// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Characters/Enemy/CoreEnemyBase.h"
#include "Gameplay/Characters/Enemy/Components/CoreEnemyDataComponent.h"
#include "Gameplay/Attributes/Enemy/CoreEnemyAttributeSet.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Gameplay/Types/CoreGASTypes.h"
#include "Gameplay/AI/CoreAIController.h"
#include "Gameplay/Data/CoreCombatStyleData.h"

UCoreASCBase* ACoreEnemyBase::GetCoreAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

ACoreEnemyBase::ACoreEnemyBase()
{
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GetMesh()->SetCollisionObjectType(ECC_Enemy);
	GetMesh()->SetCollisionResponseToAllChannels(ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Damage, ECR_Block);

	// Subobject name intentionally kept as the old "EnemyGASDataComponent": blueprint overrides (GASData, AIData,
	// CombatStyle) are serialized against it, so renaming it would silently reset every enemy BP.
	EnemyDataComponent = CreateDefaultSubobject<UCoreEnemyDataComponent>(TEXT("EnemyGASDataComponent"));
	EnemyAttributeSet     = CreateDefaultSubobject<UCoreEnemyAttributeSet>(TEXT("EnemyAttributeSet"));

	AIControllerClass = ACoreAIController::StaticClass();

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void ACoreEnemyBase::BeginPlay()
{
	Super::BeginPlay();

	EnemyDataComponent->Initialize(AbilitySystemComponent, EnemyAttributeSet);
}

AActor* ACoreEnemyBase::GetCurrentTarget() const
{
	ACoreAIController* AI = Cast<ACoreAIController>(GetController());
	return AI ? AI->GetCurrentTarget() : nullptr;
}

UCoreCombatStyleData* ACoreEnemyBase::GetCombatStyle() const
{
	return EnemyDataComponent ? EnemyDataComponent->CombatStyle.Get() : nullptr;
}
void ACoreEnemyBase::OnStrafingChanged(bool bIsStrafing)
{
	Super::OnStrafingChanged(bIsStrafing);

	ACoreAIController* AI = Cast<ACoreAIController>(GetController());
	if (!AI)
	{
		return;
	}

	AActor* Target = AI->GetCurrentTarget();
	if (bIsStrafing && Target)
	{
		AI->SetFocus(Target, EAIFocusPriority::Gameplay);
	}
	else
	{
		AI->ClearFocus(EAIFocusPriority::Gameplay);
	}
}
