#include "EW/Orders/BVPlayerController.h"
#include "EW/Camera/BVRTSCameraPawn.h"
#include "EngineUtils.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/Hero/BVHero.h"
#include "EW/City/BVBuildingBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "EW/Contracts/BVSelectableInterface.h"
#include "EW/Contracts/BVUnitInterface.h"
#include "EW/Hero/BVItemActor.h"
#include "Kismet/GameplayStatics.h"
#include "EW/City/BVCityBase.h"

void ABVPlayerController::OnCameraZoom(const FInputActionValue& Value)
{
	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		// 휠 스크롤 값(float)을 넘겨줍니다.
		CamPawn->ZoomCamera(Value.Get<float>());
	}
}

void ABVPlayerController::OnCameraPan(const FInputActionValue& Value)
{
	AActor* LockTarget = GetCameraCenterTargetFromSelection();
	const bool bIsFallbackHero = LockTarget == HeroCharacter && !SelectedHero.IsValid();
	const bool bIsItemSelection = LockTarget && LockTarget == SelectedItem.Get();
	if (LockTarget && !bIsFallbackHero && !bIsItemSelection)
	{
		return;
	}

	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		CamPawn->MoveCamera(Value.Get<FVector2D>());
	}
}

void ABVPlayerController::OnCameraCenterPressed()
{
	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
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

void ABVPlayerController::LockCameraToActor(AActor* TargetActor)
{
	if (!IsValid(TargetActor))
	{
		return;
	}

	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		CamPawn->CenterOnActor(TargetActor);
	}
}

void ABVPlayerController::LockCameraToCurrentSelection()
{
	AActor* Target = GetCameraCenterTargetFromSelection();
	if (!Target || Target == HeroCharacter)
	{
		return;
	}

	LockCameraToActor(Target);
}

void ABVPlayerController::ClearCameraLock()
{
	if (ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn()))
	{
		CamPawn->ClearFollowTarget();
	}
}

// EW: DP-FOCUS
void ABVPlayerController::OnFocusLastCombatPressed()
{
	if (!bHasLastCombatLocation)
	{
		return;
	}

	ABVRTSCameraPawn* CamPawn = Cast<ABVRTSCameraPawn>(GetPawn());
	if (!CamPawn)
	{
		return;
	}

	CamPawn->JumpToLocation(LastCombatLocation);
}

void ABVPlayerController::OnSelectHeroPressed()
{
	OnCameraCenterPressed();
}

AActor* ABVPlayerController::GetCameraCenterTargetFromSelection() const
{
	TArray<ABVUnitBase*> ValidUnits;
	ValidUnits.Reserve(SelectedUnits.Num());

	FVector UnitCenter = FVector::ZeroVector;
	for (const TWeakObjectPtr<ABVUnitBase>& WeakUnit : SelectedUnits)
	{
		ABVUnitBase* Unit = WeakUnit.Get();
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

		ABVUnitBase* CenterUnit = ValidUnits[0];
		float BestDistSq = FVector::DistSquared2D(CenterUnit->GetActorLocation(), UnitCenter);
		for (ABVUnitBase* Unit : ValidUnits)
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

	if (ABVBuildingBase* Building = DetailBuilding.Get())
	{
		if (IsValid(Building) && !Building->bIsDestroyed)
		{
			return Building;
		}
	}

	if (ABVHero* Hero = SelectedHero.Get())
	{
		if (IsValid(Hero))
		{
			return Hero;
		}
	}

	if (ABVUnitBase* Unit = DetailUnit.Get())
	{
		if (IsValid(Unit) && !Unit->IsUnitDead())
		{
			return Unit;
		}
	}

	if (ABVItemActor* Item = SelectedItem.Get())
	{
		if (IsValid(Item))
		{
			return Item;
		}
	}

	return HeroCharacter;
}

void ABVPlayerController::OnFocusFirstCityPressed()
{
	// Slot 1 = HomeCity(시작 시점 본진). 새로 점령한 도시가 슬롯 1을 빼앗지 않도록 고정.
	CacheHomeCityIfNeeded();

	ABVCityBase* TargetCity = HomeCity.Get();
	// HomeCity가 적에게 넘어갔거나 유효하지 않으면, 내 팀 소유 거점 중 첫 번째로 폴백.
	if (!TargetCity || TargetCity->GetGenericTeamId() != GetGenericTeamId())
	{
		const FGenericTeamId MyTeamId = GetGenericTeamId();
		for (TActorIterator<ABVCityBase> It(GetWorld()); It; ++It)
		{
			ABVCityBase* City = *It;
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

void ABVPlayerController::OnFocusSecondCityPressed()
{
	// Slot 2 = LastCapturedCity(가장 최근에 아군이 점령한 거점).
	// 그 사이에 잃었으면(GetGenericTeamId != MyTeam) 무시.
	ABVCityBase* TargetCity = LastCapturedCity.Get();
	if (!TargetCity || TargetCity->GetGenericTeamId() != GetGenericTeamId())
	{
		return;
	}

	ClearHeroSelection();
	HideUnitDetail();
	ShowBuildingDetail(TargetCity);
	LockCameraToActor(TargetCity);
}

void ABVPlayerController::CacheHomeCityIfNeeded()
{
	if (HomeCity.IsValid()) return;

	const FGenericTeamId MyTeamId = GetGenericTeamId();
	for (TActorIterator<ABVCityBase> It(GetWorld()); It; ++It)
	{
		ABVCityBase* City = *It;
		if (City && City->GetGenericTeamId() == MyTeamId)
		{
			HomeCity = City;
			return;
		}
	}
}

void ABVPlayerController::NotifyCityOwnershipChanged(ABVCityBase* City, EBVTeam PrevTeam, EBVTeam NewTeam)
{
	if (!City) return;

	if (NewTeam == EBVTeam::Player && PrevTeam != EBVTeam::Player)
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
	else if (NewTeam != EBVTeam::Player && LastCapturedCity.Get() == City)
	{
		// Slot 2였던 도시를 잃었으면 트래킹 해제.
		LastCapturedCity = nullptr;
	}
}

void ABVPlayerController::ReportCombatLocation(const FVector& WorldLocation)
{
	LastCombatLocation = WorldLocation;
	bHasLastCombatLocation = true;
}
