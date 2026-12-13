// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Components/CoreComboComponent.h"
#include "Gameplay/Tags/CoreAbilityTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

UCoreComboComponent::UCoreComboComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UCoreComboComponent::BeginCombo(int32 InNumSteps)
{
	EndCombo();

	NumSteps = FMath::Max(InNumSteps, 0);
	CurrentStep = 0;
	ResetStepState();

	if (NumSteps <= 1)
	{
		return;
	}

	ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (ASC.IsValid())
	{
		WindowTagHandle = ASC->RegisterGameplayTagEvent(CoreGAS::Ability::TAG_Ability_Window_Combo, EGameplayTagEventType::NewOrRemoved)
			.AddUObject(this, &UCoreComboComponent::OnWindowTagChanged);
		bWindowOpen = ASC->HasMatchingGameplayTag(CoreGAS::Ability::TAG_Ability_Window_Combo);
	}
}

void UCoreComboComponent::EndCombo()
{
	if (ASC.IsValid() && WindowTagHandle.IsValid())
	{
		ASC->RegisterGameplayTagEvent(CoreGAS::Ability::TAG_Ability_Window_Combo, EGameplayTagEventType::NewOrRemoved).Remove(WindowTagHandle);
	}
	WindowTagHandle.Reset();
	ASC.Reset();

	NumSteps = 0;
	CurrentStep = 0;
	ResetStepState();
}

void UCoreComboComponent::RegisterInput()
{
	if (NumSteps <= 1 || CurrentStep + 1 >= NumSteps || bWindowClosed)
	{
		return;
	}

	bInputBuffered = true;
	BufferedTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	if (bWindowOpen)
	{
		TryAdvance();
	}
}

void UCoreComboComponent::OnWindowTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	if (NewCount > 0)
	{
		bWindowOpen = true;
		TryAdvance();
	}
	else
	{
		// A window that closes while it was open ends this step's chance to continue. A removal right after an
		// advance belongs to the previous step's montage and is ignored (ResetStepState cleared bWindowOpen) —
		// it must not drop input already buffered for the new step.
		if (bWindowOpen)
		{
			bWindowClosed = true;
			bInputBuffered = false;
		}
		bWindowOpen = false;
	}
}

void UCoreComboComponent::TryAdvance()
{
	if (!bInputBuffered || CurrentStep + 1 >= NumSteps)
	{
		return;
	}

	if (InputBufferTime > 0.f && GetWorld() && GetWorld()->GetTimeSeconds() - BufferedTime > InputBufferTime)
	{
		bInputBuffered = false;
		return;
	}

	++CurrentStep;
	ResetStepState();
	OnAdvance.Broadcast();
}

void UCoreComboComponent::ResetStepState()
{
	bWindowOpen = false;
	bWindowClosed = false;
	bInputBuffered = false;
	BufferedTime = 0.0;
}

void UCoreComboComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndCombo();
	Super::EndPlay(EndPlayReason);
}
