// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Components/CoreASCBase.h"
#include "Gameplay/Types/CoreGASTypes.h"
#include "Gameplay/Data/CoreCombatStyleData.h"
#include "Gameplay/Data/CoreAttackProfile.h"
#include "Gameplay/Abilities/Combat/CoreGA_AttackBase.h"
#include "Gameplay/Abilities/CoreGA_Base.h"

void UCoreASCBase::AbilityInputTagPressed(FGameplayTag InputTag)
{
	if (!InputTag.IsValid())
	{
		return;
	}

	FScopedAbilityListLock ActiveScopeLock(*this);
	for (FGameplayAbilitySpec& Spec : ActivatableAbilities.Items)
	{
		if (Spec.Ability && Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			Spec.InputPressed = true;
			if (Spec.IsActive())
			{
				AbilitySpecInputPressed(Spec);
			}
			else
			{
				TryActivateAbility(Spec.Handle);
			}
		}
	}
}

void UCoreASCBase::AbilityInputTagReleased(FGameplayTag InputTag)
{
	if (!InputTag.IsValid()) return;

	FScopedAbilityListLock ActiveScopeLock(*this);
	for (FGameplayAbilitySpec& Spec : ActivatableAbilities.Items)
	{
		if (Spec.Ability && Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag))
		{
			Spec.InputPressed = false;
			if (Spec.IsActive())
			{
				AbilitySpecInputReleased(Spec);
			}
		}
	}
}

void UCoreASCBase::ListenForAttributeChange(FGameplayAttribute Attribute, const FCoreOnAttributeChanged& OnChanged)
{
	GetGameplayAttributeValueChangeDelegate(Attribute).AddLambda([OnChanged](const FOnAttributeChangeData& Data) mutable
	{
		FCoreAttributeChangeData ChangeData;
		ChangeData.Attribute = Data.Attribute;
		ChangeData.NewValue = Data.NewValue;
		ChangeData.OldValue = Data.OldValue;
		OnChanged.Broadcast(ChangeData);
	});
}

void UCoreASCBase::ListenForTagChange(FGameplayTag Tag, const FCoreOnTagChanged& OnChanged)
{
	TSharedPtr<int32> PreviousCount = MakeShared<int32>(GetTagCount(Tag));
	RegisterGameplayTagEvent(Tag, EGameplayTagEventType::AnyCountChange).AddLambda([OnChanged, PreviousCount](const FGameplayTag InTag, int32 NewCount) mutable
	{
		const int32 OldCount = *PreviousCount;
		*PreviousCount = NewCount;

		FCoreTagChangeData ChangeData;
		ChangeData.Tag = InTag;
		ChangeData.NewCount = NewCount;
		ChangeData.OldCount = OldCount;
		if (OldCount == 0) ChangeData.ChangeEvent = ECoreTagChangeEvent::Added;
		else if (NewCount == 0) ChangeData.ChangeEvent = ECoreTagChangeEvent::Removed;
		else if (NewCount > OldCount) ChangeData.ChangeEvent = ECoreTagChangeEvent::StackAdded;
		else ChangeData.ChangeEvent = ECoreTagChangeEvent::StackRemoved;
		if (OnChanged.IsBound())
		{
			OnChanged.Execute(ChangeData);
		}
	});
}

void UCoreASCBase::NotifyGASDataInitialized()
{
	OnGASDataInitialized.Broadcast();
}

FDelegateHandle UCoreASCBase::ListenForAbilityEndedByHandle(FGameplayAbilitySpecHandle SpecHandle, TFunction<void(const FAbilityEndedData&)> Callback)
{
	if (!MasterAbilityEndedHandle.IsValid())
	{
		MasterAbilityEndedHandle = OnAbilityEnded.AddUObject(this, &UCoreASCBase::OnAnyAbilityEnded);
	}

	FCoreAbilityEndListener Listener;
	Listener.WatchedHandle = SpecHandle;
	Listener.Callback = MoveTemp(Callback);
	Listener.DelegateHandle = FDelegateHandle(FDelegateHandle::GenerateNewHandle);

	FDelegateHandle Result = Listener.DelegateHandle;
	ActiveEndListeners.Add(MoveTemp(Listener));
	return Result;
}

bool UCoreASCBase::ActivateAbilityByClassAndReturnHandle(TSubclassOf<UGameplayAbility> AbilityClass, FGameplayAbilitySpecHandle& OutHandle)
{
	FGameplayAbilitySpec* Spec = FindAbilitySpecFromClass(AbilityClass);
	if (!Spec)
	{
		return false;
	}

	OutHandle = Spec->Handle;
	return TryActivateAbility(Spec->Handle);
}

bool UCoreASCBase::ActivateAbilityByClassAndReturnHandle(TSubclassOf<UGameplayAbility> AbilityClass, FGameplayAbilitySpecHandle& OutHandle, const FGameplayEventData& EventData)
{
	FGameplayAbilitySpec* Spec = FindAbilitySpecFromClass(AbilityClass);
	if (!Spec)
	{
		return false;
	}

	OutHandle = Spec->Handle;
	return InternalTryActivateAbility(Spec->Handle, FPredictionKey(), nullptr, nullptr, &EventData);
}

