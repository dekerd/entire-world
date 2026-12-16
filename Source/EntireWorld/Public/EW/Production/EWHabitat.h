#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Run/EWRunDataTypes.h"
#include "EWHabitat.generated.h"

class UEWUnitRecruitData;
class UEWHabitatData;
class UEWRunStateSubsystem;

UCLASS(Blueprintable)
class ENTIREWORLD_API AEWHabitat : public AActor
{
	GENERATED_BODY()

public:
	AEWHabitat();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

public:
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "EW|Habitat")
	void ApplyHabitatData();

	UFUNCTION(BlueprintCallable, Category = "EW|Habitat")
	void SetProductionEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "EW|Habitat")
	float GetEffectiveProductionCooldown() const;

	UFUNCTION(BlueprintPure, Category = "EW|Habitat")
	float GetProductionProgressRatio() const;

	UFUNCTION(BlueprintCallable, Category = "EW|Habitat")
	void ProduceUnits(int32 ProductionCycles = 1);

	UFUNCTION(BlueprintCallable, Category = "EW|Habitat")
	bool ClaimProducedUnits();

	UFUNCTION(BlueprintCallable, Category = "EW|Habitat")
	bool TryGrowPopulation();

	UFUNCTION(BlueprintPure, Category = "EW|Habitat")
	FEWUnitStack GetPendingUnitStack() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habitat")
	TObjectPtr<UEWHabitatData> HabitatData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Habitat")
	FName HabitatId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Habitat")
	FName RegionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Habitat")
	FName FactionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Habitat")
	TObjectPtr<UEWUnitRecruitData> RecruitData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population", meta = (ClampMin = "1"))
	int32 Population = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population", meta = (ClampMin = "1"))
	int32 MaxPopulation = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population")
	TArray<FEWResourceCost> PopulationGrowthCosts;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production")
	bool bProductionEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production", meta = (ClampMin = "0.0"))
	float PopulationCooldownReductionPerPerson = 0.05f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Production")
	float ProductionProgress = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Production")
	int32 StoredUnitCount = 0;

	UEWRunStateSubsystem* GetRunStateSubsystem() const;

private:
	bool bGrowing = false;
};
