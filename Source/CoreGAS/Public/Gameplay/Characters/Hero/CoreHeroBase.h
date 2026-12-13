// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Gameplay/Characters/CoreCharacterBase.h"
#include "Gameplay/Interfaces/ICoreCombatStyleProvider.h"
#include "CoreHeroBase.generated.h"

class UCoreHeroInputComponent;
class UCoreHeroDataComponent;
class UCoreHeroAttributeSet;
class UCoreTargetLockComponent;

UCLASS()
class COREGAS_API ACoreHeroBase : public ACoreCharacterBase, public ICoreCombatStyleProvider
{
	GENERATED_BODY()

public:
	ACoreHeroBase();

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual UCoreASCBase* GetCoreAbilitySystemComponent() const override;
	virtual AActor* GetCurrentTarget() const override;

	// ICoreCombatStyleProvider
	virtual UCoreCombatStyleData* GetCombatStyle() const override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<UCoreHeroInputComponent> HeroInputComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<UCoreHeroDataComponent> HeroDataComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<UCoreTargetLockComponent> TargetLockComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Attributes")
	TObjectPtr<UCoreHeroAttributeSet> HeroAttributeSet;
};
