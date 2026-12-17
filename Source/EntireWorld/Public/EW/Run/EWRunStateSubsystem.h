#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EW/Run/EWRunDataTypes.h"
#include "EW/Run/EWSettlement.h"
#include "EWRunStateSubsystem.generated.h"

USTRUCT(BlueprintType)
struct ENTIREWORLD_API FEWRunBattleResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Result")
	FName EncounterId = NAME_None;

private:
	friend class UEWRunStateSubsystem;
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
	FEWArmyRoster SurvivingArmy;

	// A native encounter reports only losses from units that actually entered it.
	UPROPERTY()
	FEWArmyRoster Casualties;

	UPROPERTY()
	bool bHasCasualtyReport = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Battle Result")
	FEWResourceInventory RewardResources;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FEWGoldChanged, int32);

UCLASS(BlueprintType)
class ENTIREWORLD_API UEWRunStateSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UEWRunStateSubsystem();
	bool TryPurchase(int32 GoldCost, TFunctionRef<bool()> Deliver);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "EW|Run State")
	void ResetRunState();

	void InitializeGold(int32 InitialAmount);
	FEWGoldChanged& OnGoldChanged() { return GoldChanged; }

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Army")
	FEWArmyRoster GetArmyRosterSnapshot() const { return ArmyRoster; }

	const FEWArmyRoster& GetArmyRoster() const { return ArmyRoster; }

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Army")
	void SetArmyRoster(const FEWArmyRoster& NewArmyRoster);

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Army")
	void ClearArmyRoster();

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Army")
	int32 AddUnitStack(const FEWUnitStack& UnitStack);

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Army")
	bool RemoveUnitStack(const FEWUnitStack& UnitStack);

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Army")
	int32 GetTotalUnitCount() const;

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Resources")
	FEWResourceInventory GetResourceInventorySnapshot() const { return ResourceInventory; }

	const FEWResourceInventory& GetResourceInventory() const { return ResourceInventory; }

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Resources")
	void SetResourceInventory(const FEWResourceInventory& NewResourceInventory);

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Resources")
	int32 GetResourceAmount(EEWResourceType ResourceType) const;

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Resources")
	void SetResourceAmount(EEWResourceType ResourceType, int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Resources")
	void AddResource(EEWResourceType ResourceType, int32 Amount);

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Resources")
	bool CanAffordResources(const TArray<FEWResourceCost>& Costs) const;

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Resources")
	bool TrySpendResources(const TArray<FEWResourceCost>& Costs);

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Wave")
	int32 GetCurrentWaveIndex() const;

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Wave")
	void SetCurrentWaveIndex(int32 NewWaveIndex);

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Wave")
	int32 AdvanceWaveIndex();

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Wave")
	float GetWaveTimeRemaining() const;

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Wave")
	void SetWaveTimeRemaining(float NewTimeRemaining);

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Wave")
	void ResetWaveCountdown();

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Wave")
	bool ConsumeWaveTime(float DeltaSeconds);

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Map")
	void SaveWorldMapReturnState(FName MapName, const FTransform& ReturnTransform);

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Map")
	bool HasWorldMapReturnState() const { return bHasWorldMapReturnState; }

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Map")
	FName GetWorldMapName() const { return WorldMapName; }

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Map")
	FTransform GetWorldMapReturnTransform() const { return WorldMapReturnTransform; }

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Map")
	void ClearWorldMapReturnState();

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Battle")
	FEWRunBattleResult BeginBattleResult();

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Battle")
	bool SetLastBattleResult(const FEWRunBattleResult& BattleResult);

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Battle")
	bool HasLastBattleResult() const { return bHasLastBattleResult; }

	UFUNCTION(BlueprintPure, Category = "EW|Run State|Battle")
	FEWRunBattleResult GetLastBattleResult() const { return LastBattleResult; }

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Battle")
	void ClearLastBattleResult();

	UFUNCTION(BlueprintCallable, Category = "EW|Run State|Battle")
	void ApplyLastBattleResultToRunState(bool bApplySurvivingArmy = true, bool bApplyRewardResources = true);

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Run State|Wave", meta = (ClampMin = "1"))
	int32 InitialWaveIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Run State|Wave", meta = (ClampMin = "0.0"))
	float DefaultWaveIntervalSeconds = 180.0f;

private:
	struct FBindings;
	TSharedPtr<FBindings> Bindings;
	const FBindings& Contracts() const { return *Bindings; }
	void ResetBalances();
	void GrantRewards(const FEWResourceInventory& Rewards);
	FEWGoldChanged GoldChanged;
	bool bGoldInitialized = false;
	UPROPERTY(Transient)
	TMap<FGuid, FEWArmyRoster> PendingBattles;
	EW::Run::FEWPurchaseTransaction Purchase;
	EW::Run::FEWBattleSettlement Settlement;
	void PublishGold(int32 Previous);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Army", meta = (AllowPrivateAccess = "true"))
	FEWArmyRoster ArmyRoster;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Run State|Resources", meta = (AllowPrivateAccess = "true"))
	FEWResourceInventory ResourceInventory;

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
	FEWRunBattleResult LastBattleResult;
};
