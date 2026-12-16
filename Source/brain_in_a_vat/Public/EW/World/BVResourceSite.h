#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EW/Run/BVRunDataTypes.h"
#include "BVResourceSite.generated.h"

class UBVEncounterData;
class UBVResourceSiteData;
class UBVRunStateSubsystem;

UCLASS(Blueprintable)
class BRAIN_IN_A_VAT_API ABVResourceSite : public AActor
{
	GENERATED_BODY()

public:
	ABVResourceSite();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

public:
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "BV|Resource Site")
	void ApplyResourceSiteData();

	UFUNCTION(BlueprintCallable, Category = "BV|Resource Site")
	bool Interact();

	UFUNCTION(BlueprintCallable, Category = "BV|Resource Site")
	bool CollectResource();

	UFUNCTION(BlueprintCallable, Category = "BV|Resource Site")
	bool StartGuardEncounter();

	UFUNCTION(BlueprintCallable, Category = "BV|Resource Site")
	void MarkGuardCleared(bool bCollectRewardImmediately = true);

	UFUNCTION(BlueprintPure, Category = "BV|Resource Site")
	bool CanCollect() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource Site")
	TObjectPtr<UBVResourceSiteData> ResourceSiteData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site")
	FName SiteId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site")
	EBVResourceType ResourceType = EBVResourceType::Gold;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site", meta = (ClampMin = "0"))
	int32 YieldAmount = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site")
	bool bOneShot = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource Site")
	bool bCollected = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard")
	TObjectPtr<UBVEncounterData> GuardEncounterData;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Guard")
	bool bGuardCleared = false;

	UBVRunStateSubsystem* GetRunStateSubsystem() const;
};
