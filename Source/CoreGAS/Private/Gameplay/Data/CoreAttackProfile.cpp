// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Data/CoreAttackProfile.h"
#include "Gameplay/Effects/CoreGameplayEffect_Damage.h"

FCoreAttackProfileRow::FCoreAttackProfileRow()
{
	DamageEffect = UCoreGameplayEffect_Damage::StaticClass();
}

namespace CoreAttackProfile
{
	namespace
	{
		struct FTableCache
		{
			TMap<FGameplayTag, FName> RowByTag;
			int32 RowCount = -1;
		};

		TMap<TWeakObjectPtr<const UDataTable>, FTableCache> GCache;

		const FTableCache& GetCache(const UDataTable* Table, bool bForceRebuild)
		{
			FTableCache& Cache = GCache.FindOrAdd(Table);
			const int32 RowCount = Table->GetRowMap().Num();
			if (bForceRebuild || Cache.RowCount != RowCount)
			{
				Cache.RowByTag.Reset();
				Cache.RowCount = RowCount;
				for (const TPair<FName, uint8*>& Pair : Table->GetRowMap())
				{
					const FCoreAttackProfileRow* Row = reinterpret_cast<const FCoreAttackProfileRow*>(Pair.Value);
					if (Row && Row->AttackTag.IsValid())
					{
						Cache.RowByTag.Add(Row->AttackTag, Pair.Key);
					}
				}
			}
			return Cache;
		}
	}

	const FCoreAttackProfileRow* Find(const UDataTable* Table, const FGameplayTag& AttackTag)
	{
		if (!Table || !AttackTag.IsValid() || !Table->GetRowStruct()
			|| !Table->GetRowStruct()->IsChildOf(FCoreAttackProfileRow::StaticStruct()))
		{
			return nullptr;
		}

		// Two passes: a cached row name can go stale when a row's tag is edited without changing the row count.
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			const FTableCache& Cache = GetCache(Table, Pass == 1);
			const FName* RowName = Cache.RowByTag.Find(AttackTag);
			const FCoreAttackProfileRow* Row = RowName
				? Table->FindRow<FCoreAttackProfileRow>(*RowName, TEXT("CoreAttackProfile::Find"), false)
				: nullptr;

			if (Row && Row->AttackTag == AttackTag)
			{
				return Row;
			}
		}
		return nullptr;
	}

	const FCoreAttackProfileRow* Find(const UDataTable* OverrideTable, const UDataTable* Table, const FGameplayTag& AttackTag)
	{
		if (const FCoreAttackProfileRow* Row = Find(OverrideTable, AttackTag))
		{
			return Row;
		}
		return Find(Table, AttackTag);
	}
}
