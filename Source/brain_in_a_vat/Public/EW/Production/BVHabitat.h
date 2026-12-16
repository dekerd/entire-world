#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Run/BVRunDataTypes.h"
#include "BVHabitat.generated.h"

class UBVUnitRecruitData;
class UBVHabitatData;
class UBVRunStateSubsystem;

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVHabitat : public AActor
{
	GENERATED_BODY()

public:
	ABVHabitat();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

public:
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "BV|Habitat")
	void ApplyHabitatData();

	UFUNCTION(BlueprintCallable, Category = "BV|Habitat")
	void SetProductionEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "BV|Habitat")
	float GetEffectiveProductionCooldown() const;

	UFUNCTION(BlueprintPure, Category = "BV|Habitat")
	float GetProductionProgressRatio() const;

	UFUNCTION(BlueprintCallable, Category = "BV|Habitat")
	void ProduceUnits(int32 ProductionCycles = 1);

	UFUNCTION(BlueprintCallable, Category = "BV|Habitat")
	bool ClaimProducedUnits();

	UFUNCTION(BlueprintCallable, Category = "BV|Habitat")
	bool TryGrowPopulation();

	UFUNCTION(BlueprintPure, Category = "BV|Habitat")
	FBVUnitStack GetPendingUnitStack() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Habitat")
	TObjectPtr<UBVHabitatData> HabitatData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Habitat")
	FName HabitatId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Habitat")
	FName RegionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Habitat")
	FName FactionId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Habitat")
	TObjectPtr<UBVUnitRecruitData> RecruitData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population", meta = (ClampMin = "1"))
	int32 Population = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population", meta = (ClampMin = "1"))
	int32 MaxPopulation = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Population")
	TArray<FBVResourceCost> PopulationGrowthCosts;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production")
	bool bProductionEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Production", meta = (ClampMin = "0.0"))
	float PopulationCooldownReductionPerPerson = 0.05f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Production")
	float ProductionProgress = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Production")
	int32 StoredUnitCount = 0;

	UBVRunStateSubsystem* GetRunStateSubsystem() const;

private:
	bool bGrowing = false;
};
