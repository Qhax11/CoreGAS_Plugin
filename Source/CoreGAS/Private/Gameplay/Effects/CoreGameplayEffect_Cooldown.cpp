// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Effects/CoreGameplayEffect_Cooldown.h"
#include "Gameplay/Tags/CoreCombatTags.h"

UCoreGameplayEffect_Cooldown::UCoreGameplayEffect_Cooldown()
{
	DurationPolicy = EGameplayEffectDurationType::HasDuration;

	FSetByCallerFloat Duration;
	Duration.DataTag = CoreGAS::Combat::TAG_SetByCaller_Cooldown;
	DurationMagnitude = FGameplayEffectModifierMagnitude(Duration);
}
