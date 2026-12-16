#pragma once

#include "CoreMinimal.h"
#include "EW/Hero/EWPlayerData.h"
#include "EWHeroData.generated.h"

/**
 * Hero-specific data asset.
 *
 * It inherits the legacy player data fields so existing DA_PlayerData values can be copied
 * into a new DA_Hero without changing every gameplay reader at once.
 */
UCLASS(BlueprintType)
class ENTIREWORLD_API UEWHeroData : public UEWPlayerData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Migration")
	TObjectPtr<UEWPlayerData> SourcePlayerData;

	UFUNCTION(CallInEditor, Category = "Migration")
	void CopyFromSourcePlayerData();

	UFUNCTION(BlueprintCallable, Category = "Migration")
	void CopyFromPlayerData(const UEWPlayerData* SourceData);
};
