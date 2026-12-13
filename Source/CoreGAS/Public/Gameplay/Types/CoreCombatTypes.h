// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/HitResult.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "CoreCombatTypes.generated.h"

class UAbilitySystemComponent;
struct FGameplayEventData;

/** How the target reacts to a hit. Built by the damage execution from the attack profile, read by the HitReaction ability. */
USTRUCT(BlueprintType)
struct COREGAS_API FCoreHitReaction
{
	GENERATED_BODY()

	// Strength of the reaction (CoreGAS.HitReaction.Light/Heavy/Knockdown). Empty = default reaction.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CoreGAS", meta = (Categories = "CoreGAS.HitReaction"))
	FGameplayTag ReactionTag;

	// Distance (cm) the target is pushed. 0 = no knockback.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CoreGAS")
	float KnockbackDistance = 0.f;

	// World-space push direction (flattened, normalized). Zero = away from the instigator.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CoreGAS")
	FVector KnockbackDirection = FVector::ZeroVector;

	// Side of the target the hit came from (CoreGAS.HitDirection.*). Filled by UCoreCombatLibrary::DispatchHit
	// from the knockback direction when empty; also sent in the event's TargetTags (hit reaction montage chooser).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "CoreGAS", meta = (Categories = "CoreGAS.HitDirection"))
	FGameplayTag HitDirection;
};

/** Carries an FCoreHitReaction inside FGameplayEventData::TargetData (Event.HitReaction / Event.Death payload). */
USTRUCT()
struct COREGAS_API FCoreHitReactionTargetData : public FGameplayAbilityTargetData
{
	GENERATED_BODY()

	UPROPERTY()
	FCoreHitReaction Reaction;

	virtual UScriptStruct* GetScriptStruct() const override { return StaticStruct(); }
};

/** One resolved hit, broadcast by UCoreCombatLibrary::DispatchHit to both ASCs and used to trigger the target's reaction. */
USTRUCT(BlueprintType)
struct COREGAS_API FCoreHitData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	TObjectPtr<AActor> SourceActor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	TObjectPtr<UAbilitySystemComponent> SourceASC = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	TObjectPtr<UAbilitySystemComponent> TargetASC = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	FHitResult HitResult;

	// Attack that caused the hit (empty for damage that did not come from an attack profile).
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS", meta = (Categories = "CoreGAS.Attack"))
	FGameplayTag AttackTag;

	// Damage actually removed from Health (after mitigation, clamped to the remaining health).
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	float DamageDealt = 0.f;

	// Target health once this hit is applied. Computed by the execution: the attribute itself is not updated yet
	// while DispatchHit runs, so listeners must read this instead of the attribute.
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	float NewHealth = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	bool bLethal = false;

	// Hit landed on a blocking target: no damage, no reaction event; delegates still fire.
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	bool bBlocked = false;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	FCoreHitReaction Reaction;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCoreOnHit, const FCoreHitData&, HitData);
