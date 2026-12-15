// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#include "Gameplay/Components/CoreTargetLockComponent.h"
#include "Gameplay/Characters/Enemy/CoreEnemyBase.h"
#include "Gameplay/Debug/CoreDebugDeveloperSettings.h"
#include "Gameplay/Tags/CoreCharacterTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "DrawDebugHelpers.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"

namespace
{
	UAbilitySystemComponent* GetASC(const AActor* Actor)
	{
		return Actor ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor) : nullptr;
	}

	bool ProjectToScreen(const APlayerController* PC, const FVector& World, FVector2D& OutScreen)
	{
		return PC && PC->ProjectWorldLocationToScreen(World, OutScreen, false);
	}

	// While locked the hero faces the target itself, not the control rotation: the camera interpolates from where it was
	// looking, and a character following the control rotation turned to the camera direction first and then swung
	// along with the camera even when it already faced the target.
	void FaceTarget(ACharacter* Character, const AActor* Target, float DeltaTime)
	{
		UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
		if (!Movement || !Target || Character->HasAnyRootMotion())
		{
			return; // root-motion montages (attacks, dash) keep their facing, like physics rotation does
		}

		const FVector ToTarget = Target->GetActorLocation() - Character->GetActorLocation();
		if (ToTarget.SizeSquared2D() < 1.f)
		{
			return;
		}

		const float CurrentYaw = Character->GetActorRotation().Yaw;
		const float WantedYaw = ToTarget.Rotation().Yaw;
		const float TurnRate = Movement->RotationRate.Yaw;
		const float NewYaw = TurnRate < 0.f ? WantedYaw : FMath::FixedTurn(CurrentYaw, WantedYaw, TurnRate * DeltaTime);
		if (!FMath::IsNearlyEqual(FRotator::NormalizeAxis(NewYaw - CurrentYaw), 0.f, 1.e-3f))
		{
			Character->SetActorRotation(FRotator(0.f, NewYaw, 0.f));
		}
	}

	bool IsInsideViewport(const APlayerController* PC, const FVector2D& Screen)
	{
		int32 SizeX = 0, SizeY = 0;
		PC->GetViewportSize(SizeX, SizeY);
		return Screen.X >= 0.f && Screen.Y >= 0.f && Screen.X <= SizeX && Screen.Y <= SizeY;
	}
}

UCoreTargetLockComponent::UCoreTargetLockComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // ticks only while locked
}

void UCoreTargetLockComponent::BeginPlay()
{
	Super::BeginPlay();

	GetWorld()->GetTimerManager().SetTimer(SoftTargetTimer, this, &UCoreTargetLockComponent::UpdateSoftTarget,
		SoftTargetInterval, true);

	// Movement rotates the character toward the control rotation, so it must tick after the lock has overwritten the
	// yaw; otherwise it turns toward the player's raw yaw input for a frame (character jitter below the switch threshold).
	// Order while locked: PlayerController (input) -> this -> CharacterMovement. Ignored while this tick is disabled.
	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->PrimaryComponentTick.AddPrerequisite(this, PrimaryComponentTick);
		}
	}

	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		OwnerDeadHandle = ASC->RegisterGameplayTagEvent(CoreGAS::Character::TAG_Status_Dead, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &UCoreTargetLockComponent::OnOwnerDeadChanged);
		OwnerSprintingHandle = ASC->RegisterGameplayTagEvent(CoreGAS::Character::TAG_State_Sprinting, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &UCoreTargetLockComponent::OnOwnerSprintingChanged);
	}
}

void UCoreTargetLockComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndLock();
	SoftTarget.Reset();
	RefreshTargetedTag();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	if (UAbilitySystemComponent* ASC = GetOwnerASC())
	{
		ASC->RegisterGameplayTagEvent(CoreGAS::Character::TAG_Status_Dead, EGameplayTagEventType::NewOrRemoved).Remove(OwnerDeadHandle);
		ASC->RegisterGameplayTagEvent(CoreGAS::Character::TAG_State_Sprinting, EGameplayTagEventType::NewOrRemoved).Remove(OwnerSprintingHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UCoreTargetLockComponent::BindInput(UEnhancedInputComponent* InputComponent)
{
	if (!InputComponent)
	{
		return;
	}
	if (ToggleLockAction)
	{
		InputComponent->BindAction(ToggleLockAction, ETriggerEvent::Started, this, &UCoreTargetLockComponent::ToggleLock);
	}
	if (LookAction)
	{
		InputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &UCoreTargetLockComponent::OnLook);
		InputComponent->BindAction(LookAction, ETriggerEvent::Completed, this, &UCoreTargetLockComponent::OnLookCompleted);
	}
}

void UCoreTargetLockComponent::ToggleLock()
{
	if (IsLocked())
	{
		EndLock();
	}
	else
	{
		StartLock();
	}
}

bool UCoreTargetLockComponent::StartLock()
{
	const UAbilitySystemComponent* OwnerASC = GetOwnerASC();
	if (IsLocked() || (OwnerASC && OwnerASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_Status_Dead)))
	{
		return false;
	}

	AActor* Target = FindBestTarget(LockRadius, /*bRequireOnScreen*/ true, /*bRequireSight*/ true, nullptr);
	if (!Target)
	{
		return false;
	}

	if (APlayerController* PC = GetOwnerPlayerController())
	{
		LockYaw = PC->GetControlRotation().Yaw;
		AutoPitch = LastSetPitch = FRotator::NormalizeAxis(PC->GetControlRotation().Pitch);
		PlayerPitchOffset = 0.f;
		PitchInputIdleTime = 0.f;
		// Tick after the controller has applied this frame's look input, so the lock overrides the yaw before the
		// camera and the character read the control rotation
		AddTickPrerequisiteActor(PC);
	}

	SetLockedTarget(Target);
	OnLockStarted.Broadcast(Target);
	return true;
}

void UCoreTargetLockComponent::EndLock()
{
	if (!LockedTarget.IsValid() && !LockedTargetASC.IsValid() && !bTargetLockedTagGranted)
	{
		return;
	}

	AActor* OldTarget = LockedTarget.Get();
	SetLockedTarget(nullptr);
	OnLockEnded.Broadcast(OldTarget);
}

AActor* UCoreTargetLockComponent::GetCurrentTarget() const
{
	return LockedTarget.IsValid() ? LockedTarget.Get() : SoftTarget.Get();
}

void UCoreTargetLockComponent::SetLockedTarget(AActor* NewTarget)
{
	// Unbind the old target
	if (UAbilitySystemComponent* OldASC = LockedTargetASC.Get())
	{
		OldASC->RegisterGameplayTagEvent(CoreGAS::Character::TAG_Status_Dead, EGameplayTagEventType::NewOrRemoved).Remove(LockedTargetDeadHandle);
	}
	if (AActor* OldTarget = LockedTarget.Get())
	{
		OldTarget->OnDestroyed.RemoveDynamic(this, &UCoreTargetLockComponent::OnLockedTargetDestroyed);
	}
	LockedTargetDeadHandle.Reset();
	LockedTargetASC.Reset();

	LockedTarget = NewTarget;
	OutOfSightTime = 0.f;

	if (NewTarget)
	{
		if (UAbilitySystemComponent* NewASC = GetASC(NewTarget))
		{
			LockedTargetASC = NewASC;
			LockedTargetDeadHandle = NewASC->RegisterGameplayTagEvent(CoreGAS::Character::TAG_Status_Dead, EGameplayTagEventType::NewOrRemoved)
				.AddUObject(this, &UCoreTargetLockComponent::OnLockedTargetDeadChanged);
		}
		NewTarget->OnDestroyed.AddDynamic(this, &UCoreTargetLockComponent::OnLockedTargetDestroyed);
	}

	// Hero state
	if (UAbilitySystemComponent* OwnerASC = GetOwnerASC())
	{
		const bool bLocked = NewTarget != nullptr;
		if (bLocked != bTargetLockedTagGranted)
		{
			if (bLocked)
			{
				OwnerASC->AddLooseGameplayTag(CoreGAS::Character::TAG_State_TargetLocked);
			}
			else
			{
				OwnerASC->RemoveLooseGameplayTag(CoreGAS::Character::TAG_State_TargetLocked);
			}
			bTargetLockedTagGranted = bLocked;
		}
	}

	SetComponentTickEnabled(NewTarget != nullptr);
	RefreshStrafing();
	RefreshTargetedTag();
}

