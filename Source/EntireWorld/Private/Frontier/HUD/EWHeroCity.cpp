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
	const bool Exchange=C.Friendly;
	const bool Back=Troops && Troops->FromHero>=0;
	const auto Tint=Exchange ? Gold : Enemy;
	Rect(0,0,1600,900,Ink(0x030b17,.69f));
	Sheet(360,238,880,424,Tint);
	Label(398,282,Exchange ? TEXT("병력 교환") : TEXT("공성 준비"),26,Tint);
	Label(800,282,C.Name,23,Paper,1);
	Button(1178,259,40,40,TEXT("×"),EOrder::Close,-1,TEXT("닫기   Esc"));
	Line(398,317,1202,317,Rule);
	Label(398,350,Exchange ? TEXT("도시 주둔군") : TEXT("적 수비대"),18,Tint);
	Label(837,350,Exchange ? TEXT("영웅") : TEXT("출전할 영웅"),18,Ally);
	UnitArea(398,378,338,192,EUnitSource::Garrison,View.Source);
	const bool OverTown=Exchange && Hit(398,378,338,192,EOrder::Transfer,-1,{});
	Box(398,378,338,192,OverTown ? Base : Well,OverTown || Back ? Tint : Border);
	Portrait(UnitArt(View.Source,C.Population),462,451,48,Tint);
	Label(534,429,C.RecruitName(),C.RecruitName().Len()>5 ? 17 : 20,Paper);
	Label(534,469,C.Role,17,Muted);
	Label(687,450,Num(C.Guard)+TEXT("명"),C.Guard>99 ? 18 : 22,Tint,1);
	Line(417,514,716,514,Rule);
	Label(425,541,TEXT("성벽    ")+Num(C.Health)+TEXT(" / ")+Num(C.MaxHealth()),17,Muted);
	Label(654,541,TEXT("등급  ")+Num(C.Population),17,Tint,1);
	const float A=Exchange && !Back ? 761 : 812, B=Exchange && !Back ? 812 : 761;
	Line(A,474,B,474,Tint,2);
	Line(B,474,(A+B*2)/3,463,Tint,2);
	Line(B,474,(A+B*2)/3,485,Tint,2);
	const bool Pair=View.Recipients.Num()>1;
	FString Help=Exchange ? TEXT("주둔군과 영웅 사이로 드래그    ·    Shift 절반    ·    휠로 인원 조절") :
		TEXT("선택한 영웅이 성에 도착하면 공성이 시작됩니다");
	if (Exchange && !C.Guard) Help=TEXT("주둔군 모집 중");
	if (Troops) Help=TEXT("휠로 인원 조절    ·    우클릭 취소");
	for (const auto& R : View.Recipients)
	{
		const auto& H=*R.Hero;
		const float Y=378+(Pair ? H.Id*101 : 0), Height=Pair ? 91 : 192;
		const float Mid=Y+Height/2;
		const bool Hover=Exchange && R.Nearby && Hit(837,Y,365,Height,EOrder::Recipient,H.Id,{});
		const int Delta=DropCount(View,H.Id);
		const bool Preview=Delta && (Back ? OverTown : Hover);
		const auto Edge=Preview ? Gold : H.Busy() ? Muted : Ally;
		Box(837,Y,365,Height,Preview ? Teal : Well,Hover || Delta ? Edge : Border);
		Portrait(H.Id,837+(Pair ? 49 : 66),Mid,Pair ? 35 : 49,Edge);
		const float L=Pair ? 932 : 972;
		Label(L,Mid-(Pair ? 20 : 48),H.Name(),Pair ? 19 : 24,Paper);
		Label(1144,Mid-(Pair ? 20 : 48),Num(H.Retinue)+TEXT("명"),21,Edge,1);
		if (Exchange && R.Nearby)
		{
			int After=H.Formation.Total(true);
			if (Preview)
			{
				After+=FMath::Max(0,Delta)*View.Weight;
				int Remaining=-Delta;
				for (const auto& G : H.Formation.Groups)
					if (Remaining>0 && G.Origin==View.Source)
					{
						const int Returned=FMath::Min(G.Count,Remaining);
						After-=Returned*G.Weight();
						Remaining-=Returned;
					}
				Help=TEXT("주둔군 ")+Num(C.Guard)+TEXT(" → ")+Num(C.Guard-Delta)+TEXT("     ·     ")+H.Name()+TEXT(" ")+Num(H.Retinue)+TEXT(" → ")+Num(H.Retinue+Delta)+TEXT("     ·     휠로 인원 조절");
			}
			const float Row=Mid+(Pair ? 9 : 0);
			Label(L,Row,TEXT("지도력   ")+Num(After)+TEXT(" / ")+Num(H.Capacity()),17,Muted);
			Meter(L,Row+18,1176-L,5,float(After)/H.Capacity(),Edge);
			const FString Info=!R.Space ? TEXT("편성 8칸 가득 참") : R.Limit || !C.Guard ?
				TEXT("최대 ")+Num(R.Limit)+TEXT("명 배정 가능") : TEXT("지도력 부족");
			if (!Pair) Label(L,Mid+52,Preview ? Num(FMath::Abs(Delta))+(Back ? TEXT("명 복귀") : TEXT("명 배정")) : Info,17,Edge);
			if (Hover && !Preview && !R.Limit && !Back) Help=Info;
		}
		else
		{
			if (Exchange && !Pair) Help=TEXT("영웅이 도시 근처에 도착하면 병력을 교환할 수 있습니다");
			if (H.Busy()) Label(L,Mid+14,TEXT("회복 중"),17,Muted);
			else Button(L,Mid+(Pair ? 0 : 5),1176-L,Pair ? 35 : 48,Exchange ? TEXT("도시로 호출") : TEXT("공성 출발"),EOrder::Visit,H.Id,{},!Exchange);
		}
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
