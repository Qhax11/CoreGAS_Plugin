// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Components/CoreEquipmentComponent.h"
#include "Gameplay/Actors/Weapon/CoreWeaponBase.h"
#include "Gameplay/Data/CoreEquipmentData.h"
#include "Gameplay/Data/CoreWeaponSlotData.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Gameplay/Interfaces/ICoreCombatStyleProvider.h"
#include "Gameplay/Data/CoreCombatStyleData.h"

UCoreEquipmentComponent::UCoreEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UCoreEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	EquipAllFromData(ResolveEquipmentData());
}

UCoreEquipmentData* UCoreEquipmentComponent::ResolveEquipmentData() const
{
	if (const ICoreCombatStyleProvider* Provider = Cast<ICoreCombatStyleProvider>(GetOwner()))
	{
		if (const UCoreCombatStyleData* Style = Provider->GetCombatStyle())
		{
			if (Style->EquipmentData)
			{
				return Style->EquipmentData;
			}
		}
	}
	return EquipmentData;
}

void UCoreEquipmentComponent::RefreshEditorPreview()
{
	ClearEditorPreview();

	AActor* Owner = GetOwner();
	const UCoreEquipmentData* Data = ResolveEquipmentData();
	USkeletalMeshComponent* OwnerMesh = Owner ? Owner->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
	if (!Data || !OwnerMesh)
	{
		return;
	}

	for (const FCoreWeaponSlotData& Entry : Data->DefaultWeapons)
	{
		const ACoreWeaponBase* WeaponCDO = Entry.WeaponClass ? Entry.WeaponClass->GetDefaultObject<ACoreWeaponBase>() : nullptr;
		UStaticMesh* Mesh = WeaponCDO ? WeaponCDO->GetWeaponStaticMesh() : nullptr;
		if (!Mesh)
		{
			continue;
		}

		const FName Name = MakeUniqueObjectName(Owner, UStaticMeshComponent::StaticClass(), TEXT("EquipmentPreview"));
		UStaticMeshComponent* Preview = NewObject<UStaticMeshComponent>(Owner, Name, RF_Transient | RF_TextExportTransient | RF_DuplicateTransient);
		Preview->CreationMethod = EComponentCreationMethod::UserConstructionScript; // engine cleans it up on construction rerun
		Preview->bIsEditorOnly = true;
		Preview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Preview->SetStaticMesh(Mesh);
		Preview->SetupAttachment(OwnerMesh, Entry.AttachSocket);
		Preview->SetRelativeLocationAndRotation(Entry.AttachLocationOffset, Entry.AttachRotationOffset);
		Preview->RegisterComponent();
		PreviewComponents.Add(Preview);
	}
}

void UCoreEquipmentComponent::ClearEditorPreview()
{
	for (UStaticMeshComponent* Preview : PreviewComponents)
	{
		if (IsValid(Preview))
		{
			Preview->DestroyComponent();
		}
	}
	PreviewComponents.Empty();
}

void UCoreEquipmentComponent::ApplyEquipmentData(UCoreEquipmentData* Data)
{
	ClearEquipment();
	EquipmentData = Data;
	EquipAllFromData(EquipmentData);
}

void UCoreEquipmentComponent::ClearEquipment()
{
	for (const TPair<FGameplayTag, TObjectPtr<ACoreWeaponBase>>& Pair : EquippedWeapons)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->Destroy();
		}
	}
	EquippedWeapons.Empty();
}

void UCoreEquipmentComponent::EquipAllFromData(const UCoreEquipmentData* Data)
{
	if (!Data)
	{
		return;
	}

	for (const FCoreWeaponSlotData& Entry : Data->DefaultWeapons)
	{
		// AttachSocket may be a socket or a plain bone name (e.g. "hand_r"); AttachToComponent accepts both.
		EquipWeaponByClass(Entry.WeaponClass, Entry.AttachSocket, Entry.SlotTag, Entry.AttachLocationOffset, Entry.AttachRotationOffset);
	}
}

void UCoreEquipmentComponent::EquipWeaponByClass(TSubclassOf<ACoreWeaponBase> WeaponClass, FName AttachSocket, FGameplayTag SlotTag, FVector LocationOffset, FRotator RotationOffset)
{
	if (!WeaponClass || !GetOwner() || !GetOwner()->GetWorld())
	{
		return;
	}

	ACoreWeaponBase* SpawnedWeapon = GetOwner()->GetWorld()->SpawnActor<ACoreWeaponBase>(WeaponClass);
	if (!SpawnedWeapon)
	{
		UE_LOG(LogTemp, Warning, TEXT("UCoreEquipmentComponent::EquipWeaponByClass - Failed to spawn weapon of class '%s'"), *WeaponClass->GetName());
		return;
	}

	EquipWeapon(SpawnedWeapon, AttachSocket, SlotTag, LocationOffset, RotationOffset);
}

void UCoreEquipmentComponent::EquipWeapon(ACoreWeaponBase* Weapon, FName AttachSocket, FGameplayTag SlotTag, FVector LocationOffset, FRotator RotationOffset)
{
	if (!Weapon)
	{
		return;
	}

	if (EquippedWeapons.Contains(SlotTag))
	{
		UnequipWeapon(SlotTag);
	}

	USkeletalMeshComponent* OwnerMesh = GetOwner() ? GetOwner()->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
	if (!OwnerMesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("UCoreEquipmentComponent::EquipWeapon - Owner has no SkeletalMeshComponent"));
		return;
	}

	FAttachmentTransformRules AttachRules(EAttachmentRule::SnapToTarget, false);
	Weapon->AttachToComponent(OwnerMesh, AttachRules, AttachSocket);
	Weapon->SetActorRelativeLocation(LocationOffset);
	Weapon->SetActorRelativeRotation(RotationOffset);

	EquippedWeapons.Add(SlotTag, Weapon);
}

void UCoreEquipmentComponent::UnequipWeapon(FGameplayTag SlotTag)
{
	TObjectPtr<ACoreWeaponBase>* Found = EquippedWeapons.Find(SlotTag);
	if (!Found || !(*Found))
	{
		UE_LOG(LogTemp, Warning, TEXT("UCoreEquipmentComponent::UnequipWeapon - No weapon in slot '%s'"), *SlotTag.ToString());
		return;
	}

	(*Found)->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	EquippedWeapons.Remove(SlotTag);
}

ACoreWeaponBase* UCoreEquipmentComponent::GetWeaponBySlotTag(FGameplayTag SlotTag) const
{
	const TObjectPtr<ACoreWeaponBase>* Found = EquippedWeapons.Find(SlotTag);
	return Found ? Found->Get() : nullptr;
}

ACoreWeaponBase* UCoreEquipmentComponent::GetFirstWeapon() const
{
	for (const TPair<FGameplayTag, TObjectPtr<ACoreWeaponBase>>& Pair : EquippedWeapons)
	{
		if (Pair.Value)
		{
			return Pair.Value.Get();
		}
	}
	return nullptr;
}
