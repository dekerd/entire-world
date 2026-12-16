// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Hud/EWSelectionSummaryWidget.h"
#include "EW/Hud/EWWidgetVisibility.h"

#include "EW/City/EWCityBase.h"
#include "EW/City/EWBuildingBase.h"
#include "Blueprint/WidgetTree.h"
#include "EW/Forces/EWUnitBase.h"
#include "EW/Combat/EWHealthComponent.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "EW/City/EWBuildingData.h"
#include "EW/Hero/EWPlayerData.h"
#include "EW/Forces/EWUnitData.h"
#include "GenericTeamAgentInterface.h"
#include "EW/Hero/EWItemActor.h"
#include "EW/Hero/EWItemData.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Hero/EWHero.h"

namespace
{

	static FText ActorFallbackName(const AActor* Actor)
	{
		return Actor ? FText::FromString(Actor->GetName()) : FText::GetEmpty();
	}

	static FText ItemTypeToText(EEWItemType ItemType)
	{
		switch (ItemType)
		{
		case EEWItemType::Weapon:     return FText::FromString(TEXT("Weapon Item"));
		case EEWItemType::Armor:      return FText::FromString(TEXT("Armor Item"));
		case EEWItemType::Consumable: return FText::FromString(TEXT("Consumable Item"));
		default:                    return FText::FromString(TEXT("Item"));
		}
	}
}

void UEWSelectionSummaryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindOptionalWidgetsByName();
}

void UEWSelectionSummaryWidget::NativeDestruct()
{
	UnbindHealth();
	Super::NativeDestruct();
}

void UEWSelectionSummaryWidget::SetFromActor(AActor* InActor)
{
	UnbindHealth();
	BoundActor = InActor;

	if (!InActor)
	{
		Clear();
		return;
	}

	UTexture2D* IconTexture = nullptr;
	FText DisplayName = ActorFallbackName(InActor);
	FText TypeTextValue = FText::FromString(TEXT("Actor"));
	FText Description;
	bool bHasHealth = false;

	if (AEWHero* Hero = Cast<AEWHero>(InActor))
	{
		const UEWPlayerData* PlayerData = Hero->GetResolvedHeroData();
		const UEWUnitData* HeroUnitData = Hero->UnitData;
		IconTexture = PlayerData ? PlayerData->PlayerIcon.Get() : (HeroUnitData ? HeroUnitData->UnitIcon.Get() : nullptr);
		DisplayName = (PlayerData && PlayerData->PlayerName != NAME_None)
			? FText::FromName(PlayerData->PlayerName)
			: ((HeroUnitData && HeroUnitData->UnitName != NAME_None)
				? FText::FromName(HeroUnitData->UnitName)
				: FText::FromString(TEXT("Hero")));
		TypeTextValue = FText::FromString(TEXT("Hero"));
		Description = PlayerData ? PlayerData->Description : (HeroUnitData ? HeroUnitData->Description : FText::GetEmpty());
		BindHealth(Hero->GetHealthComponent());
		bHasHealth = BoundHealth.IsValid();
	}
	else if (AEWCityBase* City = Cast<AEWCityBase>(InActor))
	{
		const UEWBuildingData* BuildingData = City->BuildingData;
		IconTexture = BuildingData ? BuildingData->BuildingIcon.Get() : City->BuildingIcon;
		DisplayName = (BuildingData && !BuildingData->BuildingName.IsEmpty())
			? BuildingData->BuildingName
			: City->BuildingName;
		TypeTextValue = FText::FromString(TEXT("City"));
		Description = BuildingData ? BuildingData->Description : FText::GetEmpty();
		BindHealth(City->GetHealthComponent());
		bHasHealth = BoundHealth.IsValid();
	}
	else if (AEWBuildingBase* Building = Cast<AEWBuildingBase>(InActor))
	{
		const UEWBuildingData* BuildingData = Building->BuildingData;
		IconTexture = BuildingData ? BuildingData->BuildingIcon.Get() : Building->BuildingIcon;
		DisplayName = (BuildingData && !BuildingData->BuildingName.IsEmpty())
			? BuildingData->BuildingName
			: Building->BuildingName;
		TypeTextValue = FText::FromString(TEXT("Building"));
		Description = BuildingData ? BuildingData->Description : FText::GetEmpty();
		BindHealth(Building->GetHealthComponent());
		bHasHealth = BoundHealth.IsValid();
	}
	else if (AEWUnitBase* Unit = Cast<AEWUnitBase>(InActor))
	{
		const UEWUnitData* UnitData = Unit->UnitData;
		IconTexture = UnitData ? UnitData->UnitIcon.Get() : nullptr;
		DisplayName = (UnitData && UnitData->UnitName != NAME_None)
			? FText::FromName(UnitData->UnitName)
			: ActorFallbackName(Unit);
		TypeTextValue = FText::FromString(TEXT("Unit"));
		Description = UnitData ? UnitData->Description : FText::GetEmpty();
		BindHealth(Unit->HealthComponent);
		bHasHealth = BoundHealth.IsValid();
	}
	else if (AEWItemActor* ItemActor = Cast<AEWItemActor>(InActor))
	{
		const UEWItemData* ItemData = ItemActor->GetItemData();
		IconTexture = ItemData ? ItemData->ItemIcon.Get() : nullptr;
		DisplayName = (ItemData && !ItemData->ItemName.IsEmpty())
			? ItemData->ItemName
			: ActorFallbackName(ItemActor);
		TypeTextValue = ItemData ? ItemTypeToText(ItemData->ItemType) : FText::FromString(TEXT("Item"));
		Description = ItemData ? ItemData->ItemDescription : FText::GetEmpty();
	}

	if (DisplayName.IsEmpty())
	{
		DisplayName = ActorFallbackName(InActor);
	}

	if (IconImage)
	{
		IconImage->SetBrushFromTexture(IconTexture);
	}
	if (NameText)
	{
		NameText->SetText(DisplayName);
	}
	if (TypeText)
	{
		if (!DescriptionText && !Description.IsEmpty())
		{
			TypeText->SetText(FText::Format(FText::FromString(TEXT("{0} - {1}")), TypeTextValue, Description));
		}
		else
		{
			TypeText->SetText(TypeTextValue);
		}
	}
	if (DescriptionText)
	{
		DescriptionText->SetText(Description);
		EW::UI::SetCollapsed(DescriptionText, Description.IsEmpty());
	}
	EW::UI::SetCollapsed(HealthBar, !bHasHealth);
	EW::UI::SetCollapsed(HealthText, !bHasHealth);

	RefreshLiveStats();
	SetVisibility(ESlateVisibility::Visible);
}

