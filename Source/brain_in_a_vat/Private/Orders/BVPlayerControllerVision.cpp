#include "EW/Orders/BVPlayerController.h"
#include "EW/Hero/BVHero.h"
#include "EngineUtils.h"
#include "EW/Forces/BVUnitBase.h"
#include "EW/Contracts/BVCollision.h"
#include "EW/City/BVBuildingBase.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/Widget.h"
#include "Components/WidgetComponent.h"
#include "Engine/Canvas.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "EW/Contracts/BVSelectableInterface.h"
#include "EW/Contracts/BVUnitInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "EW/City/BVCityBase.h"

// EW: DP-FOG
void ABVPlayerController::UpdateFogOfWar()
{
	if (!RT_Discovered || !RT_Vision || !VisionBrushMaterial) return;

	UKismetRenderingLibrary::ClearRenderTarget2D(this, RT_Vision, FLinearColor::Black);

	struct FVisionTarget
	{
		AActor* TargetActor;
		float Radius;
	};

	TArray<FVisionTarget> VisionProviders;

	if (HeroCharacter)
	{
		if (IBVUnitInterface* HeroUnit = Cast<IBVUnitInterface>(HeroCharacter))
		{
			if (!HeroUnit->IsUnitDead())
			{
				VisionProviders.Add({HeroCharacter, HeroUnit->GetUnitVisionRadius()});
			}
		}
	}

	for (TActorIterator<ABVBuildingBase> It(GetWorld()); It; ++It)
	{
		if (It->GetGenericTeamId() == GetGenericTeamId() && !It->bIsDestroyed)
		{
			VisionProviders.Add({*It, It->VisionRadius});
		}
	}

	for (TActorIterator<ABVUnitBase> It(GetWorld()); It; ++It)
	{
		IBVUnitInterface* Unit = Cast<IBVUnitInterface>(*It);
		if (It->GetGenericTeamId() == GetGenericTeamId() && Unit && !Unit->IsUnitDead())
		{
			VisionProviders.Add({*It, Unit->GetUnitVisionRadius()});
		}
	}

	UpdateCityDiscoveryByPlayerProximity();

	// 1. Draw to RT_Vision
	UCanvas* CanvasVision;
	FVector2D SizeVision;
	FDrawToRenderTargetContext ContextVision;

	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, RT_Vision, CanvasVision, SizeVision, ContextVision);
	if (CanvasVision)
	{
		for (const FVisionTarget& Provider : VisionProviders)
		{
			FVector Loc = Provider.TargetActor->GetActorLocation();
			float NormalizedX = ((Loc.X - MapCenter.X) / MapSize) + 0.5f;
			float NormalizedY = ((Loc.Y - MapCenter.Y) / MapSize) + 0.5f;

			// 브러시는 원이 사각형에 inscribed 되는 머티리얼이라, 한 변 = 지름(2R) 이어야 한다.
			float BrushSize = (Provider.Radius * 2.0f / MapSize) * SizeVision.X;
			FVector2D BrushExtent(BrushSize, BrushSize);
			FVector2D BrushOffset(BrushSize / 2.0f, BrushSize / 2.0f);

			FVector2D DrawPos(NormalizedX * SizeVision.X, NormalizedY * SizeVision.Y);
			FVector2D FinalPos = DrawPos - BrushOffset;

			CanvasVision->K2_DrawMaterial(
				VisionBrushMaterial, FinalPos, BrushExtent,
				FVector2D::ZeroVector, FVector2D::UnitVector, 0.0f, FVector2D(0.5f, 0.5f)
			);
		}
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, ContextVision);

	// 2. Draw to RT_Discovered
	UCanvas* CanvasDiscovered;
	FVector2D SizeDiscovered;
	FDrawToRenderTargetContext ContextDiscovered;

	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(this, RT_Discovered, CanvasDiscovered, SizeDiscovered, ContextDiscovered);
	if (CanvasDiscovered)
	{
		for (const FVisionTarget& Provider : VisionProviders)
		{
			FVector Loc = Provider.TargetActor->GetActorLocation();
			float NormalizedX = ((Loc.X - MapCenter.X) / MapSize) + 0.5f;
			float NormalizedY = ((Loc.Y - MapCenter.Y) / MapSize) + 0.5f;

			// RT_Vision과 동일하게 지름 기준
			float BrushSize = (Provider.Radius * 2.0f / MapSize) * SizeDiscovered.X;
			FVector2D BrushExtent(BrushSize, BrushSize);
			FVector2D BrushOffset(BrushSize / 2.0f, BrushSize / 2.0f);

			FVector2D DrawPos(NormalizedX * SizeDiscovered.X, NormalizedY * SizeDiscovered.Y);
			FVector2D FinalPos = DrawPos - BrushOffset;

			CanvasDiscovered->K2_DrawMaterial(
				VisionBrushMaterial, FinalPos, BrushExtent,
				FVector2D::ZeroVector, FVector2D::UnitVector, 0.0f, FVector2D(0.5f, 0.5f)
			);
		}
	}
	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(this, ContextDiscovered);

	// 적 건물 숨기기
	for (TActorIterator<ABVBuildingBase> It(GetWorld()); It; ++It)
	{
		// 아군이 아닌 '적(Hostile)' 건물만 검사합니다.
		if (It->GetGenericTeamId() != GetGenericTeamId() && !It->bIsDestroyed)
		{
			bool bIsVisible = false;

			// 모든 아군의 시야 반경과 적 건물의 거리를 비교
			for (const FVisionTarget& Provider : VisionProviders)
			{
				float Distance = FVector::Distance(It->GetActorLocation(), Provider.TargetActor->GetActorLocation());
				if (Distance <= Provider.Radius)
				{
					bIsVisible = true; // 단 한 명의 아군이라도 보고 있다면 시야 확보!
					break;
				}
			}

			// 위젯 끄기/켜기 (Tab 전역 토글과 AND)
			if (It->OverheadWidgetComponent)
			{
				It->OverheadWidgetComponent->SetVisibility(bIsVisible && bOverheadWidgetsVisible);
			}
			It->SetActorHiddenInGame(!bIsVisible);
		}
	}

	// 적 유닛 숨기기
	for (TActorIterator<ABVUnitBase> It(GetWorld()); It; ++It)
	{
		// 아군이 아닌 '적(Hostile)' 유닛만 검사합니다.
		if (It->GetGenericTeamId() != GetGenericTeamId() && !It->IsUnitDead())
		{
			bool bIsVisible = false;

			for (const FVisionTarget& Provider : VisionProviders)
			{
				float Distance = FVector::Distance(It->GetActorLocation(), Provider.TargetActor->GetActorLocation());
				if (Distance <= Provider.Radius)
				{
					bIsVisible = true;
					break;
				}
			}

			// 위젯 끄기/켜기 (Tab 전역 토글과 AND)
			if (It->OverheadWidgetComponent)
			{
				It->OverheadWidgetComponent->SetVisibility(bIsVisible && bOverheadWidgetsVisible);
			}

			It->SetActorHiddenInGame(!bIsVisible);
		}
		else if (It->GetGenericTeamId() == GetGenericTeamId() && !It->IsUnitDead())
		{
			// 아군 유닛: 항상 액터는 보이고, 위젯만 Tab 토글에 따른다
			if (It->OverheadWidgetComponent)
			{
				It->OverheadWidgetComponent->SetVisibility(bOverheadWidgetsVisible);
			}
			It->SetActorHiddenInGame(false);
		}
	}
}

void ABVPlayerController::UpdateCityDiscoveryByPlayerProximity()
{
	if (!HeroCharacter || CityDiscoveryProximityRadius <= 0.0f)
	{
		return;
	}

	const FVector PlayerLocation = HeroCharacter->GetActorLocation();
	const float DiscoveryRadiusSq = FMath::Square(CityDiscoveryProximityRadius);

	for (TActorIterator<ABVCityBase> It(GetWorld()); It; ++It)
	{
		ABVCityBase* City = *It;
		if (!City || City->bDiscoveredByPlayer)
		{
			continue;
		}

		const float DistSq = FVector::DistSquared2D(PlayerLocation, City->GetActorLocation());
		if (DistSq <= DiscoveryRadiusSq)
		{
			City->MarkDiscoveredByPlayer();
		}
	}
}
