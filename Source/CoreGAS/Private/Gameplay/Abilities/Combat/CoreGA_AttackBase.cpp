// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Abilities/Combat/CoreGA_AttackBase.h"
#include "Gameplay/Animation/CoreAttackMetaData.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Gameplay/Components/CoreComboComponent.h"
#include "Gameplay/Data/CoreAttackProfile.h"
#include "Gameplay/Data/CoreCombatStyleData.h"
#include "Gameplay/Effects/CoreGameplayEffect_Cooldown.h"
#include "Gameplay/Libraries/CoreCombatLibrary.h"
#include "Gameplay/Tags/CoreAbilityTags.h"
#include "Gameplay/Tags/CoreCombatTags.h"
#include "Gameplay/Tags/CoreCharacterTags.h"
#include "Gameplay/Tags/CoreGameplayCueTags.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"

UCoreGA_AttackBase::UCoreGA_AttackBase()
{
	// One instance per spec: the combo keeps its state across steps, and a moveset slot can't overlap itself.
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer Tags = GetAssetTags();
	Tags.AddTag(CoreGAS::Combat::TAG_Ability_Attack);
	SetAssetTags(Tags);

	// No attacking while a hit reaction plays (the AI retries after its redecide delay)
	ActivationBlockedTags.AddTag(CoreGAS::Character::TAG_State_HitReact);
	ActivationBlockedTags.AddTag(CoreGAS::Character::TAG_State_Dodge);
	ActivationBlockedTags.AddTag(CoreGAS::Character::TAG_Status_Dead);
}

const FCoreMovesetEntry* UCoreGA_AttackBase::FindMovesetEntry(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, FGameplayTag* OutSlotTag)
{
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	const FGameplayAbilitySpec* Spec = ASC ? ASC->FindAbilitySpecFromHandle(Handle) : nullptr;
	const UCoreCombatStyleData* Style = Spec ? Cast<UCoreCombatStyleData>(Spec->SourceObject.Get()) : nullptr;
	if (!Style)
	{
		return nullptr;
	}

	for (const FGameplayTag& Tag : Spec->GetDynamicSpecSourceTags())
	{
		if (Tag.MatchesTag(CoreGAS::Ability::TAG_Ability_Slot))
		{
			if (OutSlotTag)
			{
				*OutSlotTag = Tag;
			}
			return Style->Moveset.FindEntry(Tag);
		}
	}
	return nullptr;
}

void UCoreGA_AttackBase::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	CachedEntry = FindMovesetEntry(Handle, ActorInfo);
	CurrentStep = 0;

	const int32 NumSteps = (CachedEntry && CachedEntry->IsCombo()) ? CachedEntry->GetNumSteps() : 0;
	AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	ComboComponent = (NumSteps > 1 && Avatar) ? Avatar->FindComponentByClass<UCoreComboComponent>() : nullptr;
	if (ComboComponent)
	{
		ComboComponent->BeginCombo(NumSteps);
		ComboAdvanceHandle = ComboComponent->OnAdvance.AddUObject(this, &UCoreGA_AttackBase::OnComboAdvance);
	}

	OnStepStarted(0);
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UCoreGA_AttackBase::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ComboComponent)
	{
		ComboComponent->OnAdvance.Remove(ComboAdvanceHandle);
		ComboComponent->EndCombo();
		ComboComponent = nullptr;
	}
	ComboAdvanceHandle.Reset();
	CachedEntry = nullptr;
	CurrentStep = 0;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCoreGA_AttackBase::InputPressed(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputPressed(Handle, ActorInfo, ActivationInfo);

	if (ComboComponent)
	{
		ComboComponent->RegisterInput();
	}
}

void UCoreGA_AttackBase::OnComboAdvance()
{
	if (!IsActive() || !CachedEntry || !ComboComponent)
	{
		return;
	}

	CurrentStep = ComboComponent->GetCurrentStep();
	OnStepStarted(CurrentStep);
	PlayMontage(GetMontageToPlay());
}

UAnimMontage* UCoreGA_AttackBase::GetMontageToPlay_Implementation() const
{
	if (UAnimMontage* StepMontage = CachedEntry ? CachedEntry->GetStepMontage(CurrentStep) : nullptr)
	{
		return StepMontage;
	}
	return Super::GetMontageToPlay_Implementation();
}

FGameplayTag UCoreGA_AttackBase::GetCurrentAttackTag() const
{
	return UCoreAttackMetaData::GetAttackTag(GetMontageToPlay());
}

bool UCoreGA_AttackBase::CheckCooldown(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CheckCooldown(Handle, ActorInfo, OptionalRelevantTags))
	{
		return false;
	}

	FGameplayTag SlotTag;
	const FCoreMovesetEntry* Entry = FindMovesetEntry(Handle, ActorInfo, &SlotTag);
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	if (Entry && ASC && ASC->HasMatchingGameplayTag(SlotTag))
	{
		if (OptionalRelevantTags)
		{
			const FGameplayTag& FailCooldownTag = UAbilitySystemGlobals::Get().ActivateFailCooldownTag;
			if (FailCooldownTag.IsValid())
			{
				OptionalRelevantTags->AddTag(FailCooldownTag);
			}
			OptionalRelevantTags->AddTag(SlotTag);
		}
		return false;
	}
	return true;
}