void UCoreASCBase::StopListeningForAbilityEnded(FDelegateHandle Handle)
{
	for (int32 i = ActiveEndListeners.Num() - 1; i >= 0; --i)
	{
		if (ActiveEndListeners[i].DelegateHandle == Handle)
		{
			ActiveEndListeners.RemoveAt(i);
			break;
		}
	}

	if (ActiveEndListeners.IsEmpty())
	{
		OnAbilityEnded.Remove(MasterAbilityEndedHandle);
		MasterAbilityEndedHandle.Reset();
	}
}

void UCoreASCBase::OnAnyAbilityEnded(const FAbilityEndedData& Data)
{
	TArray<TFunction<void(const FAbilityEndedData&)>> PendingCallbacks;

	for (int32 i = ActiveEndListeners.Num() - 1; i >= 0; --i)
	{
		if (ActiveEndListeners[i].WatchedHandle == Data.AbilitySpecHandle)
		{
			PendingCallbacks.Add(MoveTemp(ActiveEndListeners[i].Callback));
			ActiveEndListeners.RemoveAt(i);
		}
	}

	if (ActiveEndListeners.IsEmpty())
	{
		OnAbilityEnded.Remove(MasterAbilityEndedHandle);
		MasterAbilityEndedHandle.Reset();
	}

	for (auto& Cb : PendingCallbacks)
	{
		Cb(Data);
	}
}

void UCoreASCBase::GrantMoveset(UCoreCombatStyleData* Style, UDataTable* ProfileOverride)
{
	ClearMoveset();

	MovesetStyle = Style;
	AttackProfileOverride = ProfileOverride;
	if (!Style)
	{
		return;
	}

	for (const FCoreMovesetEntry& Entry : Style->Moveset.Entries)
	{
		if (!Entry.AbilityClass || !Entry.SlotTag.IsValid() || MovesetHandles.Contains(Entry.SlotTag))
		{
			continue;
		}

		FGameplayAbilitySpec Spec(Entry.AbilityClass, 1, INDEX_NONE, Style);
		Spec.GetDynamicSpecSourceTags().AddTag(Entry.SlotTag);
		if (Entry.InputTag.IsValid())
		{
			Spec.GetDynamicSpecSourceTags().AddTag(Entry.InputTag);
		}
		MovesetHandles.Add(Entry.SlotTag, GiveAbility(Spec));
	}

	// Style abilities (hit reaction, dash...): input comes from the ability's own AbilityInputTag, as in ApplyGASData.
	for (const TSubclassOf<UCoreGA_Base>& AbilityClass : Style->DefaultAbilities)
	{
		if (!AbilityClass)
		{
			continue;
		}
		FGameplayAbilitySpec Spec(AbilityClass, 1, INDEX_NONE, Style);
		const UCoreGA_Base* CDO = AbilityClass->GetDefaultObject<UCoreGA_Base>();
		if (CDO && CDO->AbilityInputTag.IsValid())
		{
			Spec.GetDynamicSpecSourceTags().AddTag(CDO->AbilityInputTag);
		}
		StyleAbilityHandles.Add(GiveAbility(Spec));
	}
}

void UCoreASCBase::ClearMoveset()
{
	for (const TPair<FGameplayTag, FGameplayAbilitySpecHandle>& Pair : MovesetHandles)
	{
		ClearAbility(Pair.Value);
	}
	MovesetHandles.Reset();
	for (const FGameplayAbilitySpecHandle& Handle : StyleAbilityHandles)
	{
		ClearAbility(Handle);
	}
	StyleAbilityHandles.Reset();
	MovesetStyle = nullptr;
	AttackProfileOverride = nullptr;
}

const FCoreAttackProfileRow* UCoreASCBase::FindAttackProfile(const FGameplayTag& AttackTag) const
{
	return CoreAttackProfile::Find(AttackProfileOverride, MovesetStyle ? MovesetStyle->Moveset.AttackProfileTable.Get() : nullptr, AttackTag);
}

const FCoreMovesetEntry* UCoreASCBase::FindMovesetEntry(const FGameplayTag& SlotTag) const
{
	return MovesetStyle ? MovesetStyle->Moveset.FindEntry(SlotTag) : nullptr;
}

FGameplayAbilitySpecHandle UCoreASCBase::FindMovesetSpecHandle(const FGameplayTag& SlotTag) const
{
	const FGameplayAbilitySpecHandle* Handle = MovesetHandles.Find(SlotTag);
	return Handle ? *Handle : FGameplayAbilitySpecHandle();
}

bool UCoreASCBase::TryActivateMovesetSlot(FGameplayTag SlotTag)
{
	FGameplayAbilitySpec* Spec = FindAbilitySpecFromHandle(FindMovesetSpecHandle(SlotTag));
	if (!Spec)
	{
		return false;
	}

	if (Spec->IsActive())
	{
		AbilitySpecInputPressed(*Spec);
		return true;
	}
	return TryActivateAbility(Spec->Handle);
}
