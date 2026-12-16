#include "EW/Orders/EWPlayerController.h"
#include "EW/Construction/EWBuildingConstructionComponent.h"
#include "EW/Camera/EWRTSCameraPawn.h"
#include "EngineUtils.h"
#include "EW/Forces/EWUnitBase.h"
#include "EW/Contracts/EWCollision.h"
#include "EW/Hero/EWHero.h"
#include "EW/City/EWBuildingBase.h"
#include "EW/Forces/EWNPCBase.h"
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

void AEWPlayerController::SelectObject()
{
	FHitResult Hit;

	if (GetHitResultUnderCursor(ECC_Visibility, false, Hit))
	{
		AActor* HitActor = Hit.GetActor();
		SelectedActor = HitActor;
		OnSelectionChanged.Broadcast(SelectedActor);

		// 단일 클릭은 항상 기존 멀티 유닛 선택을 해제 (Toggle은 아래 Unit 분기에서 별도 처리).
		ClearUnitMultiSelection();

		if (SelectedActor)
		{
			AEWNPCBase* ClickedNPC = Cast<AEWNPCBase>(SelectedActor);
			if (ClickedNPC)
			{
				AEWHero* MyCharacter = HeroCharacter;
				if (MyCharacter)
				{
					float Distance = FVector::Dist(MyCharacter->GetActorLocation(), ClickedNPC->GetActorLocation());
					float InteractableDistance = 300.0f;

					if (Distance <= InteractableDistance)
					{
						ClickedNPC->Interact(MyCharacter);
					}
				}
			}

			// Hero(플레이어 캐릭터) 클릭: 선택 상태로 전환해 아래에 HoverRing 유지.
			if (AEWHero* ClickedHero = Cast<AEWHero>(SelectedActor))
			{
				HideBuildingDetail();
				HideUnitDetail();
				SetHeroSelected(ClickedHero);
			}
			// 건물 클릭: 첫 클릭은 패널 열기/전환, 같은 건물 재클릭은 카메라 점프.
			// (닫기는 우클릭 전담.)
			else if (AEWBuildingBase* ClickedBuilding = Cast<AEWBuildingBase>(SelectedActor))
			{
				ClearHeroSelection();
				HideUnitDetail();

				if (DetailBuilding.Get() == ClickedBuilding)
				{
					// 이미 선택된 건물이면 선택은 유지하고 카메라만 그 건물로 점프.
					ShowBuildingDetail(ClickedBuilding);
					LockCameraToActor(ClickedBuilding);
				}
				else
				{
					// 처음 열거나 다른 건물로 전환.
					ShowBuildingDetail(ClickedBuilding);
					LockCameraToActor(ClickedBuilding);
				}
			}
			// 유닛 클릭 시 상세 패널 토글
			else if (AEWUnitBase* ClickedUnit = Cast<AEWUnitBase>(SelectedActor))
			{
				ClearHeroSelection();
				HideBuildingDetail();
				if (DetailUnit.Get() == ClickedUnit)
				{
					// 이미 선택된 유닛이면 선택은 유지하고 카메라만 그 유닛으로 점프.
					ShowUnitDetail(ClickedUnit);
					SelectedUnits.AddUnique(ClickedUnit);
					LockCameraToActor(ClickedUnit);
				}
				else
				{
					ShowUnitDetail(ClickedUnit);
					// SelectedUnits를 "현재 선택 유닛 집합"으로 일관되게 유지 ? 단일도 1개 원소로.
					SelectedUnits.AddUnique(ClickedUnit);
					LockCameraToActor(ClickedUnit);
				}
			}
			else if (AEWItemActor* ClickedItem = Cast<AEWItemActor>(SelectedActor))
			{
				const bool bWasAlreadySelected = SelectedItem.Get() == ClickedItem;
				ClearHeroSelection();
				HideBuildingDetail();
				HideUnitDetail();
				SetItemSelected(ClickedItem);
				ClearCameraLock();
				if (bWasAlreadySelected)
				{
					if (AEWRTSCameraPawn* CamPawn = Cast<AEWRTSCameraPawn>(GetPawn()))
					{
						CamPawn->JumpToLocation(ClickedItem->GetActorLocation());
					}
				}
			}
			else
			{
				ClearHeroSelection();
				HideBuildingDetail();
				HideUnitDetail();
				ClearItemSelection();
				ClearSelectionSummary();
				ClearCameraLock();
			}
		}
		else
		{
			// 빈 공간 클릭 -> 선택/상세 패널 모두 해제
			ClearHeroSelection();
			HideBuildingDetail();
			HideUnitDetail();
			ClearItemSelection();
			ClearSelectionSummary();
			ClearCameraLock();
		}
	}
}

