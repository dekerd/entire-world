#include "EW/Economy/BVPlayerState.h"
#include "EW/Run/BVRunStateSubsystem.h"
#include "Engine/GameInstance.h"

ABVPlayerState::ABVPlayerState() = default;

UBVRunStateSubsystem* ABVPlayerState::Run() const
{
	const UGameInstance* Instance = GetGameInstance();
	return Instance ? Instance->GetSubsystem<UBVRunStateSubsystem>() : nullptr;
}

void ABVPlayerState::BeginPlay()
{
	Super::BeginPlay();
	Experience = InitialExperience;
	if (UBVRunStateSubsystem* State = Run())
	{
		State->InitializeGold(InitialGold);
		State->OnGoldChanged().AddUObject(this, &ABVPlayerState::RefreshGold);
		RefreshGold(GetGold());
	}
}

void ABVPlayerState::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBVRunStateSubsystem* State = Run())
	{
		State->OnGoldChanged().RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void ABVPlayerState::RefreshGold(int32 Amount)
{
	// Read-only projection for existing Blueprint property bindings.
	Gold = Amount;
	OnGoldChange.Broadcast(Amount);
}

int32 ABVPlayerState::GetGold() const
{
	const UBVRunStateSubsystem* State = Run();
	return State ? State->GetResourceAmount(EBVResourceType::Gold) : 0;
}

void ABVPlayerState::AddRewards(int32 InGold, float InExp)
{
	if (UBVRunStateSubsystem* State = Run())
	{
		Experience += InExp;
		State->AddResource(EBVResourceType::Gold, InGold);
	}
}

// EW: DP-WALLET
bool ABVPlayerState::TryPurchase(int32 GoldCost, TFunctionRef<bool()> Deliver)
{
	UBVRunStateSubsystem* State = Run();
	return State && State->TryPurchase(GoldCost, Deliver);
}