void UCoreTargetLockComponent::RefreshTargetedTag()
{
	AActor* Wanted = GetCurrentTarget();
	if (TaggedTarget.Get() == Wanted)
	{
		return;
	}
	if (UAbilitySystemComponent* OldASC = GetASC(TaggedTarget.Get()))
	{
		OldASC->RemoveLooseGameplayTag(CoreGAS::Character::TAG_State_Targeted);
	}
	TaggedTarget = Wanted;
	if (UAbilitySystemComponent* NewASC = GetASC(Wanted))
	{
		NewASC->AddLooseGameplayTag(CoreGAS::Character::TAG_State_Targeted);
	}
}

void UCoreTargetLockComponent::RefreshStrafing()
{
	UAbilitySystemComponent* OwnerASC = GetOwnerASC();
	if (!OwnerASC)
	{
		return;
	}

	// Sprinting while locked runs freely; strafing comes back when the sprint ends
	const bool bWant = IsLocked() && !OwnerASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_State_Sprinting);
	if (bWant == bStrafingGranted)
	{
		return;
	}
	if (bWant)
	{
		OwnerASC->AddLooseGameplayTag(CoreGAS::Character::TAG_State_Strafing);

		// Strafing switched the character to face the control rotation (ACoreCharacterBase::OnStrafingChanged); the
		// lock turns it toward the target itself instead (FaceTarget). Removing the tag restores the saved values.
		if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
		{
			if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
			{
				Movement->bUseControllerDesiredRotation = false;
				Movement->bOrientRotationToMovement = false;
			}
		}
	}
	else
	{
		OwnerASC->RemoveLooseGameplayTag(CoreGAS::Character::TAG_State_Strafing);
	}
	bStrafingGranted = bWant;
}

void UCoreTargetLockComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateLockedTarget(DeltaTime);
	if (IsLocked())
	{
		RotateControlToTarget(DeltaTime);
		if (bStrafingGranted) // sprinting while locked runs freely (orient to movement)
		{
			FaceTarget(Cast<ACharacter>(GetOwner()), LockedTarget.Get(), DeltaTime);
		}
	}
	DrawDebug();
}

void UCoreTargetLockComponent::UpdateLockedTarget(float DeltaTime)
{
	const AActor* Target = LockedTarget.Get();
	const AActor* Owner = GetOwner();
	if (!Target || !Owner || !IsValidTarget(Target))
	{
		// Dead targets are handled by OnLockedTargetDeadChanged; anything else invalid just ends the lock
		const UAbilitySystemComponent* TargetASC = GetASC(Target);
		if (!(TargetASC && TargetASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_Status_Dead)))
		{
			EndLock();
		}
		return;
	}

	if (FVector::Dist(Owner->GetActorLocation(), Target->GetActorLocation()) > BreakDistance)
	{
		EndLock();
		return;
	}

	OutOfSightTime = HasLineOfSight(Target) ? 0.f : OutOfSightTime + DeltaTime;
	if (OutOfSightTime > LoseSightTime)
	{
		EndLock();
	}
}

