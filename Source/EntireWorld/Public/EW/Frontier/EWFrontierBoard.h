#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "EW/Frontier/EWCampaign.h"
#include "EWFrontierBoard.generated.h"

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
	void Restart();
	double Meridian = 0, CenterY = 0;
	uint32 Generation = 0;
	FVector2D Display(FVector2D Point) const { return EW::Frontier::FGlobe::Near(Point,Meridian); }
	static FVector Ground(FVector2D P, double Z = 0) { return FVector(-P.Y,P.X,Z); }
private:
	UPROPERTY(Transient) TMap<int32,TObjectPtr<USkeletalMeshComponent>> Pieces;
	UPROPERTY() TObjectPtr<UAnimSequence> AttackAnimation;
	UPROPERTY() TObjectPtr<UStaticMesh> TrackMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> TrackMaterial;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Tracks;
	void TileLevel();
	int32 RoadCount = 0;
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
	TWeakObjectPtr<AEWFrontierBoard> Board;
	uint32 Generation = 0;
	bool bFollow = false;
	TOptional<FVector2D> PendingView;
	FVector2D LastGoal = FVector2D::ZeroVector;
	FVector2D LastMouse = FVector2D::ZeroVector;
	bool bDragging = false;
};

UCLASS()
class ENTIREWORLD_API AEWFrontierHUD : public AHUD
{
	GENERATED_BODY()
public:
	AEWFrontierHUD();
	static constexpr float PanelX = 1224.f;
	static constexpr float CityTop = 638.f;
	static constexpr float CityLeft = 314.f;
	bool CityOpen() const { return bPanel && (Subject==ESubject::City || Subject==ESubject::EnemyCity); }
	bool SideOpen() const { return bPanel && !CityOpen(); }
	bool ShowingHelp() const { return bHelp; }
	virtual void DrawHUD() override;
	void Command(FKey Key, TOptional<FVector2D> Pointer = {});
private:
	struct FHit
	{
		FBox2D Box;
		EW::Frontier::EOrder Action;
		int32 Index;
	};
	UPROPERTY() TObjectPtr<UTexture2D> CitiesAtlas;
	UPROPERTY() TObjectPtr<UTexture2D> IconsAtlas;
	bool bPanel = false, bManage = false;
	UPROPERTY() TObjectPtr<UTexture2D> MiniTerrain;
	bool bMiniDrag = false;
	void Minimap();
	void NavigateMinimap(FVector2D P);
	void Deselect();
	// Inspecting a piece does not change the campaign's dispatch origin.
	enum class ESubject : uint8 { City, Hero, Column, EnemyCity };
	ESubject Subject = ESubject::City;
	int32 SubjectId = INDEX_NONE;
	int32 MapHitCount = 0;
	void Inspect(ESubject Next, int32 Id = INDEX_NONE);
	const EW::Frontier::FColumn* SelectedColumn() const;
	void SelectionFrame(FVector2D Center, float HalfW, float HalfH, bool Hover);
	void HeroPanel(float X, float W);
	void OrdersPanel(float X,float W);
	void ManagePanel(float X, float W);
	void EnemyPanel(float X, float W, int32 City);
	void ColumnPanel(float X, float W, const EW::Frontier::FColumn& Group);
	void Section(float X, float W, float Y, const TCHAR* Name);
	void Stat(float X, float W, float Y, int32 Symbol, FString Name, FString Value);
	struct FDispatchDraft
	{
		int32 Source = INDEX_NONE, Destination = INDEX_NONE, Count = 0;
	} Draft;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> Fog;
	TArray<FColor> Clouds;
	uint32 FogRevision = 0;
	void DrawFog();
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
	void Disc(float X,float Y,float R,FLinearColor Fill,bool Hero=false);
	void Badge(float X,float Y,int32 Strength,bool Friendly);
	void Plate(float X,float Y,float W,float H,FLinearColor Fill,FLinearColor Edge,float Cut=6.f);
	void HeroCard();
	void Forecast(float X);
	void DrawRoute(FVector2D From,FVector2D To,bool Marching);
	bool Hit(float X,float Y,float W,float H,EW::Frontier::EOrder Action,int32 Index,FString Tooltip);
	void Button(float X,float Y,float W,float H,FString Text,EW::Frontier::EOrder Action,int32 Index,FString Tooltip,bool Active=false,bool Enabled=true);
	void Map();
	void Banner();
	void Deck();
	void Overlay();
};
