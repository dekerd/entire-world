#include "EW/Frontier/EWFrontierBoard.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AEWFrontierBoard::AEWFrontierBoard()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Board"));
}

void AEWFrontierBoard::BeginPlay()
{
	Super::BeginPlay();
	if (!ensure(Session.Start(GetGameInstance()->GetSubsystem<UEWRunStateSubsystem>(),Places,Routes,Sites,FMath::Rand())))
		SetActorTickEnabled(false);
}

void AEWFrontierBoard::Restart()
{
	if (!Session.Restart(FMath::Rand())) return;
	for (auto& Pair : Pieces) Pair.Value->DestroyComponent();
	Pieces.Reset();
}

void AEWFrontierBoard::Piece(int32 Key, FVector2D Point, FVector2D Direction, int32 Style)
{
	const int32 MeshIndex = Key == 0 ? 0 : 1;
	if (!Figures.IsValidIndex(MeshIndex) || !Figures[MeshIndex] || !Animations.IsValidIndex(Style)) return;
	auto& Sk = Pieces.FindOrAdd(Key);
	if (!Sk)
	{
		Sk = NewObject<USkeletalMeshComponent>(this);
		Sk->SetSkeletalMesh(Figures[MeshIndex]);
		Sk->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sk->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Sk->RegisterComponent();
		const double H = FMath::Max(1.,Figures[MeshIndex]->GetBounds().BoxExtent.Z*2.);
		Sk->SetWorldScale3D(FVector((Key == 0 ? 465. : 268.)/H));
	}
	if (!Sk->GetSingleNodeInstance() || Sk->GetSingleNodeInstance()->GetCurrentAsset() != Animations[Style]) Sk->PlayAnimation(Animations[Style],true);
	const float Yaw = Direction.IsNearlyZero() ? 240.f : Ground(Direction).Rotation().Yaw - 90;
	Sk->SetWorldLocationAndRotation(Ground(Point,10),FRotator(0,Yaw,0));
}

void AEWFrontierBoard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Session.Advance(DeltaSeconds);
	const auto& Match = Session.View();
	const auto& H = Match.Leader();
	Piece(0,H.At,H.Goal-H.At,H.Goal.Equals(H.At,1) ? 0 : 1);
	TSet<int32> Active{0}, Stopped;
	for (const auto& G : Match.Marches())
	{
		if (!Match.Visible(G)) continue;
		const auto Direction = (Match.Towns()[G.To].At - Match.Towns()[G.From].At).GetSafeNormal();
		const FVector2D Side(-Direction.Y,Direction.X);
		for (int32 Rank=0; Rank<FMath::Min(3,G.Troops); ++Rank)
		{
			const int32 Key = G.Id*3+Rank;
			Active.Add(Key);
			const auto Offset = Rank == 0 ? Direction*95 : -Direction*90 + Side*(Rank == 1 ? -110 : 110);
			Piece(Key,Match.Location(G)+Offset,Direction,2);
			if (G.Halted) Stopped.Add(Key);
		}
	}
	for (auto It = Pieces.CreateIterator(); It; ++It)
	{
		if (!Active.Contains(It.Key()))
		{
			It.Value()->DestroyComponent();
			It.RemoveCurrent();
		}
		else It.Value()->GlobalAnimRateScale = (Stopped.Contains(It.Key()) || Match.Phase()==EW::Frontier::EPhase::Paused) ? 0 : Match.Speed();
	}
}

AEWFrontierMode::AEWFrontierMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AEWFrontierController::StaticClass();
	HUDClass = AEWFrontierHUD::StaticClass();
}

AEWFrontierController::AEWFrontierController()
{
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = true;
}

void AEWFrontierController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;
	SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
	const FRotator Look(-56,0,0);
	const FVector Aim(0,0,0);
	auto* View = GetWorld()->SpawnActor<ACameraActor>(Aim - Look.Vector()*31800,Look);
	auto* Lens = View->GetCameraComponent();
	Lens->bConstrainAspectRatio = false;
	Lens->SetFieldOfView(22);
	Lens->bOverrideAspectRatioAxisConstraint = true;
	Lens->AspectRatioAxisConstraint = EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV;
	auto& Post = Lens->PostProcessSettings;
	Post.bOverride_AutoExposureMinBrightness = Post.bOverride_AutoExposureMaxBrightness = true;
	Post.AutoExposureMinBrightness = Post.AutoExposureMaxBrightness = 0.f;
	Post.bOverride_MotionBlurAmount = true;
	Post.MotionBlurAmount = 0;
	SetViewTarget(View);
}

void AEWFrontierController::SetupInputComponent()
{
	Super::SetupInputComponent();
	for (auto K : {EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::SpaceBar,EKeys::Q,EKeys::W,EKeys::E,EKeys::R,
		EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::H,EKeys::Enter,EKeys::Tab})
		InputComponent->BindKey(K,IE_Pressed,this,&AEWFrontierController::Command);
}

void AEWFrontierController::Command(FKey Key)
{
	if (auto* Hud = Cast<AEWFrontierHUD>(GetHUD())) Hud->Command(Key);
}

// EW: DP-FRONTIERHUD
void AEWFrontierController::PlayerTick(float DeltaSeconds)
{
	Super::PlayerTick(DeltaSeconds);
	FIntPoint Size;
	GetViewportSize(Size.X,Size.Y);
	const auto* Hud = Cast<AEWFrontierHUD>(GetHUD());
	const bool bPanel = Hud && Hud->PanelOpen();
	if (Size.Y > 0 && (Size != LastSize || bPanel != bFramedPanel) && PlayerCameraManager && GetViewTarget())
	{
		LastSize = Size;
		bFramedPanel = bPanel;
		const float Ratio = FMath::Max(1.f,Size.X*9.f/(Size.Y*16.f));
		// Keep the board centered in the part of the viewport available to the map.
		const float Width = bPanel ? AEWFrontierHUD::PanelX : 1600.f;
		const float Span = (bPanel ? 11400.f : 12300.f)*1600.f/Width;
		const FVector Aim(0,Span*(1600.f-Width)/3200.f,0);
		auto* Camera = GetViewTarget();
		Camera->SetActorLocation(Aim - Camera->GetActorForwardVector()*31800);
		PlayerCameraManager->SetFOV(2.f*FMath::RadiansToDegrees(FMath::Atan(Ratio*Span/(2.f*31800.f))));
	}
}
