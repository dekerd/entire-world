#include "EW/Hud/BVMinimapWidget.h"

#include "EW/Orders/BVPlayerController.h"
#include "EW/Camera/BVMinimapCaptureActor.h"
#include "EW/Camera/BVRTSCameraPawn.h"
#include "EW/City/BVCityBase.h"
#include "EW/Construction/BVBuildingBase.h"
#include "Brushes/SlateColorBrush.h"
#include "EW/Forces/BVUnitBase.h"
#include "Engine/Texture.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericTeamAgentInterface.h"
#include "InputCoreTypes.h"
#include "EW/Contracts/BVCombatTargetInterface.h"
#include "EW/Hero/BVHero.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Rendering/DrawElements.h"

namespace
{
	FVector2D ApplyMinimapOrientation(const FVector2D& Normalized, EBVMinimapOrientation Orientation)
	{
		switch (Orientation)
		{
		case EBVMinimapOrientation::Rotate90Clockwise:
			return FVector2D(1.f - Normalized.Y, Normalized.X);
		case EBVMinimapOrientation::Rotate90CounterClockwise:
			return FVector2D(Normalized.Y, 1.f - Normalized.X);
		case EBVMinimapOrientation::Rotate180:
			return FVector2D(1.f - Normalized.X, 1.f - Normalized.Y);
		default:
			return Normalized;
		}
	}

	FVector2D RemoveMinimapOrientation(const FVector2D& Oriented, EBVMinimapOrientation Orientation)
	{
		switch (Orientation)
		{
		case EBVMinimapOrientation::Rotate90Clockwise:
			return FVector2D(Oriented.Y, 1.f - Oriented.X);
		case EBVMinimapOrientation::Rotate90CounterClockwise:
			return FVector2D(1.f - Oriented.Y, Oriented.X);
		case EBVMinimapOrientation::Rotate180:
			return FVector2D(1.f - Oriented.X, 1.f - Oriented.Y);
		default:
			return Oriented;
		}
	}

	float GetMinimapOrientationAngleRadians(EBVMinimapOrientation Orientation)
	{
		switch (Orientation)
		{
		case EBVMinimapOrientation::Rotate90Clockwise:
			return HALF_PI;
		case EBVMinimapOrientation::Rotate90CounterClockwise:
			return -HALF_PI;
		case EBVMinimapOrientation::Rotate180:
			return PI;
		default:
			return 0.f;
		}
	}
}

void UBVMinimapWidget::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshTrackedActors();
	UpdateDiscoveredTerrainMaterial();
}

void UBVMinimapWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	TimeSinceLastRefresh += InDeltaTime;
	if (TimeSinceLastRefresh >= RefreshInterval)
	{
		TimeSinceLastRefresh = 0.f;
		RefreshTrackedActors();
	}

	UpdateDiscoveredTerrainMaterial();
}

