#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EW/Frontier/EWRealmStories.h"
#include "Engine/Texture2D.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Engine/World.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "ImageCore.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

using namespace EW::Frontier;

namespace TownArt
{
enum ESheet { Branford, Moonwell, Stonecrest, Settlements, Wonders, Crowns, Meadow, MoonVale, StonePass, Harbor, Grove, Caldera, NumSheets };
struct FSprite { int Sheet, Tile; };
struct FLot { int Node; float X, Foot, Width; };

// Draw from the riverbank towards the viewer. The guild and the district each occupy one site.
constexpr FLot Lots[]={
	{5,584,362,213}, {8,1100,377,233}, {4,335,393,235}, {7,1379,401,278},
	{0,834,484,349}, {1,435,545,285}, {2,1262,549,292},
	{int(EDistrict::Granary),252,653,197}, {FCityBlueprint::Guild,1450,659,224},
	{3,625,678,273}, {6,1055,681,276}
};

int Architecture(int Family)
{
	constexpr int Style[]={Branford,Moonwell,Stonecrest,Branford,Moonwell,Stonecrest,Moonwell,
		Branford,Moonwell,Branford,Moonwell,Stonecrest,Moonwell,Stonecrest,Stonecrest,Stonecrest,
		Moonwell,Stonecrest,Moonwell,Branford,Moonwell,Stonecrest};
	static_assert(UE_ARRAY_COUNT(Style)>=Atlas::End);
	return Style[Family];
}

int Panorama(int Family,EProvince Region)
{
	switch (Region)
	{
	case EProvince::Ocean: return Harbor;
	case EProvince::Grove: return Grove;
	case EProvince::Foundry: return Caldera;
	case EProvince::Night: return MoonVale;
	case EProvince::Peaks: return StonePass;
	default: return Meadow+Architecture(Family);
	}
}

FSprite Model(int Family,int Node,int School)
{
	const int Theme=Architecture(Family);
	if (Node==0 && Family>=3)
	{
		if (Family<7) return {Crowns,Family-3};
		return Family<19 ? FSprite{Wonders,Family-7} : FSprite{Crowns,Family-19+4};
	}
	if (Node==4 && School>=0) return {Settlements,8+School};
	if (Node==8 && School>=0) return {Crowns,8+School};
	if (Node<FCityBlueprint::Core) return {Theme,Node};
	if (FCityBlueprint::IsGuild(Node))
	{
		const int Path=Node-FCityBlueprint::Guild;
		return Theme==Branford ? FSprite{Settlements,Path} : FSprite{Theme,9+Path};
	}
	switch (EDistrict(Node))
	{
	case EDistrict::Granary: return {Branford,9};
	case EDistrict::Exchange: return {Settlements,2};
	case EDistrict::Stables: return {Branford,10};
	default: return {Settlements,3};
	}
}

void Celebrate(AEWFrontierHUD* Owner,int Volume)
{
	const bool Listen=Volume>0 && Owner->GetWorld()->AllowAudioPlayback();
#if !UE_BUILD_SHIPPING
	const bool Record=FParse::Param(FCommandLine::Get(),TEXT("EWCityReel"));
	if (!Listen && !Record) return;
#else
	if (!Listen) return;
#endif
	constexpr int Rate=24000, Count=Rate*6/5;
	auto* Wave=NewObject<USoundWaveProcedural>(Owner);
	Wave->SetSampleRate(Rate);
	Wave->NumChannels=1;
	Wave->Duration=float(Count)/Rate;
	Wave->bLooping=false;
	TArray<int16> Frames;
	Frames.SetNumUninitialized(Count);
	auto Tone=[](float T,float Hz)
	{
		if (T<=0) return 0.f;
		const float Phase=T*Hz*2*PI;
		return FMath::Min(1.f,T*160)*FMath::Exp(-6.f*T)*(FMath::Sin(Phase)+.33f*FMath::Sin(2*Phase)+.10f*FMath::Sin(3*Phase));
	};
	for (int I=0;I<Count;++I)
	{
		const float T=float(I)/Rate;
		const float Chord=Tone(T,329.63f)+Tone(T-.12f,415.3f)+Tone(T-.24f,493.88f)+Tone(T-.38f,659.26f);
		Frames[I]=int16(8500*Chord*FMath::Min(1.f,(Wave->Duration-T)*20));
	}
#if !UE_BUILD_SHIPPING
	if (Record)
	{
		const auto PCM=MakeArrayView(reinterpret_cast<const uint8*>(Frames.GetData()),int32(Frames.Num()*sizeof(int16)));
		FFileHelper::SaveArrayToFile(PCM,*(FPaths::ProjectSavedDir()/TEXT("CityChime.pcm")));
		if (!Listen) return;
	}
#endif
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Frames.GetData()),Count*sizeof(int16));
	if (auto* Audio=UGameplayStatics::SpawnSound2D(Owner,Wave,Volume*.035f)) Audio->StopDelayed(Wave->Duration);
}
}

