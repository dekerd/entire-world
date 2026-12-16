#include "EW/Camera/EWMinimapCaptureActor.h"

#include "EW/Contracts/EWPlayerPorts.h"
#include "EW/City/EWBuildingBase.h"
#include "EW/Forces/EWUnitBase.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "Engine/StaticMeshActor.h"
#include "InstancedFoliageActor.h"
#include "GameFramework/PlayerController.h"
#include "EW/Hero/EWHero.h"
#include "TimerManager.h"

AEWMinimapCaptureActor::AEWMinimapCaptureActor()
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

	HiddenActorClasses.Add(AEWHero::StaticClass());
	HiddenActorClasses.Add(AEWUnitBase::StaticClass());
	HiddenActorClasses.Add(AEWBuildingBase::StaticClass());
}

void AEWMinimapCaptureActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	UpdateCaptureSettings();

	UWorld* World = GetWorld();
	if (bCaptureOnConstructionInEditor && World && !World->IsGameWorld())
	{
		CaptureMinimap();
	}
}

void AEWMinimapCaptureActor::BeginPlay()
{
	Super::BeginPlay();

	UpdateCaptureSettings();

	if (bCaptureOnBeginPlay)
	{
		GetWorldTimerManager().SetTimerForNextTick(this, &AEWMinimapCaptureActor::CaptureMinimap);
	}
}

void AEWMinimapCaptureActor::CaptureMinimap()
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

void AEWMinimapCaptureActor::UpdateCaptureSettings()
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

void AEWMinimapCaptureActor::RefreshHiddenActors()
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

void AEWMinimapCaptureActor::EnsureRenderTarget()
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

FVector2D AEWMinimapCaptureActor::GetResolvedMapCenter() const
{
	if (bUsePlayerControllerFogSettings)
	{
		if (UWorld* World = GetWorld())
		{
			if (const IEWPlayerView* EWPC = Cast<IEWPlayerView>(World->GetFirstPlayerController()))
			{
				return EWPC->GetMapCenter();
			}
		}
	}

	return MapCenter;
}

float AEWMinimapCaptureActor::GetResolvedMapSize() const
{
	if (bUsePlayerControllerFogSettings)
	{
		if (UWorld* World = GetWorld())
		{
			if (const IEWPlayerView* EWPC = Cast<IEWPlayerView>(World->GetFirstPlayerController()))
			{
				return FMath::Max(EWPC->GetMapSize(), 1.f);
			}
		}
	}

	return FMath::Max(MapSize, 1.f);
}
