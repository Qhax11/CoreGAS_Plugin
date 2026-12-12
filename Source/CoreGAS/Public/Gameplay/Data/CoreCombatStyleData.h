// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CoreCombatStyleData.generated.h"

class UCoreEquipmentData;
class UAnimSequenceBase;
class UBlendSpace;

/**
 * Everything needed to make a character use one animation pack: which weapons it holds
 * (and how they sit in the hand for that pack), plus the locomotion animations the
 * anim blueprint plays. One asset per animation pack, e.g. DA_CombatStyle_AxeShield.
 *
 * Attack numbers (damage, knockback...) deliberately do NOT live here: the same pack can be
 * used by several enemies with different balance. Those belong to the attack profile.
 */
UCLASS(BlueprintType)
class COREGAS_API UCoreCombatStyleData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Weapons + attach bone/socket + grip offsets tuned for this pack's hand poses.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UCoreEquipmentData> EquipmentData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle|Animation")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	// Speed-driven locomotion (walk/run). A BlendSpace1D on ground speed is the usual setup.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle|Animation")
	TObjectPtr<UBlendSpace> LocomotionBlendSpace;

	// Optional 2D strafe locomotion (X = Direction -180..180, Y = Speed), played while the owner has
	// CoreGAS.State.Strafing (e.g. an enemy orbiting its target). Leave empty if the pack has no strafe
	// anims: the character then keeps using LocomotionBlendSpace while strafing.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle|Animation")
	TObjectPtr<UBlendSpace> StrafeBlendSpace;
};
