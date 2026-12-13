// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Abilities/Combat/CoreGA_AttackBase.h"
#include "CoreGA_MeleeAttack.generated.h"

class UCoreAbilityTask_PerformTrace;
class UCoreEquipmentComponent;
class ACoreWeaponBase;
class UGameplayEffect;

UCLASS()
class COREGAS_API UCoreGA_MeleeAttack : public UCoreGA_AttackBase
{
	GENERATED_BODY()

public:
	UCoreGA_MeleeAttack();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	virtual void OnEventReceived(FGameplayTag EventTag, FGameplayEventData EventData) override;
	virtual void OnStepStarted(int32 StepIndex) override;

private:
	UPROPERTY()
	TMap<FGameplayTag, TObjectPtr<UCoreAbilityTask_PerformTrace>> TraceTasks;

	// Actors already hit in the current trace window (reset on every TraceBegin and combo step).
	TSet<TWeakObjectPtr<AActor>> HitActors;

	// Attack tag the current trace window's hits use: notify override, else the playing montage's metadata tag.
	FGameplayTag TraceAttackTag;

	void StopAllTraces();

	UFUNCTION()
	void OnTraceHit(const TArray<FHitResult>& HitResults, FVector SweepDelta);
};
