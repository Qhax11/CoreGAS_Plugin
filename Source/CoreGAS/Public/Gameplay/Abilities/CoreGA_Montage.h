// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Abilities/CoreGA_Base.h"
#include "Gameplay/Abilities/Tasks/CoreAbilityTask_PlayMontageWaitForEvent.h"
#include "CoreGA_Montage.generated.h"

class UAbilityTask_WaitDelay;
class UChooserTable;

UENUM(BlueprintType)
enum class EMontageEndPolicy : uint8
{
	Standard   UMETA(DisplayName = "Standard"),
	Never      UMETA(DisplayName = "Never"),
};

/**
 * Plays a montage on activation. Which montage: GetMontageToPlay() (BlueprintNativeEvent, override in C++ or BP).
 * Default: MontageChooser if set (evaluated with this ability as its parameter, columns bound to
 * MontageSelectionTags), else AbilityMontage. A chooser that finds nothing also falls back to AbilityMontage.
 */
UCLASS()
class COREGAS_API UCoreGA_Montage : public UCoreGA_Base
{
	GENERATED_BODY()

public:
	UCoreGA_Montage();

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/**
	 * Tags the montage chooser selects on (bind chooser columns to this; chooser parameter class = UCoreGA_Montage or
	 * a subclass). Filled on activation by GatherMontageSelectionTags: the trigger event's EventTag + InstigatorTags +
	 * TargetTags (hit reaction: attack tag, reaction strength, hit direction), plus whatever a subclass adds (dash:
	 * direction).
	 */
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|Montage")
	FGameplayTagContainer MontageSelectionTags;

protected:
	// Played when there is no chooser, or the chooser returns nothing.
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Montage")
	UAnimMontage* AbilityMontage = nullptr;

	// Optional chooser table (Result Class: AnimMontage, Parameter: this ability class) that picks the montage.
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Montage")
	TObjectPtr<UChooserTable> MontageChooser;

	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Montage")
	float PlayRate = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Montage")
	FName StartSection = NAME_None;

	// Standard: ability ends when the montage completes or is interrupted. Never: ability must be ended manually
	// (also when there is no montage to play); HandleMontageEvent still reports blend out/complete/interrupt.
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Montage")
	EMontageEndPolicy MontageEndPolicy = EMontageEndPolicy::Standard;

	// Extra seconds to keep the ability alive after blend-out begins. Ignored on interruption/cancellation. Only used when MontageEndPolicy is Standard.
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Montage")
	float PostBlendOutDelay = 0.f;

	// Gameplay events with these tags received during the montage will trigger OnEventReceived.
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Montage")
	FGameplayTagContainer WaitForEventTags;

	UFUNCTION()
	void OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageCompleted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageInterrupted(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	void OnMontageCancelled(FGameplayTag EventTag, FGameplayEventData EventData);

	UFUNCTION()
	virtual void OnEventReceived(FGameplayTag EventTag, FGameplayEventData EventData) {}

	// Montage played on activation. Default: MontageChooser result, else AbilityMontage. Attack abilities return the
	// current moveset/combo step.
	UFUNCTION(BlueprintNativeEvent, BlueprintPure = false, Category = "CoreGAS|Montage")
	UAnimMontage* GetMontageToPlay() const;
	virtual UAnimMontage* GetMontageToPlay_Implementation() const;

	// Fills MontageSelectionTags before GetMontageToPlay. Default: trigger event EventTag + InstigatorTags +
	// TargetTags. Override to add tags the ability works out itself; call Super to keep the event's tags.
	virtual void GatherMontageSelectionTags(const FGameplayEventData* TriggerEventData, FGameplayTagContainer& OutTags) const;

	bool HasMontageTask() const { return MontageTask != nullptr; }

	/**
	 * Plays a montage on a fresh task. The previous montage task (if any) is released without stopping its montage,
	 * so the new montage blends over it and its interruption does not end the ability (combo steps).
	 */
	void PlayMontage(UAnimMontage* Montage, FName Section = NAME_None);

	// Montage blended out (Never policy only), completed, interrupted or cancelled. Standard: ends the ability.
	virtual void HandleMontageEvent(bool bWasCancelled);
	void CancelBlendOutDelay();

private:
	UPROPERTY()
	UCoreAbilityTask_PlayMontageWaitForEvent* MontageTask = nullptr;

	UPROPERTY()
	UAbilityTask_WaitDelay* BlendOutDelayTask = nullptr;

	UFUNCTION()
	void OnBlendOutDelayFinished();

	void ReleaseMontageTask();
};
