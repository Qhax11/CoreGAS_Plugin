// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "CoreDebugDeveloperSettings.generated.h"

/**
 * Every CoreGAS debug toggle, in one place: Project Settings > CoreGAS > Debug.
 * Read at runtime through Get(), so a change applies at once, also during PIE.
 * Stored per user (Saved/Config, Game.ini); "Set as Default" writes them to DefaultGame.ini for everyone.
 */
UCLASS(Config = Game, meta = (DisplayName = "Debug"))
class COREGAS_API UCoreDebugDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UCoreDebugDeveloperSettings* Get() { return GetDefault<UCoreDebugDeveloperSettings>(); }

	virtual FName GetCategoryName() const override { return TEXT("CoreGAS"); }

	// Draws every UCoreTraceConfig trace (melee weapon traces, sweeps between frames, AoE) with the config's
	// DebugColor / DebugDuration
	UPROPERTY(Config, EditAnywhere, Category = "Melee Trace")
	bool bDrawTraces = false;

	// State, selected attack and distance to the target above every AI (UCoreAIDebugComponent)
	UPROPERTY(Config, EditAnywhere, Category = "AI")
	bool bShowAIDebug = false;

	// UCoreTargetLockComponent: soft target radius, lock radius / break distance while locked, current target
	UPROPERTY(Config, EditAnywhere, Category = "Target Lock")
	bool bDrawTargetLock = false;
};
