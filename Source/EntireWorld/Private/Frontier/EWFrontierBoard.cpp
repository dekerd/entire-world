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
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

using EW::Frontier::FGlobe;
using EW::Frontier::FRealmGlobe;

AEWFrontierBoard::AEWFrontierBoard()
{
	PrimaryActorTick.bCanEverTick = true;
	// Imported meshes have different local forward axes. Face each gate toward the fixed camera.
	CityFacing = {
		{TEXT("TempleofWings"), 180.0f},
		{TEXT("ArcaneTower"), 90.0f},
		{TEXT("EarthGolemTemple"), 90.0f},
		{TEXT("AltarOfMana"), 157.5f},
		{TEXT("golem_sanctuary_retopoed"), 90.0f},
		{TEXT("EnergyTower"), 90.0f},
		{TEXT("ImmuneCoreMesh"), 180.0f}
	};
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Board"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Gravel(TEXT("/Game/Levels/FrontierArt/M_FrontierTrack.M_FrontierTrack"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Punch(TEXT("/Game/1-Units/StoneGolem/Mesh/Mutant_Punch_Anim.Mutant_Punch_Anim"));
	for (int Stage=1; Stage<=EW::Frontier::FMatch::MaxPop; ++Stage)
	{
		const FString Path=FString::Printf(TEXT("/Game/Levels/FrontierArt/Kingdom/SM_Kingdom_%02d.SM_Kingdom_%02d"),Stage,Stage);
		ConstructorHelpers::FObjectFinder<UStaticMesh> City(*Path);
		CapitalStages.Add(City.Object);
	}
	AttackAnimation = Punch.Object;
	TrackMesh = Plane.Object;
	TrackMaterial = Gravel.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Landscape(TEXT("/Game/Levels/FrontierArt/M_FrontierAtlas.M_FrontierAtlas"));
	AtlasMaterial = Landscape.Object;
}

void AEWFrontierBoard::TileLevel()
{
	// Only scenery is repeated. All commands and units refer to the single campaign.
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		auto* Source = It->GetStaticMeshComponent();
		if (!Source || !Source->GetStaticMesh()) continue;
		auto Transform = Source->GetComponentTransform();
		if (const float* Yaw = CityFacing.Find(Source->GetStaticMesh()->GetFName()))
		{
			const FQuat Facing = FRotator(0,*Yaw,0).Quaternion();
			if (!Transform.GetRotation().Equals(Facing))
			{
				Source->SetMobility(EComponentMobility::Movable);
				Source->SetWorldRotation(Facing);
				Transform = Source->GetComponentTransform();
			}
		}
		const double East = Transform.GetLocation().Y;
		const bool Capital=CityFacing.Contains(Source->GetStaticMesh()->GetFName()) &&
			FVector::Dist2D(Transform.GetLocation(),Ground(Places[0]))<1.;
		const bool GroundPlane = Source->GetStaticMesh()==TrackMesh && Transform.GetScale3D().X>100;
		if (!GroundPlane && FMath::Abs(East)>=FGlobe::Circumference*.5)
		{
			Source->SetVisibility(false);
			continue;
		}
		const bool Generated=Session.View().Generated();
		if (Generated) Source->SetMobility(EComponentMobility::Movable);
		if (GroundPlane)
		{
			TerrainTiles.Add(Source);
			auto Size = Transform.GetScale3D();
			Size.X = WorldWidth()/100.;
			Size.Y = WorldScale()*FGlobe::TerrainHeight/100.;
			Transform.SetScale3D(Size);
			Source->SetMobility(EComponentMobility::Movable);
			Source->SetWorldTransform(Transform);
		}
		if (Capital)
		{
			Source->SetMobility(EComponentMobility::Movable);
			CapitalTiles.Add(Source);
		}
		for (int Side : {-1,1})
		{
			if (!GroundPlane && (East*Side>0 || (Generated && East==0 && Side>0))) continue;
			auto* Image = NewObject<UStaticMeshComponent>(this);
			Image->SetStaticMesh(Source->GetStaticMesh());
			for (int I=0; I<Source->GetNumMaterials(); ++I) Image->SetMaterial(I,Source->GetMaterial(I));
			Image->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Image->SetCanEverAffectNavigation(false);
			auto Copy = Transform;
			Copy.AddToTranslation(FVector(0,Side*WorldWidth(),0));
			Image->SetWorldTransform(Copy);
			Image->RegisterComponent();
			if (Capital) CapitalTiles.Add(Image);
			if (GroundPlane) TerrainTiles.Add(Image);
			else if (Generated)
			{
				const auto Loc=Transform.GetLocation();
				const FVector2D P(Loc.Y,-Loc.X);
				const int32 City=Places.IndexOfByPredicate([&](FVector2D C){return P.Equals(C,1.);});
				const int32 Camp=Sites.IndexOfByPredicate([&](FVector2D C){return FVector2D::Distance(P,C)<225.;});
				Scenery.Add(FScenery{Source,Image,Loc,City,Camp});
			}
		}
	}
}

