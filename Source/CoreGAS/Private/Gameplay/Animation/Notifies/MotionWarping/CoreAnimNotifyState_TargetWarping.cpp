// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#include "Gameplay/Animation/Notifies/MotionWarping/CoreAnimNotifyState_TargetWarping.h"
#include "Gameplay/Interfaces/ICoreCombatInterface.h"
#include "MotionWarpingComponent.h"
#include "RootMotionModifier.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimTypes.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/KismetMathLibrary.h"

URootMotionModifier* UCoreAnimNotifyState_TargetWarping::AddRootMotionModifier_Implementation(UMotionWarpingComponent* MotionWarpingComp,
	const UAnimSequenceBase* Animation, float StartTime, float EndTime, int32 TrackIndex) const
{
	// Before the window starts, so the modifier finds its target on its first update
	if (MotionWarpingComp)
	{
		const float NaturalTravel = Animation
			? UMotionWarpingUtilities::ExtractRootMotionFromAnimation(Animation, StartTime, EndTime).GetTranslation().Size2D()
			: 0.f;
		SetWarpTarget(MotionWarpingComp->GetOwner(), MotionWarpingComp, NaturalTravel);
	}
	return Super::AddRootMotionModifier_Implementation(MotionWarpingComp, Animation, StartTime, EndTime, TrackIndex);
}

void UCoreAnimNotifyState_TargetWarping::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	UpdateWarpTarget(MeshComp, Animation, EventReference);
}

void UCoreAnimNotifyState_TargetWarping::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (bUpdateWarpTargetOnTick) 
	{
		UpdateWarpTarget(MeshComp, Animation, EventReference);
	}
}

#if WITH_EDITOR
bool UCoreAnimNotifyState_TargetWarping::CanEditChange(const FProperty* InProperty) const
{
	const bool ParentVal = Super::CanEditChange(InProperty);

	if (InProperty && (InProperty->GetFName() == GET_MEMBER_NAME_CHECKED(UCoreAnimNotifyState_TargetWarping, StopDistanceFromTarget)
		|| InProperty->GetFName() == GET_MEMBER_NAME_CHECKED(UCoreAnimNotifyState_TargetWarping, MaxExtraDistance)))
	{
		const URootMotionModifier_Warp* WarpModifier = Cast<URootMotionModifier_Warp>(RootMotionModifier);
		return ParentVal && WarpModifier && WarpModifier->bWarpTranslation;
	}

	return ParentVal;
}
#endif

float UCoreAnimNotifyState_TargetWarping::GetNaturalTravel(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference) const
{
	const FAnimNotifyEvent* Event = EventReference.GetNotify();
	if (!Animation || !Event)
	{
		return 0.f;
	}

	float StartTime = Event->GetTriggerTime();
	const float EndTime = Event->GetEndTriggerTime();

	// Updating on tick: only what is left of the window counts
	const UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	const UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	if (Montage && AnimInstance && AnimInstance->Montage_IsPlaying(Montage))
	{
		StartTime = FMath::Clamp(AnimInstance->Montage_GetPosition(Montage), StartTime, EndTime);
	}

	return UMotionWarpingUtilities::ExtractRootMotionFromAnimation(Animation, StartTime, EndTime).GetTranslation().Size2D();
}

void UCoreAnimNotifyState_TargetWarping::UpdateWarpTarget(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference) const
{
	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	UMotionWarpingComponent* WarpComp = Owner ? Owner->FindComponentByClass<UMotionWarpingComponent>() : nullptr;
	if (WarpComp)
	{
		SetWarpTarget(Owner, WarpComp, GetNaturalTravel(MeshComp, Animation, EventReference));
	}
}

void UCoreAnimNotifyState_TargetWarping::SetWarpTarget(AActor* Owner, UMotionWarpingComponent* WarpComp, float NaturalTravel) const
{
	const URootMotionModifier_Warp* WarpModifier = Cast<URootMotionModifier_Warp>(RootMotionModifier);
	if (!Owner || !WarpComp || !WarpModifier)
	{
		return;
	}

	const ICoreCombatInterface* CombatInterface = Cast<ICoreCombatInterface>(Owner);
	AActor* Target = CombatInterface ? CombatInterface->GetCurrentTarget() : nullptr;

	if (!IsValid(Target))
	{
		WarpComp->RemoveWarpTarget(WarpModifier->WarpTargetName);
		return;
	}

	const FVector OwnerLocation  = Owner->GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();
	const FVector Direction      = (TargetLocation - OwnerLocation).GetSafeNormal2D();

	// Travel = to StopDistanceFromTarget in front of the target, at most the animation's own reach + MaxExtraDistance,
	// never negative (a target inside the stop distance only turns the owner, it doesn't pull it back)
	const float WantedTravel = FMath::Max(FVector::Dist2D(OwnerLocation, TargetLocation) - StopDistanceFromTarget, 0.f);
	const float MaxTravel    = NaturalTravel + MaxExtraDistance;
	const FVector WarpLocation = OwnerLocation + Direction * FMath::Min(WantedTravel, MaxTravel);

	FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(OwnerLocation, TargetLocation);
	LookAtRotation.Pitch = 0.f;
	LookAtRotation.Roll  = 0.f;

	WarpComp->AddOrUpdateWarpTargetFromLocationAndRotation(WarpModifier->WarpTargetName, WarpLocation, LookAtRotation);
}
