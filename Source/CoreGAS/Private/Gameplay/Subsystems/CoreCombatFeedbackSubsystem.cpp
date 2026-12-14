// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#include "Gameplay/Subsystems/CoreCombatFeedbackSubsystem.h"
#include "Gameplay/Subsystems/CoreSpawnSubsystem.h"
#include "Gameplay/Settings/CoreCombatDeveloperSettings.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

bool UCoreCombatFeedbackSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UCoreCombatFeedbackSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UCoreCombatFeedbackSubsystem, STATGROUP_Tickables);
}

void UCoreCombatFeedbackSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	UGameInstance* GameInstance = InWorld.GetGameInstance();
	UCoreSpawnSubsystem* SpawnSubsystem = GameInstance ? GameInstance->GetSubsystem<UCoreSpawnSubsystem>() : nullptr;
	if (!SpawnSubsystem)
	{
		return;
	}

	SpawnSubsystem->OnHeroSpawn.AddDynamic(this, &UCoreCombatFeedbackSubsystem::OnHeroSpawned);

	// Hero already spawned in this world (the spawn subsystem outlives worlds, so check the world)
	const FHeroSpawnData& Last = SpawnSubsystem->GetLastHeroSpawnData();
	if (SpawnSubsystem->IsHeroSpawned() && IsValid(Last.HeroActor) && Last.HeroActor->GetWorld() == &InWorld)
	{
		BindHero(Last.HeroASC);
	}
}

void UCoreCombatFeedbackSubsystem::Deinitialize()
{
	StopAllHitStops();
	UnbindHero();

	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UCoreSpawnSubsystem* SpawnSubsystem = GameInstance->GetSubsystem<UCoreSpawnSubsystem>())
			{
				SpawnSubsystem->OnHeroSpawn.RemoveDynamic(this, &UCoreCombatFeedbackSubsystem::OnHeroSpawned);
			}
		}
	}

	Super::Deinitialize();
}

void UCoreCombatFeedbackSubsystem::OnHeroSpawned(const FHeroSpawnData& SpawnData)
{
	if (SpawnData.HeroActor && SpawnData.HeroActor->GetWorld() == GetWorld())
	{
		BindHero(SpawnData.HeroASC);
	}
}

void UCoreCombatFeedbackSubsystem::BindHero(UCoreASCBase* ASC)
{
	if (HeroASC.Get() == ASC)
	{
		return;
	}
	UnbindHero();
	if (!ASC)
	{
		return;
	}

	HeroASC = ASC;
	ASC->OnHitReceived.AddDynamic(this, &UCoreCombatFeedbackSubsystem::OnHeroHitReceived);
	ASC->OnHitDealt.AddDynamic(this, &UCoreCombatFeedbackSubsystem::OnHeroHitDealt);
}

void UCoreCombatFeedbackSubsystem::UnbindHero()
{
	if (UCoreASCBase* ASC = HeroASC.Get())
	{
		ASC->OnHitReceived.RemoveDynamic(this, &UCoreCombatFeedbackSubsystem::OnHeroHitReceived);
		ASC->OnHitDealt.RemoveDynamic(this, &UCoreCombatFeedbackSubsystem::OnHeroHitDealt);
	}
	HeroASC.Reset();
}

void UCoreCombatFeedbackSubsystem::OnHeroHitReceived(const FCoreHitData& HitData)
{
	const ECoreCombatFeedbackEvent Event = HitData.bParried ? ECoreCombatFeedbackEvent::Parry
		: HitData.bBlocked ? ECoreCombatFeedbackEvent::Block
		: ECoreCombatFeedbackEvent::HitReceived;
	HandleEvent(Event, HitData);
}

void UCoreCombatFeedbackSubsystem::OnHeroHitDealt(const FCoreHitData& HitData)
{
	// The player's hit got blocked or parried by an enemy: no event for it yet
	if (HitData.bBlocked || HitData.bParried)
	{
		return;
	}
	HandleEvent(HitData.bLethal ? ECoreCombatFeedbackEvent::Kill : ECoreCombatFeedbackEvent::HitDealt, HitData);
}

void UCoreCombatFeedbackSubsystem::HandleEvent(ECoreCombatFeedbackEvent Event, const FCoreHitData& HitData)
{
	PlayFeedback(Event, HitData.SourceActor, HitData.TargetActor);
	OnPlayerCombatEvent.Broadcast(Event, HitData);
}