double AEWFrontierBoard::CapitalHeight() const
{
	return CapitalTiles.IsEmpty() ? 0. : CapitalTiles[0]->Bounds.BoxExtent.Z*2;
}

#if !UE_BUILD_SHIPPING
void AEWFrontierBoard::CheckCapitalStage(int Stage) const
{
	ensure(CapitalTiles.Num()>=2);
#if WITH_EDITOR
	if (CapitalStages.IsValidIndex(Stage-1) && CapitalStages[Stage-1])
	{
		TMap<FVector3f,FColor> Colors;
		CapitalStages[Stage-1]->GetVertexColorData(Colors);
		bool HasColor=false;
		for (const auto& Pair : Colors)
			if (int(Pair.Value.R)>int(Pair.Value.B)+20) { HasColor=true; break; }
		ensure(HasColor);
	}
#endif
	for (const UStaticMeshComponent* Tile : CapitalTiles)
	{
		ensure(Tile->GetMaterial(0) && Tile->GetMaterial(0)->GetName()==TEXT("M_Kingdom"));
		ensure(Tile->GetStaticMesh()->GetName()==FString::Printf(TEXT("SM_Kingdom_%02d"),Stage));
		ensure(FMath::Abs(Tile->Bounds.Origin.Z-Tile->Bounds.BoxExtent.Z)<1.);
	}
}
#endif

void AEWFrontierBoard::UpdateCapital()
{
	// Preserve each tile's longitude. The level contains a shared placement marker.
	const int Index=(Realm ? Realm->Cities[0].Population : Session.View().Towns()[0].Population)-1;
	if (!CapitalStages.IsValidIndex(Index) || !CapitalStages[Index]) return;
	auto* Mesh=CapitalStages[Index].Get();
	for (UStaticMeshComponent* Tile : CapitalTiles)
	{
		if (Tile->GetStaticMesh()==Mesh) continue;
		Tile->EmptyOverrideMaterials();
		Tile->SetStaticMesh(Mesh);
		const auto Bounds=Mesh->GetBounds();
		// Fit the tallest spire inside the starting fog aperture.
		const double Size=FMath::Min(925./(2*FMath::Max(Bounds.BoxExtent.X,Bounds.BoxExtent.Y)),1430./(2*Bounds.BoxExtent.Z));
		FVector Position=Tile->GetComponentLocation();
		Position.Z=(Bounds.BoxExtent.Z-Bounds.Origin.Z)*Size;
		Tile->SetWorldTransform(FTransform(FRotator(0,90,0),Position,FVector(Size)));
	}
}

int32 AEWFrontierBoard::NextSeed() const
{
	int32 Seed=0;
	if (FParse::Value(FCommandLine::Get(),TEXT("EWSeed="),Seed)) return Seed;
	const int32 Fresh=FGuid::NewGuid().A & MAX_int32;
	return Fresh==Session.View().SeedValue() ? Fresh^1 : Fresh;
}

void AEWFrontierBoard::BeginPlay()
{
	Super::BeginPlay();
	const bool bRealm=FParse::Param(FCommandLine::Get(),TEXT("EWRealm"));
	using namespace EW::Frontier;
	const auto Mode=FParse::Param(FCommandLine::Get(),TEXT("EWRoads")) ? ERules::Roads :
		FParse::Param(FCommandLine::Get(),TEXT("EWLegions")) ? ERules::Legions : ERules::Battlefront;
	const auto Layout=!bRealm && FParse::Param(FCommandLine::Get(),TEXT("EWFixedMap")) ? ELevelSource::Authored : ELevelSource::Generated;
	if (!ensure(Session.Start(GetGameInstance()->GetSubsystem<UEWRunStateSubsystem>(),Places,Sites,NextSeed(),{},Mode,Layout)))
	{
		SetActorTickEnabled(false);
		return;
	}
	Meridian=Session.HomeLongitude();
	if (bRealm) StartRealm();
	TileLevel();
	if (!Realm && Mode==ERules::Battlefront) BuildArena();
	ApplyLayout();
	UpdateCapital();
}

