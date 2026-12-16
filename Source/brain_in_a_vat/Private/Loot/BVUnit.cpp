#include "EW/Loot/BVUnit.h"

#include "EW/Contracts/BVPlayerPorts.h"
#include "EW/Economy/BVPlayerState.h"
#include "EW/Forces/BVUnitData.h"
#include "EW/Hero/BVItemActor.h"
#include "EW/Hero/BVItemData.h"
#include "Kismet/GameplayStatics.h"

ABVUnit::ABVUnit()
{
}

// EW: DP-LOOT
void ABVUnit::HandleDeathRewards()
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

	ABVPlayerState* PS = PC->GetPlayerState<ABVPlayerState>();
	if (!PS)
	{
		return;
	}

	const FVector PopupLocation = GetActorLocation() + FVector(0.f, 0.f, 100.f);
	if (IBVWorldEvents* Events = Cast<IBVWorldEvents>(PC)) Events->ShowGoldReward(UnitData->GoldReward, PopupLocation);
	PS->AddRewards(UnitData->GoldReward, UnitData->ExpReward);
}

FVector ABVUnit::ResolveItemDropOrigin() const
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
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(BVItemDropGroundTrace), false, this);
	if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QueryParams))
	{
		return Hit.ImpactPoint;
	}

	return ActorLocation;
}

void ABVUnit::SpawnItemDrops()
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

	for (const FBVItemDropEntry& DropEntry : UnitData->ItemDrops)
	{
		if (DropEntry.DropChance <= 0.f || (!DropEntry.ItemData && !DropEntry.ItemActorClass))
		{
			continue;
		}

		if (DropEntry.DropChance < 1.f && FMath::FRand() > DropEntry.DropChance)
		{
			continue;
		}

		TSubclassOf<ABVItemActor> DropActorClass = DropEntry.ItemActorClass;
		if (!DropActorClass && DropEntry.ItemData)
		{
			DropActorClass = DropEntry.ItemData->PickupActorClass;
		}
		if (!DropActorClass)
		{
			DropActorClass = ABVItemActor::StaticClass();
		}

		const FTransform SpawnTransform(FRotator::ZeroRotator, DropOrigin + FVector(0.f, 0.f, 25.f));
		ABVItemActor* DroppedItem = World->SpawnActorDeferred<ABVItemActor>(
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
