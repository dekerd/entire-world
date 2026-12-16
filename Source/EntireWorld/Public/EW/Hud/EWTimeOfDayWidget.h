#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EW/World/EWWorldTimeManager.h"
#include "EWTimeOfDayWidget.generated.h"

class SWidget;
class UTextBlock;

UCLASS()
class ENTIREWORLD_API UEWTimeOfDayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "World Time")
	void SetWorldTimeManager(AEWWorldTimeManager* InWorldTimeManager);

	UFUNCTION(BlueprintCallable, Category = "World Time")
	void RefreshTimeDisplay();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time")
	TObjectPtr<AEWWorldTimeManager> WorldTimeManager;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "World Time")
	bool bAutoFindWorldTimeManager = true;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* TimeText;

	UPROPERTY(meta = (BindWidgetOptional))
	UTextBlock* PhaseText;

private:
	UFUNCTION()
	void HandleWorldTimeChanged(float CurrentHour, EEWDayNightPhase CurrentPhase);

	UFUNCTION()
	void HandleDayNightPhaseChanged(EEWDayNightPhase NewPhase, float CurrentHour);

	void ResolveWorldTimeManager();
	void BindToWorldTimeManager();
	void UnbindFromWorldTimeManager();
	void BuildDefaultLayout();
};
