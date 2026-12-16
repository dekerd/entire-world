#include "EW/Orders/EWPlayerController.h"
#include "EW/Construction/EWBuildingConstructionComponent.h"
#include "EW/Hud/EWMainHUDWidget.h"
#include "EW/Hud/EWSelectionSummaryWidget.h"
#include "EW/CityUI/EWConstructionMenuWidget.h"
#include "EW/CityUI/EWCityDetailWidget.h"
#include "EW/Contracts/EWCollision.h"
#include "EW/City/EWBuildingBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EW/Contracts/EWSelectableInterface.h"
#include "EW/Contracts/EWUnitInterface.h"
#include "Kismet/GameplayStatics.h"
#include "EW/City/EWCityBase.h"
#include "EW/Construction/EWConstructionSite.h"

void AEWPlayerController::OnBuildKeyPressed()
{
	if (IsConstructionModeActive())
	{
		ExitConstructionMode();
		return;
	}

	// 건설메뉴가 이미 열려 있으면 B를 다시 누를 때 곧장 닫는다.
	if (ConstructionMenuWidget && ConstructionMenuWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ToggleConstructionMenuUI(nullptr);
		return;
	}

	// City-only 빌드: 현재 선택된 건물이 거점일 때만 B키가 먹힌다.
	// 도시가 아닌 상태에서는 B키 무시 (Hero 주도 글로벌 빌드 경로는 제거됨).
	AEWCityBase* ContextCity = Cast<AEWCityBase>(DetailBuilding.Get());

	if (!ContextCity)
	{
		return;
	}

	// 적군/중립 거점은 패널은 보여도 빌드 액션은 막는다 (정보 열람만 허용).
	if (ContextCity->GetTeam() != static_cast<EEWTeam>(GetGenericTeamId().GetId()))
	{
		return;
	}

	ToggleConstructionMenuUI(ContextCity);
}

void AEWPlayerController::OnBuildClick()
{
	if (!BuildingConstructionComponent)
	{
		return;
	}

	AEWConstructionSite* ConstructionSite = nullptr;
	AEWCityBase* CityToReSelect = nullptr;
	if (!BuildingConstructionComponent->ConfirmBuild(this, ConstructionSite, CityToReSelect))
	{
		return;
	}

	PlayAnnouncerVoice(EEWAnnouncerEvent::ConstructionStarted);

	// 착공 후 거점 선택(Detail 패널 + hover ring)을 유지.
	if (CityToReSelect)
	{
		ShowBuildingDetail(CityToReSelect);
		LockCameraToActor(CityToReSelect);
	}
}

bool AEWPlayerController::IsConstructionModeActive() const
{
	return BuildingConstructionComponent && BuildingConstructionComponent->IsConstructionMode();
}

void AEWPlayerController::EnterConstructionMode(TSubclassOf<AEWBuildingBase> InBuildingClass, float InConstructionTime)
{
	AEWCityBase* ContextCity = Cast<AEWCityBase>(DetailBuilding.Get());
	EnterCityBuildMode(ContextCity, InBuildingClass, InConstructionTime);
}

// EW: DP-PLACEMENT
void AEWPlayerController::EnterCityBuildMode(AEWCityBase* City, TSubclassOf<AEWBuildingBase> InBuildingClass, float InConstructionTime)
{
	if (!BuildingConstructionComponent)
	{
		return;
	}

	if (ConstructionMenuWidget && ConstructionMenuWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ToggleConstructionMenuUI();
	}

	if (BuildingConstructionComponent->BeginCityBuildMode(this, City, InBuildingClass, InConstructionTime))
	{
		// ghost 배치 모드 동안에도 거점 선택 상태(DetailBuilding + hover ring)는 유지하되,
		// 패널 자체는 잠시 숨김 (화면 가림 방지). 착공/취소 후 다시 표시됨.
		SelectedActor = City;
		OnSelectionChanged.Broadcast(SelectedActor);
		ShowBuildingDetail(City);
		LockCameraToActor(City);
		if (MainHUDWidget && MainHUDWidget->CityDetailPanel)
		{
			MainHUDWidget->CityDetailPanel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void AEWPlayerController::ExitConstructionMode()
{
	if (BuildingConstructionComponent)
	{
		BuildingConstructionComponent->Cancel(this);
	}
}

void AEWPlayerController::UpdateGhostLocation()
{
	if (BuildingConstructionComponent)
	{
		BuildingConstructionComponent->TickPreview(this);
	}
}

void AEWPlayerController::RestoreConstructionContextSelection()
{
	if (!BuildingConstructionComponent || !BuildingConstructionComponent->IsConstructionMode())
	{
		return;
	}

	AEWCityBase* City = BuildingConstructionComponent->GetCurrentBuildCity();
	if (!City)
	{
		return;
	}

	if (SelectedActor != City)
	{
		SelectedActor = City;
		OnSelectionChanged.Broadcast(SelectedActor);
	}

	if (DetailBuilding.Get() != City)
	{
		ShowBuildingDetail(City);
	}
	else
	{
		if (City->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(City, true);
		}

		if (MainHUDWidget && MainHUDWidget->SelectionSummaryPanel &&
			MainHUDWidget->SelectionSummaryPanel->GetBoundActor() != City)
		{
			ShowSelectionSummary(City);
		}
	}
}
