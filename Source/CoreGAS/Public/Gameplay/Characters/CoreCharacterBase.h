// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "Gameplay/Interfaces/CoreAbilitySystemInterface.h"
#include "Gameplay/Interfaces/ICoreCombatInterface.h"
#include "MotionWarpingComponent.h"
#include "CoreCharacterBase.generated.h"

class UCoreEquipmentComponent;

UCLASS()
class COREGAS_API ACoreCharacterBase : public ACharacter, public IAbilitySystemInterface, public ICoreAbilitySystemInterface, public ICoreCombatInterface
{
	GENERATED_BODY()

public:
	ACoreCharacterBase();

	virtual class UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	virtual UCoreASCBase* GetCoreAbilitySystemComponent() const override { return AbilitySystemComponent; }

protected:
	virtual void BeginPlay() override;

	// In editor (non-game) worlds, shows the equipment as preview meshes so blueprint viewports match the game.
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<class UCoreASCBase> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<UCoreEquipmentComponent> EquipmentComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS")
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;
};