void AEWPlayerController::SetHeroSelected(AEWHero* Hero)
{
	ClearItemSelection();

	if (AEWHero* Prev = SelectedHero.Get())
	{
		if (Prev != Hero && Prev->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(Prev, false);
		}
	}

	SelectedHero = Hero;

	if (Hero && Hero->Implements<UEWSelectableInterface>())
	{
		IEWSelectableInterface::Execute_SetSelected(Hero, true);
	}

	if (Hero)
	{
		ShowSelectionSummary(Hero);
		LockCameraToActor(Hero);
	}
}

void AEWPlayerController::ClearHeroSelection()
{
	AEWHero* Prev = SelectedHero.Get();
	if (Prev)
	{
		if (Prev->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(Prev, false);
		}
	}
	SelectedHero = nullptr;
	ClearSelectionSummary(Prev);
}

void AEWPlayerController::SetItemSelected(AEWItemActor* Item)
{
	if (AEWItemActor* Prev = SelectedItem.Get())
	{
		if (Prev != Item && Prev->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(Prev, false);
		}
	}

	SelectedItem = Item;

	if (Item)
	{
		if (Item->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(Item, true);
		}
		ShowSelectionSummary(Item);
	}
}

void AEWPlayerController::ClearItemSelection()
{
	AEWItemActor* Prev = SelectedItem.Get();
	if (Prev)
	{
		if (Prev->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(Prev, false);
		}
	}

	SelectedItem = nullptr;
	if (Prev)
	{
		ClearSelectionSummary(Prev);
	}
}

void AEWPlayerController::ClearUnitMultiSelection()
{
	for (const TWeakObjectPtr<AEWUnitBase>& Weak : SelectedUnits)
	{
		AEWUnitBase* U = Weak.Get();
		if (!U) continue;

		// DetailUnit과 겹치는 경우엔 HideUnitDetail이 나중에 또 끌 수 있지만 무해 (idempotent).
		if (U->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetSelected(U, false);
		}
	}
	SelectedUnits.Empty();
}

void AEWPlayerController::OnSelectPressed()
{
	if (IsConstructionModeActive())
	{
		return;
	}

	if (IsCursorOverBlockingUI())
	{
		MarkUIClickConsumed();
		return;
	}

	// 기존 박스 셀렉션 먼저 해제
	ClearBoxSelection();

	// 드래그 중엔 박스가 아웃라인을 전담. 기존 커서 호버 상태는 비우고,
	// 드래그 종료 후 PlayerTick이 재평가하도록 HoveredObject를 리셋.
	if (AActor* Prev = HoveredObject)
	{
		if (Prev->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetHovered(Prev, false);
		}
	}
	HoveredObject = nullptr;

	bIsDragSelecting = true;
	bDragMovedBeyondThreshold = false;

	float MX = 0.f, MY = 0.f;
	if (GetMousePosition(MX, MY))
	{
		DragStartScreenPos = FVector2D(MX, MY);
		DragCurrentScreenPos = DragStartScreenPos;
	}
}

