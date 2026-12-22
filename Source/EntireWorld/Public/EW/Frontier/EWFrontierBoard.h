#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "EW/Frontier/EWCampaign.h"
#include "EW/Frontier/EWRealm.h"
#include "EWFrontierBoard.generated.h"

class FTexture;

namespace EW::Frontier::HUD
{
	struct FResourceBar;
	struct FFrontView;
	struct FFrontBar;
	struct FFieldView;
	struct FWaveForecast;
	struct FWorldMap;
	struct FMinimap;
	struct FCityPanel;
	struct FDeployment;
	struct FHeroCity;
	struct FSiegePanel;
	struct FUnitDetails;
	enum class EUnitSource : uint8 { Garrison, Company, Battle, Raid };
	struct FUnitTarget
	{
		EUnitSource Source;
		int32 Index, Stack=INDEX_NONE;
	};
	struct FManagement;
	struct FEnemyCityPanel;
	struct FHeroPanel;
	struct FBattlePanel;
	struct FArmyPanel;
	struct FOverlay;
}

UCLASS()
class ENTIREWORLD_API AEWFrontierBoard : public AActor
{
	GENERATED_BODY()
public:
	AEWFrontierBoard();
	UPROPERTY(VisibleAnywhere, Transient, Category="Board") TMap<FName,float> CityFacing;
	UPROPERTY(EditAnywhere, Category="Board") TArray<FVector2D> Places;
	UPROPERTY(EditAnywhere, Category="Board") TArray<FVector2D> Sites;
	UPROPERTY(EditAnywhere, Category="Board") TArray<TObjectPtr<USkeletalMesh>> Figures;
	UPROPERTY(EditAnywhere, Category="Board") TArray<TObjectPtr<UAnimSequence>> Animations;
	UPROPERTY(EditAnywhere, Category="Board") TArray<TObjectPtr<UTexture2D>> Portraits;
	UPROPERTY(EditAnywhere, Category="Board") TArray<TObjectPtr<USoundBase>> Sounds;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	EW::Frontier::FSession Session;
	TOptional<EW::Frontier::FRealm> Realm;
	int WorldScale() const { return Realm ? EW::Frontier::FRealmGlobe::Scale : 1; }
	int WorldWidth() const { return EW::Frontier::FGlobe::Circumference*WorldScale(); }
	void Restart();
	void StartRealm();
	static FVector FieldPoint(FVector2D P) { return FVector(64000-P.Y*4,(P.X-692)*4,500); }
	double CapitalHeight() const;
	UTexture2D* TerrainAtlas() const { return Atlas; }
	double Meridian = 0, CenterY = 0;
	uint32 Generation = 0;
	FVector2D Display(FVector2D Point) const { return Realm ? EW::Frontier::FRealmGlobe::Near(Point,Meridian) : EW::Frontier::FGlobe::Near(Point,Meridian); }
	static FVector Ground(FVector2D P, double Z = 0) { return FVector(-P.Y,P.X,Z); }
private:
	UPROPERTY(Transient) TMap<int32,TObjectPtr<USkeletalMeshComponent>> Pieces;
	UPROPERTY() TObjectPtr<UAnimSequence> AttackAnimation;
	UPROPERTY() TObjectPtr<UStaticMesh> TrackMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> TrackMaterial;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Tracks;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> CapitalStages;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> CapitalTiles;
	struct FScenery
	{
		TWeakObjectPtr<UStaticMeshComponent> Original, Twin;
		FVector Location;
		int32 City, Camp;
	};
	TArray<FScenery> Scenery;
	UPROPERTY() TObjectPtr<UMaterialInterface> AtlasMaterial;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Atlas;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> TerrainTiles;
	void ApplyLayout();
	void BuildArena();
	int32 NextSeed() const;
	void TileLevel();
	void UpdateCapital();
#if !UE_BUILD_SHIPPING
public:
	void CheckCapitalStage(int Stage) const;
private:
#endif
	int32 RoadCount = 0, PaintedRoads = 0;
	void BuildTrack(FIntPoint Link);
	void Piece(int32 Key, FVector2D Point, FVector2D Direction, int32 Style, float Swing = -1.f);
};

UCLASS()
class ENTIREWORLD_API AEWFrontierMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AEWFrontierMode();
};

UCLASS()
class ENTIREWORLD_API AEWFrontierController : public APlayerController
{
	GENERATED_BODY()
public:
	AEWFrontierController();
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaSeconds) override;
	void LookAtMap(FVector2D Point) { PendingView = Point; }
