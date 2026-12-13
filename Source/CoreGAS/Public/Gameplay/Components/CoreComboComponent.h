// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CoreComboComponent.generated.h"

class UAbilitySystemComponent;

DECLARE_MULTICAST_DELEGATE(FCoreOnComboAdvance);

/**
 * Owns the combo state of a character: current step, buffered input and the combo window.
 * A multi-montage attack ability calls BeginCombo/EndCombo and plays GetCurrentStep(); it advances when this
 * component broadcasts OnAdvance.
 *
 * Buffer method: an input pressed any time during a step is kept until the step's combo window opens
 * (CoreGAS.Ability.Window.Combo, granted by a UCoreAnimNotifyState_GrantTags on the montage). Input inside the open
 * window advances at once. Once the window has closed the step can no longer be continued.
 * Heroes feed input from the ability's InputPressed; the AI can call RegisterInput directly.
 */
UCLASS(ClassGroup = (CoreGAS), meta = (BlueprintSpawnableComponent))
class COREGAS_API UCoreComboComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoreComboComponent();

	void BeginCombo(int32 InNumSteps);
	void EndCombo();

	// Combo input (button press). Buffered until the window opens, or advances immediately inside the window.
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Combo")
	void RegisterInput();

	UFUNCTION(BlueprintPure, Category = "CoreGAS|Combo")
	int32 GetCurrentStep() const { return CurrentStep; }

	UFUNCTION(BlueprintPure, Category = "CoreGAS|Combo")
	bool IsComboActive() const { return NumSteps > 0; }

	FCoreOnComboAdvance OnAdvance;

protected:
	// Seconds a buffered input stays valid before the window opens. 0 = until the window (whole step).
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Combo", meta = (ClampMin = "0"))
	float InputBufferTime = 0.f;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void OnWindowTagChanged(const FGameplayTag Tag, int32 NewCount);
	void TryAdvance();
	void ResetStepState();

	TWeakObjectPtr<UAbilitySystemComponent> ASC;
	FDelegateHandle WindowTagHandle;

	int32 NumSteps = 0;
	int32 CurrentStep = 0;
	bool bWindowOpen = false;
	bool bWindowClosed = false;   // this step's window already ended
	bool bInputBuffered = false;
	double BufferedTime = 0.0;
};
