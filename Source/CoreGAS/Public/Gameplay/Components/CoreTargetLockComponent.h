// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "CoreTargetLockComponent.generated.h"

class UAbilitySystemComponent;
class UEnhancedInputComponent;
class UInputAction;
class APlayerController;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCoreOnTargetLockEvent, AActor*, Target);

/**
 * Hero targeting (replaced UCoreTargetingComponent, Dec 2026).
 *
 * Soft target (not locked): every SoftTargetInterval the enemy scoring best on screen centrality (70%) and distance
 * (30%) within SoftTargetRadius, inside the viewport and in line of sight. Attacks warp to it (GetCurrentTarget).
 *
 * Lock (ToggleLockAction): the best enemy on screen within LockRadius with line of sight. While locked the hero owns
 * CoreGAS.State.TargetLocked + CoreGAS.State.Strafing (faces the control rotation, 2D strafe locomotion). The control
 * yaw is owned by the lock (interpolated toward the target, the player's yaw input is discarded, so look input only
 * switches targets). The pitch is automatic, souls-like: ClosePitch near the target, FarPitch at range, plus the
 * elevation angle to the target; the player can nudge it by PlayerPitchOffsetMax, which springs back. Strafing is dropped while the hero owns
 * CoreGAS.State.Sprinting. A flick of LookAction (mouse / right stick X) switches to the nearest enemy on that side of
 * the current target on screen; one switch per flick. The lock ends on toggle, hero death, target destroyed, target
 * beyond BreakDistance or out of sight for LoseSightTime; a dead target hands over to the next one (bLockNextOnDeath).
 *
 * CoreGAS.State.Targeted sits on whatever GetCurrentTarget() returns.
 */
UCLASS(ClassGroup=(CoreGAS), meta=(BlueprintSpawnableComponent))
class COREGAS_API UCoreTargetLockComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCoreTargetLockComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// Called by the hero's SetupPlayerInputComponent
	void BindInput(UEnhancedInputComponent* InputComponent);

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|TargetLock")
	void ToggleLock();

	// Locks onto the best target in view; false when there is none
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|TargetLock")
	bool StartLock();

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|TargetLock")
	void EndLock();

	UFUNCTION(BlueprintPure, Category = "CoreGAS|TargetLock")
	bool IsLocked() const { return LockedTarget.IsValid(); }

	// Locked target, else the soft target
	UFUNCTION(BlueprintPure, Category = "CoreGAS|TargetLock")
	AActor* GetCurrentTarget() const;

	UFUNCTION(BlueprintPure, Category = "CoreGAS|TargetLock")
	AActor* GetLockedTarget() const { return LockedTarget.Get(); }

	UPROPERTY(BlueprintAssignable, Category = "CoreGAS|TargetLock")
	FCoreOnTargetLockEvent OnLockStarted;

	// New locked target after a switch or a dead target's hand-over
	UPROPERTY(BlueprintAssignable, Category = "CoreGAS|TargetLock")
	FCoreOnTargetLockEvent OnTargetChanged;

	// Target = the target that was locked (may be null if it was destroyed)
	UPROPERTY(BlueprintAssignable, Category = "CoreGAS|TargetLock")
	FCoreOnTargetLockEvent OnLockEnded;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Input")
	TObjectPtr<UInputAction> ToggleLockAction;

	// The hero's look action; its X value switches targets while locked
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Soft Target", meta = (ClampMin = "0.01"))
	float SoftTargetInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Soft Target")
	float SoftTargetRadius = 500.f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Lock")
	float LockRadius = 1500.f;

	// Lock ends when the target gets farther than this
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Lock")
	float BreakDistance = 2000.f;

	// Lock ends after the target has been out of sight this long (s)
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Lock")
	float LoseSightTime = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Lock")
	bool bLockNextOnDeath = true;

	// Line of sight is traced on this channel (world geometry blocks it)
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Lock")
	TEnumAsByte<ECollisionChannel> SightChannel = ECC_Visibility;

	// |Look X| above this switches target (mouse delta or stick value, after the action's modifiers)
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Switch")
	float SwitchThreshold = 1.5f;

	// |Look X| below this (or the look input ending) arms the next switch
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Switch")
	float SwitchResetThreshold = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Switch")
	float SwitchCooldown = 0.25f;

	// Switch score (lower wins) among the enemies on the flicked side of the current target:
	// SwitchDistanceWeight * (hero distance / LockRadius) + SwitchScreenWeight * (horizontal screen offset from the
	// current target / viewport width). The distance term makes a nearby enemy win over a far one that happens to sit
	// closer on screen
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Switch", meta = (ClampMin = "0"))
	float SwitchDistanceWeight = 0.6f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Switch", meta = (ClampMin = "0"))
	float SwitchScreenWeight = 0.4f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera")
	float CameraInterpSpeed = 8.f;

	// Automatic pitch: ClosePitch at ClosePitchDistance or nearer, FarPitch at FarPitchDistance or farther (smooth in
	// between; negative = looking down). The elevation angle hero -> target is added (targets above pull the camera up)
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "-89", ClampMax = "89"))
	float ClosePitch = -30.f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "-89", ClampMax = "89"))
	float FarPitch = -10.f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "0"))
	float ClosePitchDistance = 200.f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "0"))
	float FarPitchDistance = 1200.f;

	// 0..1 of the hero -> target elevation angle added to the pitch
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "0", ClampMax = "1"))
	float ElevationInfluence = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "0"))
	float PitchInterpSpeed = 5.f;

	// How far the player's look input can push the pitch off the automatic value (degrees, 0 = fully automatic)
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "0", ClampMax = "45"))
	float PlayerPitchOffsetMax = 10.f;

	// Seconds without pitch input before the offset starts returning (mouse input doesn't come every frame; returning
	// between input frames fought the player and made the camera jitter)
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "0"))
	float PitchOffsetReturnDelay = 0.6f;

	// Speed the player's pitch offset returns to 0 (interp speed; 0 = it stays)
	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera|Pitch", meta = (ClampMin = "0"))
	float PitchOffsetReturnSpeed = 2.f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera", meta = (ClampMin = "-89", ClampMax = "89"))
	float MinPitch = -35.f;

	UPROPERTY(EditDefaultsOnly, Category = "TargetLock|Camera", meta = (ClampMin = "-89", ClampMax = "89"))
	float MaxPitch = 15.f;

