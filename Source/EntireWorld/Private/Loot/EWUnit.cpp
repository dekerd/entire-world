#include "EW/Loot/EWUnit.h"

#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/Economy/EWPlayerState.h"
#include "EW/Forces/EWUnitData.h"
#include "EW/Hero/EWItemActor.h"
#include "EW/Hero/EWItemData.h"
#include "Kismet/GameplayStatics.h"

AEWUnit::AEWUnit()
{
}

// EW: DP-LOOT
void AEWUnit::HandleDeathRewards()
{
	SpawnItemDrops();

	if (!UnitData)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	const IGenericTeamAgentInterface* Team = Cast<IGenericTeamAgentInterface>(PC);
	if (!Team || Team->GetTeamAttitudeTowards(*this) != ETeamAttitude::Hostile)
	{
		return;
	}

	AEWPlayerState* PS = PC->GetPlayerState<AEWPlayerState>();
	if (!PS)
	{
		return;
	}

	const FVector PopupLocation = GetActorLocation() + FVector(0.f, 0.f, 100.f);
	if (IEWWorldEvents* Events = Cast<IEWWorldEvents>(PC)) Events->ShowGoldReward(UnitData->GoldReward, PopupLocation);
	PS->AddRewards(UnitData->GoldReward, UnitData->ExpReward);
}

FVector AEWUnit::ResolveItemDropOrigin() const
{
	const FVector ActorLocation = GetActorLocation();
	const UWorld* World = GetWorld();
	if (!World)
	{
		return ActorLocation;
	}

	const FVector TraceStart = ActorLocation + FVector(0.f, 0.f, 300.f);
	const FVector TraceEnd = ActorLocation - FVector(0.f, 0.f, 2000.f);

	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EWItemDropGroundTrace), false, this);
	if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		return Hit.ImpactPoint;
	}

	return ActorLocation;
}

void AEWUnit::SpawnItemDrops()
{
	if (!UnitData || UnitData->ItemDrops.Num() == 0)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	const FVector DropOrigin = ResolveItemDropOrigin();

	for (const FEWItemDropEntry& DropEntry : UnitData->ItemDrops)
	{
		if (DropEntry.DropChance <= 0.f || (!DropEntry.ItemData && !DropEntry.ItemActorClass))
		{
			continue;
		}

		if (DropEntry.DropChance < 1.f && FMath::FRand() > DropEntry.DropChance)
		{
			continue;
		}

		TSubclassOf<AEWItemActor> DropActorClass = DropEntry.ItemActorClass;
		if (!DropActorClass && DropEntry.ItemData)
		{
			DropActorClass = DropEntry.ItemData->PickupActorClass;
		}
		if (!DropActorClass)
		{
			DropActorClass = AEWItemActor::StaticClass();
		}

		const FTransform SpawnTransform(FRotator::ZeroRotator, DropOrigin + FVector(0.f, 0.f, 25.f));
		AEWItemActor* DroppedItem = World->SpawnActorDeferred<AEWItemActor>(
			DropActorClass,
			SpawnTransform,
			this,
			this,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		if (DroppedItem)
		{
			if (DropEntry.ItemData)
			{
				DroppedItem->SetItemData(DropEntry.ItemData);
			}
			UGameplayStatics::FinishSpawningActor(DroppedItem, SpawnTransform);
			DroppedItem->PlayDropPop(DropOrigin);
		}
	}
}
