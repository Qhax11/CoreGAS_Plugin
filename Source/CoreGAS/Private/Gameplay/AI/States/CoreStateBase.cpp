// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/AI/States/CoreStateBase.h"
#include "Gameplay/Debug/CoreGameplayLog.h"
#include "Gameplay/AI/CoreStateManager.h"
#include "Gameplay/AI/BehaviorDecision/CoreAIBehaviorDecision.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UCoreStateBase::InitializeContext(const FCoreStateContext& InContext)
{
	Context = InContext;
}

void UCoreStateBase::OnEnter(UCoreStateManager* StateManager)
{
	CachedStateManager = StateManager;
}

void UCoreStateBase::OnExit(UCoreStateManager* StateManager)
{
	if (UWorld* World = Context.OwnerActor ? Context.OwnerActor->GetWorld() : nullptr)
	{
		World->GetTimerManager().ClearTimer(RedecideTimer);
	}
	CachedStateManager = nullptr;
}

void UCoreStateBase::OnTick(UCoreStateManager* StateManager, float DeltaTime)
{
}

bool UCoreStateBase::EnterCondition(UCoreStateManager* StateManager) const
{
	return true;
}

void UCoreStateBase::RequestTransition(FGameplayTag TargetTag)
{
    if (!CachedStateManager)
    {
        CORE_AI_LOG(LogCoreAI, Warning, "RequestTransition FAILED — CachedStateManager is NULL | From: %s | To: %s",
            *StateTag.ToString(), *TargetTag.ToString());
        return;
    }

    if (!TargetTag.IsValid())
    {
        CORE_AI_LOG(LogCoreAI, Warning, "RequestTransition FAILED — TargetTag is INVALID | From: %s",
            *StateTag.ToString());
        return;
    }

    CORE_AI_LOG(LogCoreAI, Log, "RequestTransition — From: %s | To: %s",
        *StateTag.ToString(), *TargetTag.ToString());

    CachedStateManager->RequestStateEnter(TargetTag);
}

void UCoreStateBase::ScheduleRedecide(float Delay)
{
	UWorld* World = Context.OwnerActor ? Context.OwnerActor->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	CORE_AI_LOG(LogCoreAI, Log, "ScheduleRedecide in %.2fs | From: %s", Delay, *StateTag.ToString());
	World->GetTimerManager().SetTimer(RedecideTimer, FTimerDelegate::CreateUObject(this, &UCoreStateBase::HandleRedecide), FMath::Max(Delay, 0.01f), false);
}

void UCoreStateBase::HandleRedecide()
{
	// Only while this state is still the active one (OnExit clears CachedStateManager and the timer)
	if (CachedStateManager && Context.BehaviorDecision)
	{
		RequestTransition(Context.BehaviorDecision->DecideNextState());
	}
}
