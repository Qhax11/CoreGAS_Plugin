// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "CoreAttackProfile.generated.h"

class UGameplayEffect;

/**
 * Per-hit data of one attack. Row name is free; the AttackTag is the key, matched against the tag in the
 * montage's UCoreAttackMetaData (or a MeleeTrace notify override).
 *
 * Deliberately only "what happens when this hit lands". How the move is used (range, cooldown, input) lives
 * in the combat style moveset entry; when the AI picks it lives in the AI data.
 */
USTRUCT(BlueprintType)
struct COREGAS_API FCoreAttackProfileRow : public FTableRowBase
{
	GENERATED_BODY()

	FCoreAttackProfileRow();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack", meta = (Categories = "CoreGAS.Attack"))
	FGameplayTag AttackTag;

	// Raw damage before armor (SetByCaller CoreGAS.SetByCaller.DamageAmount).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0"))
	float Damage = 10.f;

	// Effect applied to the target. Defaults to UCoreGameplayEffect_Damage (instant, UCoreExecCalculation_Damage).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffect;

	// Distance (cm) the target is pushed back.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (ClampMin = "0"))
	float KnockbackDistance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reaction", meta = (Categories = "CoreGAS.HitReaction"))
	FGameplayTag HitReactionTag;

	// Gameplay cue executed on the target at the impact point (empty = none).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feedback", meta = (Categories = "GameplayCue"))
	FGameplayTag ImpactCueTag;

	// Authored swing direction (where the blade travels, seen from the attacker). The traced swing is used when it
	// agrees with this within UCoreGA_AttackBase::SwingDirectionTolerance, otherwise this; the result goes to the
	// impact/block cue as Normal (world direction) and this tag in AggregatedSourceTags. Empty = traced swing only.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Feedback", meta = (Categories = "CoreGAS.SwingDirection"))
	FGameplayTag SwingDirection;
};

namespace CoreAttackProfile
{
	/**
	 * Row whose AttackTag matches exactly, or null. A tag -> row name map is built once per table and rebuilt
	 * automatically when the table changes (editor edits), so lookups are a hash find.
	 */
	COREGAS_API const FCoreAttackProfileRow* Find(const UDataTable* Table, const FGameplayTag& AttackTag);

	// Override table first, then the moveset's table.
	COREGAS_API const FCoreAttackProfileRow* Find(const UDataTable* OverrideTable, const UDataTable* Table, const FGameplayTag& AttackTag);
}
