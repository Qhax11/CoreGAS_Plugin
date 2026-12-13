// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Characters/CoreCharacterBase.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Gameplay/Components/CoreEquipmentComponent.h"
#include "Gameplay/Components/CoreComboComponent.h"
#include "MotionWarpingComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gameplay/Tags/CoreCharacterTags.h"

ACoreCharacterBase::ACoreCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystemComponent = CreateDefaultSubobject<UCoreASCBase>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(false);

	EquipmentComponent = CreateDefaultSubobject<UCoreEquipmentComponent>(TEXT("EquipmentComponent"));
	MotionWarpingComponent = CreateDefaultSubobject<UMotionWarpingComponent>(TEXT("MotionWarpingComponent"));
	ComboComponent = CreateDefaultSubobject<UCoreComboComponent>(TEXT("ComboComponent"));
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

	AbilitySystemComponent->RegisterGameplayTagEvent(CoreGAS::Character::TAG_State_Strafing, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ACoreCharacterBase::HandleStrafingTagChanged);
}

void ACoreCharacterBase::HandleStrafingTagChanged(const FGameplayTag Tag, int32 NewCount)
{
	OnStrafingChanged(NewCount > 0);
}

void ACoreCharacterBase::OnStrafingChanged(bool bIsStrafing)
{
	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	if (!MoveComp)
	{
		return;
	}

	if (bIsStrafing)
	{
		bSavedOrientRotationToMovement     = MoveComp->bOrientRotationToMovement;
		bSavedUseControllerDesiredRotation = MoveComp->bUseControllerDesiredRotation;
		MoveComp->bOrientRotationToMovement     = false;
		MoveComp->bUseControllerDesiredRotation = true;
	}
	else
	{
		MoveComp->bOrientRotationToMovement     = bSavedOrientRotationToMovement;
		MoveComp->bUseControllerDesiredRotation = bSavedUseControllerDesiredRotation;
	}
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
