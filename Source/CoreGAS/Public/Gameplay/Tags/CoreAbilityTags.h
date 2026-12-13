// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

namespace CoreGAS::Ability
{
	// Phase tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Phase_Startup)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Phase_Active)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Phase_Recovery)

	// Window tags: granted by UCoreAnimNotifyState_GrantTags while a montage window is open
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Window_Combo)   // next combo step may start (buffered input is consumed here)

	// Moveset slots: identify a combat style moveset entry (spec DynamicSpecSourceTags) for input, AI and cooldowns.
	// While a slot is on cooldown the ASC owns its slot tag (granted by UCoreGameplayEffect_Cooldown).
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Slot)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Slot_Light)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Slot_Heavy)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Slot_Skill_1)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Slot_Skill_2)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Slot_Skill_3)

	// Direction tags
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Direction_Forward)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Direction_Backward)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Direction_Left)
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Ability_Direction_Right)
}
