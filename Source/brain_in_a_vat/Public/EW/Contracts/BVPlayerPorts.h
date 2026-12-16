#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GenericTeamAgentInterface.h"
#include "EW/Contracts/BVTeam.h"
#include "EW/Contracts/BVAnnouncerEvent.h"
#include "BVPlayerPorts.generated.h"

class ABVBuildingBase;
class ABVCityBase;
class ABVHero;
class ABVNPCBase;
class UTextureRenderTarget2D;

UINTERFACE(MinimalAPI)
class UBVPlayerView : public UInterface
{
	GENERATED_BODY()
};

class BRAIN_IN_A_VAT_API IBVPlayerView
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
class UBVWorldEvents : public UInterface
{
	GENERATED_BODY()
};

class BRAIN_IN_A_VAT_API IBVWorldEvents
{
	GENERATED_BODY()

public:
	virtual void NotifyCityOwnershipChanged(ABVCityBase* City, EBVTeam PrevTeam, EBVTeam NewTeam) = 0;
	virtual void ReportCombatLocation(const FVector& WorldLocation) = 0;
	virtual void PlayAnnouncerVoice(EBVAnnouncerEvent EventType) = 0;
	virtual void PlayRandomItemPickupSound() = 0;
	virtual void PlayCityDiscoveredSound() = 0;
	virtual void ShowGoldReward(int32 Amount, FVector WorldLocation) = 0;
	virtual void ShowCaptureAnnouncement(const FText& Message) = 0;
};

UINTERFACE(MinimalAPI)
class UBVMenuActions : public UInterface
{
	GENERATED_BODY()
};

class BRAIN_IN_A_VAT_API IBVMenuActions
{
	GENERATED_BODY()

public:
	virtual void EnterCityBuildMode(ABVCityBase* City, TSubclassOf<ABVBuildingBase> InBuildingClass, float InConstructionTime) = 0;
	virtual void OpenShopUI(ABVNPCBase* TargetNPC) = 0;
	virtual void CloseShopUI() = 0;
	virtual ABVHero* GetControlledHero() const = 0;
};