void UCoreTargetLockComponent::RotateControlToTarget(float DeltaTime)
{
	APlayerController* PC = GetOwnerPlayerController();
	const APawn* Pawn = GetOwnerPawn();
	const AActor* Target = LockedTarget.Get();
	if (!PC || !Pawn || !Target)
	{
		return;
	}

	const FVector ToTarget = Target->GetActorLocation() - Pawn->GetActorLocation();
	const float HorizontalDistance = ToTarget.Size2D();

	// Yaw from the lock's own value (not the control rotation, which already holds this frame's yaw input)
	LockYaw = FMath::RInterpTo(FRotator(0.f, LockYaw, 0.f), FRotator(0.f, ToTarget.Rotation().Yaw, 0.f), DeltaTime, CameraInterpSpeed).Yaw;

	// Automatic pitch: closer = look down more, plus the elevation to the target (stairs, tall enemies)
	const float DistanceAlpha = FMath::SmoothStep(ClosePitchDistance, FMath::Max(FarPitchDistance, ClosePitchDistance + 1.f), HorizontalDistance);
	const float Elevation = FMath::RadiansToDegrees(FMath::Atan2(ToTarget.Z, FMath::Max(HorizontalDistance, 1.f)));
	const float WantedPitch = FMath::Clamp(FMath::Lerp(ClosePitch, FarPitch, DistanceAlpha) + Elevation * ElevationInfluence, MinPitch, MaxPitch);
	AutoPitch = FMath::FInterpTo(AutoPitch, WantedPitch, DeltaTime, PitchInterpSpeed);

	// Player nudge: whatever moved the pitch since our last write is this frame's look input
	const float PitchInput = FRotator::NormalizeAxis(PC->GetControlRotation().Pitch - LastSetPitch);
	PlayerPitchOffset = FMath::Clamp(PlayerPitchOffset + PitchInput, -PlayerPitchOffsetMax, PlayerPitchOffsetMax);
	PitchInputIdleTime = FMath::IsNearlyZero(PitchInput, 0.01f) ? PitchInputIdleTime + DeltaTime : 0.f;
	if (PitchInputIdleTime >= PitchOffsetReturnDelay)
	{
		PlayerPitchOffset = FMath::FInterpTo(PlayerPitchOffset, 0.f, DeltaTime, PitchOffsetReturnSpeed);
	}

	// The clamp widens to include AutoPitch: a lock started while looking at the floor/sky (beyond Min/MaxPitch) eases
	// into the range at PitchInterpSpeed instead of snapping to the limit on the first frame
	LastSetPitch = FMath::Clamp(AutoPitch + PlayerPitchOffset, FMath::Min(MinPitch, AutoPitch), FMath::Max(MaxPitch, AutoPitch));
	PC->SetControlRotation(FRotator(LastSetPitch, LockYaw, 0.f));
}

void UCoreTargetLockComponent::UpdateSoftTarget()
{
	// Only enemies the player can see: without these checks an enemy beside/behind the camera (or behind a wall)
	// within the radius became the soft target and attacks warped to it
	SoftTarget = IsLocked() ? nullptr : FindBestTarget(SoftTargetRadius, /*bRequireOnScreen*/ true, /*bRequireSight*/ true, nullptr);
	RefreshTargetedTag();

	if (!IsLocked())
	{
		DrawDebug(); // the tick only runs while locked
	}
}

bool UCoreTargetLockComponent::IsValidTarget(const AActor* Actor) const
{
	if (!IsValid(Actor) || Actor == GetOwner() || !Actor->IsA<ACoreEnemyBase>())
	{
		return false;
	}
	const UAbilitySystemComponent* ASC = GetASC(Actor);
	return ASC && !ASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_Status_Dead);
}

bool UCoreTargetLockComponent::HasLineOfSight(const AActor* Target) const
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Target)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CoreTargetLockSight), false, Owner);
	Params.AddIgnoredActor(Target);
	return !GetWorld()->LineTraceTestByChannel(Owner->GetActorLocation(), Target->GetActorLocation(), SightChannel, Params);
}