#if WITH_EDITOR
namespace
{
// Playable handoff on day eight. Use the ordinary defeat and dawn rules, then
// place the relief party on the road. A restart always returns to the normal title.
void PrepareHomecoming(EW::Frontier::FRealm& M)
{
	using namespace EW::Frontier;
	M.Title=false;
	M.Started=true;
	M.Liberate(1);
	M.Works[1].Garrison={};
	M.Works[0].Garrison={};
	M.Construct(0,1,0);
	M.Construct(0,2,0);
	M.Round=7;
	M.Assign(1,0);
	M.EndDay();
	M.Tick(3);
	verify(M.ConfirmDeployment());
	M.Tick(61);
	M.NextWave();
	M.Tick(3);
	M.Assign(0,0);
	M.Leaders[0].At=FRealmGlobe::Canonical(M.Cities[0].At+FVector2D(-1400,-350));
	M.Leaders[1].At=FRealmGlobe::Canonical(M.Cities[0].At+FVector2D(-1400,700));
	M.Leaders[0].Army.Put(0,{1,2,10});
	M.Leaders[1].Army.Put(0,{0,1,5});
	M.RevealField();
	M.Notify(TEXT("레온을 선택하고 세린 초상화를 우클릭해 민병대를 받으세요."));
	M.NoticeTime=12;
}
}
#endif

void AEWFrontierBoard::StartRealm()
{
	PaintedRoads=0;
	const auto& Match=Session.View();
	const bool Example=WITH_EDITOR && !Realm && FParse::Param(FCommandLine::Get(),TEXT("EWHomecoming"));
	const bool Fixture=!Example && FParse::Param(FCommandLine::Get(),TEXT("EWRealmChecks")) && (!Realm || !Realm->Title);
	Realm.Emplace(Match.Towns(),Match.Camps(),Fixture ? EW::Frontier::ERealmStart::Developed : EW::Frontier::ERealmStart::NewGame,Match.SeedValue());
	Realm->Title=!Fixture;
#if WITH_EDITOR
	if (Example) PrepareHomecoming(Realm.GetValue());
#endif
	Meridian=Realm->Cities[0].At.X;
	CenterY=Realm->Cities[0].At.Y;
	++Generation;
}

void AEWFrontierBoard::Restart()
{
	if (!Session.Restart(NextSeed())) return;
	if (Realm) StartRealm();
	ApplyLayout();
	for (auto& Pair : Pieces) Pair.Value->DestroyComponent();
	Pieces.Reset();
	for (const auto& Track : Tracks) Track->DestroyComponent();
	Tracks.Reset();
	RoadCount = 0;
	CenterY = 0;
	Meridian = Session.HomeLongitude();
	UpdateCapital();
	++Generation;
}

void AEWFrontierBoard::Piece(int32 Key, FVector2D Point, FVector2D Direction, int32 Style, float Swing)
{
	const int32 MeshIndex = Key <= 0 ? 0 : 1;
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
		Sk->SetWorldScale3D(FVector((Key <= 0 ? 465. : 268.)/H));
	}
	const bool Attack = Swing>=0 && AttackAnimation;
	auto* Clip = Attack ? AttackAnimation.Get() : Animations[Style].Get();
	if (!Sk->GetSingleNodeInstance() || Sk->GetSingleNodeInstance()->GetCurrentAsset()!=Clip) Sk->PlayAnimation(Clip,true);
	if (Attack)
	{
		Sk->SetPosition(Clip->GetPlayLength()*Swing/EW::Frontier::StrikePeriod,false);
		Point += Direction*(90.*FMath::Square(FMath::Sin(Swing*UE_DOUBLE_PI)));
	}
	const float Yaw = Direction.IsNearlyZero() ? 240.f : Ground(Direction).Rotation().Yaw - 90;
	Sk->SetWorldLocationAndRotation(Ground(Display(Point),10),FRotator(0,Yaw,0));
}

