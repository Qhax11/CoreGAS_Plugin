// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "CoreAnimInstanceBase.generated.h"

class ACharacter;
class UCharacterMovementComponent;
class UCoreCombatStyleData;
class UAnimSequenceBase;
class UBlendSpace;
class UAbilitySystemComponent;

UCLASS()
class COREGAS_API UCoreAnimInstanceBase : public UAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|Animation")
	FVector Velocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|Animation")
	float GroundSpeed = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|Animation")
	bool bShouldMove = false;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|Animation")
	bool bIsFalling = false;

	// Movement direction relative to where the character faces, -180..180 (0 = forward, 90 = right).
	// X input of the strafe blend space.
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|Animation")
	float Direction = 0.f;

	// Owner has CoreGAS.State.Strafing AND the combat style provides a StrafeBlendSpace.
	// Drives the template ABP's Blend Poses by bool (true = StrafeBlendSpace, false = LocomotionBlendSpace).
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|Animation")
	bool bIsStrafing = false;

	// Resolved from the owner's ICoreCombatStyleProvider (falls back to PreviewCombatStyle).
	// Bind the Sequence Player / Blend Space Player asset pins of a template ABP to these.
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UBlendSpace> LocomotionBlendSpace;

	// Null when the style has no strafe anims (bIsStrafing then stays false).
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UBlendSpace> StrafeBlendSpace;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UCoreCombatStyleData> CombatStyle;

protected:
	// Used when the owner provides no combat style, e.g. in the anim blueprint editor preview.
	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UCoreCombatStyleData> PreviewCombatStyle;

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<UCharacterMovementComponent> OwnerMovementComponent;

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> OwnerASC;
};
