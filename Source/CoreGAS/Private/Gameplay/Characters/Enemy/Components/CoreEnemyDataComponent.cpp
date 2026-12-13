// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Characters/Enemy/Components/CoreEnemyDataComponent.h"
#include "Gameplay/AI/BehaviorDecision/CoreAIBehaviorDecision.h"
#include "Gameplay/Data/CoreEnemyAIData.h"
#include "Gameplay/AI/CoreAIController.h"
#include "Gameplay/Libraries/CoreGASLibrary.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Gameplay/Data/CoreGASData.h"

void UCoreEnemyDataComponent::Initialize(UCoreASCBase* ASC, UAttributeSet* AttributeSet)
{
	// Weapons are NOT set up here: UCoreEquipmentComponent resolves its loadout from the combat style itself
	// (via ICoreCombatStyleProvider) in BeginPlay, so there is a single owner of "where do the weapons come from".

	if (!GASData || !AIData)
	{
		return;
	}

	AAIController* AIC = GetOwner() ? Cast<AAIController>(GetOwner()->GetInstigatorController()) : nullptr;
	ACoreAIController* CoreAIC = Cast<ACoreAIController>(AIC);
	if (!CoreAIC)
	{
		return;
	}

	CoreAIC->GetBehaviorDecision()->SetBehaviorData(AIData);
	UCoreGASLibrary::ApplyGASData(ASC, AttributeSet, GASData);

	if (ASC)
	{
		// Attacks come from the combat style's moveset (specs keep the style as SourceObject).
		ASC->GrantMoveset(CombatStyle, GASData->AttackProfileOverride);
		ASC->NotifyGASDataInitialized();
	}
}
