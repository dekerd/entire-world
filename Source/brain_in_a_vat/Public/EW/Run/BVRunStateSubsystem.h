#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EW/Run/BVRunDataTypes.h"
#include "EW/Run/BVSettlement.h"
#include "BVRunStateSubsystem.generated.h"

USTRUCT(BlueprintType)
struct BRAIN_IN_A_VAT_API FBVRunBattleResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Result")
	FName EncounterId = NAME_None;

private:
	friend class UBVRunStateSubsystem;
	UPROPERTY()
	FGuid BattleInstanceId;

public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Result")
	bool bVictory = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Result")
	int32 WaveIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Result")
	float BattleDurationSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Result")
	FBVArmyRoster SurvivingArmy;

	// A native encounter reports only losses from units that actually entered it.
	UPROPERTY()
	FBVArmyRoster Casualties;

	UPROPERTY()
	bool bHasCasualtyReport = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Result")
	FBVResourceInventory RewardResources;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FBVGoldChanged, int32);

UCLASS(BlueprintType)
class BRAIN_IN_A_VAT_API UBVRunStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	bool TryPurchase(int32 GoldCost, TFunctionRef<bool()> Deliver);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "BV|Run State")
	void ResetRunState();

	void InitializeGold(int32 InitialAmount);
	FBVGoldChanged& OnGoldChanged() { return GoldChanged; }

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Army")
	FBVArmyRoster GetArmyRosterSnapshot() const { return ArmyRoster; }

	const FBVArmyRoster& GetArmyRoster() const { return ArmyRoster; }

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Army")
	void SetArmyRoster(const FBVArmyRoster& NewArmyRoster);

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Army")
	void ClearArmyRoster();

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Army")
	int32 AddUnitStack(const FBVUnitStack& UnitStack);

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Army")
	bool RemoveUnitStack(const FBVUnitStack& UnitStack);

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Army")
	int32 GetTotalUnitCount() const;

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Resources")
	FBVResourceInventory GetResourceInventorySnapshot() const { return ResourceInventory; }

	const FBVResourceInventory& GetResourceInventory() const { return ResourceInventory; }

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Resources")
	void SetResourceInventory(const FBVResourceInventory& NewResourceInventory);

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Resources")
	int32 GetResourceAmount(EBVResourceType ResourceType) const;

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Resources")
	void SetResourceAmount(EBVResourceType ResourceType, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Resources")
	void AddResource(EBVResourceType ResourceType, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Resources")
	bool CanAffordResources(const TArray<FBVResourceCost>& Costs) const;

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Resources")
	bool TrySpendResources(const TArray<FBVResourceCost>& Costs);

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Wave")
	int32 GetCurrentWaveIndex() const { return CurrentWaveIndex; }

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Wave")
	void SetCurrentWaveIndex(int32 NewWaveIndex);

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Wave")
	int32 AdvanceWaveIndex();

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Wave")
	float GetWaveTimeRemaining() const { return WaveTimeRemaining; }

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Wave")
	void SetWaveTimeRemaining(float NewTimeRemaining);

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Wave")
	void ResetWaveCountdown();

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Wave")
	bool ConsumeWaveTime(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Map")
	void SaveWorldMapReturnState(FName MapName, const FTransform& ReturnTransform);

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Map")
	bool HasWorldMapReturnState() const { return bHasWorldMapReturnState; }

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Map")
	FName GetWorldMapName() const { return WorldMapName; }

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Map")
	FTransform GetWorldMapReturnTransform() const { return WorldMapReturnTransform; }

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Map")
	void ClearWorldMapReturnState();

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Battle")
	FBVRunBattleResult BeginBattleResult();

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Battle")
	bool SetLastBattleResult(const FBVRunBattleResult& BattleResult);

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Battle")
	bool HasLastBattleResult() const { return bHasLastBattleResult; }

	UFUNCTION(BlueprintPure, Category = "BV|Run State|Battle")
	FBVRunBattleResult GetLastBattleResult() const { return LastBattleResult; }

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Battle")
	void ClearLastBattleResult();

	UFUNCTION(BlueprintCallable, Category = "BV|Run State|Battle")
	void ApplyLastBattleResultToRunState(bool bApplySurvivingArmy = true, bool bApplyRewardResources = true);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Run State|Wave", meta = (ClampMin = "1"))
	int32 InitialWaveIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Run State|Wave", meta = (ClampMin = "0.0"))
	float DefaultWaveIntervalSeconds = 180.0f;

private:
	FBVGoldChanged GoldChanged;
	bool bGoldInitialized = false;
	UPROPERTY(Transient)
	TMap<FGuid, FBVArmyRoster> PendingBattles;
	EW::Run::FPurchase Purchase;
	EW::Run::FBattleSettlement Settlement;
	void PublishGold(int32 Previous);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Army", meta = (AllowPrivateAccess = "true"))
	FBVArmyRoster ArmyRoster;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Resources", meta = (AllowPrivateAccess = "true"))
	FBVResourceInventory ResourceInventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Wave", meta = (AllowPrivateAccess = "true"))
	int32 CurrentWaveIndex = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Wave", meta = (AllowPrivateAccess = "true"))
	float WaveTimeRemaining = 180.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Map", meta = (AllowPrivateAccess = "true"))
	bool bHasWorldMapReturnState = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Map", meta = (AllowPrivateAccess = "true"))
	FName WorldMapName = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Map", meta = (AllowPrivateAccess = "true"))
	FTransform WorldMapReturnTransform = FTransform::Identity;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Battle", meta = (AllowPrivateAccess = "true"))
	bool bHasLastBattleResult = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Battle", meta = (AllowPrivateAccess = "true"))
	FBVRunBattleResult LastBattleResult;
};
