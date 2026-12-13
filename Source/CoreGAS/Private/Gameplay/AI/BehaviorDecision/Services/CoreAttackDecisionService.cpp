// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/AI/BehaviorDecision/Services/CoreAttackDecisionService.h"
#include "Gameplay/Abilities/Combat/CoreGA_AttackBase.h"
#include "Gameplay/Data/CoreCombatStyleData.h"
#include "Gameplay/Utilities/Combat/CoreCombatDistance.h"
#include "Gameplay/Debug/CoreGameplayLog.h"

void UCoreAttackDecisionService::Initialize(const FCoreDecisionServiceInitParams& Params)
{
	CachedOwner = Params.OwnerActor;
	CachedOwnerASC = Params.OwnerASC;
	CachedTarget = Params.TargetActor;
	CachedTargetASC = Params.TargetASC;
}

const FCoreAttackDataBase* UCoreAttackDecisionService::GetBestAttack(const TArray<TInstancedStruct<FCoreAttackDataBase>>& AttackOptions)
{
	TArray<const FCoreAttackDataBase*> Valid;
	const float Distance = CoreCombat::GetDistance(CachedOwner, CachedTarget);

	for (const TInstancedStruct<FCoreAttackDataBase>& Option : AttackOptions)
	{
		const FCoreAttackDataBase* Data = Option.GetPtr<FCoreAttackDataBase>();
		if (!Data)
		{
			continue;
		}

		if (!IsAttackSelectable(Data, Distance))
		{
			continue;
		}

		Valid.Add(Data);
		UE_LOG(LogCoreAIDecision, Verbose, TEXT("[AttackDecision] Candidate: %s | Distance: %.1f | Weight: %.2f"), *Data->AttackName.ToString(), Distance, Data->SelectionConfig.SelectionWeight);
	}

	if (Valid.IsEmpty())
	{
		return nullptr;
	}

	float TotalWeight = 0.f;
	for (const FCoreAttackDataBase* Data : Valid) 
	{
		TotalWeight += Data->SelectionConfig.SelectionWeight;
	}

	float Roll = FMath::FRandRange(0.f, TotalWeight);
	float Accumulated = 0.f;
	const FCoreAttackDataBase* Selected = Valid.Last();

	for (const FCoreAttackDataBase* Data : Valid)
	{
		Accumulated += Data->SelectionConfig.SelectionWeight;
		if (Roll <= Accumulated)
		{
			Selected = Data;
			break;
		}
	}

	UE_LOG(LogCoreAIDecision, Verbose, TEXT("[AttackDecision] Selected: %s (Roll: %.2f / Total: %.2f)"), *Selected->AttackName.ToString(), Roll, TotalWeight);
	return Selected;
}

bool UCoreAttackDecisionService::IsAttackSelectable(const FCoreAttackDataBase* Data, float Distance) const
{
	if (!Data)
	{
		return false;
	}

	if (!Data->SlotTag.IsValid() || !CachedOwnerASC)
	{
		return false;
	}

	const FCoreMovesetEntry* Entry = CachedOwnerASC->FindMovesetEntry(Data->SlotTag);
	if (!Entry || !Entry->AbilityClass)
	{
		UE_LOG(LogCoreAIDecision, Warning, TEXT("[AttackDecision] %s: slot %s is not in the owner's moveset"), *Data->AttackName.ToString(), *Data->SlotTag.ToString());
		return false;
	}

	if (Distance < Data->SelectionConfig.SelectionMinDistance || Distance > Data->SelectionConfig.SelectionMaxDistance)
	{
		return false;
	}

	// Moveset cooldowns: the ASC owns the slot tag while the slot cools down
	if (CachedOwnerASC->HasMatchingGameplayTag(Data->SlotTag))
	{
		return false;
	}

	const UGameplayAbility* CDO = Entry->AbilityClass->GetDefaultObject<UGameplayAbility>();
	const FGameplayTagContainer* CooldownTags = CDO ? CDO->GetCooldownTags() : nullptr;
	if (CooldownTags && !CooldownTags->IsEmpty() && CachedOwnerASC->HasAnyMatchingGameplayTags(*CooldownTags))
	{
		return false;
	}

	return true;
}

