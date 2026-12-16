#include "EW/Camera/BVMinimapCaptureActor.h"

#include "EW/Orders/BVPlayerController.h"
#include "EW/Construction/BVBuildingBase.h"
#include "EW/Forces/BVUnitBase.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "InstancedFoliageActor.h"
#include "GameFramework/PlayerController.h"
#include "EW/Hero/BVHero.h"
#include "TimerManager.h"

ABVMinimapCaptureActor::ABVMinimapCaptureActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	RootComponent = RootSceneComponent;

	SceneCaptureComponent = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("MinimapSceneCapture"));
	SceneCaptureComponent->SetupAttachment(RootComponent);
	SceneCaptureComponent->ProjectionType = ECameraProjectionMode::Orthographic;
	SceneCaptureComponent->CaptureSource = SCS_FinalColorLDR;
	SceneCaptureComponent->bCaptureEveryFrame = false;
	SceneCaptureComponent->bCaptureOnMovement = false;
	SceneCaptureComponent->bAlwaysPersistRenderingState = true;
	SceneCaptureComponent->ShowFlags.SetInstancedFoliage(false);

	HiddenActorClasses.Add(ABVHero::StaticClass());
	HiddenActorClasses.Add(ABVUnitBase::StaticClass());
	HiddenActorClasses.Add(ABVBuildingBase::StaticClass());
}

void ABVMinimapCaptureActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	UpdateCaptureSettings();

	UWorld* World = GetWorld();
	if (bCaptureOnConstructionInEditor && World && !World->IsGameWorld())
	{
		CaptureMinimap();
	}
}

void ABVMinimapCaptureActor::BeginPlay()
{
	Super::BeginPlay();

	UpdateCaptureSettings();

	if (bCaptureOnBeginPlay)
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &ABVMinimapCaptureActor::CaptureMinimap);
	}
}

void ABVMinimapCaptureActor::CaptureMinimap()
{
	if (!SceneCaptureComponent)
	{
		return;
	}

	EnsureRenderTarget();
	UpdateCaptureSettings();
	RefreshHiddenActors();

	if (MinimapRenderTarget)
	{
		SceneCaptureComponent->TextureTarget = MinimapRenderTarget;
		SceneCaptureComponent->CaptureScene();
	}
}

void ABVMinimapCaptureActor::UpdateCaptureSettings()
{
	if (!SceneCaptureComponent)
	{
		return;
	}

	const FVector2D Center = GetResolvedMapCenter();
	const float Size = GetResolvedMapSize();

	SetActorLocation(FVector(Center.X, Center.Y, CaptureHeight));
	SetActorRotation(FRotator(-90.f, 0.f, 0.f));

	SceneCaptureComponent->SetRelativeLocation(FVector::ZeroVector);
	SceneCaptureComponent->SetRelativeRotation(FRotator::ZeroRotator);
	SceneCaptureComponent->OrthoWidth = Size;
	SceneCaptureComponent->TextureTarget = MinimapRenderTarget;
	SceneCaptureComponent->ShowFlags.SetInstancedFoliage(!bHideInstancedFoliage);
}

void ABVMinimapCaptureActor::RefreshHiddenActors()
{
	if (!SceneCaptureComponent)
	{
		return;
	}

	SceneCaptureComponent->HiddenActors.Reset();
	SceneCaptureComponent->HiddenActors.Add(this);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!Actor || Actor == this)
		{
			continue;
		}

		if ((bHideStaticMeshActors && Actor->IsA<AStaticMeshActor>()) ||
			(bHideInstancedFoliage && Actor->IsA<AInstancedFoliageActor>()))
		{
			SceneCaptureComponent->HiddenActors.Add(Actor);
			continue;
		}

		for (const TSubclassOf<AActor>& HiddenClass : HiddenActorClasses)
		{
			if (*HiddenClass && Actor->IsA(HiddenClass))
			{
				SceneCaptureComponent->HiddenActors.Add(Actor);
				break;
			}
		}
	}
}

void ABVMinimapCaptureActor::EnsureRenderTarget()
{
	if (MinimapRenderTarget || !bCreateTransientRenderTargetIfMissing)
	{
		return;
	}

	MinimapRenderTarget = NewObject<UTextureRenderTarget2D>(this, TEXT("RT_MinimapTerrain_Transient"));
	if (!MinimapRenderTarget)
	{
		return;
	}

	MinimapRenderTarget->ClearColor = FLinearColor::Black;
	MinimapRenderTarget->InitAutoFormat(TransientRenderTargetSize, TransientRenderTargetSize);
	MinimapRenderTarget->UpdateResourceImmediate(true);
}

FVector2D ABVMinimapCaptureActor::GetResolvedMapCenter() const
{
	if (bUsePlayerControllerFogSettings)
	{
		if (UWorld* World = GetWorld())
		{
			if (const ABVPlayerController* BVPC = Cast<ABVPlayerController>(World->GetFirstPlayerController()))
			{
				return BVPC->MapCenter;
			}
		}
	}

	return MapCenter;
}

float ABVMinimapCaptureActor::GetResolvedMapSize() const
{
	if (bUsePlayerControllerFogSettings)
	{
		if (UWorld* World = GetWorld())
		{
			if (const ABVPlayerController* BVPC = Cast<ABVPlayerController>(World->GetFirstPlayerController()))
			{
				return FMath::Max(BVPC->MapSize, 1.f);
			}
		}
	}

	return FMath::Max(MapSize, 1.f);
}