void UCoreTargetLockComponent::GatherCandidates(float Radius, TArray<AActor*>& OutCandidates) const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	const TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes = { UEngineTypes::ConvertToObjectType(ECC_Pawn) };
	const TArray<AActor*> Ignore = { const_cast<AActor*>(Owner) };
	TArray<AActor*> Overlapped;
	UKismetSystemLibrary::SphereOverlapActors(this, Owner->GetActorLocation(), Radius, ObjectTypes,
		ACoreEnemyBase::StaticClass(), Ignore, Overlapped);

	for (AActor* Actor : Overlapped)
	{
		if (IsValidTarget(Actor))
		{
			OutCandidates.Add(Actor);
		}
	}
}

AActor* UCoreTargetLockComponent::FindBestTarget(float Radius, bool bRequireOnScreen, bool bRequireSight, const AActor* Exclude) const
{
	const APlayerController* PC = GetOwnerPlayerController();
	const AActor* Owner = GetOwner();
	if (!PC || !Owner)
	{
		return nullptr;
	}

	TArray<AActor*> Candidates;
	GatherCandidates(Radius, Candidates);

	int32 SizeX = 0, SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);
	const FVector2D ScreenCenter(SizeX * 0.5f, SizeY * 0.5f);

	AActor* Best = nullptr;
	float BestScore = -MAX_FLT;
	for (AActor* Candidate : Candidates)
	{
		if (Candidate == Exclude)
		{
			continue;
		}

		FVector2D Screen;
		if (!ProjectToScreen(PC, Candidate->GetActorLocation(), Screen) || (bRequireOnScreen && !IsInsideViewport(PC, Screen)))
		{
			continue;
		}
		if (bRequireSight && !HasLineOfSight(Candidate))
		{
			continue;
		}

		const float ScreenDistance = FVector2D::Distance(Screen, ScreenCenter);
		const float WorldDistance = FVector::Dist(Owner->GetActorLocation(), Candidate->GetActorLocation());
		const float Score = (1.f / FMath::Max(ScreenDistance, 1.f)) * 0.7f + (1.f / FMath::Max(WorldDistance, 1.f)) * 0.3f;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	return Best;
}

AActor* UCoreTargetLockComponent::FindSwitchTarget(float Direction) const
{
	const APlayerController* PC = GetOwnerPlayerController();
	const AActor* Current = LockedTarget.Get();
	FVector2D CurrentScreen;
	if (!PC || !Current || !ProjectToScreen(PC, Current->GetActorLocation(), CurrentScreen))
	{
		return nullptr;
	}

	TArray<AActor*> Candidates;
	GatherCandidates(LockRadius, Candidates);

	int32 SizeX = 0, SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);
	const float ViewportWidth = FMath::Max(SizeX, 1);
	const FVector HeroLocation = GetOwner()->GetActorLocation();

	AActor* Best = nullptr;
	float BestScore = MAX_FLT;
	for (AActor* Candidate : Candidates)
	{
		FVector2D Screen;
		if (Candidate == Current || !ProjectToScreen(PC, Candidate->GetActorLocation(), Screen) || !IsInsideViewport(PC, Screen))
		{
			continue;
		}
		// Only enemies on the flicked side of the current target
		const float ScreenOffset = (Screen.X - CurrentScreen.X) * Direction;
		if (ScreenOffset <= 0.f || !HasLineOfSight(Candidate))
		{
			continue;
		}
		// Near the hero and near the current target on screen (horizontally) wins
		const float DistanceAlpha = FVector::Dist(HeroLocation, Candidate->GetActorLocation()) / FMath::Max(LockRadius, 1.f);
		const float Score = SwitchDistanceWeight * DistanceAlpha + SwitchScreenWeight * (ScreenOffset / ViewportWidth);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}
	return Best;
}