void AEWPlayerController::OnSelectReleased()
{
	// BuildClickAction과 SelectAction이 같은 좌클릭을 공유하면,
	// BuildClickAction 처리 뒤의 Select release가 일반 선택으로 흘러가지 않게 막는다.
	if (BuildingConstructionComponent && BuildingConstructionComponent->ConsumeBuildClickIfRecent(GetWorld()))
	{
		bIsDragSelecting = false;
		bDragMovedBeyondThreshold = false;
		return;
	}

	// Build IMC가 BP에서 누락/비활성화되어도 좌클릭 release로 건설을 확정할 수 있게 한다.
	if (IsConstructionModeActive())
	{
		bIsDragSelecting = false;
		bDragMovedBeyondThreshold = false;
		ClearBoxSelection();

		OnBuildClick();

		// 이 release 자체에서 빌드 처리가 끝났으므로 다음 입력까지 소비 플래그를 남기지 않는다.
		if (BuildingConstructionComponent)
		{
			BuildingConstructionComponent->ClearBuildClickConsumed();
		}
		return;
	}

	if (bUIClickConsumed || IsCursorOverBlockingUI())
	{
		bUIClickConsumed = false;
		bIsDragSelecting = false;
		bDragMovedBeyondThreshold = false;
		ClearBoxSelection();
		return;
	}

	if (bPendingAttackMoveCommand)
	{
		bPendingAttackMoveCommand = false;
		bIsDragSelecting = false;
		bDragMovedBeyondThreshold = false;
		ClearBoxSelection();
		IssueAttackMoveCommandUnderCursor();
		return;
	}

	const bool bWasDrag = bIsDragSelecting && bDragMovedBeyondThreshold;

	bIsDragSelecting = false;
	bDragMovedBeyondThreshold = false;

	if (bWasDrag)
	{
		// 박스 후보를 Hero/Units/기타로 분리.
		// 규칙:
		//   - Hero가 박스에 들어오면 Hero 단일 선택(기존 동작).
		//   - Hero가 없고 Unit이 하나라도 있으면 → Unit 다수 선택.
		//     (N==1이면 UnitDetail 패널 + 링. N>=2면 패널은 숨기고 링만 다 켬.)
		//   - Hero/Unit 모두 없으면 → 기존 ResolveBoxSelection로 건물 1개 선택.
		AEWHero* HeroInBox = nullptr;
		TArray<AEWUnitBase*> UnitsInBox;

		for (const TWeakObjectPtr<AActor>& Weak : BoxSelectedActors)
		{
			AActor* A = Weak.Get();
			if (!A) continue;

			if (AEWHero* H = Cast<AEWHero>(A))
			{
				HeroInBox = H; // 박스에 Hero는 한 명만 존재.
			}
			else if (AEWUnitBase* U = Cast<AEWUnitBase>(A))
			{
				UnitsInBox.Add(U);
			}
		}

		if (HeroInBox)
		{
			HideBuildingDetail();
			HideUnitDetail();
			ClearUnitMultiSelection();
			SetHeroSelected(HeroInBox);
		}
		else if (UnitsInBox.Num() >= 1)
		{
			ClearHeroSelection();
			HideBuildingDetail();
			ClearUnitMultiSelection(); // 이전 멀티 선택 링 정리 후 새로 채움.

			if (UnitsInBox.Num() == 1)
			{
				// 단일: 기존 UnitDetail 경로 재사용 ? 링 on + 패널 오픈.
				ShowUnitDetail(UnitsInBox[0]);
				SelectedUnits.Add(UnitsInBox[0]);
				LockCameraToActor(UnitsInBox[0]);
			}
			else
			{
				// 다수: 패널은 숨기고 링만 모두 on. 장래 이동 명령은 SelectedUnits 이터레이션.
				HideUnitDetail();
				for (AEWUnitBase* U : UnitsInBox)
				{
					if (!U) continue;
					if (U->Implements<UEWSelectableInterface>())
					{
						IEWSelectableInterface::Execute_SetSelected(U, true);
					}
					SelectedUnits.Add(U);
				}
				ShowSelectionSummary(UnitsInBox[0]);
				LockCameraToCurrentSelection();
			}
		}
		else
		{
			// 유닛/Hero 없음 → 건물만 남은 경우: 기존 ResolveBoxSelection로 1개 선택.
			if (AActor* Chosen = ResolveBoxSelection(BoxSelectedActors))
			{
				if (AEWBuildingBase* Building = Cast<AEWBuildingBase>(Chosen))
				{
					ClearHeroSelection();
					HideUnitDetail();
					ClearUnitMultiSelection();
					ShowBuildingDetail(Building);
					LockCameraToActor(Building);
				}
			}
			else
			{
				// 박스 비었음 → 상세 패널 닫기 (Hero 선택은 유지).
				HideBuildingDetail();
				HideUnitDetail();
				ClearUnitMultiSelection();
			}
		}

		// 후보 목록 비우기. 최종 링은 위 분기에서 각자 붙였음.
		ClearBoxSelection();
		return;
	}

	// 짧은 클릭 → 기존 단일 셀렉트 동작
	SelectObject();
}

