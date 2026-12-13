// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/AI/States/CoreState_AbilityActivation.h"
#include "CoreState_Attack.generated.h"

class UCoreComboComponent;

/**
 * Activates the moveset slot of the attack BehaviorDecision selected (no re-roll), feeds combo input through the
 * whole combo, and decides the next state when the ability ends.
 */
UCLASS()
class COREGAS_API UCoreState_Attack : public UCoreState_AbilityActivation
{
	GENERATED_BODY()

public:
	UCoreState_Attack();

	// Seconds before deciding again when the selected slot can't be activated
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|AI", meta = (ClampMin = "0.05"))
	float RetryDelay = 0.5f;

	virtual void OnExit(UCoreStateManager* StateManager) override;

protected:
	virtual FGameplayAbilitySpecHandle FindAbilityToActivate(UCoreASCBase& ASC) const override;
	virtual void OnAbilityActivated() override;
	virtual void OnActivationFailed() override;
	virtual void OnAbilityEnded() override;

private:
	void OnComboAdvance();
	void UnbindCombo();

	UPROPERTY()
	TObjectPtr<UCoreComboComponent> ComboComponent;

	FDelegateHandle ComboAdvanceHandle;
	int32 RemainingComboInputs = 0;
};