int32 UBVMinimapWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	int32 CurrentLayer = Super::NativePaint(
		Args,
		AllottedGeometry,
		MyCullingRect,
		OutDrawElements,
		LayerId,
		InWidgetStyle,
		bParentEnabled);

	const FVector2D LocalSize = AllottedGeometry.GetLocalSize();
	FVector2D MapTopLeft;
	FVector2D MapDrawSize;
	if (!GetMapRect(LocalSize, MapTopLeft, MapDrawSize))
	{
		return CurrentLayer;
	}

	const FPaintGeometry MapGeometry = AllottedGeometry.ToPaintGeometry(
		MapDrawSize,
		FSlateLayoutTransform(MapTopLeft));
	const FPaintGeometry OrientedMapGeometry = MakeMapPaintGeometry(AllottedGeometry, MapTopLeft, MapDrawSize);

	FSlateColorBrush BackgroundBrush(BackgroundColor);
	FSlateDrawElement::MakeBox(
		OutDrawElements,
		++CurrentLayer,
		MapGeometry,
		&BackgroundBrush,
		ESlateDrawEffect::None,
		BackgroundColor);

	bool bDrewTerrainThroughMask = false;
	if (bDrawDiscoveredFogTexture && DiscoveredTerrainMID)
	{
		FSlateBrush TerrainMaskBrush;
		TerrainMaskBrush.SetResourceObject(DiscoveredTerrainMID);
		TerrainMaskBrush.ImageSize = MapDrawSize;
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			++CurrentLayer,
			OrientedMapGeometry,
			&TerrainMaskBrush,
			ESlateDrawEffect::None,
			FLinearColor::White);
		bDrewTerrainThroughMask = true;
	}
	else if (BackgroundTexture)
	{
		FSlateBrush TextureBrush;
		TextureBrush.SetResourceObject(BackgroundTexture);
		TextureBrush.ImageSize = MapDrawSize;
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			++CurrentLayer,
			OrientedMapGeometry,
			&TextureBrush,
			ESlateDrawEffect::None,
			FLinearColor::White);
	}

	if (bDrawDiscoveredFogTexture && !bDrewTerrainThroughMask && bDrawRawDiscoveredFogMaskWhenNoTerrainMaterial)
	{
		if (const ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetOwningPlayer()))
		{
			if (BVPC->RT_Discovered)
			{
				FSlateBrush FogBrush;
				FogBrush.SetResourceObject(BVPC->RT_Discovered);
				FogBrush.ImageSize = MapDrawSize;
				FSlateDrawElement::MakeBox(
					OutDrawElements,
					++CurrentLayer,
					OrientedMapGeometry,
					&FogBrush,
					ESlateDrawEffect::None,
					FLinearColor::White);
			}
		}
	}

	FSlateColorBrush MarkerBrush(FLinearColor::White);
	for (const FBVMinimapMarker& Marker : CachedMarkers)
	{
		if (!Marker.Actor.IsValid())
		{
			continue;
		}

		const FVector2D MarkerLocal = WorldToMinimapLocal(
			FVector(Marker.WorldLocation.X, Marker.WorldLocation.Y, 0.f),
			LocalSize);

		if (!IsLocalPositionInsideMap(MarkerLocal, LocalSize))
		{
			continue;
		}

		const float MarkerSize = GetMarkerSize(Marker);
		const FVector2D MarkerDrawSize(MarkerSize, MarkerSize);
		const FVector2D MarkerTopLeft = MarkerLocal - MarkerDrawSize * 0.5f;

		FSlateDrawElement::MakeBox(
			OutDrawElements,
			++CurrentLayer,
			AllottedGeometry.ToPaintGeometry(MarkerDrawSize, FSlateLayoutTransform(MarkerTopLeft)),
			&MarkerBrush,
			ESlateDrawEffect::None,
			GetMarkerColor(Marker));
	}

	if (bDrawCameraBounds)
	{
		TArray<FVector2D> CameraWorldCorners;
		if (GetCameraWorldCorners(CameraWorldCorners) && CameraWorldCorners.Num() >= 4)
		{
			TArray<FVector2D> CameraLocalCorners;
			CameraLocalCorners.Reserve(CameraWorldCorners.Num() + 1);
			for (const FVector2D& WorldCorner : CameraWorldCorners)
			{
				CameraLocalCorners.Add(WorldToMinimapLocal(FVector(WorldCorner.X, WorldCorner.Y, 0.f), LocalSize));
			}
			const FVector2D FirstCorner = CameraLocalCorners[0];
			CameraLocalCorners.Add(FirstCorner);

			FSlateDrawElement::MakeLines(
				OutDrawElements,
				++CurrentLayer,
				AllottedGeometry.ToPaintGeometry(),
				CameraLocalCorners,
				ESlateDrawEffect::None,
				CameraBoundsColor,
				true,
				CameraBoundsThickness);
		}
	}

	if (BorderThickness > 0.f)
	{
		FSlateColorBrush BorderBrush(BorderColor);
		const float T = BorderThickness;
		const FVector2D HorizontalSize(MapDrawSize.X, T);
		const FVector2D VerticalSize(T, MapDrawSize.Y);

		FSlateDrawElement::MakeBox(
			OutDrawElements,
			++CurrentLayer,
			AllottedGeometry.ToPaintGeometry(HorizontalSize, FSlateLayoutTransform(MapTopLeft)),
			&BorderBrush,
			ESlateDrawEffect::None,
			BorderColor);
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			CurrentLayer,
			AllottedGeometry.ToPaintGeometry(HorizontalSize, FSlateLayoutTransform(MapTopLeft + FVector2D(0.f, MapDrawSize.Y - T))),
			&BorderBrush,
			ESlateDrawEffect::None,
			BorderColor);
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			CurrentLayer,
			AllottedGeometry.ToPaintGeometry(VerticalSize, FSlateLayoutTransform(MapTopLeft)),
			&BorderBrush,
			ESlateDrawEffect::None,
			BorderColor);
		FSlateDrawElement::MakeBox(
			OutDrawElements,
			CurrentLayer,
			AllottedGeometry.ToPaintGeometry(VerticalSize, FSlateLayoutTransform(MapTopLeft + FVector2D(MapDrawSize.X - T, 0.f))),
			&BorderBrush,
			ESlateDrawEffect::None,
			BorderColor);
	}

	return CurrentLayer;
}