void AEWPlayerController::UpdateBoxHover()
{
	// 박스 사각형 계산 (스크린 좌표)
	const FVector2D Min(FMath::Min(DragStartScreenPos.X, DragCurrentScreenPos.X),
	                    FMath::Min(DragStartScreenPos.Y, DragCurrentScreenPos.Y));
	const FVector2D Max(FMath::Max(DragStartScreenPos.X, DragCurrentScreenPos.X),
	                    FMath::Max(DragStartScreenPos.Y, DragCurrentScreenPos.Y));

	// 현재 박스 내부에 있는 액터 수집 (유닛 + 건물)
	TArray<TWeakObjectPtr<AActor>> NewSet;

	const FGenericTeamId MyTeamId = GetGenericTeamId();

	auto TestAndAdd = [&](AActor* A)
	{
		if (!A) return;
		if (!A->Implements<UEWSelectableInterface>()) return;
		if (!IEWSelectableInterface::Execute_IsSelectable(A)) return;

		// 죽은 유닛 / 파괴된 건물 제외
		if (A->Implements<UEWCombatTargetInterface>() &&
			IEWCombatTargetInterface::Execute_IsCombatTargetDestroyed(A)) return;
		if (AEWUnitBase* Bot = Cast<AEWUnitBase>(A))
		{
			if (Bot->IsUnitDead()) return;
		}

		// 아군만 선택 ? 팀이 없거나(NoTeam) 다른 팀이면 제외
		if (const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(A))
		{
			const FGenericTeamId OtherId = TeamAgent->GetGenericTeamId();
			if (OtherId == FGenericTeamId::NoTeam) return;
			if (OtherId != MyTeamId) return;
		}
		else
		{
			return;
		}

		FVector2D Screen;
		if (!ProjectWorldLocationToScreen(A->GetActorLocation(), Screen)) return;
		if (Screen.X < Min.X || Screen.X > Max.X) return;
		if (Screen.Y < Min.Y || Screen.Y > Max.Y) return;

		NewSet.Emplace(A);
	};

	UWorld* World = GetWorld();
	if (!World) return;

	for (TActorIterator<AEWUnitBase> It(World); It; ++It)
	{
		TestAndAdd(*It);
	}
	for (TActorIterator<AEWBuildingBase> It(World); It; ++It)
	{
		TestAndAdd(*It);
	}
	for (TActorIterator<AEWHero> It(World); It; ++It)
	{
		TestAndAdd(*It);
	}

	// 드래그 중 아웃라인(SetHovered) 갱신 ? 박스에 새로 들어온/빠진 액터에 대해서만 토글.
	// 링(SetSelected)은 Release 시에만 붙는다.

	// 박스에서 빠진 액터 → 아웃라인 OFF.
	for (const TWeakObjectPtr<AActor>& Old : BoxSelectedActors)
	{
		AActor* OldActor = Old.Get();
		if (!OldActor) continue;

		bool bStillIn = false;
		for (const TWeakObjectPtr<AActor>& N : NewSet)
		{
			if (N.Get() == OldActor) { bStillIn = true; break; }
		}
		if (!bStillIn && OldActor->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetHovered(OldActor, false);
		}
	}

	// 박스에 새로 들어온 액터 → 아웃라인 ON.
	for (const TWeakObjectPtr<AActor>& N : NewSet)
	{
		AActor* A = N.Get();
		if (!A) continue;

		bool bWasIn = false;
		for (const TWeakObjectPtr<AActor>& Old : BoxSelectedActors)
		{
			if (Old.Get() == A) { bWasIn = true; break; }
		}
		if (!bWasIn && A->Implements<UEWSelectableInterface>())
		{
			IEWSelectableInterface::Execute_SetHovered(A, true);
		}
	}

	BoxSelectedActors = NewSet;
}

