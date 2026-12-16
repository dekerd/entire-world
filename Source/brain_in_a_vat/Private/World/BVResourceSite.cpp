#include "EW/World/BVResourceSite.h"

#include "EW/Encounter/BVEncounterData.h"
#include "EW/World/BVResourceSiteData.h"
#include "EW/Encounter/BVBattleTransitionSubsystem.h"
#include "EW/Run/BVRunStateSubsystem.h"

ABVResourceSite::ABVResourceSite()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ABVResourceSite::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyResourceSiteData();
}

void ABVResourceSite::BeginPlay()
{
	Super::BeginPlay();
	ApplyResourceSiteData();
}

void ABVResourceSite::ApplyResourceSiteData()
{
	if (!ResourceSiteData)
	{
		return;
	}

	SiteId = ResourceSiteData->SiteId;
	ResourceType = ResourceSiteData->ResourceType;
	YieldAmount = FMath::Max(0, ResourceSiteData->YieldAmount);
	bOneShot = ResourceSiteData->bOneShot;
	GuardEncounterData = ResourceSiteData->GuardEncounterData;
	bCollected = ResourceSiteData->bInitiallyCollected;
	bGuardCleared = ResourceSiteData->bInitiallyGuardCleared;
}

// EW: DP-HARVEST
bool ABVResourceSite::Interact()
{
	if (GuardEncounterData && !bGuardCleared)
	{
		return StartGuardEncounter();
	}

	return CollectResource();
}

bool ABVResourceSite::CollectResource()
{
	if (!CanCollect())
	{
		return false;
	}

	if (UBVRunStateSubsystem* RunState = GetRunStateSubsystem())
	{
		bCollected = true;
		RunState->AddResource(ResourceType, YieldAmount);
		return true;
	}

	return false;
}

bool ABVResourceSite::StartGuardEncounter()
{
	if (!GuardEncounterData)
	{
		return false;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	UBVBattleTransitionSubsystem* BattleTransition = GameInstance
		? GameInstance->GetSubsystem<UBVBattleTransitionSubsystem>()
		: nullptr;

	return BattleTransition ? BattleTransition->StartBattleFromActor(this, GuardEncounterData) : false;
}

void ABVResourceSite::MarkGuardCleared(bool bCollectRewardImmediately)
{
	bGuardCleared = true;
	if (bCollectRewardImmediately)
	{
		CollectResource();
	}
}

bool ABVResourceSite::CanCollect() const
{
	if (bOneShot && bCollected)
	{
		return false;
	}

	if (GuardEncounterData && !bGuardCleared)
	{
		return false;
	}

	return YieldAmount > 0;
}

UBVRunStateSubsystem* ABVResourceSite::GetRunStateSubsystem() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UBVRunStateSubsystem>() : nullptr;
}
