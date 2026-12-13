// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "CoreAnimNotifyState_GrantTags.generated.h"

/**
 * Grants Tags to the owner's ASC while the window is active (e.g. CoreGAS.Ability.Window.Combo, a status, a phase).
 * The tags belong to the ability playing the montage (ASC animating ability, any UCoreGA_Base):
 * removed when the window ends or when that ability ends, whichever comes first, so nothing leaks on interruption.
 * Outside an ability (editor preview, montage played by an ABP) the notify does nothing.
 */
UCLASS(meta = (DisplayName = "Core Grant Tags"))
class COREGAS_API UCoreAnimNotifyState_GrantTags : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
		const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	virtual void PostLoad() override;

protected:
	UPROPERTY(EditAnywhere, Category = "CoreGAS")
	FGameplayTagContainer Tags;

	// Label shown on the montage timeline instead of the tag list
	UPROPERTY(EditAnywhere, Category = "CoreGAS")
	FString CustomText;

private:
	// Legacy: UCoreAnimNotifyState_PhaseTag data (class redirected here), moved into Tags on load. Remove once montages are resaved.
	UPROPERTY()
	FGameplayTag PhaseTag;
};
