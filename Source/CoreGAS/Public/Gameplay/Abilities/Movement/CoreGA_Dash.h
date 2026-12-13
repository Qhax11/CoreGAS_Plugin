// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Abilities/CoreGA_Montage.h"
#include "GameplayTagContainer.h"
#include "CoreGA_Dash.generated.h"

/**
 * Directional dash. One BP subclass + montage chooser per combat style, granted by the style's DefaultAbilities
 * (CombatStyles/<Style>/Abilities/Dash/): the chooser picks the montage from the CoreGAS.Ability.Direction.* tag in
 * MontageSelectionTags. Distance and i-frames live in the montage: root motion (a motion warping notify can make the
 * distance dynamic later) and a GrantTags window with CoreGAS.Status.Invincible (removed when the ability ends).
 *
 * Direction: a CoreGAS.Ability.Direction.* tag in the trigger event's Instigator/Target tags wins (AI); otherwise
 * the movement input (pending this frame, else last frame's) relative to the actor's facing (4 directions); no
 * input -> NoInputDirection. Owns CoreGAS.State.Dodge while active (blocks attacks).
 * Input: AbilityInputTag (default CoreGAS.Input.Movement.Dash), routed like any other ability input.
 */
UCLASS()
class COREGAS_API UCoreGA_Dash : public UCoreGA_Montage
{
	GENERATED_BODY()

public:
	UCoreGA_Dash();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	// Direction of the running dash (CoreGAS.Ability.Direction.*).
	UFUNCTION(BlueprintPure, Category = "CoreGAS|Dash")
	FGameplayTag GetDashDirection() const { return DashDirection; }

	// Maps a direction in the actor's frame (X forward, Y right) to a CoreGAS.Ability.Direction.* tag.
	static FGameplayTag GetDirectionTag(const FVector& LocalDirection);

protected:
	// Direction when there is no movement input and the trigger event gives none.
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Dash", meta = (Categories = "CoreGAS.Ability.Direction"))
	FGameplayTag NoInputDirection;

	virtual void GatherMontageSelectionTags(const FGameplayEventData* TriggerEventData, FGameplayTagContainer& OutTags) const override;

	FGameplayTag ResolveDirection(const FGameplayEventData* TriggerEventData) const;

private:
	FGameplayTag DashDirection;
};