private:
	void UpdateSoftTarget();
	void UpdateLockedTarget(float DeltaTime);
	void RotateControlToTarget(float DeltaTime);
	void DrawDebug() const;

	void SetLockedTarget(AActor* NewTarget);
	void RefreshTargetedTag();
	void RefreshStrafing();

	bool IsValidTarget(const AActor* Actor) const;
	bool HasLineOfSight(const AActor* Target) const;
	void GatherCandidates(float Radius, TArray<AActor*>& OutCandidates) const;
	AActor* FindBestTarget(float Radius, bool bRequireOnScreen, bool bRequireSight, const AActor* Exclude) const;
	AActor* FindSwitchTarget(float Direction) const;

	void OnLook(const FInputActionValue& Value);
	void OnLookCompleted(const FInputActionValue& Value);

	void OnLockedTargetDeadChanged(const FGameplayTag Tag, int32 Count);
	void OnOwnerDeadChanged(const FGameplayTag Tag, int32 Count);
	void OnOwnerSprintingChanged(const FGameplayTag Tag, int32 Count);

	UFUNCTION()
	void OnLockedTargetDestroyed(AActor* DestroyedActor);

	APawn* GetOwnerPawn() const;
	APlayerController* GetOwnerPlayerController() const;
	UAbilitySystemComponent* GetOwnerASC() const;

	TWeakObjectPtr<AActor> SoftTarget;
	TWeakObjectPtr<AActor> LockedTarget;
	TWeakObjectPtr<AActor> TaggedTarget;
	TWeakObjectPtr<UAbilitySystemComponent> LockedTargetASC;

	FDelegateHandle LockedTargetDeadHandle;
	FDelegateHandle OwnerDeadHandle;
	FDelegateHandle OwnerSprintingHandle;
	FTimerHandle SoftTargetTimer;

	// Control yaw owned by the lock; rewritten every tick so the player's yaw input never turns camera or hero
	float LockYaw = 0.f;
	// Automatic pitch (interpolated) + the player's nudge on top; LastSetPitch detects this frame's pitch input
	float AutoPitch = 0.f;
	float PlayerPitchOffset = 0.f;
	float LastSetPitch = 0.f;
	float PitchInputIdleTime = 0.f;
	float OutOfSightTime = 0.f;
	float LastSwitchTime = -1000.f;
	bool bSwitchArmed = true;
	bool bStrafingGranted = false;
	bool bTargetLockedTagGranted = false;
};
