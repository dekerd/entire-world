#include "EW/Production/EWHabitat.h"
#include "EW/Production/EWProductionRules.h"

#include "EW/Production/EWHabitatData.h"
#include "EW/Production/EWUnitRecruitData.h"
#include "EW/Run/EWRunStateSubsystem.h"

AEWHabitat::AEWHabitat()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AEWHabitat::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyHabitatData();
}

void AEWHabitat::BeginPlay()
{
	Super::BeginPlay();
	ApplyHabitatData();
	Population = FMath::Clamp(Population, 1, FMath::Max(1, MaxPopulation));
}

void AEWHabitat::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bProductionEnabled || !RecruitData || DeltaSeconds <= 0.0f)
	{
		return;
	}

	ProduceUnits(EW::Production::Advance(ProductionProgress, DeltaSeconds, GetEffectiveProductionCooldown()));
}

void AEWHabitat::ApplyHabitatData()
{
	if (!HabitatData)
	{
		return;
	}

	HabitatId = HabitatData->HabitatId;
	RegionId = HabitatData->RegionId;
	FactionId = HabitatData->FactionId;
	RecruitData = HabitatData->RecruitData;
	MaxPopulation = FMath::Max(1, HabitatData->MaxPopulation);
	Population = FMath::Clamp(HabitatData->InitialPopulation, 1, MaxPopulation);
	PopulationGrowthCosts = HabitatData->PopulationGrowthCosts;
	bProductionEnabled = HabitatData->bProductionEnabled;
	PopulationCooldownReductionPerPerson = HabitatData->PopulationCooldownReductionPerPerson;
	StoredUnitCount = FMath::Max(0, HabitatData->InitialStoredUnitCount);
	ProductionProgress = FMath::Max(0.0f, HabitatData->InitialProductionProgress);
}

void AEWHabitat::SetProductionEnabled(bool bEnabled)
{
	bProductionEnabled = bEnabled;
}

// EW: DP-POPULATION
float AEWHabitat::GetEffectiveProductionCooldown() const
{
	if (!RecruitData)
	{
		return 0.0f;
	}

	return EW::Production::Cooldown(RecruitData->BaseProductionCooldown, Population, PopulationCooldownReductionPerPerson);
}

float AEWHabitat::GetProductionProgressRatio() const
{
	const float Cooldown = GetEffectiveProductionCooldown();
	return Cooldown > 0.0f ? FMath::Clamp(ProductionProgress / Cooldown, 0.0f, 1.0f) : 0.0f;
}

void AEWHabitat::ProduceUnits(int32 ProductionCycles)
{
	if (!RecruitData || ProductionCycles <= 0)
	{
		return;
	}

	const int64 Produced = static_cast<int64>(FMath::Max(1, RecruitData->UnitsPerProduction)) * ProductionCycles;
	StoredUnitCount = static_cast<int32>(FMath::Min<int64>(MAX_int32, StoredUnitCount + Produced));
}

// EW: DP-RECRUIT
bool AEWHabitat::ClaimProducedUnits()
{
	if (!RecruitData || StoredUnitCount <= 0)
	{
		return false;
	}

	UEWRunStateSubsystem* RunState = GetRunStateSubsystem();
	if (!RunState)
	{
		return false;
	}

	FEWUnitStack Stack = RecruitData->MakeUnitStack(StoredUnitCount);
	if (!Stack.IsValidStack())
	{
		return false;
	}

	if (RunState->AddUnitStack(Stack) == INDEX_NONE) return false;
	StoredUnitCount = 0;
	return true;
}

bool AEWHabitat::TryGrowPopulation()
{
	if (bGrowing || Population >= MaxPopulation)
	{
		return false;
	}

	UEWRunStateSubsystem* RunState = GetRunStateSubsystem();
	TGuardValue<bool> Guard(bGrowing, true);
	if (!RunState || !RunState->TrySpendResources(PopulationGrowthCosts))
	{
		return false;
	}

	++Population;
	return true;
}

FEWUnitStack AEWHabitat::GetPendingUnitStack() const
{
	return RecruitData ? RecruitData->MakeUnitStack(StoredUnitCount) : FEWUnitStack();
}

UEWRunStateSubsystem* AEWHabitat::GetRunStateSubsystem() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UEWRunStateSubsystem>() : nullptr;
}