UTexture2D* AEWFrontierHUD::CitySheet(int Id)
{
	using namespace TownArt;
	static const TCHAR* Files[]={TEXT("Branford.png"),TEXT("Moonwell.png"),TEXT("Stonecrest.png"),TEXT("Settlements.png"),
		TEXT("Wonders.png"),TEXT("Crowns.png"),TEXT("Meadow.png"),TEXT("MoonVale.png"),TEXT("StonePass.png"),
		TEXT("Harbor.png"),TEXT("Grove.png"),TEXT("Caldera.png")};
	static_assert(UE_ARRAY_COUNT(Files)==NumSheets);
	if (CitySheets.IsEmpty()) CitySheets.SetNum(NumSheets);
	if (!CitySheets[Id])
	{
		FImage Source;
		const auto Path=FPaths::ProjectDir()/TEXT("Resources/Realm/Cities")/Files[Id];
		if (!ensureMsgf(FImageUtils::LoadImage(*Path,Source),TEXT("Missing city scene %s"),*Path)) return nullptr;
		if (Id<Meadow && Source.Format==ERawImageFormat::BGRA8)
		{
			// Eliminate low-alpha haze in the transparent gutters before blending neighbouring roofs.
			for (auto& Pixel:Source.AsBGRA8()) Pixel.A=uint8(FMath::Clamp((int(Pixel.A)-42)*255/200,0,255));
		}
		CitySheets[Id]=FImageUtils::CreateTexture2DFromImage(Source);
	}
	return CitySheets[Id];
}

void AEWFrontierHUD::CitySprite(int Set,int Tile,float X,float Bottom,float Width,float Alpha,float Stage,bool Highlight)
{
	using namespace TownArt;
	if (Tile<0 || Tile>=12 || Stage<=0 || Alpha<=0) return;
	auto* Art=CitySheet(Set);
	if (!Art) return;
	static constexpr int Rows[][4]={{0,342,709,1075},{0,322,667,1056},{0,342,698,1068},{0,329,689,1065},{0,333,675,1028},{0,343,688,1062}};
	const int Row=Tile/4;
	const float TopPixel=Rows[Set][Row], EndPixel=Rows[Set][Row+1];
	static constexpr int CrownGutter[3][5]={{0,379,724,1082,1448},{0,361,723,1079,1448},{0,349,709,1080,1448}};
	const float U=(Set==Crowns ? CrownGutter[Row][Tile%4]/1448.f : (Tile%4)*.25f)+.001f,V=TopPixel/1086.f;
	const float Du=Set==Crowns ? (CrownGutter[Row][Tile%4+1]-CrownGutter[Row][Tile%4])/1448.f-.002f : .248f;
	const float Span=(EndPixel-TopPixel)/1086.f;
	const float Height=Width*(EndPixel-TopPixel)/362.f;
	const auto PosX=Left+(X-Width*.5f)*Scale, PosY=Top+(Bottom-Height*Stage)*Scale;
	const float Light=Highlight ? 1.34f : 1.f;
	DrawTexture(Art,PosX,PosY,Width*Scale,Height*Scale*Stage,U,V+Span*(1-Stage),Du,Span*Stage,
		FLinearColor(Light,Light,Highlight ? 1.14f : 1.f,Alpha));
}

