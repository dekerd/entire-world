#include "EW/Orders/BVPlayerController.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/Hero/BVHero.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "EW/Contracts/BVSelectableInterface.h"
#include "EW/Contracts/BVUnitInterface.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"

void ABVPlayerController::MoveToLocation(const FInputActionValue& Value)
{
	bPendingAttackMoveCommand = false;

	if (IsConstructionModeActive())
	{
		// 건설 위치 지정 중 우클릭은 ghost 배치 취소만 수행한다.
		// 거점 선택/하단 요약은 유지해야 곧바로 다시 건설 메뉴를 열 수 있다.
		ExitConstructionMode();
		return;
	}

	// 우클릭 = 상세 패널 닫기. 단, 이동 명령을 받을 대상(유닛/히어로)이 있으면
	// 유닛 선택/링을 보존해야 하므로 HideUnitDetail은 건너뛴다.
	// (HideUnitDetail은 DetailUnit에 SetSelected(false)를 걸어 링까지 끄기 때문)
	HideBuildingDetail();
	const bool bHasMovableSelection = (SelectedUnits.Num() > 0) || SelectedHero.IsValid();
	if (!bHasMovableSelection)
	{
		HideUnitDetail();
	}

	// Hero 이동은 Hero가 '선택된' 상태일 때만 수행. Hero가 있으면 우선 처리 후 종료.
	ABVHero* MoveHero = SelectedHero.Get();
	if (MoveHero)
	{
		FHitResult Hit;
		if (GetHitResultUnderCursor(ECC_Visibility, false, Hit))
		{
			FVector DestLocation = Hit.ImpactPoint;
			if (!ResolveMoveCommandDestination(Hit.ImpactPoint, MoveHero->GetActorLocation(), DestLocation))
			{
				return;
			}

			if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(MoveHero))
			{
				HeroUnit->IssueUnitMoveCommand(DestLocation);
			}
		}
		return;
	}

	// Hero 없고 드래그/클릭으로 선택된 유닛이 있으면 → 멀티 유닛 이동 명령.
	// 각 유닛에게 SetRallyDestination으로 클릭 지점을 지시. 도시 Dispatch 컨텍스트는 해제
	// (수동 이동이 이전 자동 출격 흐름을 오버라이드한다는 규약).
	if (SelectedUnits.Num() == 0) return;

	FHitResult UnitHit;
	if (!GetHitResultUnderCursor(ECC_Visibility, false, UnitHit)) return;

	FVector UnitSourceCenter = FVector::ZeroVector;
	int32 ValidUnitCount = 0;
	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		ABVUnitBase* U = Weak.Get();
		if (!U)
		{
			continue;
		}

		if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(U))
		{
			if (!UnitCommand->IsUnitDead())
			{
				UnitSourceCenter += U->GetActorLocation();
				++ValidUnitCount;
			}
		}
	}

	if (ValidUnitCount <= 0)
	{
		return;
	}

	UnitSourceCenter /= static_cast<float>(ValidUnitCount);

	FVector UnitDest = UnitHit.ImpactPoint;
	if (!ResolveMoveCommandDestination(UnitHit.ImpactPoint, UnitSourceCenter, UnitDest))
	{
		return;
	}

	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		ABVUnitBase* U = Weak.Get();
		if (!U) continue;

		if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(U))
		{
			if (!UnitCommand->IsUnitDead())
			{
				UnitCommand->IssueUnitMoveCommand(UnitDest);
			}
		}
	}
}

bool ABVPlayerController::ResolveMoveCommandDestination(const FVector& RequestedDestination, const FVector& SourceLocation, FVector& OutDestination) const
{
	OutDestination = RequestedDestination;

	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const UNavigationSystemV1* NavSystem = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSystem)
	{
		return true;
	}

	FNavLocation ProjectedLocation;
	if (NavSystem->ProjectPointToNavigation(RequestedDestination, ProjectedLocation, MoveCommandNavProjectionExtent))
	{
		OutDestination = ProjectedLocation.Location;
		return true;
	}

	constexpr int32 BacktrackSteps = 12;
	for (int32 Step = 1; Step <= BacktrackSteps; ++Step)
	{
		const float Alpha = static_cast<float>(Step) / static_cast<float>(BacktrackSteps);
		const FVector Candidate = FMath::Lerp(RequestedDestination, SourceLocation, Alpha);
		if (NavSystem->ProjectPointToNavigation(Candidate, ProjectedLocation, MoveCommandNavProjectionExtent))
		{
			OutDestination = ProjectedLocation.Location;
			return true;
		}
	}

	return false;
}

void ABVPlayerController::OnAttackMovePressed()
{
	if (SelectedUnits.Num() == 0 && !SelectedHero.IsValid())
	{
		bPendingAttackMoveCommand = false;
		return;
	}

	bPendingAttackMoveCommand = true;
}

void ABVPlayerController::OnStopCommandPressed()
{
	bPendingAttackMoveCommand = false;

	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		if (ABVUnitBase* Unit = Weak.Get())
		{
			if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(Unit))
			{
				if (!UnitCommand->IsUnitDead())
				{
					UnitCommand->StopUnitCommand();
				}
			}
		}
	}

	if (ABVHero* Hero = SelectedHero.Get())
	{
		if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(Hero))
		{
			HeroUnit->StopUnitCommand();
		}
	}
}

// EW: DP-MOVE
void ABVPlayerController::IssueAttackMoveCommandUnderCursor()
{
	FHitResult Hit;
	if (!GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		return;
	}

	FVector SourceCenter = FVector::ZeroVector;
	int32 SourceCount = 0;
	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		if (ABVUnitBase* Unit = Weak.Get())
		{
			if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(Unit))
			{
				if (!UnitCommand->IsUnitDead())
				{
					SourceCenter += Unit->GetActorLocation();
					++SourceCount;
				}
			}
		}
	}
	if (ABVHero* Hero = SelectedHero.Get())
	{
		if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(Hero))
		{
			if (!HeroUnit->IsUnitDead())
			{
				SourceCenter += Hero->GetActorLocation();
				++SourceCount;
			}
		}
	}

	if (SourceCount <= 0)
	{
		return;
	}

	SourceCenter /= static_cast<float>(SourceCount);

	FVector Destination = Hit.ImpactPoint;
	if (!ResolveMoveCommandDestination(Hit.ImpactPoint, SourceCenter, Destination))
	{
		return;
	}

	for (const TWeakObjectPtr<ABVUnitBase>& Weak : SelectedUnits)
	{
		if (ABVUnitBase* Unit = Weak.Get())
		{
			if (IBVUnitInterface* UnitCommand = Cast<IBVUnitInterface>(Unit))
			{
				if (!UnitCommand->IsUnitDead())
				{
					UnitCommand->IssueUnitAttackMoveCommand(Destination);
				}
			}
		}
	}

	if (ABVHero* Hero = SelectedHero.Get())
	{
		if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(Hero))
		{
			if (!HeroUnit->IsUnitDead())
			{
				HeroUnit->IssueUnitAttackMoveCommand(Destination);
			}
		}
	}
}
