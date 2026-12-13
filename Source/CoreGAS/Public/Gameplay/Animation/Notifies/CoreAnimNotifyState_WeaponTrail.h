// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "CoreAnimNotifyState_WeaponTrail.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UStaticMeshComponent;

/**
 * Weapon trail for the window. The trail system is attached to the weapon in WeaponSlot (UCoreEquipmentComponent),
 * halfway between the weapon mesh's TraceStart / TraceEnd sockets, with its local Z along the blade; the socket
 * distance (+ WidthPadding) goes to User.RibbonWidth. NotifyEnd deactivates it, so the ribbon fades out on its own.
 * Built for NS_WeaponTrail (ribbon, custom side vector = local Z). No weapon in the slot (montage editor preview) -> nothing.
 */
UCLASS(meta = (DisplayName = "Core Weapon Trail"))
class COREGAS_API UCoreAnimNotifyState_WeaponTrail : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UCoreAnimNotifyState_WeaponTrail();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

protected:
	UPROPERTY(EditAnywhere, Category = "CoreGAS")
	TObjectPtr<UNiagaraSystem> TrailSystem;

	UPROPERTY(EditAnywhere, Category = "CoreGAS", meta = (Categories = "CoreGAS.Equipment.Slot"))
	FGameplayTag WeaponSlot;

	// Added to the TraceStart-TraceEnd distance (cm) for the ribbon width
	UPROPERTY(EditAnywhere, Category = "CoreGAS")
	float WidthPadding = 0.f;

	UPROPERTY(EditAnywhere, Category = "CoreGAS", meta = (InlineEditConditionToggle))
	bool bOverrideColor = false;

	// Sent to User.TrailColor
	UPROPERTY(EditAnywhere, Category = "CoreGAS", meta = (EditCondition = "bOverrideColor"))
	FLinearColor TrailColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "CoreGAS")
	FName StartSocket = "TraceStart";

	UPROPERTY(EditAnywhere, Category = "CoreGAS")
	FName EndSocket = "TraceEnd";

private:
	UStaticMeshComponent* FindWeaponMesh(const USkeletalMeshComponent* MeshComp) const;

	// Identifies the trail this notify spawned on a weapon (notify objects are shared by every character playing the montage)
	FName GetTrailTag() const;
};
