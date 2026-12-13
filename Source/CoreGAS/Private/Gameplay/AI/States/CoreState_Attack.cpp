// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/AI/States/CoreState_Attack.h"
#include "Gameplay/AI/CoreStateManager.h"
#include "Gameplay/AI/BehaviorDecision/CoreAIBehaviorDecision.h"
#include "Gameplay/AI/BehaviorDecision/Data/CoreAttackData.h"
#include "Gameplay/Components/CoreComboComponent.h"
#include "Gameplay/Data/CoreCombatStyleData.h"
#include "Gameplay/Debug/CoreGameplayLog.h"
#include "Gameplay/Tags/CoreAITags.h"

UCoreState_Attack::UCoreState_Attack()
{
	StateTag = CoreGAS::AI::TAG_State_Combat_Attack;
}

FGameplayAbilitySpecHandle UCoreState_Attack::FindAbilityToActivate(UCoreASCBase& ASC) const
{
	// The attack rolled by DecideNextState (the one Movement approached for)
	const FCoreAttackDataBase* Attack = Context.BehaviorDecision ? Context.BehaviorDecision->GetSelectedAttack() : nullptr;
	return Attack ? ASC.FindMovesetSpecHandle(Attack->SlotTag) : FGameplayAbilitySpecHandle();
}

void UCoreState_Attack::OnAbilityActivated()
{
	RemainingComboInputs = 0;

	const FCoreAttackDataBase* Attack = Context.BehaviorDecision ? Context.BehaviorDecision->GetSelectedAttack() : nullptr;
	const FCoreMovesetEntry* Entry = Context.BehaviorDecision ? Context.BehaviorDecision->FindMovesetEntry(Attack) : nullptr;
	if (!Attack || !Entry || !Entry->IsCombo())
	{
		return;
	}

	// The whole combo
	const int32 Steps = Entry->GetNumSteps();
	ComboComponent = Context.OwnerActor ? Context.OwnerActor->FindComponentByClass<UCoreComboComponent>() : nullptr;
	if (Steps < 2 || !ComboComponent || !ComboComponent->IsComboActive())
	{
		return;
	}

	// One buffered input per extra step: the component holds it until the step's combo window opens
	RemainingComboInputs = Steps - 1;
	ComboAdvanceHandle = ComboComponent->OnAdvance.AddUObject(this, &UCoreState_Attack::OnComboAdvance);
	ComboComponent->RegisterInput();
	--RemainingComboInputs;
}

void UCoreState_Attack::OnComboAdvance()
{
	if (RemainingComboInputs > 0 && ComboComponent)
	{
		ComboComponent->RegisterInput();
		--RemainingComboInputs;
	}
}

void UCoreState_Attack::OnActivationFailed()
{
	CORE_AI_LOG(LogCoreAI, Log, "Attack activation failed - retrying in %.2fs", RetryDelay);
	ScheduleRedecide(RetryDelay);
}

void UCoreState_Attack::OnAbilityEnded()
{
	if (Context.BehaviorDecision)
	{
		RequestTransition(Context.BehaviorDecision->DecideNextState());
	}
}

void UCoreState_Attack::UnbindCombo()
{
	if (ComboComponent && ComboAdvanceHandle.IsValid())
	{
		ComboComponent->OnAdvance.Remove(ComboAdvanceHandle);
	}
	ComboAdvanceHandle.Reset();
	ComboComponent = nullptr;
	RemainingComboInputs = 0;
}

void UCoreState_Attack::OnExit(UCoreStateManager* StateManager)
{
	UnbindCombo();
	Super::OnExit(StateManager);
}
