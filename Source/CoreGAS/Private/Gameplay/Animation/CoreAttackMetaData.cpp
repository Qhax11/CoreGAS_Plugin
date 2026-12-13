// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Animation/CoreAttackMetaData.h"
#include "Animation/AnimationAsset.h"

FGameplayTag UCoreAttackMetaData::GetAttackTag(const UAnimationAsset* Asset)
{
	if (!Asset)
	{
		return FGameplayTag();
	}

	if (const UCoreAttackMetaData* MetaData = Asset->FindMetaDataByClass<UCoreAttackMetaData>())
	{
		return MetaData->AttackTag;
	}

	return FGameplayTag();
}
