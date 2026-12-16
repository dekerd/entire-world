// Fill out your copyright notice in the Description page of Project Settings.


#include "EW/Hud/BVSelectionSummaryWidget.h"

#include "EW/City/BVCityBase.h"
#include "EW/Construction/BVBuildingBase.h"
#include "Blueprint/WidgetTree.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Combat/BVHealthComponent.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "EW/Construction/BVBuildingData.h"
#include "EW/Hero/BVPlayerData.h"
#include "EW/Forces/BVUnitData.h"
#include "GenericTeamAgentInterface.h"
#include "EW/Hero/BVItemActor.h"
#include "EW/Hero/BVItemData.h"
#include "Kismet/GameplayStatics.h"
#include "EW/Hero/BVHero.h"

namespace
{
	static void SetWidgetCollapsed(UWidget* Widget, bool bCollapsed)
	{
		if (!Widget) return;
		Widget->SetVisibility(bCollapsed ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}

	static FText ActorFallbackName(const AActor* Actor)
	{
		return Actor ? FText::FromString(Actor->GetName()) : FText::GetEmpty();
	}

	static FText ItemTypeToText(EItemType ItemType)
	{
		switch (ItemType)
		{
		case EItemType::Weapon:     return FText::FromString(TEXT("Weapon Item"));
		case EItemType::Armor:      return FText::FromString(TEXT("Armor Item"));
		case EItemType::Consumable: return FText::FromString(TEXT("Consumable Item"));
		default:                    return FText::FromString(TEXT("Item"));
		}
	}
}

void UBVSelectionSummaryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	BindOptionalWidgetsByName();
}

void UBVSelectionSummaryWidget::NativeDestruct()
{
	UnbindHealth();
	Super::NativeDestruct();
}

void UBVSelectionSummaryWidget::SetFromActor(AActor* InActor)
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

	if (ABVHero* Hero = Cast<ABVHero>(InActor))
	{
		const UBVPlayerData* PlayerData = Hero->GetResolvedHeroData();
		const UBVUnitData* HeroUnitData = Hero->UnitData;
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
	else if (ABVCityBase* City = Cast<ABVCityBase>(InActor))
	{
		const UBVBuildingData* BuildingData = City->BuildingData;
		IconTexture = BuildingData ? BuildingData->BuildingIcon.Get() : City->BuildingIcon;
		DisplayName = (BuildingData && !BuildingData->BuildingName.IsEmpty())
			? BuildingData->BuildingName
			: City->BuildingName;
		TypeTextValue = FText::FromString(TEXT("City"));
		Description = BuildingData ? BuildingData->Description : FText::GetEmpty();
		BindHealth(City->GetHealthComponent());
		bHasHealth = BoundHealth.IsValid();
	}
	else if (ABVBuildingBase* Building = Cast<ABVBuildingBase>(InActor))
	{
		const UBVBuildingData* BuildingData = Building->BuildingData;
		IconTexture = BuildingData ? BuildingData->BuildingIcon.Get() : Building->BuildingIcon;
		DisplayName = (BuildingData && !BuildingData->BuildingName.IsEmpty())
			? BuildingData->BuildingName
			: Building->BuildingName;
		TypeTextValue = FText::FromString(TEXT("Building"));
		Description = BuildingData ? BuildingData->Description : FText::GetEmpty();
		BindHealth(Building->GetHealthComponent());
		bHasHealth = BoundHealth.IsValid();
	}
	else if (ABVUnitBase* Unit = Cast<ABVUnitBase>(InActor))
	{
		const UBVUnitData* UnitData = Unit->UnitData;
		IconTexture = UnitData ? UnitData->UnitIcon.Get() : nullptr;
		DisplayName = (UnitData && UnitData->UnitName != NAME_None)
			? FText::FromName(UnitData->UnitName)
			: ActorFallbackName(Unit);
		TypeTextValue = FText::FromString(TEXT("Unit"));
		Description = UnitData ? UnitData->Description : FText::GetEmpty();
		BindHealth(Unit->HealthComponent);
		bHasHealth = BoundHealth.IsValid();
	}
	else if (ABVItemActor* ItemActor = Cast<ABVItemActor>(InActor))
	{
		const UBVItemData* ItemData = ItemActor->GetItemData();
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
		SetWidgetCollapsed(DescriptionText, Description.IsEmpty());
	}
	SetWidgetCollapsed(HealthBar, !bHasHealth);
	SetWidgetCollapsed(HealthText, !bHasHealth);

	RefreshLiveStats();
	SetVisibility(ESlateVisibility::Visible);
}

