#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EW/World/BVWorldTimeManager.h"
#include "BVTimeOfDayWidget.generated.h"

class SWidget;
class UTextBlock;

UCLASS()
class BRAIN_IN_A_VAT_API UBVTimeOfDayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "World Time")
	void SetWorldTimeManager(ABVWorldTimeManager* InWorldTimeManager);

	UFUNCTION(BlueprintCallable, Category = "World Time")
	void RefreshTimeDisplay();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time")
	TObjectPtr<ABVWorldTimeManager> WorldTimeManager;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time")
	bool bAutoFindWorldTimeManager = true;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TimeText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* PhaseText;

private:
	UFUNCTION()
	void HandleWorldTimeChanged(float CurrentHour, EBVDayNightPhase CurrentPhase);

	UFUNCTION()
	void HandleDayNightPhaseChanged(EBVDayNightPhase NewPhase, float CurrentHour);

	void ResolveWorldTimeManager();
	void BindToWorldTimeManager();
	void UnbindFromWorldTimeManager();
	void BuildDefaultLayout();
};
