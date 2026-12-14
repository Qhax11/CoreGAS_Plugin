// Fill out your copyright notice in the Description page of Project Settings.

#include "Gameplay/Libraries/CoreCombatLibrary.h"
#include "Gameplay/Components/CoreASCBase.h"
#include "Gameplay/Tags/CoreCharacterTags.h"
#include "Gameplay/Tags/CoreCombatTags.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "Abilities/GameplayAbilityTypes.h"

void UCoreCombatLibrary::DispatchHit(const FCoreHitData& InHitData)
{
	if (!InHitData.TargetActor || !InHitData.TargetASC)
	{
		return;
	}

	// A dead target no longer reacts (late traces, hits during the death montage).
	if (InHitData.TargetASC->HasMatchingGameplayTag(CoreGAS::Character::TAG_Status_Dead))
	{
		return;
	}

	FCoreHitData HitData = InHitData;
	if (HitData.Reaction.KnockbackDirection.IsNearlyZero())
	{
		HitData.Reaction.KnockbackDirection = GetKnockbackDirection(HitData.SourceActor, HitData.TargetActor);
	}
	if (!HitData.Reaction.HitDirection.IsValid())
	{
		// The hit comes from the side opposite to the push
		HitData.Reaction.HitDirection = GetHitDirectionTag(HitData.TargetActor, -HitData.Reaction.KnockbackDirection);
	}

	if (UCoreASCBase* TargetCoreASC = Cast<UCoreASCBase>(HitData.TargetASC))
	{
		TargetCoreASC->OnHitReceived.Broadcast(HitData);
	}
	if (UCoreASCBase* SourceCoreASC = Cast<UCoreASCBase>(HitData.SourceASC))
	{
		SourceCoreASC->OnHitDealt.Broadcast(HitData);
	}

	if (HitData.bBlocked || HitData.bParried)
	{
		return;
	}

	FCoreHitReactionTargetData* Payload = new FCoreHitReactionTargetData();
	Payload->Reaction = HitData.Reaction;

	FGameplayEventData EventData;
	EventData.Instigator = HitData.SourceActor;
	EventData.Target = HitData.TargetActor;
	EventData.EventMagnitude = HitData.DamageDealt;
	EventData.TargetData.Add(Payload);
	if (HitData.AttackTag.IsValid())
	{
		EventData.InstigatorTags.AddTag(HitData.AttackTag);
	}
	if (HitData.Reaction.ReactionTag.IsValid())
	{
		EventData.TargetTags.AddTag(HitData.Reaction.ReactionTag);
	}
	if (HitData.Reaction.HitDirection.IsValid())
	{
		EventData.TargetTags.AddTag(HitData.Reaction.HitDirection);
	}

	const FGameplayTag EventTag = HitData.bLethal ? CoreGAS::Combat::TAG_Event_Death : CoreGAS::Combat::TAG_Event_HitReaction;
	EventData.EventTag = EventTag;
	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(HitData.TargetActor, EventTag, EventData);
}

bool UCoreCombatLibrary::GetHitReactionFromEvent(const FGameplayEventData& EventData, FCoreHitReaction& OutReaction)
{
	for (int32 Index = 0; Index < EventData.TargetData.Num(); ++Index)
	{
		const FGameplayAbilityTargetData* Data = EventData.TargetData.Get(Index);
		if (Data && Data->GetScriptStruct() && Data->GetScriptStruct()->IsChildOf(FCoreHitReactionTargetData::StaticStruct()))
		{
			OutReaction = static_cast<const FCoreHitReactionTargetData*>(Data)->Reaction;
			return true;
		}
	}
	return false;
}

FVector UCoreCombatLibrary::GetKnockbackDirection(const AActor* Source, const AActor* Target)
{
	if (!Source || !Target)
	{
		return FVector::ZeroVector;
	}
	return (Target->GetActorLocation() - Source->GetActorLocation()).GetSafeNormal2D();
}

FVector UCoreCombatLibrary::GetSwingDirectionVector(const AActor* Attacker, const AActor* Victim, FGameplayTag SwingDirectionTag)
{
	using namespace CoreGAS::Combat;

	if (!Attacker || !SwingDirectionTag.IsValid())
	{
		return FVector::ZeroVector;
	}

	FVector Forward = Victim ? (Victim->GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
	if (Forward.IsNearlyZero())
	{
		Forward = Attacker->GetActorForwardVector().GetSafeNormal2D();
	}
	const FVector Up = FVector::UpVector;
	const FVector Right = FVector::CrossProduct(Up, Forward); // UE: Up x Forward = Right

	FVector Direction = FVector::ZeroVector;
	if      (SwingDirectionTag == TAG_SwingDirection_Horizontal_RightToLeft)   { Direction = -Right; }
	else if (SwingDirectionTag == TAG_SwingDirection_Horizontal_LeftToRight)   { Direction = Right; }
	else if (SwingDirectionTag == TAG_SwingDirection_Vertical_Downward)        { Direction = -Up; }
	else if (SwingDirectionTag == TAG_SwingDirection_Vertical_Upward)          { Direction = Up; }
	else if (SwingDirectionTag == TAG_SwingDirection_Diagonal_DownRightToLeft) { Direction = -Up - Right; }
	else if (SwingDirectionTag == TAG_SwingDirection_Diagonal_DownLeftToRight) { Direction = -Up + Right; }
	else if (SwingDirectionTag == TAG_SwingDirection_Diagonal_UpRightToLeft)   { Direction = Up - Right; }
	else if (SwingDirectionTag == TAG_SwingDirection_Diagonal_UpLeftToRight)   { Direction = Up + Right; }
	else if (SwingDirectionTag == TAG_SwingDirection_Thrust)                   { Direction = Forward; }

	return Direction.GetSafeNormal();
}

FVector UCoreCombatLibrary::ResolveSwingDirection(const AActor* Attacker, const AActor* Victim, FGameplayTag SwingDirectionTag,
	FVector TraceSweep, float MaxDeviationDegrees, bool& bUsedTraceSweep)
{
	bUsedTraceSweep = false;

	const FVector Authored = GetSwingDirectionVector(Attacker, Victim, SwingDirectionTag);
	const FVector Traced = TraceSweep.GetSafeNormal();

	if (Traced.IsNearlyZero())
	{
		return Authored;
	}
	if (Authored.IsNearlyZero())
	{
		bUsedTraceSweep = true;
		return Traced;
	}

	const float CosTolerance = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(MaxDeviationDegrees, 0.f, 180.f)));
	if (FVector::DotProduct(Traced, Authored) >= CosTolerance)
	{
		bUsedTraceSweep = true;
		return Traced;
	}
	return Authored;
}

FGameplayTag UCoreCombatLibrary::GetHitDirectionTag(const AActor* Victim, FVector FromDirection)
{
	using namespace CoreGAS::Combat;

	const FVector From = FromDirection.GetSafeNormal2D();
	if (!Victim || From.IsNearlyZero())
	{
		return TAG_HitDirection_Front;
	}

	const float Forward = FVector::DotProduct(From, Victim->GetActorForwardVector().GetSafeNormal2D());
	const float Right = FVector::DotProduct(From, Victim->GetActorRightVector().GetSafeNormal2D());
	if (FMath::Abs(Forward) >= FMath::Abs(Right))
	{
		return Forward >= 0.f ? TAG_HitDirection_Front : TAG_HitDirection_Back;
	}
	return Right >= 0.f ? TAG_HitDirection_Right : TAG_HitDirection_Left;
}
