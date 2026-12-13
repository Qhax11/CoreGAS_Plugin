// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Tags/CoreInputTags.h"

namespace CoreGAS::Input
{
	UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Combat_LightAttack, "CoreGAS.Input.Combat.LightAttack")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Combat_Skill_1,     "CoreGAS.Input.Combat.Skill.1")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Combat_Skill_2,     "CoreGAS.Input.Combat.Skill.2")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Combat_Skill_3,     "CoreGAS.Input.Combat.Skill.3")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Combat_Skill_4,     "CoreGAS.Input.Combat.Skill.4")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Combat_Skill_5,     "CoreGAS.Input.Combat.Skill.5")
	UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Movement_Jump,      "CoreGAS.Input.Movement.Jump")
	// Was CoreGAS.Input.Movement.Roll (GameplayTagRedirects in Config/DefaultGameplayTags.ini)
	UE_DEFINE_GAMEPLAY_TAG(TAG_Input_Movement_Dash,      "CoreGAS.Input.Movement.Dash")
}
