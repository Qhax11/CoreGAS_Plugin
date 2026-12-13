// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Abilities/CoreGA_Montage.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Animation/AnimMontage.h"
#include "Chooser.h"
#include "ChooserFunctionLibrary.h"

UCoreGA_Montage::UCoreGA_Montage()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerExecution;
}

void UCoreGA_Montage::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	// Super may have ended the ability (failed commit).
	if (!IsActive())
	{
		return;
	}

	MontageSelectionTags.Reset();
	GatherMontageSelectionTags(TriggerEventData, MontageSelectionTags);

	UAnimMontage* Montage = GetMontageToPlay();
	if (!Montage)
	{
		if (MontageEndPolicy == EMontageEndPolicy::Standard)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		}
		return;
	}

	PlayMontage(Montage, Montage == AbilityMontage ? StartSection : NAME_None);
}

void UCoreGA_Montage::GatherMontageSelectionTags(const FGameplayEventData* TriggerEventData, FGameplayTagContainer& OutTags) const
{
	if (!TriggerEventData)
	{
		return;
	}
	if (TriggerEventData->EventTag.IsValid())
	{
		OutTags.AddTag(TriggerEventData->EventTag);
	}
	OutTags.AppendTags(TriggerEventData->InstigatorTags);
	OutTags.AppendTags(TriggerEventData->TargetTags);
}

UAnimMontage* UCoreGA_Montage::GetMontageToPlay_Implementation() const
{
	if (MontageChooser)
	{
		if (UAnimMontage* Chosen = Cast<UAnimMontage>(UChooserFunctionLibrary::EvaluateChooser(this, MontageChooser, UAnimMontage::StaticClass())))
		{
			return Chosen;
		}
	}
	return AbilityMontage;
}

void UCoreGA_Montage::PlayMontage(UAnimMontage* Montage, FName Section)
{
	ReleaseMontageTask();
	CancelBlendOutDelay();

	if (!Montage)
	{
		return;
	}

	MontageTask = UCoreAbilityTask_PlayMontageWaitForEvent::PlayMontageAndWaitForEvent(
		this, NAME_None, Montage, WaitForEventTags, PlayRate, Section);

	MontageTask->OnCompleted.AddDynamic(this, &UCoreGA_Montage::OnMontageCompleted);
	MontageTask->OnBlendOut.AddDynamic(this, &UCoreGA_Montage::OnMontageBlendOut);
	MontageTask->OnInterrupted.AddDynamic(this, &UCoreGA_Montage::OnMontageInterrupted);
	MontageTask->OnCancelled.AddDynamic(this, &UCoreGA_Montage::OnMontageCancelled);
	MontageTask->EventReceived.AddDynamic(this, &UCoreGA_Montage::OnEventReceived);

	MontageTask->ReadyForActivation();
}

void UCoreGA_Montage::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	ReleaseMontageTask();
	CancelBlendOutDelay();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCoreGA_Montage::ReleaseMontageTask()
{
	if (MontageTask)
	{
		MontageTask->OnCompleted.RemoveAll(this);
		MontageTask->OnBlendOut.RemoveAll(this);
		MontageTask->OnInterrupted.RemoveAll(this);
		MontageTask->OnCancelled.RemoveAll(this);
		MontageTask->EventReceived.RemoveAll(this);
		MontageTask->EndTask();
		MontageTask = nullptr;
	}
}

void UCoreGA_Montage::OnMontageBlendOut(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (PostBlendOutDelay > 0.f && MontageEndPolicy == EMontageEndPolicy::Standard)
	{
		BlendOutDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, PostBlendOutDelay);
		BlendOutDelayTask->OnFinish.AddDynamic(this, &UCoreGA_Montage::OnBlendOutDelayFinished);
		BlendOutDelayTask->ReadyForActivation();
	}
	else if (MontageEndPolicy == EMontageEndPolicy::Standard)
	{
		EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
	}
	else
	{
		HandleMontageEvent(false);
	}
}

void UCoreGA_Montage::OnMontageCompleted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	if (BlendOutDelayTask)
	{
		return;
	}
	HandleMontageEvent(false);
}

void UCoreGA_Montage::OnMontageInterrupted(FGameplayTag EventTag, FGameplayEventData EventData)
{
	HandleMontageEvent(true);
}

void UCoreGA_Montage::OnMontageCancelled(FGameplayTag EventTag, FGameplayEventData EventData)
{
	HandleMontageEvent(true);
}

void UCoreGA_Montage::OnBlendOutDelayFinished()
{
	BlendOutDelayTask = nullptr;
	EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, false);
}

void UCoreGA_Montage::HandleMontageEvent(bool bWasCancelled)
{
	switch (MontageEndPolicy)
	{
	case EMontageEndPolicy::Standard:
		EndAbility(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo(), GetCurrentActivationInfo(), true, bWasCancelled);
		break;

	case EMontageEndPolicy::Never:
	default:
		break;
	}
}

void UCoreGA_Montage::CancelBlendOutDelay()
{
	if (BlendOutDelayTask)
	{
		BlendOutDelayTask->EndTask();
		BlendOutDelayTask = nullptr;
	}
}