void UCoreGA_AttackBase::ApplyCooldown(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) const
{
	Super::ApplyCooldown(Handle, ActorInfo, ActivationInfo);

	FGameplayTag SlotTag;
	const FCoreMovesetEntry* Entry = FindMovesetEntry(Handle, ActorInfo, &SlotTag);
	if (!Entry || Entry->Cooldown <= 0.f)
	{
		return;
	}

	FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(Handle, ActorInfo, ActivationInfo,
		UCoreGameplayEffect_Cooldown::StaticClass(), GetAbilityLevel(Handle, ActorInfo));
	if (SpecHandle.IsValid())
	{
		SpecHandle.Data->SetSetByCallerMagnitude(CoreGAS::Combat::TAG_SetByCaller_Cooldown, Entry->Cooldown);
		SpecHandle.Data->DynamicGrantedTags.AddTag(SlotTag);
		ApplyGameplayEffectSpecToOwner(Handle, ActorInfo, ActivationInfo, SpecHandle);
	}
}

void UCoreGA_AttackBase::ApplyHitToTarget(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC, const FHitResult& Hit)
{
	ApplyHitToTarget(SourceASC, TargetASC, Hit, GetCurrentAttackTag());
}

void UCoreGA_AttackBase::ApplyHitToTarget(UAbilitySystemComponent* SourceASC, UAbilitySystemComponent* TargetASC,
	const FHitResult& Hit, const FGameplayTag& AttackTag, const FVector& TraceSweep)
{
	if (!SourceASC || !TargetASC)
	{
		return;
	}

	// Enemies don't hit other enemies
	if (SourceASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_Entity_Enemy)
		&& TargetASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_Entity_Enemy))
	{
		return;
	}

	// I-frames (dash window, ...): no damage and no impact/block cue either. The exec calc also skips invincible
	// targets, but the cue below would still play.
	if (TargetASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_Status_Invincible))
	{
		return;
	}

	const UCoreASCBase* SourceCoreASC = Cast<UCoreASCBase>(SourceASC);
	const FCoreAttackProfileRow* Profile = SourceCoreASC ? SourceCoreASC->FindAttackProfile(AttackTag) : nullptr;

	FGameplayCueParameters CueParams;
	CueParams.Location = Hit.ImpactPoint;

	// Normal = resolved swing direction (impact normal stays available in the context's hit result)
	const FGameplayTag SwingTag = Profile ? Profile->SwingDirection : FGameplayTag();
	bool bUsedTraceSweep = false;
	const FVector SwingDirection = UCoreCombatLibrary::ResolveSwingDirection(SourceASC->GetAvatarActor(), TargetASC->GetAvatarActor(),
		SwingTag, TraceSweep, SwingDirectionTolerance, bUsedTraceSweep);
	CueParams.Normal = SwingDirection.IsNearlyZero() ? FVector(Hit.ImpactNormal) : SwingDirection;
	if (SwingTag.IsValid())
	{
		CueParams.AggregatedSourceTags.AddTag(SwingTag);
	}
	if (AttackTag.IsValid())
	{
		CueParams.AggregatedSourceTags.AddTag(AttackTag);
	}
	CueParams.Instigator = GetAvatarActorFromActorInfo();
	CueParams.EffectContext = MakeEffectContext(GetCurrentAbilitySpecHandle(), GetCurrentActorInfo());
	CueParams.EffectContext.AddHitResult(Hit);

	// Block: cue + blocked hit notification, no damage
	if (TargetASC->HasMatchingGameplayTag(CoreGAS::Combat::TAG_State_Block))
	{
		TargetASC->ExecuteGameplayCue(CoreGAS::GameplayCue::TAG_GameplayCue_Impact_Block, CueParams);

		FCoreHitData HitData;
		HitData.SourceActor = SourceASC->GetAvatarActor();
		HitData.TargetActor = TargetASC->GetAvatarActor();
		HitData.SourceASC = SourceASC;
		HitData.TargetASC = TargetASC;
		HitData.HitResult = Hit;
		HitData.AttackTag = AttackTag;
		HitData.bBlocked = true;
		UCoreCombatLibrary::DispatchHit(HitData);
		return;
	}

	if (Profile && Profile->DamageEffect)
	{
		FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(Profile->DamageEffect, GetAbilityLevel());
		if (SpecHandle.IsValid())
		{
			FGameplayEffectSpec& Spec = *SpecHandle.Data.Get();
			Spec.GetContext().AddHitResult(Hit, true);
			Spec.SetSetByCallerMagnitude(CoreGAS::Combat::TAG_SetByCaller_DamageAmount, Profile->Damage);
			Spec.SetSetByCallerMagnitude(CoreGAS::Combat::TAG_SetByCaller_Knockback, Profile->KnockbackDistance);
			Spec.AddDynamicAssetTag(AttackTag);
			if (Profile->HitReactionTag.IsValid())
			{
				Spec.AddDynamicAssetTag(Profile->HitReactionTag);
			}
			SourceASC->ApplyGameplayEffectSpecToTarget(Spec, TargetASC);
		}

		if (Profile->ImpactCueTag.IsValid())
		{
			TargetASC->ExecuteGameplayCue(Profile->ImpactCueTag, CueParams);
		}
		return;
	}

	if (AttackTag.IsValid() && !Profile)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: no attack profile row for %s, using HitEffects."), *GetName(), *AttackTag.ToString());
	}

	// Legacy flow: abilities not driven by an attack profile
	for (const TSubclassOf<UGameplayEffect>& EffectClass : HitEffects)
	{
		if (!EffectClass)
		{
			continue;
		}

		FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(EffectClass, GetAbilityLevel());
		if (SpecHandle.IsValid())
		{
			SpecHandle.Data->GetContext().AddHitResult(Hit, true);
			SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
		}
	}
}