int AEWFrontierHUD::FieldArtTile(const FImprovement& Improvement)
{
	if (Improvement.Protection) return Improvement.Level==1 ? 6 : 1;
	if (Improvement.Income) return Improvement.Level==1 ? 2 : 7;
	return Improvement.Level==1 ? 4 : 5;
}

void AEWFrontierHUD::BlueprintIcon(int Family,int Node,int School,float X,float Bottom,float Width)
{
	const auto Sprite=TownArt::Model(Family,Node,School);
	CitySprite(Sprite.Sheet,Sprite.Tile,X,Bottom,Width);
}

void AEWFrontierHUD::RealmCityscape()
{
	using namespace EW::Frontier::HUD;
	using namespace TownArt;
	using Action=ERealmAction;
	auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& Town=M.Cities[Id];
	auto& W=M.Works[Id];
	const int School=FMath::Max(0,Town.School);
	const bool Active=RealmUI.Page==ERealmPage::City && !M.Transition.Active() && !bRealmSettings && RealmConfirm==Action::Cancel;
	const int Scene=Panorama(Town.Family,M.Provinces.RegionOf(Id));
	const double Now=GetWorld()->GetTimeSeconds();
	if (Active && (RealmUI.RevealCity!=Id || RealmUI.RevealDay!=M.Round || Now-RealmUI.RevealStart>2.45))
	{
		RealmUI.RevealCity=Id;
		RealmUI.RevealDay=M.Round;
		RealmUI.RevealNode=W.RevealBuilding();
		RealmUI.RevealLand=RealmUI.RevealNode<0 && W.NewOutskirts;
		if (RealmUI.RevealLand) W.NewOutskirts=false;
		if (RealmUI.RevealNode>=0 || RealmUI.RevealLand)
		{
			RealmUI.RevealStart=Now;
			Celebrate(this,RealmVolume);
		}
	}
	const float Elapsed=float(Now-RealmUI.RevealStart);
	const bool Playing=Active && RealmUI.RevealCity==Id && Elapsed<2.45f;
	const int New=Playing ? RealmUI.RevealNode : INDEX_NONE;
	const bool LandReveal=Playing && RealmUI.RevealLand;
	const bool Names=Active && RealmUI.ShowLots;
	const auto NodeAt=[&W](int Key)
	{
		if (Key==FCityBlueprint::Guild) return FMath::Max(Key,W.GuildNode());
		if (Key==FCityBlueprint::Core) return FMath::Max(Key,W.District());
		return Key;
	};
	const auto SiteBounds=[](const FLot& Lot)
	{
		return FBox2D({Lot.X-Lot.Width*.40f,Lot.Foot-Lot.Width*.67f},{Lot.X+Lot.Width*.40f,Lot.Foot+10.});
	};
	const auto Preview=[&](int Node)
	{
		if (W.Building>=0 || W.Has(Node)) return false;
		if (FCityBlueprint::IsGuild(Node))
			return W.GuildNode()<0 && (W.Has(M.Blueprint(Id).Choices[0].Prerequisite) || W.Has(M.Blueprint(Id).Choices[1].Prerequisite));
		if (FCityBlueprint::IsDistrict(Node)) return Town.Population>=2 && W.District()<0;
		return Node>0 && (Node+1)/2==Town.Population;
	};
	RealmArt(CitySheet(Scene),120,77,1480,649);
	int Hovered=INDEX_NONE;
	if (Active)
		for (const auto& Lot:Lots)
		{
			const int Node=NodeAt(Lot.Node);
			if (W.Has(Node) || W.Building==Node)
			{
				const auto Area=SiteBounds(Lot);
				if (Area.IsInside(Mouse)) Hovered=Node;
				RealmButton(Area.Min.X,Area.Min.Y,Area.GetSize().X,Area.GetSize().Y,{},Action::Landmark,Node);
			}
		}
	const auto Shadow=[this](float X,float Y,float R,float Opacity)
	{
		// Canvas polygon helpers ignore alpha. Fade a translucent ellipse all the
		// way out to the grass instead of stamping an opaque base under each roof.
		constexpr int Sides=32;
		TArray<FCanvasUVTri> Faces;
		Faces.SetNumZeroed(Sides);
		const FVector2D Center(Left+X*Scale,Top+Y*Scale);
		const auto Rim=[&](int Edge)
		{
			const float Angle=Edge*(2.f*PI/Sides);
			return Center+FVector2D(.55f*FMath::Cos(Angle),.145f*FMath::Sin(Angle))*(R*Scale);
		};
		for (int I=0;I<Sides;++I)
		{
			auto& Face=Faces[I];
			Face.V0_Pos=Center;
			Face.V1_Pos=Rim(I);
			Face.V2_Pos=Rim(I+1);
			Face.V0_Color=Ink(0x201708,.79f*Opacity);
			Face.V1_Color=Face.V2_Color=Ink(0x201708,0.f);
		}
		FCanvasTriangleItem Shade(Faces,GWhiteTexture);
		Shade.BlendMode=SE_BLEND_Translucent;
		Canvas->DrawItem(Shade);
	};
	const auto Place=[&](FSprite Picture,float X,float Y,float Size,bool Building,bool Reveal,bool Lit)
	{
		const float Raw=Reveal ? FMath::Clamp(Elapsed/.68f,0.f,1.f) : 1.f;
		const float Progress=Raw*Raw*(3.f-2.f*Raw);
		Shadow(X+Size*.065f,Y-Size*.078f,Size,1.f);
		if (Building || Progress<1)
			CitySprite(Branford,11,X,Y,Size*.86f,1.f-Progress*float(!Building));
		if (!Building)
			CitySprite(Picture.Sheet,Picture.Tile,X,Y,Size,1,Progress,Lit || (Reveal && Elapsed<.78f));
		if (Reveal && Elapsed<1.6f)
		{
			const float Flare=FMath::Clamp(1.6f-Elapsed,0.f,1.f);
			for (int I=0;I<32;++I)
			{
				const float Age=FMath::Fmod(Elapsed*1.18f+I*.341f,1.f);
				const float J=X+Size*.47f*FMath::Sin(8.3f*I+Age*.32f);
				const float K=Y-Size*(.1f+.78f*Progress*Age);
				const float R=(1.8f+float(I%4))*FMath::Sin(Age*PI);
				const auto Glow=Ink(0xffeeaa,Flare*.92f);
				Gem(J,K,R,Glow);
				if (!(I%3)) { Line(J-R*2,K,J+R*2,K,Glow,1); Line(J,K-R*2,J,K+R*2,Glow,1); }
			}
		}
	};
	int DesignNode=INDEX_NONE;
	for (const auto& Lot:Lots)
	{
		const int Node=NodeAt(Lot.Node);
		const bool Building=W.Building==Node;
		if (!W.Has(Node) && !Building)
		{
			if (Active && Preview(Node) && Node<FCityBlueprint::Core && FVector2D::Distance(Mouse,{Lot.X,Lot.Foot-1})<=23)
			{
				DesignNode=Node;
				const auto Plan=Model(Town.Family,Node,School);
				CitySprite(Plan.Sheet,Plan.Tile,Lot.X,Lot.Foot,Lot.Width,.52f);
			}
			continue;
		}
		Place(Model(Town.Family,Node,Town.School),Lot.X,Lot.Foot,Lot.Width,Building,Node==New,Node==Hovered);
	}
	const bool RuralWork=W.Crew.Active() && W.Crew.Site==INDEX_NONE;
	const auto& Frontier=W.Outskirts;
	const bool HasField=Frontier.Level>0;
	const bool RuralHover=Active && (HasField || RuralWork) && FBox2D({766,520},{914,660}).IsInside(Mouse);
	const auto Farm=M.Improvement(Id,INDEX_NONE,Frontier.Use,Frontier.Level);
	if (HasField || RuralWork)
	{
		const FSprite LandArt={Settlements,FieldArtTile(Farm)};
		Place(LandArt,841,650,156,RuralWork && !HasField,LandReveal,RuralHover);
		if (RuralWork && HasField) CitySprite(Branford,11,884,657,82);
		if (Active)
		{
			RealmButton(766,520,148,140,{},Action::FieldOffice,Id,INDEX_NONE);
			if (Names || RuralWork || RuralHover || LandReveal)
			{
				const auto Text=RuralWork ? TEXT("외곽 공사  ·  ")+Num(W.Crew.Days)+TEXT("일") :
					LandReveal ? Farm.Name+TEXT("  ·  완공") : Farm.Name;
				const float Width=FMath::Max(158.f,Text.Len()*16.f+28);
				Plate(841-Width*.5f,641,Width,34,Base,LandReveal ? Ally : Border,6);
				Label(841,658,Text,16,LandReveal ? Ally : Gold,1);
			}
		}
	}
	if (!Active) return;
	for (const auto& Lot:Lots)
	{
		const int Node=NodeAt(Lot.Node);
		const bool Building=W.Building==Node;
		const bool Available=Preview(Node);
		if (!Building && !W.Has(Node) && !Available) continue;
		const bool Focus=Hovered==Node || Node==New;
		if (!Names && !Building && !Focus && !Available) continue;
		const float X=Lot.X,Y=Lot.Foot-1;
		const FString Name=Available && FCityBlueprint::IsGuild(Node) ? TEXT("고유 길드") :
			Available && FCityBlueprint::IsDistrict(Node) ? TEXT("특화 건물") : M.Project(Id,Node,School).Name;
		if (Available)
		{
			const bool Over=FVector2D::Distance(Mouse,{X,Y})<=23;
			Disc(X,Y,21,Ink(0x151e25,.88f));
			Disc(X,Y,18,Over ? Paper : Gold);
			Disc(X,Y,16,Over ? Teal : Base);
			Line(X-7,Y,X+7,Y,Gold,3);
			Line(X,Y-7,X,Y+7,Gold,3);
			RealmButton(X-22,Y-22,44,44,{},Action::Landmark,Node);
			if (!Names && !Over) continue;
		}
		FString Title=Name;
		if (Building) Title+=TEXT("  ·  ")+Num(W.BuildLeft)+TEXT("턴");
		else if (Focus && W.Original(Node)) Title+=Id==0 ? TEXT("  ·  처음부터 보유") : TEXT("  ·  점령 전 건물");
		else if (Node==New) Title+=TEXT("  ·  완공");
		const float Mid=Y+(Available ? -42 : 0);
		const float Width=FMath::Max(114.f,Title.Len()*16.f+28);
		const auto Tint=Building || Available ? Gold : Focus ? Ally : Paper;
		Plate(X-Width*.5f,Mid-17,Width,34,Ink(0x06141e,.94f),Focus ? Ally : Border,6);
		Label(X,Mid,Title,16,Tint,1);
		RealmButton(X-Width*.5f,Mid-17,Width,34,{},Action::Landmark,Node);
		if (Building)
		{
			const auto Project=M.Project(Id,Node,School);
			Meter(X-Width*.5f+5,Mid+14,Width-10,3,1.-double(W.BuildLeft)/Project.Turns,Gold);
		}
	}
	const bool HasRegion=M.Provinces.RegionOf(Id)!=EProvince::None;
	const FString Fields=W.Crew.Active() ? TEXT("외곽 공사 ")+Num(W.Crew.Days)+TEXT("일") : FString(TEXT("외곽 개발"));
	RealmButton(930,94,163,43,Fields,Action::FieldOffice,Id,W.Crew.Active() ? W.Crew.Site : INDEX_NONE);
	if (HasRegion) RealmButton(1102,94,134,43,TEXT("지역 장부"),Action::Ledger);
	RealmButton(1245,94,155,43,TEXT("도시 이야기"),Action::Skyline);
	RealmButton(1409,94,165,43,Names ? TEXT("이름표 숨기기") : TEXT("건물 이름표"),Action::Lots,0,0,0,true,Names);
	if (LandReveal || (New<0 && RuralHover))
	{
		const auto ActiveFarm=RuralWork ? M.Improvement(Id,INDEX_NONE,W.Crew.Use,Frontier.Level+1) : Farm;
		const auto Edge=LandReveal ? Ally : Gold;
		Plate(144,94,562,88,Ink(0x081825,.94f),Edge,9);
		CitySprite(Settlements,FieldArtTile(ActiveFarm),193,173,76);
		Label(248,121,ActiveFarm.Name,22,Paper);
		Label(615,121,LandReveal ? TEXT("완공") : RuralWork ? TEXT("작업 중") : TEXT("근교"),16,Edge,1);
		Label(248,155,ActiveFarm.Effect(),16,Edge);
		RealmButton(144,94,562,88,{},Action::FieldOffice,Id,INDEX_NONE);
		return;
	}
	const int Detail=New>=0 ? New : DesignNode>=0 ? DesignNode : Hovered;
	if (Detail<0) return;
	const auto Project=M.Project(Id,Detail,School);
	const FString Name=Project.Name;
	const bool Complete=Detail==New;
	const bool Pending=Detail==W.Building;
	const FString TopLine=Complete ? TEXT("완공") : Detail==DesignNode ? GoldAmount(Project.Gold) : Pending ? TEXT("건설 중") :
		W.Original(Detail) ? (Id==0 ? TEXT("기존 건물") : TEXT("점령 전 건물")) : TEXT("건설 완료");
	const auto Edge=Complete ? Ally : Gold;
	const auto ModelId=Model(Town.Family,Detail,School);
	const FString Benefit=M.BuildingBenefit(Id,Detail);
	const bool Witness=W.Has(Detail) && !Complete;
	const float PanelWidth=Witness ? 756.f : 562.f;
	const float PanelHeight=Witness ? 119.f : 88.f;
	Plate(144,94,PanelWidth,PanelHeight,Ink(0x081825,.94f),Edge,9);
	CitySprite(ModelId.Sheet,ModelId.Tile,193,173,76);
	Label(248,121,Name,22,Paper);
	Label(144+PanelWidth-91,121,TopLine,16,Edge,1);
	Label(248,155,Benefit,Benefit.Len()>28 ? 14 : 16,Edge);
	if (Witness)
	{
		const FString Tale=Stories::BuildingMemory(Town.Family,Detail);
		Label(169,188,Tale,Tale.Len()>47 ? 14 : 15,Paper);
	}
	RealmButton(144,94,PanelWidth,PanelHeight,{},Action::Landmark,Detail);
}

