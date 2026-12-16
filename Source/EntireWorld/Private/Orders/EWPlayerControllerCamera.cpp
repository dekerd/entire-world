#include "EW/Orders/EWPlayerController.h"
#include "EW/Camera/EWRTSCameraPawn.h"
#include "EngineUtils.h"
#include "EW/Forces/EWUnitBase.h"
#include "EW/Contracts/EWCollision.h"
#include "EW/Hero/EWHero.h"
#include "EW/City/EWBuildingBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "EW/Contracts/EWCombatTargetInterface.h"
#include "EW/Contracts/EWSelectableInterface.h"
#include "EW/Contracts/EWUnitInterface.h"
#include "EW/Hero/EWItemActor.h"
#include "Kismet/GameplayStatics.h"
#include "EW/City/EWCityBase.h"

void AEWPlayerController::OnCameraZoom(const FInputActionValue& Value)
{
	if (AEWRTSCameraPawn* CamPawn = Cast<AEWRTSCameraPawn>(GetPawn()))
	{
		// 휠 스크롤 값(float)을 넘겨줍니다.
		CamPawn->ZoomCamera(Value.Get<float>());
	}
}

void AEWPlayerController::OnCameraPan(const FInputActionValue& Value)
{
	AActor* LockTarget = GetCameraCenterTargetFromSelection();
	const bool bIsFallbackHero = LockTarget == HeroCharacter && !SelectedHero.IsValid();
	const bool bIsItemSelection = LockTarget && LockTarget == SelectedItem.Get();
	if (LockTarget && !bIsFallbackHero && !bIsItemSelection)
	{
		return;
	}

	if (AEWRTSCameraPawn* CamPawn = Cast<AEWRTSCameraPawn>(GetPawn()))
	{
		CamPawn->MoveCamera(Value.Get<FVector2D>());
	}
}

void AEWPlayerController::OnCameraCenterPressed()
{
	if (AEWRTSCameraPawn* CamPawn = Cast<AEWRTSCameraPawn>(GetPawn()))
	{
		AActor* Target = GetCameraCenterTargetFromSelection();
		if (!Target)
		{
			return;
		}

		CamPawn->ResetZoomToDefault(/*bInstant=*/true);
		CamPawn->CenterOnActor(Target);
	}
}

void AEWPlayerController::LockCameraToActor(AActor* TargetActor)
{
	if (!IsValid(TargetActor))
	{
		return;
	}

	if (AEWRTSCameraPawn* CamPawn = Cast<AEWRTSCameraPawn>(GetPawn()))
	{
		CamPawn->CenterOnActor(TargetActor);
	}
}

void AEWPlayerController::LockCameraToCurrentSelection()
{
	AActor* Target = GetCameraCenterTargetFromSelection();
	if (!Target || Target == HeroCharacter)
	{
		return;
	}

	LockCameraToActor(Target);
}

void AEWPlayerController::ClearCameraLock()
{
	if (AEWRTSCameraPawn* CamPawn = Cast<AEWRTSCameraPawn>(GetPawn()))
	{
		CamPawn->ClearFollowTarget();
	}
}

// EW: DP-FOCUS
void AEWPlayerController::OnFocusLastCombatPressed()
{
	if (!bHasLastCombatLocation)
	{
		return;
	}

	AEWRTSCameraPawn* CamPawn = Cast<AEWRTSCameraPawn>(GetPawn());
	if (!CamPawn)
	{
		return;
	}

	CamPawn->JumpToLocation(LastCombatLocation);
}

void AEWPlayerController::OnSelectHeroPressed()
{
	OnCameraCenterPressed();
}

