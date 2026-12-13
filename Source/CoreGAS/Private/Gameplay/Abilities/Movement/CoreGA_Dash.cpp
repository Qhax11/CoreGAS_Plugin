// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Abilities/Movement/CoreGA_Dash.h"
#include "Gameplay/Tags/CoreAbilityTags.h"
#include "Gameplay/Tags/CoreCharacterTags.h"
#include "Gameplay/Tags/CoreCombatTags.h"
#include "Gameplay/Tags/CoreInputTags.h"
#include "GameFramework/Pawn.h"

UCoreGA_Dash::UCoreGA_Dash()
{
	// One dash at a time: pressing again while dashing fails instead of starting a second instance.
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	FGameplayTagContainer Tags = GetAssetTags();
	Tags.AddTag(CoreGAS::Combat::TAG_Ability_Dodge);
	SetAssetTags(Tags);

	ActivationBlockedTags.AddTag(CoreGAS::Character::TAG_State_HitReact);
	ActivationBlockedTags.AddTag(CoreGAS::Character::TAG_Status_Dead);
	// Dash cancels a running attack, and no attack can start until it ends.
	CancelAbilitiesWithTag.AddTag(CoreGAS::Combat::TAG_Ability_Attack);
	ActivationOwnedTags.AddTag(CoreGAS::Character::TAG_State_Dodge);

	AbilityInputTag = CoreGAS::Input::TAG_Input_Movement_Dash;
	NoInputDirection = CoreGAS::Ability::TAG_Ability_Direction_Backward;
}

void UCoreGA_Dash::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	// Resolved before Super: Super gathers the selection tags (GatherMontageSelectionTags) and plays the montage.
	DashDirection = ResolveDirection(TriggerEventData);

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UCoreGA_Dash::GatherMontageSelectionTags(const FGameplayEventData* TriggerEventData, FGameplayTagContainer& OutTags) const
{
	Super::GatherMontageSelectionTags(TriggerEventData, OutTags);
	if (DashDirection.IsValid())
	{
		OutTags.AddTag(DashDirection);
	}
}

FGameplayTag UCoreGA_Dash::ResolveDirection(const FGameplayEventData* TriggerEventData) const
{
	const FGameplayTag Directions[] = {
		CoreGAS::Ability::TAG_Ability_Direction_Forward, CoreGAS::Ability::TAG_Ability_Direction_Backward,
		CoreGAS::Ability::TAG_Ability_Direction_Left, CoreGAS::Ability::TAG_Ability_Direction_Right };

	if (TriggerEventData)
	{
		for (const FGameplayTag& Direction : Directions)
		{
			if (TriggerEventData->InstigatorTags.HasTagExact(Direction) || TriggerEventData->TargetTags.HasTagExact(Direction))
			{
				return Direction;
			}
		}
	}

	if (const APawn* Pawn = Cast<APawn>(GetAvatarActorFromActorInfo()))
	{
		// Pending = input added this frame before the dash input (direction and dash pressed together); last = the
		// input movement consumed on the previous frame.
		FVector Input = Pawn->GetPendingMovementInputVector().GetSafeNormal2D();
		if (Input.IsNearlyZero())
		{
			Input = Pawn->GetLastMovementInputVector().GetSafeNormal2D();
		}
		if (!Input.IsNearlyZero())
		{
			return GetDirectionTag(Pawn->GetActorRotation().UnrotateVector(Input));
		}
	}

	return NoInputDirection;
}

FGameplayTag UCoreGA_Dash::GetDirectionTag(const FVector& LocalDirection)
{
	if (FMath::Abs(LocalDirection.X) >= FMath::Abs(LocalDirection.Y))
	{
		return LocalDirection.X >= 0.f ? CoreGAS::Ability::TAG_Ability_Direction_Forward : CoreGAS::Ability::TAG_Ability_Direction_Backward;
	}
	return LocalDirection.Y >= 0.f ? CoreGAS::Ability::TAG_Ability_Direction_Right : CoreGAS::Ability::TAG_Ability_Direction_Left;
}