// Seen only after opening a scouted enemy city. This view never issues orders.
void AEWFrontierHUD::RealmSpoils()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City;
	const auto& Town=M.Cities[Id];
	const auto& W=M.Works[Id];
	const auto& Plan=M.Blueprint(Id);
	// AtlasTown owns the right side, including relic and regional ledger targets.
	const bool HasRegion=M.Provinces.RegionOf(Id)!=EProvince::None;
	const float Width=HasRegion ? (726.f-77.f)*1.5f : 1600.f;
	constexpr float Y=551;
	Fade(0,Y-52,Width,52,Ink(0x081320,0.f),Ink(0x081320,.88f),false);
	Rect(0,Y,Width,726-Y,Ink(0x081320,.88f));
	const int Chosen=W.GuildNode();
	const auto Unit=M.UnitName(Id,Town.Population,ECompany::Regular,Town.School);
	const FString Prize=W.EverHeld ? TEXT("탈환 시   ·   ")+Unit+TEXT(" 모집 재개") :
		TEXT("첫 점령 시   ·   ")+Unit+TEXT(" ")+Num(FRealm::Volunteers)+TEXT("명 귀순");
	Label(35,Y+24,Prize,19,Gold);
	Label(Width*.5f+22,Y+24,Chosen>=0 ? TEXT("기존 길드 복구") : TEXT("점령 후 길드 한 곳을 선택"),17,Paper);
	Rect(29,Y+47,Width-58,1,Border);
	Rect(Width*.5f,Y+62,1,94,Border);
	for (int J=0;J<2;++J)
	{
		const int Node=FCityBlueprint::Guild+J;
		const auto& Site=Plan.Choices[J];
		const auto Building=TownArt::Model(Town.Family,Node,0);
		const float X=23+Width*.5f*J;
		const bool Closed=Chosen>=0 && Chosen!=Node;
		const auto Project=M.Project(Id,Node,0);
		const FString How=Closed ? TEXT("다른 길드 선택됨") : W.Has(Node) ? TEXT("탈환하면 다시 사용") :
			W.Has(Site.Prerequisite) ? TEXT("바로 건설 가능   ·   ")+GoldAmount(Project.Gold) :
			FString(Plan.Buildings[Site.Prerequisite])+TEXT(" 건설 후 해금");
		CitySprite(Building.Sheet,Building.Tile,X+53,Y+156,102,Closed ? .52f : 1.f);
		Label(X+121,Y+75,Site.Name,21,Closed ? Muted : Paper);
		const FString Description=FCityBlueprint::Benefit(Site.Craft);
		Label(X+121,Y+110,Description,Description.Len()>24 ? 14 : 16,Closed ? Muted : Ally);
		Label(X+121,Y+143,How,15,Closed ? Muted : Gold);
	}
}