FReply UBVMinimapWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bClickMovesCamera || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	const FVector2D LocalPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
	if (!IsLocalPositionInsideMap(LocalPosition, InGeometry.GetLocalSize()))
	{
		return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	}

	bIsDraggingCamera = true;
	MoveCameraToLocalPosition(LocalPosition, InGeometry.GetLocalSize());

	return FReply::Handled().CaptureMouse(TakeWidget());
}

FReply UBVMinimapWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDraggingCamera && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bIsDraggingCamera = false;
		return FReply::Handled().ReleaseMouseCapture();
	}

	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UBVMinimapWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bIsDraggingCamera && InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
	{
		const FVector2D LocalPosition = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		if (IsLocalPositionInsideMap(LocalPosition, InGeometry.GetLocalSize()))
		{
			MoveCameraToLocalPosition(LocalPosition, InGeometry.GetLocalSize());
		}

		return FReply::Handled();
	}

	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

void UBVMinimapWidget::RefreshTrackedActors()
{
	CachedMarkers.Reset();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<ABVHero> It(World); It; ++It)
	{
		ABVHero* Hero = *It;
		if (!ShouldTrackActor(Hero, Hero->TeamType, EBVMinimapMarkerType::Hero))
		{
			continue;
		}

		FBVMinimapMarker Marker;
		Marker.Actor = Hero;
		Marker.WorldLocation = FVector2D(Hero->GetActorLocation().X, Hero->GetActorLocation().Y);
		Marker.Team = Hero->TeamType;
		Marker.Type = EBVMinimapMarkerType::Hero;
		CachedMarkers.Add(Marker);
	}

	for (TActorIterator<ABVUnitBase> It(World); It; ++It)
	{
		ABVUnitBase* Unit = *It;
		const EBVTeam UnitTeam = static_cast<EBVTeam>(Unit->GetGenericTeamId().GetId());
		if (!ShouldTrackActor(Unit, UnitTeam, EBVMinimapMarkerType::Unit))
		{
			continue;
		}

		FBVMinimapMarker Marker;
		Marker.Actor = Unit;
		Marker.WorldLocation = FVector2D(Unit->GetActorLocation().X, Unit->GetActorLocation().Y);
		Marker.Team = UnitTeam;
		Marker.Type = EBVMinimapMarkerType::Unit;
		CachedMarkers.Add(Marker);
	}

	for (TActorIterator<ABVBuildingBase> It(World); It; ++It)
	{
		ABVBuildingBase* Building = *It;
		const EBVTeam BuildingTeam = static_cast<EBVTeam>(Building->GetGenericTeamId().GetId());
		const EBVMinimapMarkerType MarkerType = Building->IsA<ABVCityBase>()
			? EBVMinimapMarkerType::City
			: EBVMinimapMarkerType::Building;

		if (!ShouldTrackActor(Building, BuildingTeam, MarkerType))
		{
			continue;
		}

		FBVMinimapMarker Marker;
		Marker.Actor = Building;
		Marker.WorldLocation = FVector2D(Building->GetActorLocation().X, Building->GetActorLocation().Y);
		Marker.Team = BuildingTeam;
		Marker.Type = MarkerType;
		CachedMarkers.Add(Marker);
	}
}

