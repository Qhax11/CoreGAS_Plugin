// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace CoreGAS::Character
{
	// Status tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Status_Dead)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Status_Stunned)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Status_Invincible)

	// State tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_InCombat)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_InAir)
	// On the actor UCoreTargetLockComponent currently targets (locked target, else soft target)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Targeted)
	// On the hero while a target lock is active (UCoreTargetLockComponent)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_TargetLocked)
	// Owned while sprinting (sprint ability ActivationOwnedTags); a target lock drops strafing during it
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Sprinting)
	// While present: locomotion uses the combat style's 2D strafe blend space and the character faces its
	// controller rotation (AI: focus on its target) instead of its movement direction.
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Strafing)
	// Owned while a hit reaction plays (UCoreGA_HitReaction ActivationOwnedTags); blocks attacks (UCoreGA_AttackBase)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_HitReact)
	// Owned while dashing (UCoreGA_Dash ActivationOwnedTags); blocks attacks (UCoreGA_AttackBase), so an attack
	// input or an AI re-attack can't replace the dash montage and cut its i-frames
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Dodge)

	// Entity tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Entity_Hero)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Entity_Enemy)
}
