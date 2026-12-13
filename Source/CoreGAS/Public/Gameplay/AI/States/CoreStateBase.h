// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Engine/TimerHandle.h"
#include "CoreStateBase.generated.h"

class UCoreStateManager;
class UCoreAIBehaviorDecision;

USTRUCT()
struct FCoreStateContext
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<AActor> OwnerActor = nullptr;

	UPROPERTY()
	TObjectPtr<UCoreASCBase> OwnerASC = nullptr;

	UPROPERTY()
	TObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY()
	TObjectPtr<UCoreAIBehaviorDecision> BehaviorDecision = nullptr;
};

UCLASS(Abstract, Blueprintable, EditInlineNew)
class COREGAS_API UCoreStateBase : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|AI", meta = (Categories = "CoreGAS.AI.State"))
	FGameplayTag StateTag;

	UPROPERTY()
	FCoreStateContext Context;

	void InitializeContext(const FCoreStateContext& InContext);

	virtual void OnEnter(UCoreStateManager* StateManager);
	virtual void OnExit(UCoreStateManager* StateManager);
	virtual void OnTick(UCoreStateManager* StateManager, float DeltaTime);
	virtual bool EnterCondition(UCoreStateManager* StateManager) const;

protected:
	UPROPERTY()
	TObjectPtr<UCoreStateManager> CachedStateManager;

	void RequestTransition(FGameplayTag TargetTag);

	// Re-runs BehaviorDecision->DecideNextState() after Delay seconds while this state is still active.
	// The state manager doesn't tick, so a state that can't proceed (no attack, failed move/activation) uses this to avoid a dead end.
	void ScheduleRedecide(float Delay);

private:
	FTimerHandle RedecideTimer;

	void HandleRedecide();
};