void UBVMinimapWidget::UpdateDiscoveredTerrainMaterial()
{
	if (!bDrawDiscoveredFogTexture || !DiscoveredTerrainMaterial)
	{
		DiscoveredTerrainMID = nullptr;
		return;
	}

	UTexture* ResolvedTerrainTexture = GetResolvedTerrainTexture();
	if (!ResolvedTerrainTexture)
	{
		DiscoveredTerrainMID = nullptr;
		return;
	}

	ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetOwningPlayer());
	if (!BVPC || !BVPC->RT_Discovered)
	{
		DiscoveredTerrainMID = nullptr;
		return;
	}

	if (!DiscoveredTerrainMID)
	{
		DiscoveredTerrainMID = UMaterialInstanceDynamic::Create(DiscoveredTerrainMaterial, this);
	}

	if (!DiscoveredTerrainMID)
	{
		return;
	}

	DiscoveredTerrainMID->SetTextureParameterValue(TerrainTextureParamName, ResolvedTerrainTexture);
	DiscoveredTerrainMID->SetTextureParameterValue(DiscoveredMaskTextureParamName, BVPC->RT_Discovered);
}

UTexture* UBVMinimapWidget::GetResolvedTerrainTexture()
{
	if (TerrainTexture)
	{
		return TerrainTexture.Get();
	}

	if (bUseMinimapCaptureActorWhenTerrainTextureIsMissing)
	{
		if (ABVMinimapCaptureActor* CaptureActor = FindMinimapCaptureActor())
		{
			if (UTextureRenderTarget2D* RenderTarget = CaptureActor->GetRenderTarget())
			{
				return RenderTarget;
			}
		}
	}

	return BackgroundTexture.Get();
}

ABVMinimapCaptureActor* UBVMinimapWidget::FindMinimapCaptureActor()
{
	if (CachedCaptureActor.IsValid())
	{
		return CachedCaptureActor.Get();
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<ABVMinimapCaptureActor> It(World); It; ++It)
	{
		CachedCaptureActor = *It;
		return *It;
	}

	return nullptr;
}

FPaintGeometry UBVMinimapWidget::MakeMapPaintGeometry(
	const FGeometry& AllottedGeometry,
	const FVector2D& MapTopLeft,
	const FVector2D& MapDrawSize) const
{
	const float AngleRadians = GetMinimapOrientationAngleRadians(MapOrientation);
	if (FMath::IsNearlyZero(AngleRadians))
	{
		return AllottedGeometry.ToPaintGeometry(MapDrawSize, FSlateLayoutTransform(MapTopLeft));
	}

	return AllottedGeometry.ToPaintGeometry(
		MapDrawSize,
		FSlateLayoutTransform(MapTopLeft),
		FSlateRenderTransform(FQuat2D(AngleRadians)),
		FVector2D(0.5f, 0.5f));
}

FVector2D UBVMinimapWidget::WorldToMinimapLocal(const FVector& WorldLocation, const FVector2D& LocalSize) const
{
	FVector2D MapTopLeft;
	FVector2D MapDrawSize;
	if (!GetMapRect(LocalSize, MapTopLeft, MapDrawSize))
	{
		return FVector2D::ZeroVector;
	}

	const FVector2D Center = GetResolvedMapCenter();
	const float Size = GetResolvedMapSize();

	float NormalizedX = ((WorldLocation.X - Center.X) / Size) + 0.5f;
	float NormalizedY = ((WorldLocation.Y - Center.Y) / Size) + 0.5f;
	FVector2D Normalized = ApplyMinimapOrientation(FVector2D(NormalizedX, NormalizedY), MapOrientation);
	if (bFlipYAxis)
	{
		Normalized.Y = 1.f - Normalized.Y;
	}

	return MapTopLeft + FVector2D(Normalized.X * MapDrawSize.X, Normalized.Y * MapDrawSize.Y);
}

