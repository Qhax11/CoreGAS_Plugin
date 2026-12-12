// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ICoreCombatStyleProvider.generated.h"

class UCoreCombatStyleData;

UINTERFACE(MinimalAPI)
class UCoreCombatStyleProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * Lets systems (anim instance, equipment...) ask an actor for its combat style without
 * knowing whether it is an enemy, a hero, or where the style is stored.
 */
class COREGAS_API ICoreCombatStyleProvider
{
	GENERATED_BODY()

public:
	virtual UCoreCombatStyleData* GetCombatStyle() const { return nullptr; }
};
