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

	// Resolved from the owner's ICoreCombatStyleProvider (falls back to PreviewCombatStyle).
	// Bind the Sequence Player / Blend Space Player asset pins of a template ABP to these.
	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	UPROPERTY(BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UBlendSpace> LocomotionBlendSpace;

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
};
