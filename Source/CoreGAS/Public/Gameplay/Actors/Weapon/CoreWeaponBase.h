// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CoreWeaponBase.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class UCoreTraceConfig;

UCLASS()
class COREGAS_API ACoreWeaponBase : public AActor
{
	GENERATED_BODY()

public:
	ACoreWeaponBase();

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Weapon")
	FVector GetTraceStart() const;

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Weapon")
	FVector GetTraceEnd() const;

	UCoreTraceConfig* GetTraceConfig() const;

	// Static mesh shown by WeaponMesh. Valid on the CDO too, so editor previews can read it without spawning the weapon.
	UStaticMesh* GetWeaponStaticMesh() const;

	UStaticMeshComponent* GetWeaponMeshComponent() const { return WeaponMesh; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "CoreGAS|Components")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Weapon")
	TObjectPtr<UCoreTraceConfig> TraceConfig;

	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Weapon")
	FName TraceStartSocket = "TraceStart";

	UPROPERTY(EditDefaultsOnly, Category = "CoreGAS|Weapon")
	FName TraceEndSocket = "TraceEnd";
};
