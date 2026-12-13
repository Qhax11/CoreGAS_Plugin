// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Effects/CoreGameplayEffect_Damage.h"
#include "Gameplay/Effects/Calculations/CoreExecCalculation_Damage.h"

UCoreGameplayEffect_Damage::UCoreGameplayEffect_Damage()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayEffectExecutionDefinition Execution;
	Execution.CalculationClass = UCoreExecCalculation_Damage::StaticClass();
	Executions.Add(Execution);
}