void AEWPlayerController::ClearBoxSelection()
{
	// 박스에 남아있던 액터들의 아웃라인 OFF.
	for (const TWeakObjectPtr<AActor>& W : BoxSelectedActors)
	{
		if (AActor* A = W.Get())
		{
			if (A->Implements<UEWSelectableInterface>())
			{
				IEWSelectableInterface::Execute_SetHovered(A, false);
			}
		}
	}
	BoxSelectedActors.Reset();
}

// EW: DP-SELECT
AActor* AEWPlayerController::ResolveBoxSelection(const TArray<TWeakObjectPtr<AActor>>& Candidates) const
{
	if (Candidates.Num() == 0) return nullptr;

	// 스크린 X 좌표(없으면 월드 X 폴백). 정렬 키로 사용.
	auto GetScreenX = [this](AActor* A) -> float
	{
		if (!A) return TNumericLimits<float>::Max();
		FVector2D Screen;
		if (ProjectWorldLocationToScreen(A->GetActorLocation(), Screen))
		{
			return Screen.X;
		}
		return A->GetActorLocation().X;
	};

	// 카테고리별로 분류. EWHero는 AEWUnitBase/AEWBuildingBase와 별도 계층.
	AEWHero* FoundHero = nullptr;
	TArray<AEWUnitBase*> Units;
	TArray<AEWCityBase*> Cities;
	TArray<AEWBuildingBase*> OtherBuildings;

	for (const TWeakObjectPtr<AActor>& W : Candidates)
	{
		AActor* A = W.Get();
		if (!A) continue;

		if (AEWHero* Hero = Cast<AEWHero>(A))
		{
			FoundHero = Hero; // Hero는 사실상 1명이라고 가정.
			continue;
		}
		if (AEWUnitBase* Unit = Cast<AEWUnitBase>(A))
		{
			Units.Add(Unit);
			continue;
		}
		if (AEWCityBase* City = Cast<AEWCityBase>(A))
		{
			Cities.Add(City);
			continue;
		}
		if (AEWBuildingBase* Building = Cast<AEWBuildingBase>(A))
		{
			OtherBuildings.Add(Building);
			continue;
		}
	}

	// Rule 1: Hero
	if (FoundHero) return FoundHero;

	// Rule 2: Unit 중 가장 왼쪽
	if (Units.Num() > 0)
	{
		Units.Sort([&GetScreenX](AEWUnitBase& A, AEWUnitBase& B)
		{
			return GetScreenX(&A) < GetScreenX(&B);
		});
		return Units[0];
	}

	// Rule 3: City 중 가장 왼쪽
	if (Cities.Num() > 0)
	{
		Cities.Sort([&GetScreenX](AEWCityBase& A, AEWCityBase& B)
		{
			return GetScreenX(&A) < GetScreenX(&B);
		});
		return Cities[0];
	}

	// Rule 4 + 5: 일반 건물만 남음. 클래스별로 묶어 최다 그룹에서 가장 왼쪽을 고름.
	// 동수(Rule 5, 각 1개씩 포함)면 동수 그룹들의 모든 건물 중 가장 왼쪽.
	if (OtherBuildings.Num() > 0)
	{
		TMap<UClass*, TArray<AEWBuildingBase*>> Groups;
		for (AEWBuildingBase* B : OtherBuildings)
		{
			if (B) Groups.FindOrAdd(B->GetClass()).Add(B);
		}

		int32 MaxCount = 0;
		for (const auto& Pair : Groups)
		{
			MaxCount = FMath::Max(MaxCount, Pair.Value.Num());
		}

		TArray<AEWBuildingBase*> BestCandidates;
		for (const auto& Pair : Groups)
		{
			if (Pair.Value.Num() == MaxCount)
			{
				BestCandidates.Append(Pair.Value);
			}
		}

		if (BestCandidates.Num() > 0)
		{
			BestCandidates.Sort([&GetScreenX](AEWBuildingBase& A, AEWBuildingBase& B)
			{
				return GetScreenX(&A) < GetScreenX(&B);
			});
			return BestCandidates[0];
		}
	}

	return nullptr;
}
