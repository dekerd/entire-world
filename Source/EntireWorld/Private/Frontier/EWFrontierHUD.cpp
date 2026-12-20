#include "EW/Frontier/EWFrontierBoard.h"
#include "HUD/EWHUDStyle.h"
#include "HUD/EWHUDViews.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FHeroPanel;

AEWFrontierHUD::AEWFrontierHUD()
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> Cities(TEXT("/Game/Levels/FrontierArt/T_AtlasCities.T_AtlasCities"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Icons(TEXT("/Game/Levels/FrontierArt/T_AtlasIcons.T_AtlasIcons"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Terrain(TEXT("/Game/Levels/FrontierArt/T_Frontier.T_Frontier"));
	for (int Stage=1; Stage<=FMatch::MaxPop; ++Stage)
	{
		const auto Path=FString::Printf(TEXT("/Game/Levels/FrontierArt/Branford/T_Branford_%02d.T_Branford_%02d"),Stage,Stage);
		ConstructorHelpers::FObjectFinder<UTexture2D> Picture(*Path);
		BranfordArt.Add(Picture.Object);
	}
	static ConstructorHelpers::FObjectFinder<UTexture2D> Portraits(TEXT("/Game/Levels/FrontierArt/HUDArt/T_FrontierAtlas.T_FrontierAtlas"));
	ArtAtlas = Portraits.Object;
	static ConstructorHelpers::FObjectFinder<UTexture2D> Units(TEXT("/Game/Levels/FrontierArt/HUDArt/T_UnitTiers.T_UnitTiers"));
	UnitAtlas=Units.Object;
	MiniTerrain = Terrain.Object;
	CitiesAtlas = Cities.Object;
	IconsAtlas = Icons.Object;
}

void AEWFrontierHUD::DrawSelection(const FSession& Session,const FHeroPanel& Hero)
{
	using namespace EW::Frontier::HUD;
	if (!bPanel) return;
	const auto& M = Session.View();
	const bool Friendly=Subject==ESubject::City && !M.Towns()[M.Chosen()].Besieged;
	const auto* Group=SelectedColumn();
	const auto Tint=Friendly ? Gold : Subject==ESubject::Hero || (Group && Group->Friendly) ? Ally : Enemy;
	Chrome.Emplace(FVector2D(CityLeft,CityTop),FVector2D(1584,DockBottom));
	Sheet(CityLeft,CityTop,1584-CityLeft,DockBottom-CityTop,Tint);
	Button(1536,CityTop+9,32,32,TEXT("×"),EOrder::Close,-1,TEXT("닫기"));
	if (Subject==ESubject::Hero) { HeroPanel(334,1230,Hero); return; }
	if (Group) { ColumnPanel(334,1230,ReadArmy(M,*Group)); return; }

	const float X=596, W=968;
	if (Subject==ESubject::EnemyCity)
	{
		const auto& C=M.Towns()[SubjectId];
		CityFrame(SubjectId,C);
		EnemyPanel(X,W,SubjectId,C,ReadEnemy(M,SubjectId));
		return;
	}
	CityPanel(X,W,ReadCity(Session));
	if (M.Legions() || bRoadManagement) ManagePanel(X,W,ReadManagement(M));
	if (!M.Legions() && !bRoadManagement) OrdersPanel(X,W,ReadDeployment(M));
}

void AEWFrontierHUD::DrawUnitWindow(const FSession& Session)
{
	if (!UnitOpen()) return;
	const auto View=HUD::ReadUnit(Session,*Inspecting);
	if (!View) { Inspecting.Reset(); return; }
	Hits.Reset();
	MapHitCount=0;
	Hint.Reset();
	UnitHits.Reset();
	UnitPanel(*View);
}

// EW: DP-FRONTIERHUD
void AEWFrontierHUD::DrawHUD()
{
	using namespace EW::Frontier::HUD;
	Super::DrawHUD();
	if (!Board.IsValid())
	{
		for (TActorIterator<AEWFrontierBoard> It(GetWorld()); It; ++It) { Board = *It; break; }
	}
	if (!Board.IsValid() || Board->Session.View().Towns().IsEmpty() || !Canvas || !Canvas->SizeX || !Canvas->SizeY) return;
	Scale = FMath::Min(Canvas->SizeX/1600.f,Canvas->SizeY/900.f);
	Left = (Canvas->SizeX-1600*Scale)*.5f;
	Top = (Canvas->SizeY-900*Scale)*.5f;
	float X=-1,Y=-1;
	PlayerOwner->GetMousePosition(X,Y);
	Mouse = FVector2D((X-Left)/Scale,(Y-Top)/Scale);
	Hits.Reset();
	UnitHits.Reset();
	Chrome.Reset();
	if (Subject==ESubject::Column && !SelectedColumn()) Deselect();
	if (Subject==ESubject::EnemyCity && Board->Session.View().Towns()[SubjectId].Friendly) Deselect();
	if (Draft.Source!=Board->Session.View().Chosen()) Draft = {};
	const auto& Session=Board->Session;
	const auto& M=Session.View();
	if (M.Encounter().Active())
	{
		bMiniDrag=false;
		CloseInteraction();
		CancelMapPress();
#if !UE_BUILD_SHIPPING
		// Offscreen verification supplies a virtual cursor at the test's cast point.
		if (Aim==0 && FParse::Param(FCommandLine::Get(),TEXT("EWLegionOrders"))) Mouse={800,302};
#endif
		BattlePanel(ReadBattle(Session));
		DrawUnitWindow(Session);
		DrawPointer(PointerAt(Mouse,M));
#if !UE_BUILD_SHIPPING
		RunInputChecks();
#endif
		return;
	}
	if (M.Legions() && !M.Towns()[M.Chosen()].Friendly) Deselect();
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(),TEXT("EWBranfordOrders")))
	{
		if (Troops) Mouse={1102,464};
		else if (!bPanel) Mouse=Screen(M.Towns()[0].At);
		else if (Subject==ESubject::Hero) Mouse=Screen(M.Leader().At);
	}
	if (InDialog() && !bExchange && FParse::Param(FCommandLine::Get(),TEXT("EWLegionOrders"))) Mouse={1110,510};
#endif
	CityTop=M.Legions() || Subject==ESubject::Hero || Subject==ESubject::Column ? DockTop : 622.f;
	const FWorldMap World(M,Subject==ESubject::Column ? SubjectId : INDEX_NONE);
	const auto Wave=ReadForecast(Session);
	const auto Resources=ReadResources(Session);
	const auto Hero=ReadHero(M);
	DrawFog(World.Fog);
	Fade(0,0,1600,210,Ink(0x080e1a,.65f),Mist);
	Fade(0,655,1600,245,Mist,Ink(0x060d18,.66f));
	Hint.Reset();
	if (Left > 0) { Rect(-Left/Scale,0,Left/Scale,900,Dark); Rect(1600,0,Left/Scale,900,Dark); }
	if (Top > 0) { Rect(0,-Top/Scale,1600,Top/Scale,Dark); Rect(0,900,1600,Top/Scale,Dark); }
	Map(World);
	MapHitCount = Hits.Num();
	if (SelectionOpen() && Mouse.X>=CityLeft && Mouse.Y>=CityTop && Mouse.X<=1584 && Mouse.Y<=DockBottom) Hint.Reset();
	Banner(Resources);
	Minimap({World,Wave,Session.HomeLongitude(),Resources.Phase});
	HeroCard(Hero.Hero,true,Hero.Other!=nullptr);
	if (Hero.Other) HeroCard(*Hero.Other,false,true);
	if (InDialog() && (Ended(M.Phase()) || !M.Towns().IsValidIndex(InteractionCity) ||
		M.Towns()[InteractionCity].Friendly!=bExchange || (bExchange && InteractionCity!=M.Chosen()))) CloseInteraction();
	if (InDialog())
	{
		Hits.Reset();
		MapHitCount=0;
		Hint.Reset();
		Chrome.Emplace(FVector2D(0,0),FVector2D(1600,900));
		InteractionPanel(ReadInteraction(M,InteractionCity));
	}
	else
	{
		DrawSelection(Session,Hero);
		if (M.Legions() && CityOpen())
			Button(680,12,240,43,TEXT("상호작용    [G]"),
				EOrder::Interact,Subject==ESubject::City ? M.Chosen() : SubjectId,Subject==ESubject::City ? TEXT("병력 교환 및 영웅 호출") : TEXT("공성 준비"),true);
	}
	DrawUnitWindow(Session);
	if (!Ended(Resources.Phase) && !bHelp) Forecast(Wave);
	Overlay({Resources.Phase,Resources.Time,Resources.Occupied,Wave.Number,M.Revision(),M.Notice(),M.Error(),M.Legions()});
	DrawPointer(PointerAt(Mouse,M));
#if !UE_BUILD_SHIPPING
	RunInputChecks();
#endif
}