void UCoreCombatFeedbackSubsystem::PlayFeedback(ECoreCombatFeedbackEvent Event, AActor* Source, AActor* Target)
{
	const UCoreCombatDeveloperSettings* Settings = UCoreCombatDeveloperSettings::Get();
	const FCoreHitFeedback& Feedback = Settings->GetFeedback(Event);

	if (Settings->bEnableHitStop)
	{
		ApplyHitStop(Feedback.HitStopMode, Feedback.HitStopDuration, Feedback.HitStopTimeDilation, Source, Target);
	}
	if (Settings->bEnableCameraShake)
	{
		PlayCameraShake(Feedback);
	}
}

void UCoreCombatFeedbackSubsystem::ApplyHitStop(ECoreHitStopMode Mode, float Duration, float TimeDilation, AActor* Source, AActor* Target)
{
	UWorld* World = GetWorld();
	if (!World || Mode == ECoreHitStopMode::None || Duration <= 0.f)
	{
		return;
	}

	TimeDilation = FMath::Clamp(TimeDilation, 0.001f, 1.f);
	const double EndTime = World->GetRealTimeSeconds() + Duration;

	if (Mode == ECoreHitStopMode::Global)
	{
		if (!bGlobalHitStopActive)
		{
			SavedGlobalTimeDilation = UGameplayStatics::GetGlobalTimeDilation(World);
			bGlobalHitStopActive = true;
		}
		UGameplayStatics::SetGlobalTimeDilation(World, FMath::Min(TimeDilation, SavedGlobalTimeDilation));
		GlobalHitStopEndTime = FMath::Max(GlobalHitStopEndTime, EndTime);
		return;
	}

	for (AActor* Actor : { Source, Target })
	{
		if (!IsValid(Actor))
		{
			continue;
		}
		if (!LocalHitStopActors.Contains(Actor))
		{
			LocalHitStopActors.Add(Actor, Actor->CustomTimeDilation); // original value, kept through overlapping stops
		}
		Actor->CustomTimeDilation = TimeDilation;
	}
	LocalHitStopEndTime = FMath::Max(LocalHitStopEndTime, EndTime);
}

void UCoreCombatFeedbackSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (LocalHitStopActors.IsEmpty() && !bGlobalHitStopActive)
	{
		return;
	}

	// Real time: a global hit stop slows the world's own clock (and DeltaTime) too
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (!LocalHitStopActors.IsEmpty() && Now >= LocalHitStopEndTime)
	{
		EndLocalHitStop();
	}
	if (bGlobalHitStopActive && Now >= GlobalHitStopEndTime)
	{
		EndGlobalHitStop();
	}
}

void UCoreCombatFeedbackSubsystem::StopAllHitStops()
{
	EndLocalHitStop();
	EndGlobalHitStop();
}

void UCoreCombatFeedbackSubsystem::EndLocalHitStop()
{
	for (const TPair<TWeakObjectPtr<AActor>, float>& Pair : LocalHitStopActors)
	{
		if (AActor* Actor = Pair.Key.Get())
		{
			Actor->CustomTimeDilation = Pair.Value;
		}
	}
	LocalHitStopActors.Reset();
	LocalHitStopEndTime = 0.0;
}

void UCoreCombatFeedbackSubsystem::EndGlobalHitStop()
{
	if (!bGlobalHitStopActive)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		UGameplayStatics::SetGlobalTimeDilation(World, SavedGlobalTimeDilation);
	}
	bGlobalHitStopActive = false;
	GlobalHitStopEndTime = 0.0;
}

void UCoreCombatFeedbackSubsystem::PlayCameraShake(const FCoreHitFeedback& Feedback) const
{
	if (Feedback.CameraShake.IsNull() || Feedback.CameraShakeScale <= 0.f)
	{
		return;
	}

	const UCoreASCBase* ASC = HeroASC.Get();
	const APawn* HeroPawn = ASC ? Cast<APawn>(ASC->GetAvatarActor()) : nullptr;
	const APlayerController* PC = HeroPawn ? Cast<APlayerController>(HeroPawn->GetController()) : nullptr;
	if (!PC || !PC->PlayerCameraManager)
	{
		return;
	}

	if (const TSubclassOf<UCameraShakeBase> ShakeClass = Feedback.CameraShake.LoadSynchronous())
	{
		PC->PlayerCameraManager->StartCameraShake(ShakeClass, Feedback.CameraShakeScale);
	}
}