void AEWFrontierHUD::RealmGuilds()
{
	using namespace EW::Frontier::HUD;
	using Action=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const int City=RealmUI.City, Family=M.Cities[City].Family;
	const auto& W=M.Works[City];
	const auto& Plan=M.Blueprint(City);
	const int Chosen=W.GuildNode(), AllyCity=M.Partner(City);
	Sheet(90,96,1420,750,Gold);
	Label(143,145,M.Cities[City].Name+TEXT("의 길드"),29,Gold);
	Label(145,192,TEXT("한 곳만 지을 수 있습니다. 완공하면 짝을 맺은 두 도시에서 서로의 기술을 씁니다."),18,Paper);
	RealmButton(1402,119,54,47,TEXT("×"),Action::Back);
	for (int J=0;J<2;++J)
	{
		const int Node=FCityBlueprint::Guild+J;
		const auto& Site=Plan.Choices[J];
		const auto P=M.Project(City,Node,0);
		const auto Reason=M.BuildBlock(City,Node,0);
		const bool Owned=Chosen==Node, Closed=Chosen>=0 && !Owned;
		const float X=140+J*670;
		const auto Edge=Owned ? Ally : Closed ? Rule : Border;
		Plate(X,232,649,246,Owned ? Ink(0x113436) : Well,Edge,8);
		const auto Building=TownArt::Model(Family,Node,0);
		CitySprite(Building.Sheet,Building.Tile,X+108,425,179,Closed ? .40f : 1.f);
		Label(X+216,274,Site.Name,24,Closed ? Muted : Gold);
		Label(X+216,315,FString(TEXT("선행 건물   "))+Plan.Buildings[Site.Prerequisite],16,W.Has(Site.Prerequisite) ? Ally : Muted);
		const FString Description=FCityBlueprint::Benefit(Site.Craft);
		Label(X+216,356,Description,Description.Len()>28 ? 14 : 17,Closed ? Muted : Paper);
		const auto Status=Reason.IsEmpty() ? GoldAmount(P.Gold)+(P.Turns==1 ? TEXT("   ·   즉시 건설") : TEXT("   ·   ")+Num(P.Turns)+TEXT("턴 건설")) :
			W.Building==Node ? TEXT("완공까지 ")+Num(W.BuildLeft)+TEXT("턴") : W.Has(Node) ? FString(TEXT("기술 사용 중")) : Reason;
		RealmButton(X+216,391,401,54,Status,Action::Build,Node,0,0,Reason.IsEmpty(),true);
	}
	const float LineY=538;
	Label(146,LineY,TEXT("도시 간 협약"),25,Gold);
	Rect(141,573,1315,1,Rule);
	if (AllyCity>=0)
	{
		const auto& Other=M.Cities[AllyCity];
		const auto PartnerNode=M.Works[AllyCity].GuildNode();
		Label(330,LineY,Other.Name+TEXT("와 기술 공유 중"),19,Ally);
		const auto Pic=TownArt::Model(Other.Family,PartnerNode,0);
		CitySprite(Pic.Sheet,Pic.Tile,226,751,135);
		Label(342,633,Other.Name+TEXT("   ·   ")+M.Project(AllyCity,PartnerNode,0).Name,23,Paper);
		Label(342,680,TEXT("받은 기술     ")+FString(FCityBlueprint::Benefit(M.GuildCraft(AllyCity))),18,Ally);
		Label(342,717,TEXT("보낸 기술     ")+FString(FCityBlueprint::Benefit(M.GuildCraft(City))),18,Gold);
		Label(146,787,TEXT("어느 한 도시라도 잃으면 협약은 끝납니다. 직접 해지하면 다음 날 새로 맺을 수 있습니다."),16,Muted);
		RealmButton(1202,645,233,58,TEXT("협약 해지"),Action::Dissolve);
		return;
	}
	TArray<int,TInlineAllocator<24>> Towns;
	for (int J=0;J<M.Cities.Num();++J) if (J!=City && M.Cities[J].Friendly) Towns.Add(J);
	if (!Towns.Num())
	{
		Label(800,659,TEXT("첫 원정에서 어떤 기술을 가져올까요?"),22,Gold,1);
		Label(800,712,TEXT("다른 도시를 점령하고 그곳에 길드를 세우면 두 도시가 기술을 나눌 수 있습니다."),18,Paper,1);
		return;
	}
	Towns.StableSort([&M,City](int A,int B){return M.PactBlock(City,A).IsEmpty() && !M.PactBlock(City,B).IsEmpty();});
	constexpr int PerPage=3;
	const int Last=(Towns.Num()-1)/PerPage, Page=FMath::Clamp(RealmUI.TradePage,0,Last);
	Label(330,LineY,TEXT("도시마다 한 곳과 교류   ·   함락되면 해지"),17,Muted);
	if (Last)
	{
		RealmButton(1206,513,63,44,TEXT("‹"),Action::TradePage,Page-1,0,0,Page>0);
		Label(1329,535,Num(Page+1)+TEXT(" / ")+Num(Last+1),18,Paper,1);
		RealmButton(1389,513,63,44,TEXT("›"),Action::TradePage,Page+1,0,0,Page<Last);
	}
	for (int K=0;K<PerPage && Page*PerPage+K<Towns.Num();++K)
	{
		const int Other=Towns[Page*PerPage+K], Node=M.Works[Other].GuildNode();
		const auto Reason=M.PactBlock(City,Other);
		const float Y=619+K*75;
		Label(148,Y,M.Cities[Other].Name,20,Paper);
		Label(342,Y,Node<0 ? FString(TEXT("길드 미선택")) : M.Project(Other,Node,0).Name,18,Gold);
		Label(590,Y,FCityBlueprint::Benefit(M.GuildCraft(Other)),16,Muted);
		RealmButton(1196,Y-25,254,50,Reason.IsEmpty() ? TEXT("협약 체결") : Reason,Action::Pact,Other,0,0,Reason.IsEmpty(),true);
	}
}
