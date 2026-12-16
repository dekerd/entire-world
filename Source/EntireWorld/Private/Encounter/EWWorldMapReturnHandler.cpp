#include "EW/Encounter/EWWorldMapReturnHandler.h"

#include "Kismet/GameplayStatics.h"
#include "EW/Run/EWRunStateSubsystem.h"

AEWWorldMapReturnHandler::AEWWorldMapReturnHandler()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AEWWorldMapReturnHandler::BeginPlay()
{
	Super::BeginPlay();

	if (bRestoreOnBeginPlay)
	{
		RestorePlayerToSavedReturnTransform();
	}
}

bool AEWWorldMapReturnHandler::RestorePlayerToSavedReturnTransform()
{
	const UGameInstance* GameInstance = GetGameInstance();
	UEWRunStateSubsystem* RunState = GameInstance ? GameInstance->GetSubsystem<UEWRunStateSubsystem>() : nullptr;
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
