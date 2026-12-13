// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#include "Gameplay/Animation/Notifies/CoreAnimNotifyState_WeaponTrail.h"
#include "Gameplay/Actors/Weapon/CoreWeaponBase.h"
#include "Gameplay/Components/CoreEquipmentComponent.h"
#include "Gameplay/Tags/CoreEquipmentTags.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshSocket.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace
{
	const FName RibbonWidthParam("User.RibbonWidth");
	const FName TrailColorParam("User.TrailColor");

	bool GetSocketLocation(const UStaticMeshComponent* Mesh, FName Socket, FVector& OutLocation)
	{
		const UStaticMesh* StaticMesh = Mesh->GetStaticMesh();
		const UStaticMeshSocket* MeshSocket = StaticMesh ? StaticMesh->FindSocket(Socket) : nullptr;
		if (!MeshSocket)
		{
			return false;
		}
		OutLocation = MeshSocket->RelativeLocation;
		return true;
	}
}

UCoreAnimNotifyState_WeaponTrail::UCoreAnimNotifyState_WeaponTrail()
{
	WeaponSlot = CoreGAS::Equipment::TAG_Equipment_Slot_RightHand;
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(255, 160, 40);
#endif
}

void UCoreAnimNotifyState_WeaponTrail::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	UStaticMeshComponent* WeaponMesh = TrailSystem ? FindWeaponMesh(MeshComp) : nullptr;
	FVector Start, End;
	if (!WeaponMesh || !GetSocketLocation(WeaponMesh, StartSocket, Start) || !GetSocketLocation(WeaponMesh, EndSocket, End))
	{
		return;
	}

	// Component space of the weapon mesh: centre of the blade, local Z along it (the system's ribbon axis)
	const FVector Blade = End - Start;
	const FRotator Rotation = FRotationMatrix::MakeFromZ(Blade.GetSafeNormal()).Rotator();
	const float Width = (Blade * WeaponMesh->GetComponentScale()).Size() + WidthPadding;

	UNiagaraComponent* Trail = UNiagaraFunctionLibrary::SpawnSystemAttached(TrailSystem, WeaponMesh, NAME_None,
		(Start + End) * 0.5f, Rotation, EAttachLocation::KeepRelativeOffset, /*bAutoDestroy*/ true,
		/*bAutoActivate*/ false, ENCPoolMethod::None, /*bPreCullCheck*/ true);
	if (!Trail)
	{
		return;
	}

	Trail->ComponentTags.Add(GetTrailTag());
	Trail->SetVariableFloat(RibbonWidthParam, Width);
	if (bOverrideColor)
	{
		Trail->SetVariableLinearColor(TrailColorParam, TrailColor);
	}
	Trail->Activate(true);
}

void UCoreAnimNotifyState_WeaponTrail::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	UStaticMeshComponent* WeaponMesh = FindWeaponMesh(MeshComp);
	if (!WeaponMesh)
	{
		return;
	}

	const FName Tag = GetTrailTag();
	TArray<USceneComponent*> Children;
	WeaponMesh->GetChildrenComponents(false, Children);
	for (USceneComponent* Child : Children)
	{
		UNiagaraComponent* Trail = Cast<UNiagaraComponent>(Child);
		if (Trail && Trail->ComponentHasTag(Tag))
		{
			// Stop spawning; the existing ribbon fades out and the component destroys itself (bAutoDestroy)
			Trail->ComponentTags.Remove(Tag);
			Trail->Deactivate();
		}
	}
}

FString UCoreAnimNotifyState_WeaponTrail::GetNotifyName_Implementation() const
{
	const FString Slot = WeaponSlot.IsValid() ? WeaponSlot.GetTagName().ToString().RightChop(FString(TEXT("CoreGAS.Equipment.Slot.")).Len()) : TEXT("None");
	return FString::Printf(TEXT("Weapon Trail (%s)"), *Slot);
}

UStaticMeshComponent* UCoreAnimNotifyState_WeaponTrail::FindWeaponMesh(const USkeletalMeshComponent* MeshComp) const
{
	const AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	const UCoreEquipmentComponent* Equipment = Owner ? Owner->FindComponentByClass<UCoreEquipmentComponent>() : nullptr;
	const ACoreWeaponBase* Weapon = Equipment ? Equipment->GetWeaponBySlotTag(WeaponSlot) : nullptr;
	return Weapon ? Weapon->GetWeaponMeshComponent() : nullptr;
}

FName UCoreAnimNotifyState_WeaponTrail::GetTrailTag() const
{
	// Path name is unique per montage notify, so a combo step's trail never ends the next step's
	return FName(*GetPathName());
}
