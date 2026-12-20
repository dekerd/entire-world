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
	Label(800,278,View.Nearby ? TEXT("병력 교환") : TEXT("도시 방문"),25,Gold,1);
	Button(1178,259,40,40,TEXT("×"),EOrder::Close,-1,TEXT("닫기   Esc"));
	Line(398,315,1202,315,Rule);
	Label(398,347,TEXT("영웅 군단"),17,Ally);
	Label(850,347,TEXT("도시 주둔군"),17,Gold);
	const bool OverHero=View.Nearby && Hit(398,378,352,192,EOrder::HeroStack,H.Id,{});
	const bool OverTown=View.Nearby && Hit(850,378,352,192,EOrder::CityStack,-1,{});
	UnitArea(850,378,352,192,EUnitSource::Garrison,View.Source);
	const int Delta=DropCount(View,H.Id);
	const bool Preview=Delta && (Back ? OverTown : OverHero);
	const int Move=Preview ? Delta : 0;
	Box(398,378,352,192,Preview && !Back ? Teal : Well,OverHero ? Ally : Rule);
	Portrait(H.Id,457,440,43,Ally);
	Label(521,420,H.Name(),24,Paper);
	Label(521,458,TEXT("Lv. ")+Num(H.Level()),17,Muted);
	Label(694,435,Num(H.Retinue+Move)+TEXT("명"),23,Ally,1);
	Line(417,496,730,496,Rule);
	int After=H.Formation.Total(true)+FMath::Max(0,Move)*View.Weight;
	int Remaining=-Move;
	for (const auto& G : H.Formation.Groups)
		if (Remaining>0 && G.Origin==View.Source)
		{
			const int Returned=FMath::Min(G.Count,Remaining);
			After-=Returned*G.Weight();
			Remaining-=Returned;
		}
	Label(418,521,TEXT("지도력   ")+Num(After)+TEXT(" / ")+Num(H.Capacity()),16,Muted);
	Meter(418,544,311,5,float(After)/H.Capacity(),Ally);

	Box(850,378,352,192,Preview && Back ? Teal : Well,OverTown ? Gold : Rule);
	Portrait(UnitArt(View.Source,C.Population),908,440,43,Gold);
	Label(968,420,C.Name,22,Paper);
	Label(968,459,C.RecruitName()+TEXT("  T")+Num(C.Population),16,Muted);
	Label(1152,430,Num(C.Guard-Move)+TEXT("명"),C.Guard>99 ? 17 : 22,Gold,1);
	Line(870,496,1182,496,Rule);
	FString Help;
	if (View.Nearby)
	{
		const FString Info=!View.Space ? TEXT("편성 8칸 가득 참") : !C.Guard ? TEXT("주둔군 모집 중") :
			View.Limit ? TEXT("최대 ")+Num(View.Limit)+TEXT("명 배정 가능") : TEXT("지도력 부족");
		Label(870,530,Info,17,Gold);
		if (View.Available) Label(694,521,TEXT("복귀 ")+Num(View.Available)+TEXT("명"),15,Muted,1);
		for (int Sign : {-1,1})
		{
			const auto Tint=Sign<0 ? Ally : Gold;
			const float Y=473-Sign*10;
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
		Label(800,462,TEXT("→"),35,Gold,1);
		Button(871,509,310,46,H.Busy() ? TEXT("전투 또는 회복 중") : TEXT("도시로 이동"),EOrder::Visit,H.Id,{},true,!H.Busy());
		Help=TEXT("영웅이 도시에 도착하면 병력을 교환할 수 있습니다");
	}
	Label(800,614,Help,17,Muted,1);
	if (Troops)
	{
		const int Id=Back ? Troops->FromHero : TroopSlot(Mouse);
		const int Moved=FMath::Abs(DropCount(View,Id));
		const float Px=FMath::Clamp(float(Mouse.X)-62,4.f,1472.f);
		const float Py=FMath::Clamp(float(Mouse.Y)-66,4.f,315.f);
		if (Mouse.Y>378) Line(Px+62,Py+54,Mouse.X,Mouse.Y,Gold,1.5f);
		Plate(Px,Py,124,54,Dark,Gold);
		Portrait(UnitArt(View.Source,C.Population),Px+29,Py+27,21,Gold);
		Label(Px+86,Py+27,Num(Moved ? Moved : Troops->Count)+TEXT("명"),19,Paper,1);
	}
}
