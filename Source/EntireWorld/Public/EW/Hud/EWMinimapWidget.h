#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "EW/Contracts/EWTeam.h"
#include "Input/Events.h"
#include "Input/Reply.h"
#include "EWMinimapWidget.generated.h"

class UTexture;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class AEWMinimapCaptureActor;

UENUM(BlueprintType)
enum class EEWMinimapMarkerType : uint8
{
	Hero,
	Unit,
	Building,
	City
};

UENUM(BlueprintType)
enum class EEWMinimapOrientation : uint8
{
	Normal,
	Rotate90Clockwise,
	Rotate90CounterClockwise,
	Rotate180
};

struct FEWMinimapMarker
{
	TWeakObjectPtr<AActor> Actor;
	FVector2D WorldLocation = FVector2D::ZeroVector;
	EEWTeam Team = EEWTeam::Neutral;
	EEWMinimapMarkerType Type = EEWMinimapMarkerType::Unit;
};

UCLASS()
class ENTIREWORLD_API UEWMinimapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled) const override;

	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION(BlueprintCallable, Category = "Minimap")
	void RefreshTrackedActors();

	UFUNCTION(BlueprintPure, Category = "Minimap")
	FVector2D WorldToMinimapLocal(const FVector& WorldLocation, const FVector2D& LocalSize) const;

	UFUNCTION(BlueprintPure, Category = "Minimap")
	FVector MinimapLocalToWorld(const FVector2D& LocalPosition, const FVector2D& LocalSize) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	bool bUsePlayerControllerFogSettings = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	FVector2D MapCenter = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map", meta=(ClampMin="1.0"))
	float MapSize = 10000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	bool bForceSquareMap = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	bool bFlipYAxis = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	EEWMinimapOrientation MapOrientation = EEWMinimapOrientation::Rotate90CounterClockwise;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	TObjectPtr<UTexture> BackgroundTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	bool bDrawDiscoveredFogTexture = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	bool bDrawRawDiscoveredFogMaskWhenNoTerrainMaterial = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Terrain")
	TObjectPtr<UTexture> TerrainTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Terrain")
	bool bUseMinimapCaptureActorWhenTerrainTextureIsMissing = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Terrain")
	TObjectPtr<UMaterialInterface> DiscoveredTerrainMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Terrain")
	FName TerrainTextureParamName = TEXT("TerrainTexture");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Terrain")
	FName DiscoveredMaskTextureParamName = TEXT("DiscoveredMaskTexture");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	FLinearColor BackgroundColor = FLinearColor(0.015f, 0.025f, 0.035f, 0.9f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map")
	FLinearColor BorderColor = FLinearColor(0.95f, 0.73f, 0.35f, 0.9f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Map", meta=(ClampMin="0.0"))
	float BorderThickness = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers", meta=(ClampMin="0.01"))
	float RefreshInterval = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	bool bHideHiddenHostileActors = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	bool bHideUndiscoveredCities = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers", meta=(ClampMin="1.0"))
	float HeroMarkerSize = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers", meta=(ClampMin="1.0"))
	float UnitMarkerSize = 4.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers", meta=(ClampMin="1.0"))
	float BuildingMarkerSize = 6.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	FLinearColor HeroColor = FLinearColor(1.f, 0.92f, 0.45f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	FLinearColor FriendlyColor = FLinearColor(0.2f, 0.95f, 0.45f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	FLinearColor HostileColor = FLinearColor(1.f, 0.2f, 0.2f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Markers")
	FLinearColor NeutralColor = FLinearColor(0.35f, 0.7f, 1.f, 1.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Camera")
	bool bDrawCameraBounds = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Camera")
	FLinearColor CameraBoundsColor = FLinearColor(1.f, 1.f, 1.f, 0.8f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Camera", meta=(ClampMin="0.5"))
	float CameraBoundsThickness = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Minimap|Input")
	bool bClickMovesCamera = true;

protected:
	TArray<FEWMinimapMarker> CachedMarkers;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DiscoveredTerrainMID;

	UPROPERTY(Transient)
	TWeakObjectPtr<AEWMinimapCaptureActor> CachedCaptureActor;

	float TimeSinceLastRefresh = 0.f;
	bool bIsDraggingCamera = false;

	void UpdateDiscoveredTerrainMaterial();
	UTexture* GetResolvedTerrainTexture();
	AEWMinimapCaptureActor* FindMinimapCaptureActor();
	FPaintGeometry MakeMapPaintGeometry(const FGeometry& AllottedGeometry, const FVector2D& MapTopLeft, const FVector2D& MapDrawSize) const;
	FVector2D GetResolvedMapCenter() const;
	float GetResolvedMapSize() const;
	EEWTeam GetViewerTeam() const;
	bool ShouldTrackActor(AActor* Actor, EEWTeam ActorTeam, EEWMinimapMarkerType MarkerType) const;
	FLinearColor GetMarkerColor(const FEWMinimapMarker& Marker) const;
	float GetMarkerSize(const FEWMinimapMarker& Marker) const;
	bool GetMapRect(const FVector2D& LocalSize, FVector2D& OutTopLeft, FVector2D& OutSize) const;
	bool IsLocalPositionInsideMap(const FVector2D& LocalPosition, const FVector2D& LocalSize) const;
	void MoveCameraToLocalPosition(const FVector2D& LocalPosition, const FVector2D& LocalSize) const;
	bool GetCameraWorldCorners(TArray<FVector2D>& OutWorldCorners) const;
};
