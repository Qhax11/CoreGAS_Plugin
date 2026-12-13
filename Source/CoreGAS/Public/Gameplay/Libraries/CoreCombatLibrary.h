// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Gameplay/Types/CoreCombatTypes.h"
#include "CoreCombatLibrary.generated.h"

struct FGameplayEventData;

/**
 * Single place where a resolved hit is announced. Called at the end of UCoreExecCalculation_Damage (and for blocked
 * hits by UCoreGA_AttackBase).
 *  1. Broadcasts UCoreASCBase::OnHitReceived on the target and OnHitDealt on the source (UI, camera shake, hit stop...).
 *  2. Unless blocked, sends CoreGAS.Event.Death (lethal) or CoreGAS.Event.HitReaction to the target with the
 *     FCoreHitReaction payload in TargetData, which triggers the matching ability. InstigatorTags = attack tag,
 *     TargetTags = reaction tag + hit direction (what a montage chooser selects on).
 *
 * Runs inside the effect execution, before the Health modifier is applied: read FCoreHitData::NewHealth/bLethal,
 * not the attribute.
 */
UCLASS()
class COREGAS_API UCoreCombatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Combat")
	static void DispatchHit(const FCoreHitData& HitData);

	// Reads the FCoreHitReaction payload of an Event.HitReaction / Event.Death event. False if the event has none.
	UFUNCTION(BlueprintPure, Category = "CoreGAS|Combat")
	static bool GetHitReactionFromEvent(const FGameplayEventData& EventData, FCoreHitReaction& OutReaction);

	// Flattened direction from source to target (zero if either is missing).
	static FVector GetKnockbackDirection(const AActor* Source, const AActor* Target);

	/**
	 * World direction of an authored CoreGAS.SwingDirection.* tag. Frame: forward = attacker -> victim (flattened,
	 * attacker forward if no victim), right/up from it, so the swing is expressed relative to the character being hit.
	 * Zero for an empty/unknown tag.
	 */
	UFUNCTION(BlueprintPure, Category = "CoreGAS|Combat")
	static FVector GetSwingDirectionVector(const AActor* Attacker, const AActor* Victim, FGameplayTag SwingDirectionTag);

	/**
	 * Final swing direction for hit effects: the traced swing (weapon tip movement) when it is within
	 * MaxDeviationDegrees of the authored direction, else the authored one (hit windows don't always match the
	 * visible swing). Either alone is used when the other is missing; zero if both are.
	 */
	UFUNCTION(BlueprintPure, Category = "CoreGAS|Combat")
	static FVector ResolveSwingDirection(const AActor* Attacker, const AActor* Victim, FGameplayTag SwingDirectionTag,
		FVector TraceSweep, float MaxDeviationDegrees, bool& bUsedTraceSweep);

	// CoreGAS.HitDirection.Front/Back/Left/Right: side of Victim that FromDirection (pointing from the victim toward the hit source) is on.
	UFUNCTION(BlueprintPure, Category = "CoreGAS|Combat")
	static FGameplayTag GetHitDirectionTag(const AActor* Victim, FVector FromDirection);
};
