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
	constexpr float L=363,R=907,W=330;
	Sheet(344,TownDockTop,912,289,Gold);
	Line(L,623,673,623,Border);
	Gem(682,623,5,Gold);
	Label(800,623,View.Nearby ? TEXT("병력 배정") : TEXT("도시 방문"),24,Gold,1);
	Gem(918,623,5,Gold);
	Line(927,623,R+W,623,Border);
	const bool OverHero=View.Nearby && Hit(L,722,W,116,EOrder::HeroStack,H.Id,{});
	const bool OverTown=View.Nearby && Hit(R,722,W,116,EOrder::CityStack,-1,{});
	UnitArea(R,722,W,116,EUnitSource::Garrison,View.Source);
	const int Delta=DropCount(View,H.Id);
	const bool Preview=Delta && (Back ? OverTown : OverHero);
	const int Move=Preview ? Delta : 0;
	int After=H.Formation.Total(true)+FMath::Max(0,Move)*View.Weight;
	int Remaining=FMath::Max(0,-Move);
	int Count[FCity::Tiers]={};
	for (int I=0;I<FFormation::Slots;++I)
	{
		const auto& G=H.Formation.Groups[I];
		if (!G.Count || G.Origin!=View.Source) continue;
		const int Returned=FMath::Min(G.Count,Remaining);
		After-=Returned*G.Weight();
		Remaining-=Returned;
		Count[G.Tier-1]+=G.Count-Returned;
	}
	Count[C.Population-1]+=FMath::Max(0,Move);
	Portrait(H.Id,L+34,676,33,Ally);
	Label(L+82,663,H.Name(),21,Paper);
	Label(L+160,663,TEXT("Lv. ")+Num(H.Level()),15,Muted);
	Label(L+278,663,TEXT("총 ")+Num(H.Retinue+Move)+TEXT("명"),17,Ally,1);
	Label(L+82,693,TEXT("지도력  ")+Num(After)+TEXT(" / ")+Num(H.Capacity()),15,Paper);
	Meter(L+211,692,113,5,float(After)/H.Capacity(),Ally);
	CastleView(C.Family,R,646,94,61);
	Label(R+110,663,C.Name,20,Paper);
	Label(R+110,693,TEXT("도시 주둔군"),16,Gold);
	Label(R+281,678,Num(C.Guard-Move)+TEXT("명"),22,Gold,1);

	Box(L,722,W,116,Preview && !Back ? Teal : Well,OverHero ? Ally : Rule);
	Box(R,722,W,116,Preview && Back ? Teal : Well,OverTown ? Gold : Rule);
	UnitCard(UnitArt(View.Source,C.Population),R+51,780,102,Gold);
	Label(R+108,755,C.RecruitName(),20,Paper);
	Label(R+108,785,TEXT("T")+Num(C.Population)+TEXT("    ")+C.Role,16,Muted);
	const auto Stats=C.Recruits();
	Label(R+108,813,TEXT("공격 ")+Num(Stats.Attack)+TEXT("   체력 ")+Num(Stats.Health)+TEXT("   사거리 ")+Num(Stats.Range),14,Muted);
	Label(R+292,755,TEXT("+")+Num(C.UnitRank-1),16,Gold,1);

	int Kinds=0;
	for (int N : Count) Kinds+=N>0;
	if (!Kinds) Label(L+W/2,780,View.Nearby ? TEXT("여기로 병력 배정") : TEXT("이 도시 출신 병력 없음"),17,Muted,1);
	int Column=0;
	for (int I=0;I<FCity::Tiers;++I)
	{
		if (!Count[I]) continue;
		const float X=Kinds==1 ? L+51 : L+W*(Column+.5f)/Kinds;
		UnitCard(UnitArt(View.Source,I+1),X,Kinds==1 ? 780 : 768,Kinds==1 ? 102 : 78,Ally);
		if (Kinds==1)
		{
			Label(L+108,764,C.Unit(I+1).Name,20,Paper);
			Label(L+108,797,TEXT("T")+Num(I+1)+TEXT("    ")+C.Role,16,Muted);
			Label(L+283,780,Num(Count[I])+TEXT("명"),22,Ally,1);
		}
		else Label(X,821,TEXT("T")+Num(I+1)+TEXT("  ")+Num(Count[I])+TEXT("명"),14,Ally,1);
		++Column;
	}
	if (!View.Nearby)
	{
		Button(711,747,178,53,H.Busy() ? TEXT("회복 중") : TEXT("도시로 이동"),EOrder::Visit,H.Id,{},true,!H.Busy());
		Label(800,861,TEXT("영웅이 도시에 도착하면 병력을 배정할 수 있습니다"),16,Muted,1);
		return;
	}
	const auto Tint=Back ? Gold : Ally;
	const int Sign=Back ? 1 : -1;
	Line(759,700,841,700,Tint,2);
	for (int S : {-1,1}) Line(800+Sign*41,700,800+Sign*26,700+S*10,Tint,2);
	if (Troops)
	{
		Label(800,769,Num(Preview ? FMath::Abs(Move) : Troops->Count)+TEXT("명"),27,Tint,1);
		Label(800,808,Back ? TEXT("도시로 복귀") : TEXT("영웅에게 배정"),16,Tint,1);
	}
	else
	{
		const FString Action=View.Limit ? Num(View.Limit)+TEXT("명 배정") : !C.Guard ? TEXT("모집 중") :
			!View.Space ? TEXT("편성 가득 참") : TEXT("지도력 부족");
		Button(711,747,178,53,Action,EOrder::Assign,H.Id,TEXT("지도력 한도까지 배정"),true,View.Limit>0);
	}
	Label(800,861,Preview ? H.Name()+TEXT("  ")+Num(H.Retinue)+TEXT(" → ")+Num(H.Retinue+Move)+
		TEXT("명        ·        ")+C.Name+TEXT("  ")+Num(C.Guard)+TEXT(" → ")+Num(C.Guard-Move)+TEXT("명") :
		C.Name+TEXT(" 출신 ")+Num(View.Available)+TEXT("명    ·    드래그로 교환    ·    Shift 절반    ·    휠로 인원 조절"),15,Muted,1);
}
