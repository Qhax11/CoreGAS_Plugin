// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace CoreGAS::Combat
{
	// Ability tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Attack)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Jump)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Dodge)

	// Effect tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Effect_Damage)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Effect_Heal)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Effect_DoT)

	// SetByCaller tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SetByCaller_DamageAmount)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SetByCaller_HealAmount)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SetByCaller_Knockback)   // knockback distance (cm), carried from the attack profile to the damage execution
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SetByCaller_Cooldown)    // cooldown duration (s) for UCoreGameplayEffect_Cooldown

	// Attack IDs: root only. The per-attack tags (CoreGAS.Attack.<Style>.<Name>) are content and live in
	// Config/Tags/CoreGASAttackTags.ini of the game project (add them with the tag picker, no compile needed).
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Attack)

	// Hit reaction strength (attack profile row -> FCoreHitReaction -> HitReaction ability)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitReaction)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitReaction_Light)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitReaction_Heavy)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitReaction_Knockdown)

	// Side of the victim a hit came from (combat style hit reaction lookup)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitDirection)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitDirection_Front)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitDirection_Back)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitDirection_Left)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_HitDirection_Right)

	// Authored swing direction of an attack (attack profile row): where the blade travels, seen from the attacker.
	// Resolved against the traced swing and sent to impact/block cues (Normal) to orient blood/parry effects.
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Horizontal_RightToLeft)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Horizontal_LeftToRight)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Vertical_Downward)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Vertical_Upward)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Diagonal_DownRightToLeft)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Diagonal_DownLeftToRight)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Diagonal_UpRightToLeft)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Diagonal_UpLeftToRight)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_SwingDirection_Thrust)

	// State tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Combo_Active)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_State_Block)

	// Melee event tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Melee_TraceBegin)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Melee_TraceEnd)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Melee_TraceBegin_RightHand)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Melee_TraceBegin_LeftHand)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Melee_TraceEnd_RightHand)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Melee_TraceEnd_LeftHand)

	// Range event tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Range_Projectile_Spawn)

	// AoE event tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_AoE_Impact)

	// Death event tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_Death)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Event_HitReaction)
}
