#include "EW/Economy/EWPlayerState.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "Engine/GameInstance.h"

AEWPlayerState::AEWPlayerState() = default;

UEWRunStateSubsystem* AEWPlayerState::Run() const
{
	const UGameInstance* Instance = GetGameInstance();
	return Instance ? Instance->GetSubsystem<UEWRunStateSubsystem>() : nullptr;
}

void AEWPlayerState::BeginPlay()
{
	Super::BeginPlay();
	Experience = InitialExperience;
	if (UEWRunStateSubsystem* State = Run())
	{
		State->InitializeGold(InitialGold);
		State->OnGoldChanged().AddUObject(this, &AEWPlayerState::RefreshGold);
		RefreshGold(GetGold());
	}
}

void AEWPlayerState::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UEWRunStateSubsystem* State = Run())
	{
		State->OnGoldChanged().RemoveAll(this);
	}
	Super::EndPlay(Reason);
}

void AEWPlayerState::RefreshGold(int32 Amount)
{
	// Read-only projection for existing Blueprint property bindings.
	Gold = Amount;
	OnGoldChange.Broadcast(Amount);
}

int32 AEWPlayerState::GetGold() const
{
	const UEWRunStateSubsystem* State = Run();
	return State ? State->GetResourceAmount(EEWResourceType::Gold) : 0;
}

void AEWPlayerState::AddRewards(int32 InGold, float InExp)
{
	if (UEWRunStateSubsystem* State = Run())
	{
		Experience += InExp;
		State->AddResource(EEWResourceType::Gold, InGold);
	}
}

// EW: DP-WALLET
bool AEWPlayerState::TryPurchase(int32 GoldCost, TFunctionRef<bool()> Deliver)
{
	UEWRunStateSubsystem* State = Run();
	return State && State->TryPurchase(GoldCost, Deliver);
}