FVector UBVMinimapWidget::MinimapLocalToWorld(const FVector2D& LocalPosition, const FVector2D& LocalSize) const
{
	FVector2D MapTopLeft;
	FVector2D MapDrawSize;
	if (!GetMapRect(LocalSize, MapTopLeft, MapDrawSize))
	{
		return FVector::ZeroVector;
	}

	const FVector2D Center = GetResolvedMapCenter();
	const float Size = GetResolvedMapSize();

	FVector2D Normalized = (LocalPosition - MapTopLeft) / MapDrawSize;
	Normalized.X = FMath::Clamp(Normalized.X, 0.f, 1.f);
	Normalized.Y = FMath::Clamp(Normalized.Y, 0.f, 1.f);
	if (bFlipYAxis)
	{
		Normalized.Y = 1.f - Normalized.Y;
	}
	Normalized = RemoveMinimapOrientation(Normalized, MapOrientation);

	return FVector(
		Center.X + (Normalized.X - 0.5f) * Size,
		Center.Y + (Normalized.Y - 0.5f) * Size,
		0.f);
}

FVector2D UBVMinimapWidget::GetResolvedMapCenter() const
{
	if (bUsePlayerControllerFogSettings)
	{
		if (const ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetOwningPlayer()))
		{
			return BVPC->MapCenter;
		}
	}

	return MapCenter;
}

float UBVMinimapWidget::GetResolvedMapSize() const
{
	if (bUsePlayerControllerFogSettings)
	{
		if (const ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetOwningPlayer()))
		{
			return FMath::Max(BVPC->MapSize, 1.f);
		}
	}

	return FMath::Max(MapSize, 1.f);
}

EBVTeam UBVMinimapWidget::GetViewerTeam() const
{
	if (const ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetOwningPlayer()))
	{
		return static_cast<EBVTeam>(BVPC->GetGenericTeamId().GetId());
	}

	return EBVTeam::Player;
}

bool UBVMinimapWidget::ShouldTrackActor(AActor* Actor, EBVTeam ActorTeam, EBVMinimapMarkerType MarkerType) const
{
	if (!IsValid(Actor) || Actor->IsActorBeingDestroyed())
	{
		return false;
	}

	if (Actor->GetClass()->ImplementsInterface(UBVCombatTargetInterface::StaticClass()))
	{
		if (IBVCombatTargetInterface::Execute_IsCombatTargetDestroyed(Actor))
		{
			return false;
		}
	}

	if (MarkerType == EBVMinimapMarkerType::City && bHideUndiscoveredCities)
	{
		if (const ABVCityBase* City = Cast<ABVCityBase>(Actor))
		{
			if (!City->bDiscoveredByPlayer)
			{
				return false;
			}
		}
	}

	const EBVTeam ViewerTeam = GetViewerTeam();
	if (bHideHiddenHostileActors && ActorTeam != ViewerTeam && Actor->IsHidden())
	{
		return false;
	}

	return true;
}

FLinearColor UBVMinimapWidget::GetMarkerColor(const FBVMinimapMarker& Marker) const
{
	if (Marker.Type == EBVMinimapMarkerType::Hero)
	{
		return HeroColor;
	}

	if (Marker.Team == EBVTeam::Neutral)
	{
		return NeutralColor;
	}

	return Marker.Team == GetViewerTeam() ? FriendlyColor : HostileColor;
}

