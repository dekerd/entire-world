#include "EW/World/EWResourceSite.h"

#include "EW/Encounter/EWEncounterData.h"
#include "EW/World/EWResourceSiteData.h"
#include "EW/Encounter/EWBattleTransitionSubsystem.h"
#include "EW/Run/EWRunStateSubsystem.h"

AEWResourceSite::AEWResourceSite()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AEWResourceSite::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyResourceSiteData();
}

void AEWResourceSite::BeginPlay()
{
	Super::BeginPlay();
	ApplyResourceSiteData();
}

void AEWResourceSite::ApplyResourceSiteData()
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
bool AEWResourceSite::Interact()
{
	if (GuardEncounterData && !bGuardCleared)
	{
		return StartGuardEncounter();
	}

	return CollectResource();
}

bool AEWResourceSite::CollectResource()
{
	if (!CanCollect())
	{
		return false;
	}

	if (UEWRunStateSubsystem* RunState = GetRunStateSubsystem())
	{
		bCollected = true;
		RunState->AddResource(ResourceType, YieldAmount);
		return true;
	}

	return false;
}

bool AEWResourceSite::StartGuardEncounter()
{
	if (!GuardEncounterData)
	{
		return false;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	UEWBattleTransitionSubsystem* BattleTransition = GameInstance
		? GameInstance->GetSubsystem<UEWBattleTransitionSubsystem>()
		: nullptr;

	return BattleTransition ? BattleTransition->StartBattleFromActor(this, GuardEncounterData) : false;
}

void AEWResourceSite::MarkGuardCleared(bool bCollectRewardImmediately)
{
	bGuardCleared = true;
	if (bCollectRewardImmediately)
	{
		CollectResource();
	}
}

bool AEWResourceSite::CanCollect() const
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

UEWRunStateSubsystem* AEWResourceSite::GetRunStateSubsystem() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UEWRunStateSubsystem>() : nullptr;
}
