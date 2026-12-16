#include "EW/Encounter/BVBattleTransitionSubsystem.h"

#include "EW/Encounter/BVEncounterData.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Run/BVRunStateSubsystem.h"

bool UBVBattleTransitionSubsystem::StartBattleFromActor(AActor* SourceActor, UBVEncounterData* EncounterData)
{
	if (!SourceActor)
	{
		return false;
	}

	return StartBattle(EncounterData, ResolveCurrentMapName(), SourceActor->GetActorTransform());
}

// EW: DP-TRAVEL
bool UBVBattleTransitionSubsystem::StartBattle(UBVEncounterData* EncounterData, FName ReturnMapName, const FTransform& ReturnTransform)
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

	if (UBVRunStateSubsystem* RunState = GetGameInstance()->GetSubsystem<UBVRunStateSubsystem>())
	{
		RunState->SaveWorldMapReturnState(ReturnMapName, ReturnTransform);
	}

	PendingEncounterData = EncounterData;
	UGameplayStatics::OpenLevel(World, EncounterData->BattleMapName);
	return true;
}

bool UBVBattleTransitionSubsystem::ReturnToWorldMap()
{
	UWorld* World = GetWorld();
	const UGameInstance* GameInstance = GetGameInstance();
	UBVRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UBVRunStateSubsystem>() : nullptr;
	if (!World || !RunState || !RunState->HasWorldMapReturnState() || RunState->GetWorldMapName().IsNone())
	{
		return false;
	}

	UGameplayStatics::OpenLevel(World, RunState->GetWorldMapName());
	return true;
}

void UBVBattleTransitionSubsystem::ClearPendingEncounter()
{
	PendingEncounterData = nullptr;
}

FName UBVBattleTransitionSubsystem::ResolveCurrentMapName() const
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
