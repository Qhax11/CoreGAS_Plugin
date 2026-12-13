// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Tags/CoreCombatTags.h"

namespace CoreGAS::Combat
{
	// Ability tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Attack, "CoreGAS.Ability.Attack")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Jump,   "CoreGAS.Ability.Jump")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Dodge,  "CoreGAS.Ability.Dodge")

	// Effect tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Effect_Damage, "CoreGAS.Effect.Damage")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Effect_Heal,   "CoreGAS.Effect.Heal")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Effect_DoT,    "CoreGAS.Effect.DoT")

	// SetByCaller tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_SetByCaller_DamageAmount, "CoreGAS.SetByCaller.DamageAmount")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SetByCaller_HealAmount,   "CoreGAS.SetByCaller.HealAmount")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SetByCaller_Knockback,    "CoreGAS.SetByCaller.Knockback")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SetByCaller_Cooldown,     "CoreGAS.SetByCaller.Cooldown")

	// Attack IDs (root; children are content tags from Config/Tags/CoreGASAttackTags.ini)
	UE_DEFINE_GAMEPLAY_TAG(TAG_Attack, "CoreGAS.Attack")

	// Hit reaction strength
	UE_DEFINE_GAMEPLAY_TAG(TAG_HitReaction,           "CoreGAS.HitReaction")
	UE_DEFINE_GAMEPLAY_TAG(TAG_HitReaction_Light,     "CoreGAS.HitReaction.Light")
	UE_DEFINE_GAMEPLAY_TAG(TAG_HitReaction_Heavy,     "CoreGAS.HitReaction.Heavy")
	UE_DEFINE_GAMEPLAY_TAG(TAG_HitReaction_Knockdown, "CoreGAS.HitReaction.Knockdown")

	UE_DEFINE_GAMEPLAY_TAG(TAG_HitDirection,       "CoreGAS.HitDirection")
	UE_DEFINE_GAMEPLAY_TAG(TAG_HitDirection_Front, "CoreGAS.HitDirection.Front")
	UE_DEFINE_GAMEPLAY_TAG(TAG_HitDirection_Back,  "CoreGAS.HitDirection.Back")
	UE_DEFINE_GAMEPLAY_TAG(TAG_HitDirection_Left,  "CoreGAS.HitDirection.Left")
	UE_DEFINE_GAMEPLAY_TAG(TAG_HitDirection_Right, "CoreGAS.HitDirection.Right")

	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection,                          "CoreGAS.SwingDirection")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Horizontal_RightToLeft,   "CoreGAS.SwingDirection.Horizontal.RightToLeft")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Horizontal_LeftToRight,   "CoreGAS.SwingDirection.Horizontal.LeftToRight")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Vertical_Downward,        "CoreGAS.SwingDirection.Vertical.Downward")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Vertical_Upward,          "CoreGAS.SwingDirection.Vertical.Upward")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Diagonal_DownRightToLeft, "CoreGAS.SwingDirection.Diagonal.DownRightToLeft")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Diagonal_DownLeftToRight, "CoreGAS.SwingDirection.Diagonal.DownLeftToRight")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Diagonal_UpRightToLeft,   "CoreGAS.SwingDirection.Diagonal.UpRightToLeft")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Diagonal_UpLeftToRight,   "CoreGAS.SwingDirection.Diagonal.UpLeftToRight")
	UE_DEFINE_GAMEPLAY_TAG(TAG_SwingDirection_Thrust,                   "CoreGAS.SwingDirection.Thrust")

	// State tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_State_Combo_Active, "CoreGAS.State.Combo.Active")
	UE_DEFINE_GAMEPLAY_TAG(TAG_State_Block, "CoreGAS.State.Block")

	// Melee event tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Melee_TraceBegin, "CoreGAS.Event.Melee.TraceBegin")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Melee_TraceEnd,   "CoreGAS.Event.Melee.TraceEnd")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Melee_TraceBegin_RightHand, "CoreGAS.Event.Melee.TraceBegin.RightHand")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Melee_TraceBegin_LeftHand,  "CoreGAS.Event.Melee.TraceBegin.LeftHand")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Melee_TraceEnd_RightHand,   "CoreGAS.Event.Melee.TraceEnd.RightHand")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Melee_TraceEnd_LeftHand,    "CoreGAS.Event.Melee.TraceEnd.LeftHand")

	// Range event tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Range_Projectile_Spawn, "CoreGAS.Event.Range.Projectile.Spawn")

	// AoE event tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_AoE_Impact, "CoreGAS.Event.AoE.Impact")

	// Death event tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_Death,   "CoreGAS.Event.Death")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Event_HitReaction, "CoreGAS.Event.HitReaction")
}
