// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimNotifyState_MotionWarping.h"
#include "CoreAnimNotifyState_TargetWarping.generated.h"

/**
 * Warps the attack toward the owner's current target (ICoreCombatInterface::GetCurrentTarget) during the window.
 *
 * The travel is measured against the animation's own root motion in the window (its natural reach):
 *  - target far: the character travels at most natural reach + MaxExtraDistance toward it (always faces it)
 *  - target close: the travel shrinks so it stops StopDistanceFromTarget in front of the target
 *  - target closer than StopDistanceFromTarget: no travel, only turning (never pulled backwards)
 *
 * The warp target is set in AddRootMotionModifier, when the motion warping component adds the modifier at montage
 * start - before the window. Setting it only in NotifyBegin was too late: the modifier updated first (the montage
 * passes an early window start within its first frame), found no target and disabled itself for the whole window.
 */
UCLASS()
class COREGAS_API UCoreAnimNotifyState_TargetWarping : public UAnimNotifyState_MotionWarping
{
	GENERATED_BODY()

public:
	// Distance (cm) the warp tries to leave between the owner and the target
	UPROPERTY(EditAnywhere, Category = "Motion Warping", meta = (ClampMin = "0"))
	float StopDistanceFromTarget = 200.f;

	// How far (cm) the warp may stretch the animation's own travel in this window to reach the target. Raise it on
	// lunges; 0 = never travel farther than the animation does by itself (the warp only turns / shortens)
	UPROPERTY(EditAnywhere, Category = "Motion Warping", meta = (ClampMin = "0"))
	float MaxExtraDistance = 150.f;

	UPROPERTY(EditAnywhere, Category = "Motion Warping")
	bool bUpdateWarpTargetOnTick = false;

	using Super::AddRootMotionModifier_Implementation;
	virtual URootMotionModifier* AddRootMotionModifier_Implementation(UMotionWarpingComponent* MotionWarpingComp,
		const UAnimSequenceBase* Animation, float StartTime, float EndTime, int32 TrackIndex) const override;

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;

#if WITH_EDITOR
	virtual bool CanEditChange(const FProperty* InProperty) const override;
#endif

private:
	void UpdateWarpTarget(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) const;

	// Sets (or removes, without a target) the warp target; NaturalTravel = the animation's own horizontal root motion left in the window
	void SetWarpTarget(AActor* Owner, UMotionWarpingComponent* WarpComp, float NaturalTravel) const;

	// Horizontal root motion (cm) the animation itself covers from now (or the window start) to the window end
	float GetNaturalTravel(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) const;
};
