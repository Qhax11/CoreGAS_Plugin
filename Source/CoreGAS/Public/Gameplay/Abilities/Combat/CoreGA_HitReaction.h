// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Abilities/CoreGA_Montage.h"
#include "CoreGA_HitReaction.generated.h"

/**
 * Triggered by CoreGAS.Event.HitReaction (sent by UCoreCombatLibrary::DispatchHit). Pushes the character
 * KnockbackDistance along KnockbackDirection with root motion (FCoreHitReaction payload) and plays a reaction montage.
 * Ends when both are done. A new hit restarts the reaction (InstancedPerActor + retrigger).
 *
 * Montage: the base montage ability's selection. The event's tags (attack tag, CoreGAS.HitReaction.* strength,
 * CoreGAS.HitDirection.* side) land in MontageSelectionTags, so a MontageChooser with tag columns bound to it picks
 * the pack's reaction; AbilityMontage is the fallback. One BP subclass + chooser per combat style
 * (CombatStyles/<Style>/Abilities/HitReaction/), granted through the style's DefaultAbilities.
 */
UCLASS()
class COREGAS_API UCoreGA_HitReaction : public UCoreGA_Montage
{
	GENERATED_BODY()

public:
	UCoreGA_HitReaction();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

protected:
	// Seconds the knockback distance is covered in.
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|HitReaction", meta = (ClampMin = "0.01"))
	float KnockbackDuration = 0.2f;

	virtual void HandleMontageEvent(bool bWasCancelled) override;

private:
	UFUNCTION()
	void OnKnockbackFinished();

	void TryEnd();

	bool bKnockbackPending = false;
	bool bMontagePending = false;
};