float UBVMinimapWidget::GetMarkerSize(const FBVMinimapMarker& Marker) const
{
	switch (Marker.Type)
	{
	case EBVMinimapMarkerType::Hero:
		return HeroMarkerSize;
	case EBVMinimapMarkerType::Building:
	case EBVMinimapMarkerType::City:
		return BuildingMarkerSize;
	default:
		return UnitMarkerSize;
	}
}

bool UBVMinimapWidget::GetMapRect(const FVector2D& LocalSize, FVector2D& OutTopLeft, FVector2D& OutSize) const
{
	if (LocalSize.X <= 1.f || LocalSize.Y <= 1.f)
	{
		return false;
	}

	if (bForceSquareMap)
	{
		const float Size = FMath::Min(LocalSize.X, LocalSize.Y);
		OutSize = FVector2D(Size, Size);
		OutTopLeft = (LocalSize - OutSize) * 0.5f;
		return true;
	}

	OutTopLeft = FVector2D::ZeroVector;
	OutSize = LocalSize;
	return true;
}

bool UBVMinimapWidget::IsLocalPositionInsideMap(const FVector2D& LocalPosition, const FVector2D& LocalSize) const
{
	FVector2D MapTopLeft;
	FVector2D MapDrawSize;
	if (!GetMapRect(LocalSize, MapTopLeft, MapDrawSize))
	{
		return false;
	}

	return LocalPosition.X >= MapTopLeft.X &&
		LocalPosition.Y >= MapTopLeft.Y &&
		LocalPosition.X <= MapTopLeft.X + MapDrawSize.X &&
		LocalPosition.Y <= MapTopLeft.Y + MapDrawSize.Y;
}

void UBVMinimapWidget::MoveCameraToLocalPosition(const FVector2D& LocalPosition, const FVector2D& LocalSize) const
{
	if (!bClickMovesCamera)
	{
		return;
	}

	ABVRTSCameraPawn* CameraPawn = nullptr;
	if (APlayerController* PC = GetOwningPlayer())
	{
		CameraPawn = Cast<ABVRTSCameraPawn>(PC->GetPawn());
	}

	if (!CameraPawn)
	{
		return;
	}

	if (const ABVPlayerController* BVPC = Cast<ABVPlayerController>(GetOwningPlayer()))
	{
		CameraPawn->JumpToLocationWithSpeed(
			MinimapLocalToWorld(LocalPosition, LocalSize),
			BVPC->GetMinimapCameraMoveSpeed());
	}
	else
	{
		CameraPawn->JumpToLocation(MinimapLocalToWorld(LocalPosition, LocalSize));
	}
}

bool UBVMinimapWidget::GetCameraWorldCorners(TArray<FVector2D>& OutWorldCorners) const
{
	OutWorldCorners.Reset();

	APlayerController* PC = GetOwningPlayer();
	if (!PC)
	{
		return false;
	}

	int32 ViewportX = 0;
	int32 ViewportY = 0;
	PC->GetViewportSize(ViewportX, ViewportY);
	if (ViewportX <= 0 || ViewportY <= 0)
	{
		return false;
	}

	const FVector2D ScreenCorners[4] = {
		FVector2D(0.f, 0.f),
		FVector2D(static_cast<float>(ViewportX), 0.f),
		FVector2D(static_cast<float>(ViewportX), static_cast<float>(ViewportY)),
		FVector2D(0.f, static_cast<float>(ViewportY))
	};

	for (const FVector2D& ScreenCorner : ScreenCorners)
	{
		FVector WorldOrigin;
		FVector WorldDirection;
		if (!PC->DeprojectScreenPositionToWorld(ScreenCorner.X, ScreenCorner.Y, WorldOrigin, WorldDirection))
		{
			return false;
		}

		if (FMath::IsNearlyZero(WorldDirection.Z))
		{
			return false;
		}

		const float T = -WorldOrigin.Z / WorldDirection.Z;
		const FVector WorldPoint = WorldOrigin + WorldDirection * T;
		OutWorldCorners.Add(FVector2D(WorldPoint.X, WorldPoint.Y));
	}

	return OutWorldCorners.Num() == 4;
}