// EW: DP-FRONTIERLINK
void AEWFrontierBoard::BuildTrack(FIntPoint Link)
{
	const auto Start = Places[Link.X], End = Places[Link.Y];
	auto Previous = Start;
	for (int I=1; I<=FGlobe::Segments; ++I)
	{
		const auto Next = FGlobe::Near(FGlobe::Along(Start,End,double(I)/FGlobe::Segments),Previous.X);
		const auto Delta = Ground(Next-Previous);
		const auto Mid = FGlobe::Canonical((Previous+Next)*.5);
		for (int Tile : {0, Mid.X>0 ? -1 : 1})
		{
			auto* Track = NewObject<UStaticMeshComponent>(this);
			Tracks.Add(Track);
			Track->SetStaticMesh(TrackMesh);
			Track->SetMaterial(0,TrackMaterial);
			Track->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Track->SetCastShadow(false);
			const auto Center = Ground(Mid+FVector2D(Tile*FGlobe::Circumference,0),3+(I%2)*.25);
			Track->SetWorldTransform(FTransform(Delta.Rotation(),Center,FVector((Delta.Size()+9)/100.,1.85,1)));
			Track->RegisterComponent();
		}
		Previous = Next;
	}
	++RoadCount;
}

// EW: DP-REALM
void AEWFrontierBoard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Realm)
	{
		if (PaintedRoads!=Realm->Roads.Num()) ApplyLayout();
		Realm->Tick((Realm->Transition.Active() || Realm->Phase==EW::Frontier::ERoundStage::Fight) ? FMath::Min(DeltaSeconds,.1f) : DeltaSeconds);
		if (Realm->Phase!=EW::Frontier::ERoundStage::Manage) return;
		UpdateCapital();
		const EW::Frontier::FRealmVisitors Visitors(*Realm);
		for (auto It=Pieces.CreateIterator();It;++It)
		{
			if (It.Key()>0 || (Realm->HasHero(-It.Key()) && !Visitors.InGroup(-It.Key()))) continue;
			It.Value()->DestroyComponent();
			It.RemoveCurrent();
		}
		for (int I=0;I<Realm->HeroCount;++I)
		{
			if (Visitors.InGroup(I)) continue;
			const auto& Leader=Realm->Leaders[I];
			Piece(-I,Leader.At,FRealmGlobe::Heading(Leader.At,Leader.Goal()),Leader.Remaining>0 ? 1 : 0);
		}
		if (Realm->Expedition)
		{
			const auto Destination=Realm->MarchPoint(.02);
			const auto Point=Realm->MarchPoint();
			Piece(1,Point,FRealmGlobe::Heading(Point,Destination),2);
			Realm->Territory.Reveal(Point,1100);
		}
		else if (auto* Scout=Pieces.Find(1))
		{
			(*Scout)->DestroyComponent();
			Pieces.Remove(1);
		}
		return;
	}
	Session.Advance(DeltaSeconds);
	const auto& Match = Session.View();
	if (!Match.Managing()) return;
	UpdateCapital();
	while (RoadCount<Match.BuiltRoads().Num()) BuildTrack(Match.BuiltRoads()[RoadCount]);
	const auto& H = Match.Leader();
	Piece(0,H.At,FGlobe::Heading(H.At,H.Goal),H.Goal.Equals(H.At,1) ? 0 : 1);
	TSet<int32> Active{0}, Stopped;
	if (const auto* Other=Match.Deputy())
	{
		Piece(-1,Other->At,FGlobe::Heading(Other->At,Other->Goal),Other->Goal.Equals(Other->At,1) ? 0 : 1);
		Active.Add(-1);
	}
	for (const auto& G : Match.Marches())
	{
		if (!Match.Visible(G)) continue;
		const auto Direction = FGlobe::Heading(Match.Location(G),Match.Towns()[G.To].At);
		const FVector2D Side(-Direction.Y,Direction.X);
		for (int32 Rank=0; Rank<FMath::Min(3,G.Troops); ++Rank)
		{
			const int32 Key = G.Id*3+Rank;
			Active.Add(Key);
			const auto Offset = Rank == 0 ? Direction*95 : -Direction*90 + Side*(Rank == 1 ? -110 : 110);
			Piece(Key,Match.Location(G)+Offset,Direction,2,G.Attacking() ? G.Swing : -1.f);
			if (G.Halted || G.Attacking()) Stopped.Add(Key);
		}
	}
	for (auto It = Pieces.CreateIterator(); It; ++It)
	{
		if (!Active.Contains(It.Key()))
		{
			It.Value()->DestroyComponent();
			It.RemoveCurrent();
		}
		else It.Value()->GlobalAnimRateScale = (Match.Encounter().Active() || Stopped.Contains(It.Key()) || Match.Phase()==EW::Frontier::EPhase::Paused) ? 0 : Match.Speed();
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
	Board = Cast<AEWFrontierBoard>(UGameplayStatics::GetActorOfClass(this,AEWFrontierBoard::StaticClass()));
	const FVector Aim = Board.IsValid() && !Board->Places.IsEmpty() ? AEWFrontierBoard::Ground(Board->Places[0]) : FVector::ZeroVector;
	if (Board.IsValid()) Board->Meridian = Aim.Y;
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
	for (auto K : {EKeys::LeftMouseButton,EKeys::RightMouseButton,EKeys::SpaceBar,EKeys::Escape,EKeys::V,EKeys::G,EKeys::Q,EKeys::W,EKeys::B,EKeys::E,EKeys::R,
		EKeys::MouseScrollUp,EKeys::MouseScrollDown,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::H,EKeys::Enter,EKeys::Tab})
		InputComponent->BindKey(K,IE_Pressed,this,&AEWFrontierController::Command);
	InputComponent->BindKey(EKeys::LeftMouseButton,IE_Released,this,&AEWFrontierController::ReleasePrimary);
}

