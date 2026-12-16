#pragma once

#include "CoreMinimal.h"
#include "EW/Hero/BVPlayerData.h"
#include "BVHeroData.generated.h"

/**
 * Hero-specific data asset.
 *
 * It inherits the legacy player data fields so existing DA_PlayerData values can be copied
 * into a new DA_Hero without changing every gameplay reader at once.
 */
UCLASS(BlueprintType)
class BRAIN_IN_A_VAT_API UBVHeroData : public UBVPlayerData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Migration")
	TObjectPtr<UBVPlayerData> SourcePlayerData;

	UFUNCTION(CallInEditor, Category = "Migration")
	void CopyFromSourcePlayerData();

	UFUNCTION(BlueprintCallable, Category = "Migration")
	void CopyFromPlayerData(const UBVPlayerData* SourceData);
};
