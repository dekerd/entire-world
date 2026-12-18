#include "EW/Frontier/EWFrontierBoard.h"
#include "HUD/EWHUDStyle.h"
#include "HUD/EWHUDViews.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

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
	MiniTerrain = Terrain.Object;
	CitiesAtlas = Cities.Object;
	IconsAtlas = Icons.Object;
}

void AEWFrontierHUD::DrawSelection(const FSession& Session,const FHeroPanel& Hero)
{
	if (!bPanel) return;
	const auto& M = Session.View();
	if (SideOpen())
	{
		const float X = PanelX+18, W = 1600-PanelX-36;
		Chrome.Emplace(FVector2D(PanelX,0),FVector2D(1600,900));
		Rect(PanelX-6,0,6,900,Ink(0x0d1c19,.48f));
		const bool HeroMode=Subject==ESubject::Hero && Hero.Other;
		Box(PanelX,0,1600-PanelX,900,HeroMode ? Ink(0x102635) : Parchment,Dark);
		Box(PanelX+4,4,1600-PanelX-8,892,FLinearColor::Transparent,Border);
		Box(PanelX+7,7,1600-PanelX-14,886,FLinearColor::Transparent,HeroMode ? Ink(0x265167) : Ink(0xd2b885));
		Button(X+W-36,17,36,36,TEXT("×"),EOrder::Close,-1,{},true);
		if (Subject==ESubject::Hero) HeroPanel(X,W,Hero);
		else if (const auto* G = SelectedColumn()) ColumnPanel(X,W,ReadArmy(M,*G));
		return;
	}

	const float X=596, W=968;
	if (Subject==ESubject::EnemyCity)
	{
		const auto& C=M.Towns()[SubjectId];
		CityFrame(SubjectId,C);
		EnemyPanel(X,W,SubjectId,C,ReadEnemy(M,SubjectId));
		return;
	}
	CityPanel(X,W,ReadCity(Session));
	if (bManage) ManagePanel(X,W,ReadManagement(M));
	else OrdersPanel(X,W,ReadDeployment(M));
}

// EW: DP-FRONTIERHUD
void AEWFrontierHUD::DrawHUD()
{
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
	Chrome.Reset();
	if (Subject==ESubject::Column && !SelectedColumn()) Deselect();
	if (Subject==ESubject::EnemyCity && Board->Session.View().Towns()[SubjectId].Friendly) Deselect();
	if (Draft.Source!=Board->Session.View().Chosen()) Draft = {};
	const auto& Session=Board->Session;
	const auto& M=Session.View();
	if (M.Encounter().Active())
	{
		bMiniDrag=false;
		CancelMapPress();
#if !UE_BUILD_SHIPPING
		// Offscreen verification supplies a virtual cursor at the test's cast point.
		if (Aim==0 && FParse::Param(FCommandLine::Get(),TEXT("EWLegionOrders"))) Mouse={800,302};
#endif
		BattlePanel(ReadBattle(Session));
#if !UE_BUILD_SHIPPING
		RunInputChecks();
#endif
		return;
	}
	if (M.Legions() && !M.Towns()[M.Chosen()].Friendly) Deselect();
	const FWorldMap World(M,Subject==ESubject::Column ? SubjectId : INDEX_NONE);
	const auto Wave=ReadForecast(Session);
	const auto Resources=ReadResources(Session);
	const auto Hero=ReadHero(M);
	DrawFog(World.Fog);
	Hint.Reset();
	if (Left > 0) { Rect(-Left/Scale,0,Left/Scale,900,Dark); Rect(1600,0,Left/Scale,900,Dark); }
	if (Top > 0) { Rect(0,-Top/Scale,1600,Top/Scale,Dark); Rect(0,900,1600,Top/Scale,Dark); }
	Map(World,Wave);
	MapHitCount = Hits.Num();
	if ((SideOpen() && Mouse.X>=PanelX) || (CityOpen() && Mouse.X>=CityLeft && Mouse.Y>=CityTop && Mouse.X<=1584 && Mouse.Y<=886)) Hint.Reset();
	Banner(Resources);
	Forecast(Wave);
	Minimap({World,Session.HomeLongitude(),Resources.Phase});
	HeroCard(Hero.Hero);
	if (Hero.Other)
	{
		Chrome.Emplace(FVector2D(18,565),FVector2D(295,621));
		for (int I=0; I<2; ++I)
		{
			const auto& H=Hero.Hero.Id==I ? Hero.Hero : *Hero.Other;
			Button(19+I*140,571,133,43,Num(I+1)+TEXT("  ")+H.Name()+TEXT("  ")+Num(H.Retinue),EOrder::Lead,I,{},I==Hero.Hero.Id);
		}
	}
	DrawSelection(Session,Hero);
	Overlay({Resources.Phase,Resources.Time,Resources.Occupied,Wave.Number,M.Revision(),M.Notice(),M.Error(),M.Legions()});
#if !UE_BUILD_SHIPPING
	RunInputChecks();
#endif
}