void UEWSelectionSummaryWidget::Clear()
{
	UnbindHealth();
	BoundActor = nullptr;
	BoundHealth = nullptr;

	if (IconImage)       { IconImage->SetBrushFromTexture(nullptr); }
	if (HealthBar)       { HealthBar->SetPercent(0.f); }
	if (HealthText)      { HealthText->SetText(FText::GetEmpty()); }
	if (NameText)        { NameText->SetText(FText::GetEmpty()); }
	if (TypeText)        { TypeText->SetText(FText::GetEmpty()); }
	if (DescriptionText) { DescriptionText->SetText(FText::GetEmpty()); }
	if (TeamText)        { TeamText->SetText(FText::GetEmpty()); }

	SetVisibility(ESlateVisibility::Hidden);
}

void UEWSelectionSummaryWidget::RefreshLiveStats()
{
	if (!BoundActor.IsValid())
	{
		Clear();
		return;
	}

	if (UEWHealthComponent* Health = BoundHealth.Get())
	{
		if (HealthBar)
		{
			HealthBar->SetPercent(Health->GetHealthRatio());
		}
	}
	else if (HealthBar)
	{
		HealthBar->SetPercent(0.f);
	}

	UpdateHealthTextFromComponent();
	UpdateRelationVisuals();
}

void UEWSelectionSummaryWidget::BindOptionalWidgetsByName()
{
	if (!WidgetTree)
	{
		return;
	}

	if (!IconImage)       { IconImage       = Cast<UImage>(WidgetTree->FindWidget(TEXT("IconImage"))); }
	if (!HealthBar)       { HealthBar       = Cast<UProgressBar>(WidgetTree->FindWidget(TEXT("HealthBar"))); }
	if (!HealthText)      { HealthText      = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("HealthText"))); }
	if (!NameText)        { NameText        = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("NameText"))); }
	if (!TypeText)        { TypeText        = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("TypeText"))); }
	if (!DescriptionText) { DescriptionText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("DescriptionText"))); }
	if (!TeamText)        { TeamText        = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("TeamText"))); }

