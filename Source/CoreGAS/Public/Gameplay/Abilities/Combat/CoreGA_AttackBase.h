// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Abilities/CoreGA_Montage.h"
#include "CoreGA_AttackBase.generated.h"

class UCoreComboComponent;
struct FCoreMovesetEntry;

/**
 * Base of all attack abilities. Normally granted from a combat style moveset (UCoreASCBase::GrantMoveset):
 *  - montages come from the moveset entry; several montages = combo steps driven by UCoreComboComponent
 *  - cooldown comes from the entry and is tracked per slot (the slot tag is granted while cooling down)
 *  - each hit looks up the attack profile row of the attack tag (montage UCoreAttackMetaData or a notify override)
 *    and applies its damage effect with SetByCaller damage/knockback and the attack/reaction tags.
 * Abilities given without a moveset (GASData arrays) keep working with AbilityMontage + HitEffects.
 */
UCLASS()
class COREGAS_API UCoreGA_AttackBase : public UCoreGA_Montage
{
	GENERATED_BODY()

public:
	UCoreGA_AttackBase();

	// Max angle (deg) between the traced swing and the row's authored SwingDirection for the traced one to be used
	UPROPERTY(EditDefaultsOnly, Category = "Attack|Feedback", meta = (ClampMin = "0", ClampMax = "180"))
	float SwingDirectionTolerance = 45.f;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) override;

	virtual bool CheckCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

	virtual void ApplyCooldown(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo) const override;

	// Moveset entry and slot of a granted spec (works on the CDO too: used by CheckCooldown before instancing).
	static const FCoreMovesetEntry* FindMovesetEntry(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, FGameplayTag* OutSlotTag = nullptr);

protected:
	// Used only when no attack profile row is found for the hit (abilities not granted from a moveset).
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|AttackBase")
	TArray<TSubclassOf<UGameplayEffect>> HitEffects;

	virtual UAnimMontage* GetMontageToPlay_Implementation() const override;

	// Called when a combo step's montage starts (0 on activation). Reset per-step state here.
	virtual void OnStepStarted(int32 StepIndex) {}

	// Attack tag of the montage currently playing (UCoreAttackMetaData), or empty.
	FGameplayTag GetCurrentAttackTag() const;

	const FCoreMovesetEntry* GetMovesetEntry() const { return CachedEntry; }

	/**
	 * Central hit handler: friendly-fire guard -> block (cue + blocked DispatchHit) -> attack profile damage effect
	 * (or legacy HitEffects when the attack tag has no profile row).
	 */
	// TraceSweep: weapon tip movement at the hit (from the trace task); resolved against the row's SwingDirection for cues
	void ApplyHitToTarget(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC, const FHitResult& Hit,
		const FGameplayTag& AttackTag, const FVector& TraceSweep = FVector::ZeroVector);
	void ApplyHitToTarget(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC, const FHitResult& Hit);

private:
	void OnComboAdvance();

	const FCoreMovesetEntry* CachedEntry = nullptr;

	UPROPERTY()
	TObjectPtr<UCoreComboComponent> ComboComponent;

	FDelegateHandle ComboAdvanceHandle;
	int32 CurrentStep = 0;
};
