// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#include "Gameplay/Animation/Notifies/CoreAnimNotifyState_GrantTags.h"
#include "Gameplay/Abilities/CoreGA_Base.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Components/SkeletalMeshComponent.h"

namespace
{
	UCoreGA_Base* FindAnimatingAbility(const USkeletalMeshComponent* MeshComp)
	{
		AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
		UAbilitySystemComponent* ASC = Owner ? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(Owner) : nullptr;
		return ASC ? Cast<UCoreGA_Base>(ASC->GetAnimatingAbility()) : nullptr;
	}
}

void UCoreAnimNotifyState_GrantTags::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (Tags.IsEmpty())
	{
		return;
	}

	if (UCoreGA_Base* Ability = FindAnimatingAbility(MeshComp))
	{
		Ability->GrantNotifyTags(this, Animation, Tags);
	}
}

void UCoreAnimNotifyState_GrantTags::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	// No-op when the granting ability already ended (it removed its tags) or another ability is animating now
	if (UCoreGA_Base* Ability = FindAnimatingAbility(MeshComp))
	{
		Ability->RemoveNotifyTags(this, Animation);
	}
}

FString UCoreAnimNotifyState_GrantTags::GetNotifyName_Implementation() const
{
	if (!CustomText.IsEmpty())
	{
		return CustomText;
	}
	return Tags.IsEmpty() ? TEXT("Tags: None") : FString::Printf(TEXT("Tags: %s"), *Tags.ToStringSimple());
}

void UCoreAnimNotifyState_GrantTags::PostLoad()
{
	Super::PostLoad();

	if (PhaseTag.IsValid())
	{
		Tags.AddTag(PhaseTag);
		PhaseTag = FGameplayTag();
	}
}
