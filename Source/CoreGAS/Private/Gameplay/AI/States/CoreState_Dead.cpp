// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/AI/States/CoreState_Dead.h"
#include "Gameplay/AI/CoreStateManager.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Gameplay/Tags/CoreAITags.h"
#include "Gameplay/Tags/CoreCombatTags.h"
#include "Gameplay/Tags/CoreCharacterTags.h"

UCoreState_Dead::UCoreState_Dead()
{
	StateTag = CoreGAS::AI::TAG_State_Dead;
}

void UCoreState_Dead::OnEnter(UCoreStateManager* StateManager)
{
	Super::OnEnter(StateManager);

	if (!Context.OwnerActor || !Context.OwnerASC)
	{
		return;
	}

	// Death already triggered (UCoreCombatLibrary::DispatchHit or the attribute set fallback).
	if (Context.OwnerASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_Status_Dead))
	{
		return;
	}

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(
		Context.OwnerActor,
		CoreGAS::Combat::TAG_Event_Death,
		FGameplayEventData()
	);
}
