// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "GameplayEffect.h"
#include "Gameplay/Abilities/CoreGA_Base.h"
#include "CoreGASData.generated.h"

class UDataTable;
class UInputAction;

USTRUCT(BlueprintType)
struct FCoreAbilityInputBinding
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UInputAction> InputAction;

	UPROPERTY(EditDefaultsOnly, Meta = (Categories = "CoreGAS.Input"))
	FGameplayTag InputTag;
};

UCLASS(BlueprintType)
class COREGAS_API UCoreGASData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Abilities|Combat|Attack")
	TArray<TSubclassOf<UCoreGA_Base>> AttackAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Abilities|Combat|Combo")
	TArray<TSubclassOf<UCoreGA_Base>> ComboAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Abilities|Combat|Reactions")
	TArray<TSubclassOf<UCoreGA_Base>> ReactionAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Abilities|Movement")
	TArray<TSubclassOf<UCoreGA_Base>> MovementAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Abilities|Passive")
	TArray<TSubclassOf<UCoreGA_Base>> PassiveAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Abilities|Utility")
	TArray<TSubclassOf<UCoreGA_Base>> UtilityAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Effects")
	TArray<TSubclassOf<UGameplayEffect>> StartupEffects;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Attributes")
	TSoftObjectPtr<UDataTable> AttributeInitializationData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Tags")
	FGameplayTagContainer PermanentTags;

	// Optional per-character balance (row type FCoreAttackProfileRow). Rows found here win over the combat style
	// moveset's AttackProfileTable for the same attack tag; missing rows fall back to the style table.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Combat", meta = (RequiredAssetDataTags = "RowStructure=/Script/CoreGAS.CoreAttackProfileRow"))
	TObjectPtr<UDataTable> AttackProfileOverride;
};
