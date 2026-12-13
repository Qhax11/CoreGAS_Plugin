// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "Gameplay/Interfaces/CoreAbilitySystemInterface.h"
#include "Gameplay/Interfaces/ICoreCombatInterface.h"
#include "MotionWarpingComponent.h"
#include "CoreCharacterBase.generated.h"

class UCoreEquipmentComponent;
class UCoreComboComponent;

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

	// CoreGAS.State.Strafing added/removed. Base: while strafing the character turns toward its controller
	// rotation (bUseControllerDesiredRotation) instead of its movement direction; the previous movement
	// rotation settings are restored afterwards. Enemies additionally focus their AI controller on the target.
	virtual void OnStrafingChanged(bool bIsStrafing);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<class UCoreASCBase> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<UCoreEquipmentComponent> EquipmentComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS")
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComponent;

	// Combo step / input buffer / window state for multi-montage moveset attacks.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<UCoreComboComponent> ComboComponent;

private:
	void HandleStrafingTagChanged(const FGameplayTag Tag, int32 NewCount);

	bool bSavedOrientRotationToMovement = true;
	bool bSavedUseControllerDesiredRotation = false;
};
