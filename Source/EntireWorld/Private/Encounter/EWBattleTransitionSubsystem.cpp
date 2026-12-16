#include "EW/Encounter/EWBattleTransitionSubsystem.h"

#include "EW/Encounter/EWEncounterData.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Run/EWRunStateSubsystem.h"

bool UEWBattleTransitionSubsystem::StartBattleFromActor(AActor* SourceActor, UEWEncounterData* EncounterData)
{
	if (!SourceActor)
	{
		return false;
	}

	return StartBattle(EncounterData, ResolveCurrentMapName(), SourceActor->GetActorTransform());
}

// EW: DP-TRAVEL
bool UEWBattleTransitionSubsystem::StartBattle(UEWEncounterData* EncounterData, FName ReturnMapName, const FTransform& ReturnTransform)
{
	if (!EncounterData || EncounterData->BattleMapName.IsNone())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	if (UEWRunStateSubsystem* RunState = GetGameInstance()->GetSubsystem<UEWRunStateSubsystem>())
	{
		RunState->SaveWorldMapReturnState(ReturnMapName, ReturnTransform);
	}

	PendingEncounterData = EncounterData;
	UGameplayStatics::OpenLevel(World, EncounterData->BattleMapName);
	return true;
}

bool UEWBattleTransitionSubsystem::ReturnToWorldMap()
{
	UWorld* World = GetWorld();
	const UGameInstance* GameInstance = GetGameInstance();
	UEWRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UEWRunStateSubsystem>() : nullptr;
	if (!World || !RunState || !RunState->HasWorldMapReturnState() || RunState->GetWorldMapName().IsNone())
	{
		return false;
	}

	UGameplayStatics::OpenLevel(World, RunState->GetWorldMapName());
	return true;
}

void UEWBattleTransitionSubsystem::ClearPendingEncounter()
{
	PendingEncounterData = nullptr;
}

FName UEWBattleTransitionSubsystem::ResolveCurrentMapName() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return NAME_None;
	}

	FString MapName = World->GetMapName();
	MapName.RemoveFromStart(World->StreamingLevelsPrefix);
	return FName(*MapName);
}