AActor* AEWPlayerController::GetCameraCenterTargetFromSelection() const
{
	TArray<AEWUnitBase*> ValidUnits;
	ValidUnits.Reserve(SelectedUnits.Num());

	FVector UnitCenter = FVector::ZeroVector;
	for (const TWeakObjectPtr<AEWUnitBase>& WeakUnit : SelectedUnits)
	{
		AEWUnitBase* Unit = WeakUnit.Get();
		if (!IsValid(Unit) || Unit->IsUnitDead())
		{
			continue;
		}

		ValidUnits.Add(Unit);
		UnitCenter += Unit->GetActorLocation();
	}

	if (ValidUnits.Num() == 1)
	{
		return ValidUnits[0];
	}

	if (ValidUnits.Num() > 1)
	{
		UnitCenter /= static_cast<float>(ValidUnits.Num());

		AEWUnitBase* CenterUnit = ValidUnits[0];
		float BestDistSq = FVector::DistSquared2D(CenterUnit->GetActorLocation(), UnitCenter);
		for (AEWUnitBase* Unit : ValidUnits)
		{
			const float DistSq = FVector::DistSquared2D(Unit->GetActorLocation(), UnitCenter);
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				CenterUnit = Unit;
			}
		}
		return CenterUnit;
	}

	if (AEWBuildingBase* Building = DetailBuilding.Get())
	{
		if (IsValid(Building) && !Building->bIsDestroyed)
		{
			return Building;
		}
	}

	if (AEWHero* Hero = SelectedHero.Get())
	{
		if (IsValid(Hero))
		{
			return Hero;
		}
	}

	if (AEWUnitBase* Unit = DetailUnit.Get())
	{
		if (IsValid(Unit) && !Unit->IsUnitDead())
		{
			return Unit;
		}
	}

	if (AEWItemActor* Item = SelectedItem.Get())
	{
		if (IsValid(Item))
		{
			return Item;
		}
	}

	return HeroCharacter;
}

void AEWPlayerController::OnFocusFirstCityPressed()
{
	// Slot 1 = HomeCity(시작 시점 본진). 새로 점령한 도시가 슬롯 1을 빼앗지 않도록 고정.
	CacheHomeCityIfNeeded();

	AEWCityBase* TargetCity = HomeCity.Get();
	// HomeCity가 적에게 넘어갔거나 유효하지 않으면, 내 팀 소유 거점 중 첫 번째로 폴백.
	if (!TargetCity || TargetCity->GetGenericTeamId() != GetGenericTeamId())
	{
		const FGenericTeamId MyTeamId = GetGenericTeamId();
		for (TActorIterator<AEWCityBase> It(GetWorld()); It; ++It)
		{
			AEWCityBase* City = *It;
			if (City && City->GetGenericTeamId() == MyTeamId)
			{
				TargetCity = City;
				break;
			}
		}
	}

	if (!TargetCity) return;

	// 거점 자동 선택 (Detail 패널 표시) + 다른 선택 상태 해제.
	ClearHeroSelection();
	HideUnitDetail();
	ShowBuildingDetail(TargetCity);
	LockCameraToActor(TargetCity);
}

void AEWPlayerController::OnFocusSecondCityPressed()
{
	// Slot 2 = LastCapturedCity(가장 최근에 아군이 점령한 거점).
	// 그 사이에 잃었으면(GetGenericTeamId != MyTeam) 무시.
	AEWCityBase* TargetCity = LastCapturedCity.Get();
	if (!TargetCity || TargetCity->GetGenericTeamId() != GetGenericTeamId())
	{
		return;
	}

	ClearHeroSelection();
	HideUnitDetail();
	ShowBuildingDetail(TargetCity);
	LockCameraToActor(TargetCity);
}

void AEWPlayerController::CacheHomeCityIfNeeded()
{
	if (HomeCity.IsValid()) return;

	const FGenericTeamId MyTeamId = GetGenericTeamId();
	for (TActorIterator<AEWCityBase> It(GetWorld()); It; ++It)
	{
		AEWCityBase* City = *It;
		if (City && City->GetGenericTeamId() == MyTeamId)
		{
			HomeCity = City;
			return;
		}
	}
}

void AEWPlayerController::NotifyCityOwnershipChanged(AEWCityBase* City, EEWTeam PrevTeam, EEWTeam NewTeam)
{
	if (!City) return;

	if (NewTeam == EEWTeam::Player && PrevTeam != EEWTeam::Player)
	{
		// 본진이 아직 정해지지 않았고 다른 아군 거점이 전혀 없다면 이번 점령을 본진으로 확정.
		// (맵 시작 시 아군 도시 없이 시작하는 케이스 보호.)
		CacheHomeCityIfNeeded();
		if (!HomeCity.IsValid())
		{
			HomeCity = City;
			return;
		}

		// 본진이 이미 있으면 이번 점령은 Slot 2로.
		if (HomeCity.Get() != City)
		{
			LastCapturedCity = City;
		}
	}
	else if (NewTeam != EEWTeam::Player && LastCapturedCity.Get() == City)
	{
		// Slot 2였던 도시를 잃었으면 트래킹 해제.
		LastCapturedCity = nullptr;
	}
}

void AEWPlayerController::ReportCombatLocation(const FVector& WorldLocation)
{
	LastCombatLocation = WorldLocation;
	bHasLastCombatLocation = true;
}
