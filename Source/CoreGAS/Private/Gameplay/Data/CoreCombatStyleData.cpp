// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Data/CoreCombatStyleData.h"
#include "Gameplay/Data/CoreAttackProfile.h"
#include "Gameplay/Animation/CoreAttackMetaData.h"
#include "Animation/AnimMontage.h"
#include "Engine/DataTable.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#define LOCTEXT_NAMESPACE "CoreCombatStyleData"

const FCoreMovesetEntry* FCoreMoveset::FindEntry(const FGameplayTag& SlotTag) const
{
	if (!SlotTag.IsValid())
	{
		return nullptr;
	}
	return Entries.FindByPredicate([&SlotTag](const FCoreMovesetEntry& Entry) { return Entry.SlotTag == SlotTag; });
}

#if WITH_EDITOR
EDataValidationResult UCoreCombatStyleData::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (Moveset.Entries.Num() > 0 && !Moveset.AttackProfileTable)
	{
		Context.AddError(LOCTEXT("NoProfileTable", "Moveset has entries but no AttackProfileTable."));
		Result = EDataValidationResult::Invalid;
	}

	TSet<FGameplayTag> Slots;
	for (int32 Index = 0; Index < Moveset.Entries.Num(); ++Index)
	{
		const FCoreMovesetEntry& Entry = Moveset.Entries[Index];
		const FText EntryName = FText::FromString(Entry.SlotTag.IsValid() ? Entry.SlotTag.ToString() : FString::Printf(TEXT("Entry %d"), Index));

		if (!Entry.SlotTag.IsValid() || Slots.Contains(Entry.SlotTag))
		{
			Context.AddError(FText::Format(LOCTEXT("BadSlot", "{0}: SlotTag is empty or used twice."), EntryName));
			Result = EDataValidationResult::Invalid;
		}
		Slots.Add(Entry.SlotTag);

		if (!Entry.AbilityClass)
		{
			Context.AddError(FText::Format(LOCTEXT("NoAbility", "{0}: AbilityClass is not set."), EntryName));
			Result = EDataValidationResult::Invalid;
		}
		if (!Entry.IsCombo() && !Entry.Montage)
		{
			Context.AddError(FText::Format(LOCTEXT("NoMontage", "{0}: Montage is not set."), EntryName));
			Result = EDataValidationResult::Invalid;
		}
		if (Entry.IsCombo() && (Entry.ComboMontages.Num() < 2 || Entry.ComboMontages.Contains(nullptr)))
		{
			Context.AddError(FText::Format(LOCTEXT("BadCombo", "{0}: a combo needs at least two ComboMontages and no empty element (use Single for one montage)."), EntryName));
			Result = EDataValidationResult::Invalid;
		}

		for (int32 Step = 0; Step < Entry.GetNumSteps(); ++Step)
		{
			const UAnimMontage* Montage = Entry.GetStepMontage(Step);
			if (!Montage)
			{
				continue;
			}
			const FGameplayTag AttackTag = UCoreAttackMetaData::GetAttackTag(Montage);
			if (!AttackTag.IsValid())
			{
				Context.AddWarning(FText::Format(LOCTEXT("NoAttackTag", "{0}: montage {1} has no CoreAttackMetaData attack tag (its hits will use no profile)."),
					EntryName, FText::FromString(Montage->GetName())));
			}
			else if (Moveset.AttackProfileTable && !CoreAttackProfile::Find(Moveset.AttackProfileTable, AttackTag))
			{
				Context.AddWarning(FText::Format(LOCTEXT("NoRow", "{0}: attack tag {1} of montage {2} has no row in {3}."),
					EntryName, FText::FromString(AttackTag.ToString()), FText::FromString(Montage->GetName()),
					FText::FromString(Moveset.AttackProfileTable->GetName())));
			}
		}
	}

	return Result;
}
#endif

#undef LOCTEXT_NAMESPACE
