// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Tags/CoreAbilityTags.h"

namespace CoreGAS::Ability
{
	// Phase tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Phase_Startup,  "CoreGAS.Ability.Phase.Startup")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Phase_Active,   "CoreGAS.Ability.Phase.Active")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Phase_Recovery, "CoreGAS.Ability.Phase.Recovery")

	// Window tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Window_Combo, "CoreGAS.Ability.Window.Combo")

	// Moveset slots
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Slot,         "CoreGAS.Ability.Slot")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Slot_Light,   "CoreGAS.Ability.Slot.Light")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Slot_Heavy,   "CoreGAS.Ability.Slot.Heavy")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Slot_Skill_1, "CoreGAS.Ability.Slot.Skill.1")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Slot_Skill_2, "CoreGAS.Ability.Slot.Skill.2")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Slot_Skill_3, "CoreGAS.Ability.Slot.Skill.3")

	// Direction tags
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Direction_Forward,  "CoreGAS.Ability.Direction.Forward")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Direction_Backward, "CoreGAS.Ability.Direction.Backward")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Direction_Left,     "CoreGAS.Ability.Direction.Left")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Ability_Direction_Right,    "CoreGAS.Ability.Direction.Right")
}