private:
	void Command(FKey Key);
	void ReleasePrimary();
	TWeakObjectPtr<AEWFrontierBoard> Board;
	uint32 Generation = 0;
	bool bFollow = false;
	TOptional<FVector2D> PendingView;
	FVector2D LastGoal = FVector2D::ZeroVector;
	FVector2D LastMouse = FVector2D::ZeroVector;
	bool bDragging = false;
	TOptional<FTransform> MapCamera;
};

UCLASS()
class ENTIREWORLD_API AEWFrontierHUD : public AHUD
{
	GENERATED_BODY()
public:
	AEWFrontierHUD();
	void RealmInput(FKey Key,TOptional<FVector2D> Pointer={});
	void DrawRealm();
	void RealmMap();
	void RealmHeader();
	void RealmLayer();
	void RealmTooltip(float X,float Y,float W,float H,FString Title,FString Body={},FString Action={});
	void RealmDrawTooltip();
	void RealmMapTooltip(const EW::Frontier::HUD::FRealmHit& Hit);
	float LabelWidth(const FString& Text,float Size) const;
	TArray<FString> RealmLines(const FString& Text,float Size,float Width) const;
	void RealmCopy(float X,float Y,float Width,const FString& Text,float Size,FLinearColor Tint,float Align=0);
	struct FRealmTooltip
	{
		FBox2D Bounds{ForceInit};
		FString Title, Body, Action;
	};
	FRealmTooltip RealmTip;
	void RealmInterfaceChecks();
	void RealmRouteGuide();
	FVector2D GuideMouse=FVector2D::ZeroVector;
	double GuideChanged=0;
	void RealmCharacter();
	void RealmJournal();
	void RealmTavern();
	void RealmHeroList();
	void RealmArmory();
	void RealmGearIndex();
	void RealmHeroBook();
	void RealmGiftCards();
	void HeroCardArt(EW::Frontier::FHeroCard Card,float X,float Y,float Size);
	void HeroDetail(float X,float Y,const FString& Text,int Limit,float Size,FLinearColor Tint);
	void HeroPortrait(EW::Frontier::EHeroId Id,float X,float Y,float Radius,FLinearColor Edge);
	void CommanderPortrait(int Hero,float X,float Y,float Radius,FLinearColor Edge);
	void RealmEncounter();
	void RealmShrine();
	UTexture2D* RealmFieldArt(int Site) const;
	void RealmEstateMarker(int Id,FVector2D At);
	void RealmSettlement(int Id);
	void RealmEstates();
	void RealmFieldOffice();
	static int FieldArtTile(const EW::Frontier::FImprovement& Improvement);
	void RealmOutskirtsAlert();
	void RealmUnitInfo();
	void RealmLineage();
	void RealmSystem();
	void AtlasLedger();
	void AtlasTown(int City,float Rail,float Header,float Height);
	void AtlasEffects(const EW::Frontier::FBattlefront& Battle);
	void AtlasDiscovery(EW::Frontier::EDiscovery Kind,float X,float Y,float Size);
	void AtlasSprite(int Id,float X,float Y,float W,float H,bool Flip=false,float Flash=0,bool Grounded=false);
	UTexture2D* AtlasPage(int Id);
	UTexture2D* TownPicture(const EW::Frontier::FCity& City);
	void AtlasView(int Family,float X,float Y,float W,float H);
	void RealmLoot();
	void RealmMark(float X,float Y,float Radius,bool Target,FLinearColor Team);
	void RealmBadge(int Index,float X,float Y,float Size);
	void RealmEnding();
	void RealmMarch();
	void RealmNewGame(bool ToTitle);
	bool RealmSystemInput(FKey Key,TOptional<FVector2D> Pointer);
	bool bRealmSettings=false, bRealmKeys=false, bRealmFinish=false;
	int RealmVolume=8, RealmSensitivity=10;
	EW::Frontier::HUD::ERealmAction RealmConfirm=EW::Frontier::HUD::ERealmAction::Cancel;
	void RealmCity();
	void RealmTownPage();
	void RealmExchange();
	void RealmObjectHit(float X,float Y,float W,float H,EW::Frontier::FRealmObject Object,int Id);
	void RealmRoster(EW::Frontier::FRealmObject Owner,float X,float Y,float Width,float Height,bool Editable,bool Hostile=false);
	void RealmRelease(FVector2D Pixel);
	void RealmSplitAmount(double X);
	void RealmAdjustQuantity(int Amount,bool Exact=false);
	void RealmQuantityButtons(float BarX,float BarY,float Width,int Value,int Limit);
	void RealmQuantityPresets(float X,float Y,int Value,int Limit);
	void RealmSplitDialog();
	void RealmTech();
	void RealmTechDetail();
	void RealmGuilds();
	void RealmCityscape();
	void BlueprintIcon(int Family,int Node,int School,float X,float Bottom,float Width);
	void RealmSpoils();
	void RealmGrowthChecks();
	UTexture2D* CitySheet(int Id);
	void CitySprite(int Set,int Tile,float X,float Bottom,float Width,float Alpha=1,float Stage=1,bool Highlight=false);
	UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> CitySheets;
	void RealmDistricts();
	void RealmRecruit();
	void RealmMenu();
	void RealmPlan();
	void RealmBattle();
	void DeploymentInput(FKey Key,TOptional<FVector2D> Pointer);
	void DrawOpening(const EW::Frontier::FBattlefront& Battle);
	void DrawBattleReview(const EW::Frontier::FDefense& Trial);
	void RealmBelfryReport();
	void WonderPortrait(EW::Frontier::EWonder Kind,int Part,float X,float Y,float Size);
	void RealmWonderVisit();
	void RealmWonderReport();
	void WonderGuards(const EW::Frontier::FRealmArmy& Army,float X,float Y);
	void DrawRealmTransition();
	void DrawSiegeTransition(const FTexture* Panorama,int Family=INDEX_NONE);
	int RealmCueStage=0;
	bool MoonWarning=false;
	void PlayMoonChime();
	void RealmAssault();
	void RealmDialog();
	void RealmDispatch();
	void RealmTreasury();
	void RealmTreasuryInput(const EW::Frontier::HUD::FRealmHit& Hit);
	void RealmResourceChecks();
	void RealmChecks();
	void RealmHeroChecks();
	void OpeningChecks();
	void AtlasChecks();
	void LineageChecks();
	void WonderChecks();
	void RealmArt(UTexture2D* Art,float X=0,float Y=0,float W=1600,float H=900);
	void RealmButton(float X,float Y,float W,float H,FString Text,EW::Frontier::HUD::ERealmAction Action,
		int A=0,int B=0,int C=0,bool Active=true,bool Primary=false);
	EW::Frontier::HUD::FRealmPanel RealmUI;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> FieldArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> LandmarksArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> GreenwayArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> MooncourtArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> StonehallArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> CompaniesArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> FellowshipArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> SchoolsArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> WildsArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> BelfryArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> TerrainArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> CragArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> BrushArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> WonderArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> LanternArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> BellChamberArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> NestArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> SanctuariesArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> PlacesArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> TreasuresArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> EstatesArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> HeroFaces;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> ArmoryArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> HeadwearArt;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> TalentsArt;
	void RealmTile(UTexture2D* Atlas,int Tile,float X,float Y,float Size,int Columns=4,int Rows=3);
	void RealmDiscovery();
	void PlaceArt(int Tile,float X,float Y,float Size);
	float CityTop=622.f;
	static constexpr float CityLeft = 310.f;
	bool CityOpen() const { return bPanel && (Subject==ESubject::City || Subject==ESubject::EnemyCity); }
	bool SelectionOpen() const { return bPanel && !InDialog() && !UnitOpen(); }
	bool FrontOpen() const { return bBattlefront; }
	bool InDialog() const { return InTown() || Interaction.IsSet(); }
	bool InTown() const { return TownId!=INDEX_NONE; }
	bool UnitOpen() const { return Inspecting.IsSet(); }
	bool ShowingHelp() const { return bHelp; }
	virtual void DrawHUD() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	bool BeginMapPress(FVector2D Pixel);
	void TrackMapPress(FVector2D Pixel,bool Released);
	FVector2D ConsumePan() { return std::exchange(PanPixels,FVector2D::ZeroVector); }
	void CancelMapPress();
	void Command(FKey Key, TOptional<FVector2D> Pointer = {});
private:
	struct FHit
	{
		FBox2D Box;
		EW::Frontier::EOrder Action;
		int32 Index;
	};
	UPROPERTY() TObjectPtr<UTexture2D> CitiesAtlas;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> BranfordArt;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> TownViews;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> AtlasPages;
	UPROPERTY() TArray<TObjectPtr<class USoundWave>> TownTracks;
	UPROPERTY() TObjectPtr<class UAudioComponent> TownPlayer;
	int32 PlayingTown=INDEX_NONE;
	bool bTownMuted=false;
	void SetTownMusic(int32 Family);
	void GarrisonPanel(const EW::Frontier::HUD::FCityPanel& City);
	void TownScene(const EW::Frontier::HUD::FCityPanel& City);
	bool bPanorama=false, bPanning=false;
	struct FTroopDrag
	{
		int32 City, FromHero, Stack, Count;
	};
	TOptional<FTroopDrag> Troops;
	int32 TroopSlot(FVector2D P) const;
	int32 DropCount(const EW::Frontier::HUD::FHeroCity& View,int32 HeroId) const;
	void DropTroops(FVector2D P);
	TOptional<EW::Frontier::FHeroCityPair> Interaction;
	uint32 InteractionGeneration=0;
	bool ValidInteraction() const;
	void SiegePanel(const EW::Frontier::HUD::FSiegePanel& View);
	bool BeginTroopPress(FVector2D P);
	int32 TownId=INDEX_NONE;
	bool bVisitRequested=false;
	void OpenTown(int32 City);
	void OpenInteraction(int32 City);
	void CloseInteraction();
	void InteractionPanel(const EW::Frontier::HUD::FHeroCity& View);
	void InteractionCommand(FKey Key,TOptional<FVector2D> Pointer);
	void WorldCommand(FKey Key,TOptional<FVector2D> Pointer);
	struct FUnitHit { FBox2D Bounds; EW::Frontier::HUD::FUnitTarget Target; };
	TArray<FUnitHit,TInlineAllocator<32>> UnitHits;
	TOptional<EW::Frontier::HUD::FUnitTarget> Inspecting;
	void UnitArea(float X,float Y,float W,float H,EW::Frontier::HUD::EUnitSource Source,int32 Index,int32 Stack=INDEX_NONE);
	bool UnitCommand(FKey Key,TOptional<FVector2D> Pointer);
	void DrawUnitWindow(const EW::Frontier::FSession& Session);
	void UnitPanel(const EW::Frontier::HUD::FUnitDetails& View);
	int32 HitIndexAt(FVector2D P) const;
	enum class EPointer : uint8 { Default, Button, City, Hero, Attack, AimSpell, Move, Grab, Pan, Drop, Blocked, Explore };
	EPointer PointerAt(FVector2D P,const EW::Frontier::FMatch& M) const;
	void DrawPointer(EPointer Shape);
	bool bCustomPointer=false;
	int32 LastWave=0;
	double AlertUntil=0;
	uint32 AlertGeneration=0;
	TOptional<FVector2D> PressPixel;
	FVector2D PanPixels=FVector2D::ZeroVector, PanLast=FVector2D::ZeroVector;
	UPROPERTY() TObjectPtr<UTexture2D> IconsAtlas;
	bool bPanel = false, bRoadManagement = false;
	UPROPERTY() TObjectPtr<UTexture2D> MiniTerrain;
	bool bMiniDrag = false;
	void Minimap(const EW::Frontier::HUD::FMinimap& Mini);
	void NavigateMinimap(FVector2D P,double HomeX);
	void ExecuteOrder(EW::Frontier::EOrder Action,int32 Index,FVector2D Point);
	void Deselect();
	// Inspecting a piece does not change the campaign's dispatch origin.
	enum class ESubject : uint8 { City, Hero, Column, EnemyCity };
	ESubject Subject = ESubject::City;
	int32 SubjectId = INDEX_NONE;
	int32 MapHitCount = 0;
	void Inspect(ESubject Next, int32 Id = INDEX_NONE);
	const EW::Frontier::FColumn* SelectedColumn() const;
	void SelectionFrame(FVector2D Center, float HalfW, float HalfH, bool Hover);
	int32 Aim=-1, SelectedFighter=-1;
	void BattlePanel(const EW::Frontier::HUD::FBattlePanel& View);
	void BattleCommand(FKey Key,TOptional<FVector2D> Pointer);
	void HeroPanel(float X,float W,const EW::Frontier::HUD::FHeroPanel& View);
	void OrdersPanel(float X,float W,const EW::Frontier::HUD::FDeployment& View);
	void ManagePanel(float X,float W,const EW::Frontier::HUD::FManagement& View);
	void RecruitPanel(int Id,const EW::Frontier::FCity& City);
	void CityFrame(int Sel,const EW::Frontier::FCity& City);
	void CityPanel(float X,float W,const EW::Frontier::HUD::FCityPanel& View);
	void EnemyPanel(float X,float W,int City,const EW::Frontier::FCity& Town,const EW::Frontier::HUD::FEnemyCityPanel& View);
	void ColumnPanel(float X,float W,const EW::Frontier::HUD::FArmyPanel& View);
	void Section(float X, float W, float Y, const TCHAR* Name);
	void Stat(float X, float W, float Y, int32 Symbol, FString Name, FString Value);
	struct FDispatchDraft
	{
		int32 Source = INDEX_NONE, Destination = INDEX_NONE, Count = 0;
	} Draft;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Fog;
	TArray<FColor> Clouds;
	uint32 FogRevision = 0;
	void DrawFog(const EW::Frontier::FExploration& Territory);
	TArray<FBox2D> Chrome;
	TWeakObjectPtr<AEWFrontierBoard> Board;
	TArray<FHit> Hits;
	float Scale = 1, Left = 0, Top = 0, NoticeUntil = 0;
	int32 LastEvent = 0;
	bool bHelp = false, bResume = false;
	FVector2D Mouse;
	FString Hint;
	FVector2D Screen(FVector2D Point);
	FVector2D ProjectMap(FVector2D Point);
	void Label(float X, float Y, FString Text, float Size, FLinearColor Tint, float Align = 0);
	void Rect(float X,float Y,float W,float H,FLinearColor Tint);
	void Line(float X,float Y,float U,float V,FLinearColor Tint,float WidthPx = 1);
	void Box(float X,float Y,float W,float H,FLinearColor Fill,FLinearColor Edge);
	void Gem(float X,float Y,float Radius,FLinearColor Tint);
	void Icon(int32 Index,float X,float Y,float W,float Opacity=1.f);
	UPROPERTY() TObjectPtr<UTexture2D> ArtAtlas;
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> BodySheets;
	UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> FieldSheets;
	void DrawField(const EW::Frontier::HUD::FFieldView& View);
	void DrawSoldier(int Id,float X,float Y,float Height,bool Reverse,float Flash);
	void CastleView(int Family,float X,float Y,float W,float H);
	void UnitCard(int Id,float X,float Y,float Height,FLinearColor Edge);
	void EntityArt(int Id,float X,float Y,float Radius,FLinearColor Edge);
	void Disc(float X,float Y,float R,FLinearColor Fill);
	void Portrait(int Id,float X,float Y,float Radius,FLinearColor Edge,UTexture2D* Page=nullptr);
	void Fade(float X,float Y,float W,float H,FLinearColor Start,FLinearColor End,bool Horizontal=false);
	void Meter(float X,float Y,float W,float H,float Ratio,FLinearColor Tint);
	void Tab(float X,float Y,float W,FString Title,EW::Frontier::EOrder Action,int Id,bool Selected);
	void Sheet(float X,float Y,float W,float H,FLinearColor Accent);
	void Badge(float X,float Y,int32 Strength,bool Friendly);
	void Plate(float X,float Y,float W,float H,FLinearColor Fill,FLinearColor Edge,float Cut=6.f);
	void HeroCard(const EW::Frontier::FHero& Hero,bool Selected,bool Multi);
	void Forecast(const EW::Frontier::HUD::FWaveForecast& Wave);
	void DrawRoute(FVector2D From,FVector2D To,bool Marching);
	bool Hit(float X,float Y,float W,float H,EW::Frontier::EOrder Action,int32 Index,FString Tooltip);
	void Button(float X,float Y,float W,float H,FString Text,EW::Frontier::EOrder Action,int32 Index,FString Tooltip,bool Active=false,bool Enabled=true);
	void Map(const EW::Frontier::HUD::FWorldMap& World);
	bool bBattlefront=false;
	void FrontPanel(const EW::Frontier::HUD::FFrontView& View);
	void FrontButton(const EW::Frontier::HUD::FFrontBar& View);
	void Banner(const EW::Frontier::HUD::FResourceBar& View);
	void DrawSelection(const EW::Frontier::FSession& Session);
	void Overlay(const EW::Frontier::HUD::FOverlay& View);
#if !UE_BUILD_SHIPPING
	void RunInputChecks();
#endif
};
