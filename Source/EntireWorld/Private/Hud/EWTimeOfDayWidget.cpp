#include "EW/Hud/EWTimeOfDayWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "EngineUtils.h"

TSharedRef<SWidget> UEWTimeOfDayWidget::RebuildWidget()
{
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"));
	}

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}

	return Super::RebuildWidget();
}

void UEWTimeOfDayWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ResolveWorldTimeManager();
	BindToWorldTimeManager();
	RefreshTimeDisplay();
}

void UEWTimeOfDayWidget::NativeDestruct()
{
	UnbindFromWorldTimeManager();

	Super::NativeDestruct();
}

void UEWTimeOfDayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!WorldTimeManager && bAutoFindWorldTimeManager)
	{
		ResolveWorldTimeManager();
		BindToWorldTimeManager();
	}

	RefreshTimeDisplay();
}

void UEWTimeOfDayWidget::SetWorldTimeManager(AEWWorldTimeManager* InWorldTimeManager)
{
	if (WorldTimeManager == InWorldTimeManager)
	{
		return;
	}

	UnbindFromWorldTimeManager();
	WorldTimeManager = InWorldTimeManager;
	BindToWorldTimeManager();
	RefreshTimeDisplay();
}

void UEWTimeOfDayWidget::RefreshTimeDisplay()
{
	if (!WorldTimeManager)
	{
		if (TimeText)
		{
			TimeText->SetText(NSLOCTEXT("EWWorldTime", "MissingTimeManager", "--:--"));
		}
		if (PhaseText)
		{
			PhaseText->SetText(FText::GetEmpty());
			PhaseText->SetVisibility(ESlateVisibility::Collapsed);
		}
		SetToolTipText(FText::GetEmpty());
		return;
	}

	if (TimeText)
	{
		TimeText->SetText(WorldTimeManager->GetFormattedTimeText());
	}
	if (PhaseText)
	{
		PhaseText->SetText(FText::GetEmpty());
		PhaseText->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetToolTipText(WorldTimeManager->GetFormattedExactTimeText());
}

void UEWTimeOfDayWidget::HandleWorldTimeChanged(float CurrentHour, EEWDayNightPhase CurrentPhase)
{
	RefreshTimeDisplay();
}

void UEWTimeOfDayWidget::HandleDayNightPhaseChanged(EEWDayNightPhase NewPhase, float CurrentHour)
{
	RefreshTimeDisplay();
}

void UEWTimeOfDayWidget::ResolveWorldTimeManager()
{
	if (WorldTimeManager || !bAutoFindWorldTimeManager)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AEWWorldTimeManager> It(World); It; ++It)
	{
		WorldTimeManager = *It;
		break;
	}
}

void UEWTimeOfDayWidget::BindToWorldTimeManager()
{
	if (!WorldTimeManager)
	{
		return;
	}

	WorldTimeManager->OnWorldTimeChanged.RemoveDynamic(this, &UEWTimeOfDayWidget::HandleWorldTimeChanged);
	WorldTimeManager->OnWorldTimeChanged.AddDynamic(this, &UEWTimeOfDayWidget::HandleWorldTimeChanged);
	WorldTimeManager->OnDayNightPhaseChanged.RemoveDynamic(this, &UEWTimeOfDayWidget::HandleDayNightPhaseChanged);
	WorldTimeManager->OnDayNightPhaseChanged.AddDynamic(this, &UEWTimeOfDayWidget::HandleDayNightPhaseChanged);
}

void UEWTimeOfDayWidget::UnbindFromWorldTimeManager()
{
	if (!WorldTimeManager)
	{
		return;
	}

	WorldTimeManager->OnWorldTimeChanged.RemoveDynamic(this, &UEWTimeOfDayWidget::HandleWorldTimeChanged);
	WorldTimeManager->OnDayNightPhaseChanged.RemoveDynamic(this, &UEWTimeOfDayWidget::HandleDayNightPhaseChanged);
}

void UEWTimeOfDayWidget::BuildDefaultLayout()
{
	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TimeRoot"));
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Root;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TimePanel"));
	Panel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Panel->SetBrushColor(FLinearColor(0.02f, 0.025f, 0.03f, 0.72f));
	Panel->SetPadding(FMargin(14.0f, 8.0f));

	UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel);
	PanelSlot->SetAnchors(FAnchors(0.5f, 0.0f));
	PanelSlot->SetAlignment(FVector2D(0.5f, 0.0f));
	PanelSlot->SetPosition(FVector2D(0.0f, 18.0f));
	PanelSlot->SetSize(FVector2D(150.0f, 48.0f));

	UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TimeStack"));
	Panel->SetContent(Stack);

	TimeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TimeText"));
	TimeText->SetText(NSLOCTEXT("EWWorldTime", "DefaultTime", "08:00"));
	TimeText->SetJustification(ETextJustify::Center);
	TimeText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	TimeText->SetShadowOffset(FVector2D(1.0f, 1.0f));
	TimeText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
	FSlateFontInfo TimeFont = TimeText->GetFont();
	TimeFont.Size = 28;
	TimeText->SetFont(TimeFont);

	UVerticalBoxSlot* TimeSlot = Stack->AddChildToVerticalBox(TimeText);
	TimeSlot->SetHorizontalAlignment(HAlign_Center);
	TimeSlot->SetVerticalAlignment(VAlign_Center);
}