void UCoreTargetLockComponent::OnLook(const FInputActionValue& Value)
{
	if (!IsLocked())
	{
		return;
	}

	const float X = Value.Get<FVector2D>().X;
	if (FMath::Abs(X) < SwitchResetThreshold)
	{
		bSwitchArmed = true;
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (!bSwitchArmed || FMath::Abs(X) < SwitchThreshold || Now - LastSwitchTime < SwitchCooldown)
	{
		return;
	}

	bSwitchArmed = false;
	LastSwitchTime = Now;
	if (AActor* NewTarget = FindSwitchTarget(FMath::Sign(X)))
	{
		SetLockedTarget(NewTarget);
		OnTargetChanged.Broadcast(NewTarget);
	}
}

void UCoreTargetLockComponent::OnLookCompleted(const FInputActionValue& Value)
{
	bSwitchArmed = true;
}

void UCoreTargetLockComponent::OnLockedTargetDeadChanged(const FGameplayTag Tag, int32 Count)
{
	if (Count <= 0)
	{
		return;
	}

	// Next tick: this runs inside the target's tag update, and the hand-over changes tags on other ASCs
	TWeakObjectPtr<UCoreTargetLockComponent> WeakThis(this);
	GetWorld()->GetTimerManager().SetTimerForNextTick([WeakThis]()
	{
		UCoreTargetLockComponent* Self = WeakThis.Get();
		if (!Self || !Self->IsLocked())
		{
			return;
		}

		AActor* Next = Self->bLockNextOnDeath
			? Self->FindBestTarget(Self->LockRadius, true, true, Self->LockedTarget.Get())
			: nullptr;
		if (Next)
		{
			Self->SetLockedTarget(Next);
			Self->OnTargetChanged.Broadcast(Next);
		}
		else
		{
			Self->EndLock();
		}
	});
}

void UCoreTargetLockComponent::OnOwnerDeadChanged(const FGameplayTag Tag, int32 Count)
{
	if (Count > 0)
	{
		TWeakObjectPtr<UCoreTargetLockComponent> WeakThis(this);
		GetWorld()->GetTimerManager().SetTimerForNextTick([WeakThis]()
		{
			if (UCoreTargetLockComponent* Self = WeakThis.Get())
			{
				Self->EndLock();
			}
		});
	}
}

void UCoreTargetLockComponent::OnOwnerSprintingChanged(const FGameplayTag Tag, int32 Count)
{
	RefreshStrafing();
}

void UCoreTargetLockComponent::OnLockedTargetDestroyed(AActor* DestroyedActor)
{
	if (DestroyedActor == LockedTarget.Get())
	{
		EndLock();
	}
}

void UCoreTargetLockComponent::DrawDebug() const
{
	if (!UCoreDebugDeveloperSettings::Get()->bDrawTargetLock)
	{
		return;
	}
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	UWorld* World = GetWorld();
	const FVector Location = Owner->GetActorLocation();
	if (IsLocked())
	{
		DrawDebugCircle(World, Location, LockRadius, 48, FColor::Orange, false, -1.f, 0, 2.f, FVector::ForwardVector, FVector::RightVector, false);
		DrawDebugCircle(World, Location, BreakDistance, 48, FColor::Red, false, -1.f, 0, 1.f, FVector::ForwardVector, FVector::RightVector, false);
	}
	else
	{
		DrawDebugCircle(World, Location, SoftTargetRadius, 32, FColor::Green, false, SoftTargetInterval, 0, 2.f, FVector::ForwardVector, FVector::RightVector, false);
	}

	if (const AActor* Target = GetCurrentTarget())
	{
		const FColor Color = IsLocked() ? FColor::Red : FColor::Green;
		DrawDebugSphere(World, Target->GetActorLocation() + FVector(0.f, 0.f, 120.f), 20.f, 8, Color, false, IsLocked() ? -1.f : SoftTargetInterval);
		DrawDebugLine(World, Location, Target->GetActorLocation(), Color, false, IsLocked() ? -1.f : SoftTargetInterval);
	}
}

APawn* UCoreTargetLockComponent::GetOwnerPawn() const
{
	return Cast<APawn>(GetOwner());
}

APlayerController* UCoreTargetLockComponent::GetOwnerPlayerController() const
{
	const APawn* Pawn = GetOwnerPawn();
	return Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
}

UAbilitySystemComponent* UCoreTargetLockComponent::GetOwnerASC() const
{
	return GetASC(GetOwner());
}
