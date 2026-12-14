// Copyright (c) 2025/26 Synty Studios Limited. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Gameplay/Types/CoreCombatTypes.h"
#include "CoreCombatDeveloperSettings.generated.h"

/**
 * Combat tuning shared by the whole project: Project Settings > CoreGAS > Combat (DefaultGame.ini).
 * Hit Feedback = hit stop + camera shake per player combat event, played by UCoreCombatFeedbackSubsystem.
 * Read at runtime through Get(), so a change applies at once, also during PIE.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Combat"))
class COREGAS_API UCoreCombatDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UCoreCombatDeveloperSettings()
	{
		HitDealt.HitStopMode = ECoreHitStopMode::Local;
		HitDealt.HitStopDuration = 0.06f;
		HitDealt.HitStopTimeDilation = 0.02f;

		Kill.HitStopMode = ECoreHitStopMode::Global;
		Kill.HitStopDuration = 0.12f;
		Kill.HitStopTimeDilation = 0.05f;

		HitReceived.HitStopMode = ECoreHitStopMode::Local;
		HitReceived.HitStopDuration = 0.08f;
		HitReceived.HitStopTimeDilation = 0.02f;

		Block.HitStopMode = ECoreHitStopMode::Local;
		Block.HitStopDuration = 0.05f;
		Block.HitStopTimeDilation = 0.05f;

		Parry.HitStopMode = ECoreHitStopMode::Global;
		Parry.HitStopDuration = 0.15f;
		Parry.HitStopTimeDilation = 0.05f;
	}

	static const UCoreCombatDeveloperSettings* Get() { return GetDefault<UCoreCombatDeveloperSettings>(); }

	virtual FName GetCategoryName() const override { return TEXT("CoreGAS"); }

	const FCoreHitFeedback& GetFeedback(ECoreCombatFeedbackEvent Event) const
	{
		switch (Event)
		{
		case ECoreCombatFeedbackEvent::Kill:        return Kill;
		case ECoreCombatFeedbackEvent::HitReceived: return HitReceived;
		case ECoreCombatFeedbackEvent::Block:       return Block;
		case ECoreCombatFeedbackEvent::Parry:       return Parry;
		default:                                    return HitDealt;
		}
	}

	// Master switches (e.g. to compare feel, or for accessibility options later)
	UPROPERTY(Config, EditAnywhere, Category = "Hit Feedback")
	bool bEnableHitStop = true;

	UPROPERTY(Config, EditAnywhere, Category = "Hit Feedback")
	bool bEnableCameraShake = true;

	// The player hit an enemy (not lethal)
	UPROPERTY(Config, EditAnywhere, Category = "Hit Feedback|Player")
	FCoreHitFeedback HitDealt;

	// The player's hit killed an enemy
	UPROPERTY(Config, EditAnywhere, Category = "Hit Feedback|Player")
	FCoreHitFeedback Kill;

	// An enemy hit the player
	UPROPERTY(Config, EditAnywhere, Category = "Hit Feedback|Player")
	FCoreHitFeedback HitReceived;

	// The player blocked an enemy hit
	UPROPERTY(Config, EditAnywhere, Category = "Hit Feedback|Player")
	FCoreHitFeedback Block;

	// The player parried an enemy hit (FCoreHitData::bParried; no parry mechanic sets it yet)
	UPROPERTY(Config, EditAnywhere, Category = "Hit Feedback|Player")
	FCoreHitFeedback Parry;
};
