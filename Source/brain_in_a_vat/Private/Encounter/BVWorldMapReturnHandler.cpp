#include "EW/Encounter/BVWorldMapReturnHandler.h"

#include "Kismet/GameplayStatics.h"
#include "EW/Run/BVRunStateSubsystem.h"

ABVWorldMapReturnHandler::ABVWorldMapReturnHandler()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ABVWorldMapReturnHandler::BeginPlay()
{
	Super::BeginPlay();

	if (bRestoreOnBeginPlay)
	{
		RestorePlayerToSavedReturnTransform();
	}
}

bool ABVWorldMapReturnHandler::RestorePlayerToSavedReturnTransform()
{
	const UGameInstance* GameInstance = GetGameInstance();
	UBVRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UBVRunStateSubsystem>() : nullptr;
	if (!RunState || !RunState->HasWorldMapReturnState())
	{
		return false;
	}

	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!PlayerPawn)
	{
		return false;
	}

	PlayerPawn->SetActorTransform(RunState->GetWorldMapReturnTransform(), false, nullptr, ETeleportType::TeleportPhysics);

	if (bClearReturnStateAfterRestore)
	{
		RunState->ClearWorldMapReturnState();
	}

	return true;
}
