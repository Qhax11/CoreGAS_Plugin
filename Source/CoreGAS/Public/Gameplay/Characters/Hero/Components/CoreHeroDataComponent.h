// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CoreHeroDataComponent.generated.h"

class UCoreHeroGASData;
class UCoreCombatStyleData;
class UCoreASCBase;
class UAttributeSet;

UCLASS()
class COREGAS_API UCoreHeroDataComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Data")
	TObjectPtr<UCoreHeroGASData> GASData;

	// Weapon set / animation pack this hero uses (weapons via the equipment component, anims via ICoreCombatStyleProvider).
	// Static for now; runtime switching (weapon swap) is a planned extension.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UCoreCombatStyleData> CombatStyle;

	void Initialize(UCoreASCBase* ASC, UAttributeSet* AttributeSet);
};
