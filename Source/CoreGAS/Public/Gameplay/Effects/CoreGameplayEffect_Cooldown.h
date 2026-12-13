// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CoreGameplayEffect_Cooldown.generated.h"

/**
 * Generic cooldown: duration from SetByCaller CoreGAS.SetByCaller.Cooldown, granted tag added per spec
 * (DynamicGrantedTags). Lets one ability class serve several moveset slots, each with its own cooldown:
 * the slot tag itself is granted while that slot is cooling down (see UCoreGA_AttackBase).
 */
UCLASS()
class COREGAS_API UCoreGameplayEffect_Cooldown : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UCoreGameplayEffect_Cooldown();
};
