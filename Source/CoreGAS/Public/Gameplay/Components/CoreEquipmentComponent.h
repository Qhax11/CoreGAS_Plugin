// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CoreEquipmentComponent.generated.h"

class ACoreWeaponBase;
class UCoreEquipmentData;
class UStaticMeshComponent;

UCLASS(ClassGroup=(CoreGAS), meta=(BlueprintSpawnableComponent))
class COREGAS_API UCoreEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoreEquipmentComponent();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Equipment")
	void EquipWeaponByClass(TSubclassOf<ACoreWeaponBase> WeaponClass, FName AttachSocket, FGameplayTag SlotTag, FVector LocationOffset = FVector::ZeroVector, FRotator RotationOffset = FRotator::ZeroRotator);

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Equipment")
	void EquipWeapon(ACoreWeaponBase* Weapon, FName AttachSocket, FGameplayTag SlotTag, FVector LocationOffset = FVector::ZeroVector, FRotator RotationOffset = FRotator::ZeroRotator);

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Equipment")
	void UnequipWeapon(FGameplayTag SlotTag);

	// Replaces the current loadout: destroys weapons this component spawned, then equips everything in Data.
	// Used by combat styles (e.g. enemy data component) to drive the loadout from a data asset.
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Equipment")
	void ApplyEquipmentData(UCoreEquipmentData* Data);

	// Destroys every equipped weapon and clears the slots.
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Equipment")
	void ClearEquipment();

	// Single source of truth for the loadout: the owner's combat style equipment if it provides one
	// (ICoreCombatStyleProvider), otherwise this component's own EquipmentData (e.g. heroes without a style).
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "CoreGAS|Equipment")
	UCoreEquipmentData* ResolveEquipmentData() const;

	// Editor-only: shows the resolved loadout as static meshes at the exact runtime attach bone/offsets,
	// so blueprint viewports match the game. Called from the owner's OnConstruction in non-game worlds.
	void RefreshEditorPreview();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "CoreGAS|Equipment")
	ACoreWeaponBase* GetWeaponBySlotTag(FGameplayTag SlotTag) const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "CoreGAS|Equipment")
	ACoreWeaponBase* GetFirstWeapon() const;

protected:
	// Ignored when the owner provides a combat style (its EquipmentData wins). Used by characters without a style, e.g. heroes.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|Equipment")
	TObjectPtr<UCoreEquipmentData> EquipmentData;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "CoreGAS|Equipment")
	TMap<FGameplayTag, TObjectPtr<ACoreWeaponBase>> EquippedWeapons;

private:
	void EquipAllFromData(const UCoreEquipmentData* Data);
	void ClearEditorPreview();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PreviewComponents;
};
