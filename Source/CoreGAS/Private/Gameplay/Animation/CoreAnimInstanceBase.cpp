// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Animation/CoreAnimInstanceBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gameplay/Interfaces/ICoreCombatStyleProvider.h"
#include "Gameplay/Data/CoreCombatStyleData.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"

void UCoreAnimInstanceBase::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	OwnerCharacter = Cast<ACharacter>(GetOwningActor());
	OwnerMovementComponent = OwnerCharacter ? OwnerCharacter->GetCharacterMovement() : nullptr;

	const ICoreCombatStyleProvider* Provider = Cast<ICoreCombatStyleProvider>(GetOwningActor());
	CombatStyle = Provider ? Provider->GetCombatStyle() : nullptr;
	if (!CombatStyle)
	{
		CombatStyle = PreviewCombatStyle;
	}

	IdleAnimation        = CombatStyle ? CombatStyle->IdleAnimation.Get() : nullptr;
	LocomotionBlendSpace = CombatStyle ? CombatStyle->LocomotionBlendSpace.Get() : nullptr;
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
}
