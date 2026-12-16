#include "Widget/BVTimeOfDayWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "EngineUtils.h"

TSharedRef<SWidget> UBVTimeOfDayWidget::RebuildWidget()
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

void UBVTimeOfDayWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ResolveWorldTimeManager();
	BindToWorldTimeManager();
	RefreshTimeDisplay();
}

void UBVTimeOfDayWidget::NativeDestruct()
{
	UnbindFromWorldTimeManager();

	Super::NativeDestruct();
}

void UBVTimeOfDayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!WorldTimeManager && bAutoFindWorldTimeManager)
	{
		ResolveWorldTimeManager();
		BindToWorldTimeManager();
	}

	RefreshTimeDisplay();
}

void UBVTimeOfDayWidget::SetWorldTimeManager(ABVWorldTimeManager* InWorldTimeManager)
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

void UBVTimeOfDayWidget::RefreshTimeDisplay()
{
	if (!WorldTimeManager)
	{
		if (TimeText)
		{
			TimeText->SetText(NSLOCTEXT("BVWorldTime", "MissingTimeManager", "--:--"));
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

void UBVTimeOfDayWidget::HandleWorldTimeChanged(float CurrentHour, EBVDayNightPhase CurrentPhase)
{
	RefreshTimeDisplay();
}

void UBVTimeOfDayWidget::HandleDayNightPhaseChanged(EBVDayNightPhase NewPhase, float CurrentHour)
{
	RefreshTimeDisplay();
}

void UBVTimeOfDayWidget::ResolveWorldTimeManager()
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

	for (TActorIterator<ABVWorldTimeManager> It(World); It; ++It)
	{
		WorldTimeManager = *It;
		break;
	}
}

void UBVTimeOfDayWidget::BindToWorldTimeManager()
{
	if (!WorldTimeManager)
	{
		return;
	}

	WorldTimeManager->OnWorldTimeChanged.RemoveDynamic(this, &UBVTimeOfDayWidget::HandleWorldTimeChanged);
	WorldTimeManager->OnWorldTimeChanged.AddDynamic(this, &UBVTimeOfDayWidget::HandleWorldTimeChanged);
	WorldTimeManager->OnDayNightPhaseChanged.RemoveDynamic(this, &UBVTimeOfDayWidget::HandleDayNightPhaseChanged);
	WorldTimeManager->OnDayNightPhaseChanged.AddDynamic(this, &UBVTimeOfDayWidget::HandleDayNightPhaseChanged);
}

void UBVTimeOfDayWidget::UnbindFromWorldTimeManager()
{
	if (!WorldTimeManager)
	{
		return;
	}

	WorldTimeManager->OnWorldTimeChanged.RemoveDynamic(this, &UBVTimeOfDayWidget::HandleWorldTimeChanged);
	WorldTimeManager->OnDayNightPhaseChanged.RemoveDynamic(this, &UBVTimeOfDayWidget::HandleDayNightPhaseChanged);
}

void UBVTimeOfDayWidget::BuildDefaultLayout()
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
	TimeText->SetText(NSLOCTEXT("BVWorldTime", "DefaultTime", "08:00"));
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
