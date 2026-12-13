// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "CoreCombatStyleData.generated.h"

class UCoreEquipmentData;
class UAnimSequenceBase;
class UBlendSpace;
class UAnimMontage;
class UDataTable;
class UCoreGA_AttackBase;
class UCoreGA_Base;

UENUM(BlueprintType)
enum class ECoreMoveType : uint8
{
	// One montage.
	Single,
	// Several montages played as combo steps, advanced with UCoreComboComponent inside each step's combo window.
	Combo
};

/**
 * One move of a combat style. Granted to the owner as an ability spec (SourceObject = the style,
 * DynamicSpecSourceTags = SlotTag + InputTag), so one generic ability class can serve many entries.
 */
USTRUCT(BlueprintType)
struct COREGAS_API FCoreMovesetEntry
{
	GENERATED_BODY()

	// Identifies the move for input, AI and cooldown (granted as a tag while the slot cools down).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset", meta = (Categories = "CoreGAS.Ability.Slot"))
	FGameplayTag SlotTag;

	// Hero input that activates the move (matched by UCoreASCBase::AbilityInputTagPressed). Empty = AI only.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset", meta = (Categories = "CoreGAS.Input"))
	FGameplayTag InputTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset")
	TSubclassOf<UCoreGA_AttackBase> AbilityClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset")
	ECoreMoveType Type = ECoreMoveType::Single;

	// Each montage carries its attack tag in UCoreAttackMetaData (key into the attack profile table).
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset", meta = (EditCondition = "Type == ECoreMoveType::Single", EditConditionHides))
	TObjectPtr<UAnimMontage> Montage;

	// Combo steps in order (at least two). Step index = position in this array.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset", meta = (EditCondition = "Type == ECoreMoveType::Combo", EditConditionHides))
	TArray<TObjectPtr<UAnimMontage>> ComboMontages;

	// Distance (cm) at which the move connects. The AI stops chasing at this range.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset", meta = (ClampMin = "0"))
	float AttackRange = 150.f;

	// Seconds before this slot can be used again (0 = none). Starts when the move is committed.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset", meta = (ClampMin = "0"))
	float Cooldown = 0.f;

	bool IsCombo() const { return Type == ECoreMoveType::Combo; }

	// Montages of the active type only (a montage left in the hidden field is ignored).
	int32 GetNumSteps() const { return IsCombo() ? ComboMontages.Num() : (Montage ? 1 : 0); }
	UAnimMontage* GetStepMontage(int32 Step) const
	{
		if (IsCombo())
		{
			return ComboMontages.IsValidIndex(Step) ? ComboMontages[Step].Get() : nullptr;
		}
		return Step == 0 ? Montage.Get() : nullptr;
	}
};

/** Attacks a combat style provides: the move list plus the per-hit numbers of its montages. */
USTRUCT(BlueprintType)
struct COREGAS_API FCoreMoveset
{
	GENERATED_BODY()

	// Row type FCoreAttackProfileRow. Default numbers for this pack; a character can override rows with
	// UCoreGASData::AttackProfileOverride.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset", meta = (RequiredAssetDataTags = "RowStructure=/Script/CoreGAS.CoreAttackProfileRow"))
	TObjectPtr<UDataTable> AttackProfileTable;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Moveset", meta = (TitleProperty = "SlotTag"))
	TArray<FCoreMovesetEntry> Entries;

	const FCoreMovesetEntry* FindEntry(const FGameplayTag& SlotTag) const;
};

/**
 * Everything needed to make a character use one animation pack: which weapons it holds
 * (and how they sit in the hand for that pack), plus the locomotion animations the
 * anim blueprint plays. One asset per animation pack, e.g. DA_CombatStyle_AxeShield.
 *
 * Moveset: which moves the pack offers (ability class, montages, range, cooldown). The per-hit numbers
 * (damage, knockback...) live in the moveset's attack profile DataTable, keyed by the montages' attack tags,
 * so balance can be overridden per character (UCoreGASData::AttackProfileOverride) without a new style.
 */
UCLASS(BlueprintType)
class COREGAS_API UCoreCombatStyleData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Weapons + attach bone/socket + grip offsets tuned for this pack's hand poses.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle")
	TObjectPtr<UCoreEquipmentData> EquipmentData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle|Locomotion")
	TObjectPtr<UAnimSequenceBase> IdleAnimation;

	// Speed-driven locomotion (walk/run). A BlendSpace1D on ground speed is the usual setup.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle|Locomotion")
	TObjectPtr<UBlendSpace> LocomotionBlendSpace;

	// Optional 2D strafe locomotion (X = Direction -180..180, Y = Speed), played while the owner has
	// CoreGAS.State.Strafing (e.g. an enemy orbiting its target). Leave empty if the pack has no strafe
	// anims: the character then keeps using LocomotionBlendSpace while strafing.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle|Locomotion")
	TObjectPtr<UBlendSpace> StrafeBlendSpace;

	// Abilities that come with the pack besides its moves, e.g. its hit reaction (UCoreGA_HitReaction BP + montage
	// chooser). Granted with the moveset (UCoreASCBase::GrantMoveset) and removed with it on a style change.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle|Abilities")
	TArray<TSubclassOf<UCoreGA_Base>> DefaultAbilities;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CoreGAS|CombatStyle|Moveset")
	FCoreMoveset Moveset;


#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
};
