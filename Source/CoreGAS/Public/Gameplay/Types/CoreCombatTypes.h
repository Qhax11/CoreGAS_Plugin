// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/HitResult.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "CoreCombatTypes.generated.h"

class UAbilitySystemComponent;
class UCameraShakeBase;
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

	// Hit was parried by the target: no damage, no reaction event; delegates still fire. No parry mechanic sets it
	// yet; UCoreCombatFeedbackSubsystem already plays the Parry feedback for it.
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	bool bParried = false;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS")
	FCoreHitReaction Reaction;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCoreOnHit, const FCoreHitData&, HitData);

/** Hit stop (hit freeze): briefly slows time when a hit lands. */
UENUM(BlueprintType)
enum class ECoreHitStopMode : uint8
{
	None,
	// Only the hit's source and target slow down (their CustomTimeDilation); everything else keeps running
	Local,
	// The whole world slows down (global time dilation)
	Global
};

/** Player-centred combat moments the combat feedback subsystem reacts to (hit stop, camera shake). */
UENUM(BlueprintType)
enum class ECoreCombatFeedbackEvent : uint8
{
	// The player hit an enemy (not lethal)
	HitDealt,
	// The player's hit killed an enemy
	Kill,
	// An enemy hit the player
	HitReceived,
	// The player blocked an enemy hit
	Block,
	// The player parried an enemy hit
	Parry
};

/** Feedback for one ECoreCombatFeedbackEvent (UCoreCombatDeveloperSettings). */
USTRUCT(BlueprintType)
struct COREGAS_API FCoreHitFeedback
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Stop")
	ECoreHitStopMode HitStopMode = ECoreHitStopMode::Local;

	// Real-time seconds the slow-down lasts
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Stop", meta = (ClampMin = "0", ClampMax = "1", EditCondition = "HitStopMode != ECoreHitStopMode::None"))
	float HitStopDuration = 0.06f;

	// Time scale during the hit stop (0.01 = nearly frozen, 1 = no effect)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hit Stop", meta = (ClampMin = "0.001", ClampMax = "1", EditCondition = "HitStopMode != ECoreHitStopMode::None"))
	float HitStopTimeDilation = 0.02f;

	// Played on the player's camera; empty = no shake
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera Shake")
	TSoftClassPtr<UCameraShakeBase> CameraShake;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Camera Shake", meta = (ClampMin = "0"))
	float CameraShakeScale = 1.f;
};