void UBVSelectionSummaryWidget::Clear()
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

void UBVSelectionSummaryWidget::RefreshLiveStats()
{
	if (!BoundActor.IsValid())
	{
		Clear();
		return;
	}

	if (UBVHealthComponent* Health = BoundHealth.Get())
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

void UBVSelectionSummaryWidget::BindOptionalWidgetsByName()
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

void UBVSelectionSummaryWidget::HandleHealthChanged(float NewRatio)
{
	if (HealthBar)
	{
		HealthBar->SetPercent(NewRatio);
	}

	UpdateHealthTextFromComponent();
}

void UBVSelectionSummaryWidget::UnbindHealth()
{
	if (UBVHealthComponent* PreviousHealth = BoundHealth.Get())
	{
		PreviousHealth->OnHealthChangedUI.RemoveDynamic(this, &UBVSelectionSummaryWidget::HandleHealthChanged);
	}
	BoundHealth = nullptr;
}

void UBVSelectionSummaryWidget::BindHealth(UBVHealthComponent* InHealthComponent)
{
	BoundHealth = InHealthComponent;
	if (InHealthComponent)
	{
		InHealthComponent->OnHealthChangedUI.AddUniqueDynamic(this, &UBVSelectionSummaryWidget::HandleHealthChanged);
	}
}

void UBVSelectionSummaryWidget::UpdateHealthTextFromComponent()
{
	if (!HealthText) return;

	if (UBVHealthComponent* Health = BoundHealth.Get())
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

void UBVSelectionSummaryWidget::UpdateRelationVisuals()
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

EBVTeam UBVSelectionSummaryWidget::ResolveActorTeam(AActor* InActor) const
{
	if (const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(InActor))
	{
		const uint8 TeamId = TeamAgent->GetGenericTeamId().GetId();
		if (TeamId == FGenericTeamId::NoTeam.GetId())
		{
			return EBVTeam::Neutral;
		}
		return static_cast<EBVTeam>(TeamId);
	}

	return EBVTeam::None;
}

EBVTeam UBVSelectionSummaryWidget::ResolveViewerTeam() const
{
	if (const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(PlayerController))
		{
			const uint8 TeamId = TeamAgent->GetGenericTeamId().GetId();
			if (TeamId == FGenericTeamId::NoTeam.GetId())
			{
				return EBVTeam::Neutral;
			}
			return static_cast<EBVTeam>(TeamId);
		}
	}

	return EBVTeam::Player;
}

FText UBVSelectionSummaryWidget::ResolveRelationLabel(AActor* InActor) const
{
	if (Cast<ABVItemActor>(InActor))
	{
		return FText::FromString(TEXT("Pickup"));
	}

	const EBVTeam ActorTeam = ResolveActorTeam(InActor);
	if (ActorTeam == EBVTeam::Neutral || ActorTeam == EBVTeam::None)
	{
		return FText::FromString(TEXT("Neutral"));
	}

	return ActorTeam == ResolveViewerTeam()
		? FText::FromString(TEXT("Friendly"))
		: FText::FromString(TEXT("Hostile"));
}

FLinearColor UBVSelectionSummaryWidget::ResolveRelationColor(AActor* InActor) const
{
	const EBVTeam ActorTeam = ResolveActorTeam(InActor);
	if (ActorTeam == EBVTeam::Neutral || ActorTeam == EBVTeam::None)
	{
		return NeutralColor;
	}

	return ActorTeam == ResolveViewerTeam() ? FriendlyColor : HostileColor;
}
