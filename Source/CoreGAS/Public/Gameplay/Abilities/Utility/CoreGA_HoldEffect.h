// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Abilities/CoreGA_Base.h"
#include "CoreGA_HoldEffect.generated.h"

class UGameplayEffect;

UCLASS()
class COREGAS_API UCoreGA_HoldEffect : public UCoreGA_Base
{
	GENERATED_BODY()

public:
	UCoreGA_HoldEffect();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|HoldEffect")
	TSubclassOf<UGameplayEffect> EffectToApply;

private:
	FActiveGameplayEffectHandle ActiveEffectHandle;
};