void AEWFrontierController::Command(FKey Key)
{
	if (auto* Hud=Cast<AEWFrontierHUD>(GetHUD()))
	{
		float X,Y;
		if (Board.IsValid() && Board->Realm)
		{
			if (Board->Realm->Transition.Active()) return;
			if (Key==EKeys::LeftMouseButton && !Board->Realm->Title && !Hud->bRealmSettings && Hud->RealmUI.Page==EW::Frontier::HUD::ERealmPage::Map &&
				Board->Realm->Phase==EW::Frontier::ERoundStage::Manage && GetMousePosition(X,Y) && Hud->BeginMapPress({X,Y})) return;
			Hud->RealmInput(Key);
			return;
		}
		if (Key==EKeys::LeftMouseButton && GetMousePosition(X,Y) && Hud->BeginMapPress({X,Y})) return;
		Hud->Command(Key);
	}
}

void AEWFrontierController::ReleasePrimary()
{
	if (auto* Hud=Cast<AEWFrontierHUD>(GetHUD()))
	{
		float X,Y;
		if (Board.IsValid() && Board->Realm && Board->Realm->Transition.Active()) { Hud->CancelMapPress(); return; }
		if (Board.IsValid() && Board->Realm && (Hud->RealmUI.EditingArmy() || Board->Realm->Phase==EW::Frontier::ERoundStage::Draft))
		{
			if (GetMousePosition(X,Y)) Hud->RealmRelease({X,Y});
			else { Hud->RealmUI.Split={}; Hud->RealmUI.DeploySlot=INDEX_NONE; }
			return;
		}
		if (GetMousePosition(X,Y)) Hud->TrackMapPress({X,Y},true);
		else Hud->CancelMapPress();
	}
}

