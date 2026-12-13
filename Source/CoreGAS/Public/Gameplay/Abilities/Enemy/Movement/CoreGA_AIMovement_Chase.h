// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Abilities/Enemy/Movement/CoreGA_AIMovementBase.h"
#include "CoreGA_AIMovement_Chase.generated.h"

UCLASS()
class COREGAS_API UCoreGA_AIMovement_Chase : public UCoreGA_AIMovementBase
{
	GENERATED_BODY()

public:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	UFUNCTION()
	void OnMoveCancelled();
};
