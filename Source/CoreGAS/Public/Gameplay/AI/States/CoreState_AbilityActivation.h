// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/AI/States/CoreStateBase.h"
#include "GameplayAbilitySpec.h"
#include "CoreState_AbilityActivation.generated.h"

class UGameplayAbility;

UCLASS()
class COREGAS_API UCoreState_AbilityActivation : public UCoreStateBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|AI")
	TSubclassOf<UGameplayAbility> AbilityClass;

	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|AI")
	FGameplayTag TransitionTag;

	virtual void OnEnter(UCoreStateManager* StateManager) override;
	virtual void OnExit(UCoreStateManager* StateManager) override;

protected:
	virtual void OnAbilityEnded();

	// Spec to activate on enter. Default: the spec granted for AbilityClass.
	virtual FGameplayAbilitySpecHandle FindAbilityToActivate(UCoreASCBase& ASC) const;

	// Called right after a successful activation (the state is still active).
	virtual void OnAbilityActivated() {}

	// No spec found or TryActivateAbility failed. Default: nothing (the state waits).
	virtual void OnActivationFailed() {}

private:

	FGameplayAbilitySpecHandle ActiveAbilityHandle;
	FDelegateHandle            EndListenerHandle;

	// Inside TryActivateAbility: an ability that ends right there counts as a failed activation (no transition
	// from inside OnEnter, which recursed Attack -> Attack until the stack overflowed when abilities ended instantly)
	bool bActivating = false;
	bool bEndedDuringActivation = false;
};
