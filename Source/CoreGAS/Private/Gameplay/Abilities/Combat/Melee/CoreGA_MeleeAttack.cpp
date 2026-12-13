// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#include "Gameplay/Abilities/Combat/Melee/CoreGA_MeleeAttack.h"
#include "Gameplay/Abilities/Tasks/CoreAbilityTask_PerformTrace.h"
#include "Gameplay/Tags/CoreCombatTags.h"
#include "Gameplay/Tags/CoreEquipmentTags.h"
#include "Gameplay/Components/CoreEquipmentComponent.h"
#include "Gameplay/Actors/Weapon/CoreWeaponBase.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"

UCoreGA_MeleeAttack::UCoreGA_MeleeAttack()
{
	// Generic tags (UCoreAnimNotifyState_MeleeTrace defaults) are treated as the right hand.
	WaitForEventTags.AddTag(CoreGAS::Combat::TAG_Event_Melee_TraceBegin);
	WaitForEventTags.AddTag(CoreGAS::Combat::TAG_Event_Melee_TraceEnd);
	WaitForEventTags.AddTag(CoreGAS::Combat::TAG_Event_Melee_TraceBegin_RightHand);
	WaitForEventTags.AddTag(CoreGAS::Combat::TAG_Event_Melee_TraceBegin_LeftHand);
	WaitForEventTags.AddTag(CoreGAS::Combat::TAG_Event_Melee_TraceEnd_RightHand);
	WaitForEventTags.AddTag(CoreGAS::Combat::TAG_Event_Melee_TraceEnd_LeftHand);
}

void UCoreGA_MeleeAttack::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UCoreGA_MeleeAttack::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	StopAllTraces();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCoreGA_MeleeAttack::OnStepStarted(int32 StepIndex)
{
	// A new combo step interrupts the previous montage before its TraceEnd notify fires.
	StopAllTraces();
}

void UCoreGA_MeleeAttack::StopAllTraces()
{
	for (auto& [SlotTag, Task] : TraceTasks)
	{
		if (Task)
		{
			Task->EndTask();
		}
	}
	TraceTasks.Empty();
	HitActors.Empty();
	TraceAttackTag = FGameplayTag();
}

void UCoreGA_MeleeAttack::OnEventReceived(FGameplayTag EventTag, FGameplayEventData EventData)
{
	const bool bIsTraceBegin = EventTag == CoreGAS::Combat::TAG_Event_Melee_TraceBegin
		|| EventTag == CoreGAS::Combat::TAG_Event_Melee_TraceBegin_RightHand
		|| EventTag == CoreGAS::Combat::TAG_Event_Melee_TraceBegin_LeftHand;
	const bool bIsTraceEnd = EventTag == CoreGAS::Combat::TAG_Event_Melee_TraceEnd
		|| EventTag == CoreGAS::Combat::TAG_Event_Melee_TraceEnd_RightHand
		|| EventTag == CoreGAS::Combat::TAG_Event_Melee_TraceEnd_LeftHand;

	const FGameplayTag SlotTag = (EventTag == CoreGAS::Combat::TAG_Event_Melee_TraceBegin_LeftHand
		|| EventTag == CoreGAS::Combat::TAG_Event_Melee_TraceEnd_LeftHand)
		? CoreGAS::Equipment::TAG_Equipment_Slot_LeftHand
		: CoreGAS::Equipment::TAG_Equipment_Slot_RightHand;

	if (bIsTraceBegin)
	{
		// New hit window: targets can be hit again, and the window's attack tag is resolved.
		HitActors.Empty();
		TraceAttackTag = GetCurrentAttackTag();
		for (const FGameplayTag& Tag : EventData.InstigatorTags)
		{
			if (Tag.MatchesTag(CoreGAS::Combat::TAG_Attack))
			{
				TraceAttackTag = Tag;
				break;
			}
		}

		if (TObjectPtr<UCoreAbilityTask_PerformTrace>* Existing = TraceTasks.Find(SlotTag))
		{
			if (*Existing)
			{
				(*Existing)->EndTask();
			}
			TraceTasks.Remove(SlotTag);
		}

		AActor* AvatarActor = GetAvatarActorFromActorInfo();

		UCoreEquipmentComponent* EquipmentComponent = AvatarActor ? AvatarActor->FindComponentByClass<UCoreEquipmentComponent>() : nullptr;
		if (!EquipmentComponent)
		{
			UE_LOG(LogTemp, Warning, TEXT("UCoreGA_MeleeAttack::OnEventReceived - No UCoreEquipmentComponent on avatar actor"));
			return;
		}

		ACoreWeaponBase* Weapon = EquipmentComponent->GetWeaponBySlotTag(SlotTag);
		if (!Weapon)
		{
			UE_LOG(LogTemp, Warning, TEXT("UCoreGA_MeleeAttack::OnEventReceived - No weapon in slot '%s'"), *SlotTag.ToString());
			return;
		}

		if (!Weapon->GetTraceConfig())
		{
			UE_LOG(LogTemp, Warning, TEXT("UCoreGA_MeleeAttack::OnEventReceived - Weapon in slot '%s' has no TraceConfig"), *SlotTag.ToString());
			return;
		}

		UCoreAbilityTask_PerformTrace* NewTask = UCoreAbilityTask_PerformTrace::PerformTraceTick(this, Weapon->GetTraceConfig(), MAX_FLT, Weapon);
		TraceTasks.Add(SlotTag, NewTask);
		NewTask->OnHit.AddDynamic(this, &UCoreGA_MeleeAttack::OnTraceHit);
		NewTask->ReadyForActivation();
	}
	else if (bIsTraceEnd)
	{
		if (TObjectPtr<UCoreAbilityTask_PerformTrace>* Found = TraceTasks.Find(SlotTag))
		{
			if (*Found)
			{
				(*Found)->EndTask();
			}
			TraceTasks.Remove(SlotTag);
		}
	}
}

void UCoreGA_MeleeAttack::OnTraceHit(const TArray<FHitResult>& HitResults, FVector SweepDelta)
{
	UAbilitySystemComponent* SourceASC = GetAbilitySystemComponentFromActorInfo();
	if (!SourceASC)
	{
		return;
	}

	for (const FHitResult& Hit : HitResults)
	{
		AActor* HitActor = Hit.GetActor();
		if (!HitActor || HitActors.Contains(HitActor))
		{
			continue;
		}

		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
		if (!TargetASC)
		{
			continue;
		}

		ApplyHitToTarget(SourceASC, TargetASC, Hit, TraceAttackTag, SweepDelta);

		HitActors.Add(HitActor);
	}
}