#if !UE_BUILD_SHIPPING
	if (!IconImage || !HealthBar || !NameText || !TypeText || !TeamText)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[SelectionSummary] Missing one or more core widgets. Required names: IconImage, HealthBar, NameText, TypeText, TeamText. Optional: HealthText, DescriptionText."));
	}
#endif
}

void UEWSelectionSummaryWidget::HandleHealthChanged(float NewRatio)
{
	if (HealthBar)
	{
		HealthBar->SetPercent(NewRatio);
	}

	UpdateHealthTextFromComponent();
}

void UEWSelectionSummaryWidget::UnbindHealth()
{
	if (UEWHealthComponent* PreviousHealth = BoundHealth.Get())
	{
		PreviousHealth->OnHealthChangedUI.RemoveDynamic(this, &UEWSelectionSummaryWidget::HandleHealthChanged);
	}
	BoundHealth = nullptr;
}

void UEWSelectionSummaryWidget::BindHealth(UEWHealthComponent* InHealthComponent)
{
	BoundHealth = InHealthComponent;
	if (InHealthComponent)
	{
		InHealthComponent->OnHealthChangedUI.AddUniqueDynamic(this, &UEWSelectionSummaryWidget::HandleHealthChanged);
	}
}

void UEWSelectionSummaryWidget::UpdateHealthTextFromComponent()
{
	if (!HealthText) return;

	if (UEWHealthComponent* Health = BoundHealth.Get())
	{
		const int32 CurrentHealth = FMath::RoundToInt(Health->GetCurrentHealth());
		const int32 MaxHealth = FMath::RoundToInt(Health->GetMaxHealth());
		HealthText->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), CurrentHealth, MaxHealth)));
	}
	else
	{
		HealthText->SetText(FText::GetEmpty());
	}
}

void UEWSelectionSummaryWidget::UpdateRelationVisuals()
{
	AActor* Actor = BoundActor.Get();
	if (!Actor) return;

	if (TeamText)
	{
		TeamText->SetText(ResolveRelationLabel(Actor));
	}
	if (HealthBar)
	{
		HealthBar->SetFillColorAndOpacity(ResolveRelationColor(Actor));
	}
}

EEWTeam UEWSelectionSummaryWidget::ResolveActorTeam(AActor* InActor) const
{
	if (const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(InActor))
	{
		const uint8 TeamId = TeamAgent->GetGenericTeamId().GetId();
		if (TeamId == FGenericTeamId::NoTeam.GetId())
		{
			return EEWTeam::Neutral;
		}
		return static_cast<EEWTeam>(TeamId);
	}

	return EEWTeam::None;
}

EEWTeam UEWSelectionSummaryWidget::ResolveViewerTeam() const
{
	if (const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(PlayerController))
		{
			const uint8 TeamId = TeamAgent->GetGenericTeamId().GetId();
			if (TeamId == FGenericTeamId::NoTeam.GetId())
			{
				return EEWTeam::Neutral;
			}
			return static_cast<EEWTeam>(TeamId);
		}
	}

	return EEWTeam::Player;
}

FText UEWSelectionSummaryWidget::ResolveRelationLabel(AActor* InActor) const
{
	if (Cast<AEWItemActor>(InActor))
	{
		return FText::FromString(TEXT("Pickup"));
	}

	const EEWTeam ActorTeam = ResolveActorTeam(InActor);
	if (ActorTeam == EEWTeam::Neutral || ActorTeam == EEWTeam::None)
	{
		return FText::FromString(TEXT("Neutral"));
	}

	return ActorTeam == ResolveViewerTeam()
		? FText::FromString(TEXT("Friendly"))
		: FText::FromString(TEXT("Hostile"));
}

FLinearColor UEWSelectionSummaryWidget::ResolveRelationColor(AActor* InActor) const
{
	const EEWTeam ActorTeam = ResolveActorTeam(InActor);
	if (ActorTeam == EEWTeam::Neutral || ActorTeam == EEWTeam::None)
	{
		return NeutralColor;
	}

	return ActorTeam == ResolveViewerTeam() ? FriendlyColor : HostileColor;
}
