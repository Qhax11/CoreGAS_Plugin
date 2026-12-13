// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/AI/States/CoreState_Movement.h"
#include "Gameplay/AI/CoreStateManager.h"
#include "Gameplay/AI/BehaviorDecision/CoreAIBehaviorDecision.h"
#include "Gameplay/AI/BehaviorDecision/Data/CoreAttackData.h"
#include "Gameplay/Abilities/Enemy/Movement/CoreGA_AIMovementBase.h"
#include "Gameplay/Debug/CoreGameplayLog.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Gameplay/Tags/CoreAITags.h"
#include "Abilities/GameplayAbilityTypes.h"

UCoreState_Movement::UCoreState_Movement()
{
	StateTag = CoreGAS::AI::TAG_State_Combat_Movement;
}

void UCoreState_Movement::OnEnter(UCoreStateManager* StateManager)
{
    Super::OnEnter(StateManager);

    // --- Validation ---
    if (!Context.TargetActor || !Context.BehaviorDecision || !Context.OwnerASC)
    {
        CORE_AI_LOG(LogCoreAIMovement, Warning, "OnEnter ABORTED - TargetActor:%s BehaviorDecision:%s OwnerASC:%s",
            Context.TargetActor ? TEXT("OK") : TEXT("NULL"),
            Context.BehaviorDecision ? TEXT("OK") : TEXT("NULL"),
            Context.OwnerASC ? TEXT("OK") : TEXT("NULL"));
        return;
    }

    UCoreASCBase* ASC = Context.OwnerASC;

    // --- Config ---
    // Move toward the attack DecideNextState already rolled (the one the Attack state will use); roll only if none
    const FCoreAttackDataBase* BestAttack = Context.BehaviorDecision->GetSelectedAttack();
    if (!BestAttack)
    {
        BestAttack = Context.BehaviorDecision->GetBestAttack();
    }
    if (!BestAttack)
    {
        CORE_AI_LOG(LogCoreAIMovement, Log, "No selectable attack - retrying in %.2fs", RetryDelay);
        ScheduleRedecide(RetryDelay);
        return;
    }

    const FCoreMovementConfigBase* MovementConfig = BestAttack->MovementConfig.GetPtr<FCoreMovementConfigBase>();
    if (!MovementConfig || !MovementConfig->MovementAbilityClass)
    {
        CORE_AI_LOG(LogCoreAIMovement, Warning, "OnEnter ABORTED - No MovementAbilityClass on BestAttack");
        ScheduleRedecide(RetryDelay);
        return;
    }

    FGameplayAbilitySpec* Spec = ASC->FindAbilitySpecFromClass(MovementConfig->MovementAbilityClass);
    if (!Spec)
    {
        CORE_AI_LOG(LogCoreAIMovement, Warning, "OnEnter ABORTED - AbilitySpec not found");
        ScheduleRedecide(RetryDelay);
        return;
    }
    ActiveAbilityHandle = Spec->Handle;

    // --- Listen ---
    // Bind before activating to avoid missing AlreadyAtGoal completions
    EndListenerHandle = ASC->ListenForAbilityEndedByHandle(ActiveAbilityHandle,
        [this](const FAbilityEndedData& EndData) { OnMovementAbilityEnded(EndData); });

    // --- Activate ---
    FGameplayEventData EventData = BuildMovementEventData(BestAttack);
    if (!ASC->ActivateAbilityByClassAndReturnHandle(MovementConfig->MovementAbilityClass, ActiveAbilityHandle, EventData))
    {
        CORE_AI_LOG(LogCoreAIMovement, Warning, "ActivateAbility FAILED - ability did not activate");
        ASC->StopListeningForAbilityEnded(EndListenerHandle);
        EndListenerHandle = FDelegateHandle();
        ScheduleRedecide(RetryDelay);
        return;
    }

    CORE_AI_LOG(LogCoreAIMovement, Log, "Ability activated. Listening for end...");
}

FGameplayEventData UCoreState_Movement::BuildMovementEventData(const FCoreAttackDataBase* BestAttack) const
{
    FGameplayEventData EventData;
    EventData.Target = Context.TargetActor;

    // Stop where the attack connects (moveset entry AttackRange)
    EventData.EventMagnitude = Context.BehaviorDecision->GetAttackRange(BestAttack);
    CORE_AI_LOG(LogCoreAIMovement, Log, "AcceptanceRadius set to: %.1f", EventData.EventMagnitude);

    FCoreMovementConfigBase* ConfigPtr = const_cast<FCoreMovementConfigBase*>(BestAttack->MovementConfig.GetPtr<FCoreMovementConfigBase>());
    if (ConfigPtr)
    {
        EventData.TargetData.Data.Add(TSharedPtr<FGameplayAbilityTargetData>(ConfigPtr, [](FGameplayAbilityTargetData*) {}));
    }

    return EventData;
}

void UCoreState_Movement::OnMovementAbilityEnded(const FAbilityEndedData& EndData)
{
    UCoreGA_AIMovementBase* MovementAbility = Cast<UCoreGA_AIMovementBase>(EndData.AbilityThatEnded);
    ECoreMovementEndReason Reason = MovementAbility ? MovementAbility->EndReason : ECoreMovementEndReason::Cancelled;
    CORE_AI_LOG(LogCoreAIMovement, Log, "Ability ended - Reason:%d bWasCancelled:%s", (int32)Reason, EndData.bWasCancelled ? TEXT("true") : TEXT("false"));

    switch (Reason)
    {
    case ECoreMovementEndReason::Success:
        if (TransitionTag.IsValid())
            RequestTransition(TransitionTag);
        break;
    case ECoreMovementEndReason::SetupFailed:
    case ECoreMovementEndReason::QueryFailed:
    case ECoreMovementEndReason::MoveFailed:
        CORE_AI_LOG(LogCoreAIMovement, Warning, "Movement failed (Reason:%d) - retrying in %.2fs", (int32)Reason, RetryDelay);
        ScheduleRedecide(RetryDelay);
        break;
    default:
        RequestTransition(Context.BehaviorDecision->DecideNextState());
        break;
    }
}

void UCoreState_Movement::OnExit(UCoreStateManager* StateManager)
{
    UCoreASCBase* ASC = Context.OwnerASC;
    if (ASC && EndListenerHandle.IsValid())
    {
        ASC->StopListeningForAbilityEnded(EndListenerHandle);
    }

    EndListenerHandle = FDelegateHandle();
    ActiveAbilityHandle = FGameplayAbilitySpecHandle();

    Super::OnExit(StateManager);
}