// EW: DP-FRONTIERHUD
void AEWFrontierController::PlayerTick(float DeltaSeconds)
{
	Super::PlayerTick(DeltaSeconds);
	FIntPoint Size;
	GetViewportSize(Size.X,Size.Y);
	auto* Hud = Cast<AEWFrontierHUD>(GetHUD());
	const bool bSelection = Hud && (Hud->SelectionOpen() || (Board.IsValid() && Board->Realm));
	auto* Camera = Cast<ACameraActor>(GetViewTarget());
	if (Size.Y<=0 || !PlayerCameraManager || !Camera || !Board.IsValid()) return;
	if (Board->Realm && (Board->Realm->Transition.Active() || Board->Realm->Title || (Hud && Hud->bRealmSettings) || Board->Realm->Phase!=EW::Frontier::ERoundStage::Manage ||
		(Hud && Hud->RealmUI.Page!=EW::Frontier::HUD::ERealmPage::Map)))
	{
		bDragging=false;
		if (Hud) Hud->CancelMapPress();
		return;
	}
	const auto& M = Board->Session.View();
	if (M.FrontEnabled() && M.Front().Stage==EW::Frontier::ERoundStage::Fight)
	{
		if (!MapCamera) MapCamera=Camera->GetActorTransform();
		const FRotator Look(-49,0,0);
		const float AspectScale=FMath::Max(1.f,Size.X*9.f/(Size.Y*16.f));
		Camera->SetActorLocationAndRotation(AEWFrontierBoard::FieldPoint({692,0})-Look.Vector()*11500.,Look);
		PlayerCameraManager->SetFOV(2.f*FMath::RadiansToDegrees(FMath::Atan(AspectScale*6510.f/23000.f)));
		bDragging=false;
		return;
	}
	if (MapCamera)
	{
		Camera->SetActorTransform(*MapCamera);
		MapCamera.Reset();
		PlayerCameraManager->SetFOV(22);
	}
	if (M.Encounter().Active() || (Hud && Hud->FrontOpen()))
	{
		bDragging=false;
		if (Hud) Hud->CancelMapPress();
		return;
	}
	if (M.Towns().IsEmpty()) return;
	const auto* Commander=Board->Realm && Hud ? &Board->Realm->Leaders[Hud->RealmUI.ActiveHero] : nullptr;
	const auto HeroGoal=Commander ? Commander->Goal() : M.Leader().Goal;
	const auto HeroAt=Commander ? Commander->At : M.Leader().At;
	FVector2D Center(Board->Meridian,Board->CenterY);
	constexpr float Span = 10600.f;
	const bool Free = !Hud || (!Hud->ShowingHelp() && !Hud->InDialog() && !Hud->UnitOpen());
	if (Generation!=Board->Generation || (Free && WasInputKeyJustPressed(EKeys::Home)))
	{
		Generation = Board->Generation;
		Center = M.Towns()[0].At;
		LastGoal = HeroGoal;
		PendingView.Reset();
		bFollow = false;
	}
	if (!LastGoal.Equals(HeroGoal,1.))
	{
		LastGoal = HeroGoal;
		bFollow = true;
	}
	if (Free && WasInputKeyJustPressed(EKeys::F))
	{
		Center = HeroAt;
		bFollow = true;
	}
	if (PendingView.IsSet())
	{
		Center = PendingView.GetValue();
		PendingView.Reset();
		bFollow = false;
	}
	auto Held = [&](FKey Key,FKey Arrow){ return int(Free && (IsInputKeyDown(Key) || IsInputKeyDown(Arrow))); };
	const FVector2D Direction(Held(EKeys::D,EKeys::Right)-Held(EKeys::A,EKeys::Left),
		Held(EKeys::S,EKeys::Down)-Held(EKeys::W,EKeys::Up));
	float X=0,Y=0;
	FVector2D LeftPan=FVector2D::ZeroVector;
	if (Hud)
	{
		if (Hud->ShowingHelp()) Hud->CancelMapPress();
		else if (IsInputKeyDown(EKeys::LeftMouseButton) && GetMousePosition(X,Y))
			Hud->TrackMapPress({X,Y},false);
		LeftPan=Hud->ConsumePan();
	}
	const bool Drag = Free && IsInputKeyDown(EKeys::MiddleMouseButton) && GetMousePosition(X,Y);
	const FVector2D Mouse(X,Y);
	if (!Direction.IsZero() || Drag || !LeftPan.IsZero())
	{
		bFollow = false;
		const double Sensitivity=Board->Realm && Hud ? Hud->RealmSensitivity*.1 : 1.;
		Center += Direction.GetSafeNormal()*DeltaSeconds*4000.*Sensitivity;
		if ((Drag && bDragging) || !LeftPan.IsZero())
		{
			const FVector2D Delta = !LeftPan.IsZero() ? LeftPan : LastMouse-Mouse;
			Center += FVector2D(Delta.X,Delta.Y/.829)*Span*Sensitivity/FMath::Max(1.f,FMath::Min(float(Size.X),Size.Y*16.f/9));
		}
	}
	LastMouse = Mouse;
	bDragging = Drag;
	if (bFollow)
	{
		const FVector2D Gap = (Board->Realm ? FRealmGlobe::Near(HeroAt,Center.X) : FGlobe::Near(HeroAt,Center.X))-Center;
		const FVector2D Rest(FMath::Clamp(Gap.X,-2600.,2600.),FMath::Clamp(Gap.Y,-1600.,bSelection ? 1000. : 1750.));
		Center += (Gap-Rest)*FMath::Min(1.f,DeltaSeconds*8.f);
	}
	Center = Board->Realm ? FRealmGlobe::Canonical(Center) : FGlobe::Canonical(Center);
	Board->Meridian = Center.X;
	Board->CenterY = Center.Y;
	const FVector Aim = AEWFrontierBoard::Ground(Center);
	Camera->SetActorLocation(Aim - Camera->GetActorForwardVector()*31800);
	const float Ratio = FMath::Max(1.f,Size.X*9.f/(Size.Y*16.f));
	PlayerCameraManager->SetFOV(2.f*FMath::RadiansToDegrees(FMath::Atan(Ratio*Span/(2.f*31800.f))));
}
