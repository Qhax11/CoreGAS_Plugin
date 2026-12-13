// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Abilities/Combat/CoreGA_HitReaction.h"
#include "Gameplay/Libraries/CoreCombatLibrary.h"
#include "Gameplay/Tags/CoreCombatTags.h"
#include "Gameplay/Tags/CoreCharacterTags.h"
#include "Abilities/Tasks/AbilityTask_ApplyRootMotionConstantForce.h"
#include "GameFramework/Character.h"

UCoreGA_HitReaction::UCoreGA_HitReaction()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	bRetriggerInstancedAbility = true;

	FAbilityTriggerData TriggerData;
	TriggerData.TriggerTag = CoreGAS::Combat::TAG_Event_HitReaction;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	AbilityTriggers.Add(TriggerData);

	bCommitCooldownOnActivate = false;
	bCommitCostOnActivate = false;

	// Ends itself once both the knockback and the montage are done
	MontageEndPolicy = EMontageEndPolicy::Never;

	// Owned while reacting: attacks are blocked (UCoreGA_AttackBase ActivationBlockedTags) and running ones cancelled
	ActivationOwnedTags.AddTag(CoreGAS::Character::TAG_State_HitReact);
	CancelAbilitiesWithTag.AddTag(CoreGAS::Combat::TAG_Ability_Attack);
}

void UCoreGA_HitReaction::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	bKnockbackPending = false;
	bMontagePending = false;

	// Picks and plays the montage (chooser on the event's tags)
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!IsActive())
	{
		return;
	}
	bMontagePending = HasMontageTask();

	FCoreHitReaction Reaction;
	if (TriggerEventData && !UCoreCombatLibrary::GetHitReactionFromEvent(*TriggerEventData, Reaction))
	{
		Reaction.KnockbackDirection = UCoreCombatLibrary::GetKnockbackDirection(TriggerEventData->Instigator, GetAvatarActorFromActorInfo());
	}

	const FVector Direction = Reaction.KnockbackDirection.GetSafeNormal2D();
	if (Reaction.KnockbackDistance > 0.f && !Direction.IsNearlyZero() && Cast<ACharacter>(GetAvatarActorFromActorInfo()))
	{
		UAbilityTask_ApplyRootMotionConstantForce* KnockbackTask = UAbilityTask_ApplyRootMotionConstantForce::ApplyRootMotionConstantForce(
			this, TEXT("Knockback"), Direction, Reaction.KnockbackDistance / KnockbackDuration, KnockbackDuration,
			false, nullptr, ERootMotionFinishVelocityMode::SetVelocity, FVector::ZeroVector, 0.f, true);
		if (KnockbackTask)
		{
			bKnockbackPending = true;
			KnockbackTask->OnFinish.AddDynamic(this, &UCoreGA_HitReaction::OnKnockbackFinished);
			KnockbackTask->ReadyForActivation();
		}
	}

	TryEnd();
}

void UCoreGA_HitReaction::HandleMontageEvent(bool bWasCancelled)
{
	bMontagePending = false;
	TryEnd();
}

void UCoreGA_HitReaction::OnKnockbackFinished()
{
	bKnockbackPending = false;
	TryEnd();
}

void UCoreGA_HitReaction::TryEnd()
{
	if (!bKnockbackPending && !bMontagePending && IsActive())
	{
		EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
	}
}
