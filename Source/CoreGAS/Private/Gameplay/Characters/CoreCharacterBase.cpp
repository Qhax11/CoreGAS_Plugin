// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Characters/CoreCharacterBase.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Gameplay/Components/CoreEquipmentComponent.h"
#include "MotionWarpingComponent.h"

ACoreCharacterBase::ACoreCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystemComponent = CreateDefaultSubobject<UCoreASCBase>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(false);

	EquipmentComponent = CreateDefaultSubobject<UCoreEquipmentComponent>(TEXT("EquipmentComponent"));
	MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
}

UAbilitySystemComponent* ACoreCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACoreCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (!AbilitySystemComponent)
	{
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);
}

void ACoreCharacterBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const UWorld* World = GetWorld();
	if (EquipmentComponent && World && !World->IsGameWorld())
	{
		EquipmentComponent->RefreshEditorPreview();
	}
}
