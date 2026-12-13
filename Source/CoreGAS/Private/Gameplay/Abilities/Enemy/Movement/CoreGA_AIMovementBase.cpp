// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Abilities/Enemy/Movement/CoreGA_AIMovementBase.h"
#include "Gameplay/Abilities/Tasks/CoreAbilityTask_AIMoveTo.h"
#include "Gameplay/Tags/CoreAITags.h"

UCoreGA_AIMovementBase::UCoreGA_AIMovementBase()
{
	FGameplayTagContainer Tags = GetAssetTags();
	Tags.AddTag(CoreGAS::AI::TAG_AI_Ability_Movement);
	SetAssetTags(Tags);

	bCommitCooldownOnActivate = false;
	bCommitCostOnActivate = false;
}

void UCoreGA_AIMovementBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (MoveTask)
	{
		MoveTask->EndTask();
		MoveTask = nullptr;
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCoreGA_AIMovementBase::OnMoveCompleted()
{
	EndReason = ECoreMovementEndReason::Success;
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, false);
}

void UCoreGA_AIMovementBase::OnMoveAborted()
{
	EndReason = ECoreMovementEndReason::Cancelled;
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, true);
}

void UCoreGA_AIMovementBase::OnMoveFailed()
{
	EndReason = ECoreMovementEndReason::MoveFailed;
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), false, true);
}
