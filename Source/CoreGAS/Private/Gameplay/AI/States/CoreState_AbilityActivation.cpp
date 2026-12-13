// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/AI/States/CoreState_AbilityActivation.h"
#include "Gameplay/AI/CoreStateManager.h"
#include "Gameplay/Components/CoreASCBase.h"

void UCoreState_AbilityActivation::OnEnter(UCoreStateManager* StateManager)
{
	Super::OnEnter(StateManager);

	UCoreASCBase* ASC = Context.OwnerASC;
	if (!ASC)
	{
		return;
	}

	const FGameplayAbilitySpecHandle Handle = FindAbilityToActivate(*ASC);
	if (!Handle.IsValid())
	{
		OnActivationFailed();
		return;
	}

	// Bind before activating so an ability that ends during activation isn't missed
	ActiveAbilityHandle = Handle;
	EndListenerHandle = ASC->ListenForAbilityEndedByHandle(Handle, [this](const FAbilityEndedData&)
	{
		if (bActivating)
		{
			bEndedDuringActivation = true;
			return;
		}
		OnAbilityEnded();
	});

	bActivating = true;
	bEndedDuringActivation = false;
	const bool bActivated = ASC->TryActivateAbility(Handle);
	bActivating = false;

	if (!bActivated || bEndedDuringActivation)
	{
		ASC->StopListeningForAbilityEnded(EndListenerHandle);
		EndListenerHandle   = FDelegateHandle();
		ActiveAbilityHandle = FGameplayAbilitySpecHandle();
		OnActivationFailed();
		return;
	}

	OnAbilityActivated();
}

FGameplayAbilitySpecHandle UCoreState_AbilityActivation::FindAbilityToActivate(UCoreASCBase& ASC) const
{
	if (!AbilityClass)
	{
		return FGameplayAbilitySpecHandle();
	}

	const FGameplayAbilitySpec* Spec = ASC.FindAbilitySpecFromClass(AbilityClass);
	return Spec ? Spec->Handle : FGameplayAbilitySpecHandle();
}

void UCoreState_AbilityActivation::OnExit(UCoreStateManager* StateManager)
{
	UCoreASCBase* ASC = Context.OwnerASC;
	if (ASC && EndListenerHandle.IsValid())
	{
		ASC->StopListeningForAbilityEnded(EndListenerHandle);
	}

	EndListenerHandle   = FDelegateHandle();
	ActiveAbilityHandle = FGameplayAbilitySpecHandle();

	Super::OnExit(StateManager);
}

void UCoreState_AbilityActivation::OnAbilityEnded()
{
	if (TransitionTag.IsValid())
	{
		RequestTransition(TransitionTag);
	}
}
