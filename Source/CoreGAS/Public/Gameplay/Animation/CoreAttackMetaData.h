// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimMetaData.h"
#include "GameplayTagContainer.h"
#include "CoreAttackMetaData.generated.h"

class UAnimationAsset;

/**
 * Identifies which attack an animation montage performs. The tag is the key into the attack profile
 * DataTable (FCoreAttackProfileRow::AttackTag) of the owner's combat style moveset (or its override table).
 * Add it in the montage editor: Asset Details > Meta Data > + CoreAttackMetaData.
 * A single hit inside the montage can use a different profile via UCoreAnimNotifyState_MeleeTrace::AttackTagOverride.
 */
UCLASS(meta = (DisplayName = "Core Attack Meta Data"))
class COREGAS_API UCoreAttackMetaData : public UAnimMetaData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "CoreGAS", meta = (Categories = "CoreGAS.Attack"))
	FGameplayTag AttackTag;

	// First UCoreAttackMetaData tag found on the asset, or an empty tag.
	static FGameplayTag GetAttackTag(const UAnimationAsset* Asset);
};
