// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "GameplayTagContainer.h"
#include "Gameplay/Types/CoreCombatTypes.h"
#include "CoreASCBase.generated.h"

class UCoreCombatStyleData;
class UDataTable;
struct FCoreAttackProfileRow;
struct FCoreMovesetEntry;

// Forward declare to break circular include with CoreGASTypes.h
class FCoreOnAttributeChanged;
struct FCoreAttributeChangeData;
class FCoreOnTagChanged;
struct FCoreTagChangeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnGASDataInitialized);

UCLASS()
class COREGAS_API UCoreASCBase : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Input")
	void AbilityInputTagPressed(FGameplayTag InputTag);

	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Input")
	void AbilityInputTagReleased(FGameplayTag InputTag);

	void NotifyGASDataInitialized();

	void ListenForAttributeChange(FGameplayAttribute Attribute, const FCoreOnAttributeChanged& OnChanged);
	void ListenForTagChange(FGameplayTag Tag, const FCoreOnTagChanged& OnChanged);

	UPROPERTY(BlueprintAssignable, Category = "CoreGAS")
	FOnGASDataInitialized OnGASDataInitialized;

	FDelegateHandle ListenForAbilityEndedByHandle(FGameplayAbilitySpecHandle SpecHandle, TFunction<void(const FAbilityEndedData&)> Callback);
	bool ActivateAbilityByClassAndReturnHandle(TSubclassOf<UGameplayAbility> AbilityClass, FGameplayAbilitySpecHandle& OutHandle);
	bool ActivateAbilityByClassAndReturnHandle(TSubclassOf<UGameplayAbility> AbilityClass, FGameplayAbilitySpecHandle& OutHandle, const FGameplayEventData& EventData);
	void StopListeningForAbilityEnded(FDelegateHandle Handle);

	// ---- Combat ----

	// Fired by UCoreCombatLibrary::DispatchHit on the hit target / on the attacker.
	UPROPERTY(BlueprintAssignable, Category = "CoreGAS|Combat")
	FCoreOnHit OnHitReceived;

	UPROPERTY(BlueprintAssignable, Category = "CoreGAS|Combat")
	FCoreOnHit OnHitDealt;

	/**
	 * Grants every moveset entry of the style as an ability spec (SourceObject = Style, DynamicSpecSourceTags =
	 * SlotTag + InputTag), replacing the previously granted moveset. ProfileOverride (may be null) is searched
	 * before the style's attack profile table.
	 */
	void GrantMoveset(UCoreCombatStyleData* Style, UDataTable* ProfileOverride);
	void ClearMoveset();

	UCoreCombatStyleData* GetMovesetStyle() const { return MovesetStyle; }

	// Profile row for an attack tag: override table first, then the granted style's table.
	const FCoreAttackProfileRow* FindAttackProfile(const FGameplayTag& AttackTag) const;

	// Granted moveset entry for a slot, or null.
	const FCoreMovesetEntry* FindMovesetEntry(const FGameplayTag& SlotTag) const;

	// Spec handle of a granted moveset slot (invalid if not granted).
	FGameplayAbilitySpecHandle FindMovesetSpecHandle(const FGameplayTag& SlotTag) const;

	// Activates a granted moveset slot (AI, debug). If the slot's ability is already active, forwards an input press
	// instead (continues a combo).
	UFUNCTION(BlueprintCallable, Category = "CoreGAS|Combat", meta = (GameplayTagFilter = "CoreGAS.Ability.Slot"))
	bool TryActivateMovesetSlot(FGameplayTag SlotTag);

private:
	UPROPERTY()
	TObjectPtr<UCoreCombatStyleData> MovesetStyle;

	UPROPERTY()
	TObjectPtr<UDataTable> AttackProfileOverride;

	TMap<FGameplayTag, FGameplayAbilitySpecHandle> MovesetHandles;

	// Specs of the style's DefaultAbilities (removed with the moveset)
	TArray<FGameplayAbilitySpecHandle> StyleAbilityHandles;

	struct FCoreAbilityEndListener
	{
		FGameplayAbilitySpecHandle WatchedHandle;
		TFunction<void(const FAbilityEndedData&)> Callback;
		FDelegateHandle DelegateHandle;
	};

	TArray<FCoreAbilityEndListener> ActiveEndListeners;
	FDelegateHandle MasterAbilityEndedHandle;

	void OnAnyAbilityEnded(const FAbilityEndedData& Data);
};
