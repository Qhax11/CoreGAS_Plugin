// Fill out your copyright notice in the Description page of Project Settings.


#include "Gameplay/Abilities/CoreGA_Base.h"
#include "AbilitySystemComponent.h"

UCoreGA_Base::UCoreGA_Base()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;
}

void UCoreGA_Base::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (bCommitCooldownOnActivate)
	{
		CommitAbilityCooldown(Handle, ActorInfo, ActivationInfo, true);
	}

	if (bCommitCostOnActivate)
	{
		CommitAbilityCost(Handle, ActorInfo, ActivationInfo);
	}
}

void UCoreGA_Base::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	RemoveAllNotifyTags();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCoreGA_Base::GrantNotifyTags(const UAnimNotifyState* Notify, const UAnimSequenceBase* Animation, const FGameplayTagContainer& Tags)
{
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC || !IsInstantiated() || !IsActive() || Tags.IsEmpty())
	{
		return;
	}

	ASC->AddLooseGameplayTags(Tags);
	NotifyTagGrants.Add({ Notify, Animation, Tags });
}

void UCoreGA_Base::RemoveNotifyTags(const UAnimNotifyState* Notify, const UAnimSequenceBase* Animation)
{
	const int32 Index = NotifyTagGrants.IndexOfByPredicate([Notify, Animation](const FNotifyTagGrant& Grant)
	{
		return Grant.Notify.Get() == Notify && Grant.Animation.Get() == Animation;
	});
	if (Index == INDEX_NONE)
	{
		return;
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		ASC->RemoveLooseGameplayTags(NotifyTagGrants[Index].Tags);
	}
	NotifyTagGrants.RemoveAt(Index);
}

void UCoreGA_Base::RemoveAllNotifyTags()
{
	if (NotifyTagGrants.IsEmpty())
	{
		return;
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo())
	{
		for (const FNotifyTagGrant& Grant : NotifyTagGrants)
		{
			ASC->RemoveLooseGameplayTags(Grant.Tags);
		}
	}
	NotifyTagGrants.Reset();
}
