#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Run/EWRunDataTypes.h"
#include "EWResourceSite.generated.h"

class UEWEncounterData;
class UEWResourceSiteData;
class UEWRunStateSubsystem;

UCLASS(Blueprintable)
class ENTIREWORLD_API AEWResourceSite : public AActor
{
	GENERATED_BODY()

public:
	AEWResourceSite();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

public:
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "EW|Resource Site")
	void ApplyResourceSiteData();

	UFUNCTION(BlueprintCallable, Category = "EW|Resource Site")
	bool Interact();

	UFUNCTION(BlueprintCallable, Category = "EW|Resource Site")
	bool CollectResource();

	UFUNCTION(BlueprintCallable, Category = "EW|Resource Site")
	bool StartGuardEncounter();

	UFUNCTION(BlueprintCallable, Category = "EW|Resource Site")
	void MarkGuardCleared(bool bCollectRewardImmediately = true);

	UFUNCTION(BlueprintPure, Category = "EW|Resource Site")
	bool CanCollect() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Site")
	TObjectPtr<UEWResourceSiteData> ResourceSiteData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site")
	FName SiteId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site")
	EEWResourceType ResourceType = EEWResourceType::Gold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site", meta = (ClampMin = "0"))
	int32 YieldAmount = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site")
	bool bOneShot = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site")
	bool bCollected = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard")
	TObjectPtr<UEWEncounterData> GuardEncounterData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard")
	bool bGuardCleared = false;

	UEWRunStateSubsystem* GetRunStateSubsystem() const;
};
