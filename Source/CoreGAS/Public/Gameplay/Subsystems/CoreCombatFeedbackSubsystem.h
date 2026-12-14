// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "Gameplay/Types/CoreCombatTypes.h"
#include "CoreCombatFeedbackSubsystem.generated.h"

class UCoreASCBase;
struct FHeroSpawnData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCoreOnCombatFeedbackEvent, ECoreCombatFeedbackEvent, Event, const FCoreHitData&, HitData);

/**
 * Hit feel for the player's fights: listens to the hero ASC's OnHitReceived / OnHitDealt (UCoreCombatLibrary::DispatchHit),
 * classifies each hit as a player combat event (hit dealt, kill, hit received, block, parry) and plays its hit stop and
 * camera shake from UCoreCombatDeveloperSettings. Enemy-vs-enemy hits are ignored.
 *
 * Hit stop: Local = the hit's source and target get CustomTimeDilation; Global = world time dilation. Durations are
 * real time. Overlapping hit stops merge (the later end wins; actors already slowed keep their original dilation).
 */
UCLASS()
class COREGAS_API UCoreCombatFeedbackSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// Plays the settings' feedback for Event (also usable from abilities/BP for moments that are not hits)
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Combat Feedback")
	void PlayFeedback(ECoreCombatFeedbackEvent Event, AActor* Source, AActor* Target);

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Combat Feedback")
	void ApplyHitStop(ECoreHitStopMode Mode, float Duration, float TimeDilation, AActor* Source, AActor* Target);

	// Ends every running hit stop now (e.g. on pause menu / level change)
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Combat Feedback")
	void StopAllHitStops();

	// Every classified player combat event (UI, sound, rumble...)
	UPROPERTY(BlueprintAssignable, Category = "CoreGAS|Combat Feedback")
	FCoreOnCombatFeedbackEvent OnPlayerCombatEvent;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	UFUNCTION()
	void OnHeroSpawned(const FHeroSpawnData& SpawnData);

	UFUNCTION()
	void OnHeroHitReceived(const FCoreHitData& HitData);

	UFUNCTION()
	void OnHeroHitDealt(const FCoreHitData& HitData);

	void BindHero(UCoreASCBase* ASC);
	void UnbindHero();
	void HandleEvent(ECoreCombatFeedbackEvent Event, const FCoreHitData& HitData);
	void PlayCameraShake(const FCoreHitFeedback& Feedback) const;
	void EndLocalHitStop();
	void EndGlobalHitStop();

	TWeakObjectPtr<UCoreASCBase> HeroASC;

	// Actors slowed by a local hit stop -> their CustomTimeDilation before it
	TMap<TWeakObjectPtr<AActor>, float> LocalHitStopActors;
	double LocalHitStopEndTime = 0.0;

	double GlobalHitStopEndTime = 0.0;
	float SavedGlobalTimeDilation = 1.f;
	bool bGlobalHitStopActive = false;
};
