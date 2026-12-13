// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Gameplay/Tags/CoreInputTags.h"
#include "CoreGA_Base.generated.h"

class UAnimNotifyState;
class UAnimSequenceBase;


UCLASS()
class COREGAS_API UCoreGA_Base : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UCoreGA_Base();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Ability", Meta = (Categories = "CoreGAS.Input"))
	FGameplayTag AbilityInputTag;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	// Montage-window tags (UCoreAnimNotifyState_GrantTags on a montage this ability plays). Added as loose tags,
	// owned by this ability: removed by the matching window end or when the ability ends.
	void GrantNotifyTags(const UAnimNotifyState* Notify, const UAnimSequenceBase* Animation, const FGameplayTagContainer& Tags);
	void RemoveNotifyTags(const UAnimNotifyState* Notify, const UAnimSequenceBase* Animation);

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Ability|Commit")
	bool bCommitCooldownOnActivate = true;

	UPROPERTY(EditDefaultsOnly, Category = "Ability|Commit")
	bool bCommitCostOnActivate = true;

private:
	struct FNotifyTagGrant
	{
		TWeakObjectPtr<const UAnimNotifyState> Notify;
		TWeakObjectPtr<const UAnimSequenceBase> Animation;
		FGameplayTagContainer Tags;
	};
	TArray<FNotifyTagGrant> NotifyTagGrants;

	void RemoveAllNotifyTags();
};
