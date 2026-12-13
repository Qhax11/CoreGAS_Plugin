// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CoreGameplayEffect_Damage.generated.h"

/**
 * Default damage effect of attack profile rows: instant, runs UCoreExecCalculation_Damage.
 * Expects SetByCaller CoreGAS.SetByCaller.DamageAmount (and optionally .Knockback); the attack tag and hit reaction
 * tag travel as dynamic asset tags of the spec. Subclass in BP only to add extra modifiers/cues.
 */
UCLASS()
class COREGAS_API UCoreGameplayEffect_Damage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UCoreGameplayEffect_Damage();
};
