#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GenericTeamAgentInterface.h"
#include "EW/Contracts/EWTeam.h"
#include "EW/Contracts/EWAnnouncerEvent.h"
#include "EWPlayerPorts.generated.h"

class AEWBuildingBase;
class AEWCityBase;
class AEWHero;
class AEWNPCBase;
class UTextureRenderTarget2D;

UINTERFACE(MinimalAPI)
class UEWPlayerView : public UInterface
{
	GENERATED_BODY()
};

class ENTIREWORLD_API IEWPlayerView
{
	GENERATED_BODY()

public:
	virtual bool AreOverheadWidgetsVisible() const = 0;
	virtual bool IsBoxSelectActive() const = 0;
	virtual FVector2D GetBoxSelectStart() const = 0;
	virtual FVector2D GetBoxSelectCurrent() const = 0;
	virtual float GetEdgeScrollPanSpeed() const = 0;
	virtual float GetEdgeScrollMargin() const = 0;
	virtual bool IsEdgeScrollEnabled() const = 0;
	virtual bool ShouldBlockCameraEdgeScroll() const = 0;
	virtual float GetMinimapCameraMoveSpeed() const = 0;
	virtual FVector2D GetMapCenter() const = 0;
	virtual float GetMapSize() const = 0;
	virtual UTextureRenderTarget2D* GetDiscoveredMask() const = 0;
	virtual FGenericTeamId GetViewerTeam() const = 0;
};

UINTERFACE(MinimalAPI)
class UEWWorldEvents : public UInterface
{
	GENERATED_BODY()
};

class ENTIREWORLD_API IEWWorldEvents
{
	GENERATED_BODY()

public:
	virtual void NotifyCityOwnershipChanged(AEWCityBase* City, EEWTeam PrevTeam, EEWTeam NewTeam) = 0;
	virtual void ReportCombatLocation(const FVector& WorldLocation) = 0;
	virtual void PlayAnnouncerVoice(EEWAnnouncerEvent EventType) = 0;
	virtual void PlayRandomItemPickupSound() = 0;
	virtual void PlayCityDiscoveredSound() = 0;
	virtual void ShowGoldReward(int32 Amount, FVector WorldLocation) = 0;
	virtual void ShowCaptureAnnouncement(const FText& Message) = 0;
};

UINTERFACE(MinimalAPI)
class UEWMenuActions : public UInterface
{
	GENERATED_BODY()
};

class ENTIREWORLD_API IEWMenuActions
{
	GENERATED_BODY()

public:
	virtual void EnterCityBuildMode(AEWCityBase* City, TSubclassOf<AEWBuildingBase> InBuildingClass, float InConstructionTime) = 0;
	virtual void OpenShopUI(AEWNPCBase* TargetNPC) = 0;
	virtual void CloseShopUI() = 0;
	virtual AEWHero* GetControlledHero() const = 0;
};
