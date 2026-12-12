// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Characters/CoreCharacterBase.h"
#include "Gameplay/Interfaces/ICoreCombatStyleProvider.h"
#include "CoreEnemyBase.generated.h"

class UCoreEnemyDataComponent;
class UCoreEnemyAttributeSet;
class ACoreAIController;
struct FCoreEnemyRowData;

UCLASS()
class COREGAS_API ACoreEnemyBase : public ACoreCharacterBase, public ICoreCombatStyleProvider
{
	GENERATED_BODY()

public:
	ACoreEnemyBase();
	virtual UCoreASCBase* GetCoreAbilitySystemComponent() const override;

	virtual void BeginPlay() override;
	virtual AActor* GetCurrentTarget() const override;

	// ICoreCombatStyleProvider
	virtual UCoreCombatStyleData* GetCombatStyle() const override;

protected:
	// Strafing (e.g. orbiting): the AI controller focuses the current target so control rotation, and with
	// it the pawn (bUseControllerDesiredRotation), keeps facing the target while moving sideways.
	virtual void OnStrafingChanged(bool bIsStrafing) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<UCoreEnemyDataComponent> EnemyDataComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Attributes")
	TObjectPtr<UCoreEnemyAttributeSet> EnemyAttributeSet;
};
