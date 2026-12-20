#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FHeroCity;

// EW: DP-HUD-INTERACTION
void AEWFrontierHUD::InteractionPanel(const FHeroCity& View)
{
	using namespace EW::Frontier::HUD;
	const auto& C=View.Town;
	const auto& H=View.Hero;
	const bool Back=Troops && Troops->FromHero>=0;
	const auto& B=ExchangeBounds;
	Rect(0,0,1600,900,Ink(0x030b17,.76f));
	Sheet(B.Min.X,B.Min.Y,B.GetSize().X,B.GetSize().Y,Gold);
	constexpr float L=376,R=850,W=374;
	Line(L,248,680,248,Border);
	Gem(689,248,5,Gold);
	Label(800,248,View.Nearby ? TEXT("병력 교환") : TEXT("도시 방문"),25,Gold,1);
	Gem(911,248,5,Gold);
	Line(920,248,1170,248,Border);
	Button(1198,226,40,40,TEXT("×"),EOrder::Close,-1,TEXT("닫기   Esc"));

	const bool OverHero=View.Nearby && Hit(L,449,W,136,EOrder::HeroStack,H.Id,{});
	const bool OverTown=View.Nearby && Hit(R,449,W,136,EOrder::CityStack,-1,{});
	UnitArea(R,449,W,136,EUnitSource::Garrison,View.Source);
	const int Delta=DropCount(View,H.Id);
	const bool Preview=Delta && (Back ? OverTown : OverHero);
	const int Move=Preview ? Delta : 0;
	int After=H.Formation.Total(true)+FMath::Max(0,Move)*View.Weight;
	int Remaining=FMath::Max(0,-Move);
	int Count[FCity::Tiers]={};
	int First=INDEX_NONE;
	for (int I=0;I<FFormation::Slots;++I)
	{
		const auto& G=H.Formation.Groups[I];
		if (!G.Count || G.Origin!=View.Source) continue;
		if (First==INDEX_NONE) First=I;
		const int Returned=FMath::Min(G.Count,Remaining);
		After-=Returned*G.Weight();
		Remaining-=Returned;
		Count[G.Tier-1]+=G.Count-Returned;
	}
	Count[C.Population-1]+=FMath::Max(0,Move);
	Plate(L,288,W,116,Ink(0x10333e),Ink(0x2a736e));
	Portrait(H.Id,L+61,346,46,Ally);
	Label(L+126,322,H.Name(),25,Paper);
	Label(L+219,323,TEXT("Lv. ")+Num(H.Level()),17,Ally);
	Label(L+126,359,TEXT("지도력    ")+Num(After)+TEXT(" / ")+Num(H.Capacity()),16,Paper);
	Meter(L+126,380,222,5,float(After)/H.Capacity(),Ally);

	Plate(R,288,W,116,Ink(0x342c25),Border);
	CastleView(C.Family,R+7,295,156,102);
	Fade(R+130,295,35,102,Mist,Ink(0x342c25),true);
	Label(R+180,324,C.Name,23,Paper);
	Label(R+180,359,TEXT("성벽    ")+Num(C.Health)+TEXT(" / ")+Num(C.MaxHealth()),16,Paper);
	Meter(R+180,380,170,5,float(C.Health)/C.MaxHealth(),Gold);

	Label(L,428,TEXT("영웅 군단"),17,Ally);
	Label(L+321,428,TEXT("총 ")+Num(H.Retinue+Move)+TEXT("명"),17,Ally,1);
	Label(R,428,TEXT("도시 주둔군"),17,Gold);
	Box(L,449,W,136,Preview && !Back ? Teal : Well,OverHero ? Ally : Rule);
	Box(R,449,W,136,Preview && Back ? Teal : Well,OverTown ? Gold : Rule);
	UnitCard(UnitArt(View.Source,C.Population),R+59,517,117,Gold);
	Label(R+125,497,C.RecruitName(),20,Paper);
	Label(R+125,535,TEXT("T")+Num(C.Population)+TEXT("    ")+C.Role,16,Muted);
	Label(R+323,516,Num(C.Guard-Move)+TEXT("명"),C.Guard>99 ? 18 : 22,Gold,1);

	int Kinds=0;
	for (int N : Count) Kinds+=N>0;
	if (!Kinds) Label(L+W/2,517,View.Nearby ? TEXT("여기로 병력 배정") : TEXT("이 도시 출신 병력 없음"),17,Muted,1);
	int Column=0;
	for (int I=0;I<FCity::Tiers;++I)
	{
		if (!Count[I]) continue;
		const float X=Kinds==1 ? L+59 : L+W*(Column+.5f)/Kinds;
		UnitCard(UnitArt(View.Source,I+1),X,Kinds==1 ? 517 : 503,Kinds==1 ? 117 : 84,Ally);
		if (Kinds==1)
		{
			Label(L+125,497,C.Unit(I+1).Name,20,Paper);
			Label(L+125,535,TEXT("T")+Num(I+1)+TEXT("    ")+C.Role,16,Muted);
			Label(L+323,516,Num(Count[I])+TEXT("명"),22,Ally,1);
		}
		else Label(X,565,TEXT("T")+Num(I+1)+TEXT("  ")+Num(Count[I])+TEXT("명"),14,Ally,1);
		++Column;
	}
	FString Help;
	if (View.Nearby)
	{
		const FString Info=!View.Space ? TEXT("편성 8칸 가득 참") : !C.Guard ? TEXT("주둔군 모집 중") :
			View.Limit ? TEXT("최대 ")+Num(View.Limit)+TEXT("명 배정 가능") : TEXT("지도력 부족");
		Label(R,610,Info,16,Gold);
		Label(L,610,C.Name+TEXT(" 출신    ")+Num(View.Available+Move)+TEXT("명"),16,Ally);
		for (int Sign : {-1,1})
		{
			if (Troops && (Sign>0)!=Back) continue;
			const auto Tint=Sign<0 ? Ally : Gold;
			const float Y=Troops ? 540 : 517-Sign*10;
			Line(775,Y,825,Y,Tint,2);
			Line(800+Sign*25,Y,800+Sign*14,Y-7,Tint,2);
			Line(800+Sign*25,Y,800+Sign*14,Y+7,Tint,2);
		}
		Help=Troops ? TEXT("휠로 인원 조절    ·    우클릭 취소") :
			TEXT("주둔군과 영웅 사이로 드래그    ·    Shift 절반    ·    휠로 인원 조절");
		if (Preview) Help=H.Name()+TEXT("  ")+Num(H.Retinue)+TEXT(" → ")+Num(H.Retinue+Move)+
			TEXT("명       ·       ")+C.Name+TEXT("  ")+Num(C.Guard)+TEXT(" → ")+Num(C.Guard-Move)+TEXT("명");
	}
	else
	{
		Label(800,517,TEXT("→"),35,Gold,1);
		Button(871,596,332,42,H.Busy() ? TEXT("전투 또는 회복 중") : TEXT("도시로 이동"),EOrder::Visit,H.Id,{},true,!H.Busy());
		Help=TEXT("영웅이 도시에 도착하면 병력을 교환할 수 있습니다");
	}
	Label(800,661,Help,17,Muted,1);
	if (Troops && Mouse.Y>=404 && Mouse.Y<=630 && Mouse.X>=L && Mouse.X<R+W)
	{
		Label(800,499,Num(Preview ? FMath::Abs(Move) : Troops->Count)+TEXT("명"),19,Back ? Gold : Ally,1);
	}
	else if (Troops)
	{
		const float Px=FMath::Clamp(float(Mouse.X)-62,4.f,1472.f);
		const float Py=FMath::Clamp(float(Mouse.Y)-85,4.f,824.f);
		Plate(Px,Py,124,72,Dark,Gold);
		const int Tier=Back && First!=INDEX_NONE ? H.Formation.Groups[First].Tier : C.Population;
		UnitCard(UnitArt(View.Source,Tier),Px+32,Py+36,60,Gold);
		Label(Px+86,Py+36,Num(Troops->Count)+TEXT("명"),19,Paper,1);
	}
}
