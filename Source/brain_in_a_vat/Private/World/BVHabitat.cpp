#include "World/BVHabitat.h"

#include "Data/BVHabitatData.h"
#include "Data/BVUnitRecruitData.h"
#include "Systems/BVRunStateSubsystem.h"

ABVHabitat::ABVHabitat()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ABVHabitat::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyHabitatData();
}

void ABVHabitat::BeginPlay()
{
	Super::BeginPlay();
	ApplyHabitatData();
	Population = FMath::Clamp(Population, 1, FMath::Max(1, MaxPopulation));
}

void ABVHabitat::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bProductionEnabled || !RecruitData || DeltaSeconds <= 0.0f)
	{
		return;
	}

	const float Cooldown = GetEffectiveProductionCooldown();
	if (Cooldown <= 0.0f)
	{
		return;
	}

	ProductionProgress += DeltaSeconds;
	while (ProductionProgress >= Cooldown)
	{
		ProductionProgress -= Cooldown;
		ProduceUnits();
	}
}

void ABVHabitat::ApplyHabitatData()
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

void ABVHabitat::SetProductionEnabled(bool bEnabled)
{
	bProductionEnabled = bEnabled;
}

float ABVHabitat::GetEffectiveProductionCooldown() const
{
	if (!RecruitData)
	{
		return 0.0f;
	}

	const float PopulationBonus = 1.0f + FMath::Max(0, Population - 1) * FMath::Max(0.0f, PopulationCooldownReductionPerPerson);
	return FMath::Max(0.1f, RecruitData->BaseProductionCooldown / PopulationBonus);
}

float ABVHabitat::GetProductionProgressRatio() const
{
	const float Cooldown = GetEffectiveProductionCooldown();
	return Cooldown > 0.0f ? FMath::Clamp(ProductionProgress / Cooldown, 0.0f, 1.0f) : 0.0f;
}

void ABVHabitat::ProduceUnits(int32 ProductionCycles)
{
	if (!RecruitData || ProductionCycles <= 0)
	{
		return;
	}

	StoredUnitCount += FMath::Max(1, RecruitData->UnitsPerProduction) * ProductionCycles;
}

bool ABVHabitat::ClaimProducedUnits()
{
	if (!RecruitData || StoredUnitCount <= 0)
	{
		return false;
	}

	UBVRunStateSubsystem* RunState = GetRunStateSubsystem();
	if (!RunState)
	{
		return false;
	}

	FBVUnitStack Stack = RecruitData->MakeUnitStack(StoredUnitCount);
	if (!Stack.IsValidStack())
	{
		return false;
	}

	RunState->AddUnitStack(Stack);
	StoredUnitCount = 0;
	return true;
}

bool ABVHabitat::TryGrowPopulation()
{
	if (Population >= MaxPopulation)
	{
		return false;
	}

	UBVRunStateSubsystem* RunState = GetRunStateSubsystem();
	if (!RunState || !RunState->TrySpendResources(PopulationGrowthCosts))
	{
		return false;
	}

	++Population;
	return true;
}

FBVUnitStack ABVHabitat::GetPendingUnitStack() const
{
	return RecruitData ? RecruitData->MakeUnitStack(StoredUnitCount) : FBVUnitStack();
}

UBVRunStateSubsystem* ABVHabitat::GetRunStateSubsystem() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UBVRunStateSubsystem>() : nullptr;
}
