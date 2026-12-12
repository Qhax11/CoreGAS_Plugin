// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Animation/CoreAnimInstanceBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Gameplay/Interfaces/ICoreCombatStyleProvider.h"
#include "Gameplay/Data/CoreCombatStyleData.h"
#include "Gameplay/Tags/CoreCharacterTags.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"

void UCoreAnimInstanceBase::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	OwnerCharacter = Cast<ACharacter>(GetOwningActor());
	OwnerMovementComponent = OwnerCharacter ? OwnerCharacter->GetCharacterMovement() : nullptr;
	OwnerASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwningActor());

	const ICoreCombatStyleProvider* Provider = Cast<ICoreCombatStyleProvider>(GetOwningActor());
	CombatStyle = Provider ? Provider->GetCombatStyle() : nullptr;
	if (!CombatStyle)
	{
		CombatStyle = PreviewCombatStyle;
	}

	IdleAnimation        = CombatStyle ? CombatStyle->IdleAnimation.Get() : nullptr;
	LocomotionBlendSpace = CombatStyle ? CombatStyle->LocomotionBlendSpace.Get() : nullptr;
	StrafeBlendSpace     = CombatStyle ? CombatStyle->StrafeBlendSpace.Get() : nullptr;
}

void UCoreAnimInstanceBase::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!OwnerCharacter || !OwnerMovementComponent)
	{
		return;
	}

	Velocity    = OwnerMovementComponent->Velocity;
	GroundSpeed = FVector(Velocity.X, Velocity.Y, 0.f).Size();
	bIsFalling  = OwnerMovementComponent->IsFalling();
	bShouldMove = GroundSpeed > 3.f;

	// Keep the last direction while standing still so the strafe blend space doesn't snap to forward.
	if (bShouldMove)
	{
		const FVector LocalVelocity = OwnerCharacter->GetActorRotation().UnrotateVector(FVector(Velocity.X, Velocity.Y, 0.f));
		Direction = FMath::RadiansToDegrees(FMath::Atan2(LocalVelocity.Y, LocalVelocity.X));
	}

	bIsStrafing = StrafeBlendSpace && OwnerASC && OwnerASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_State_Strafing);
}
