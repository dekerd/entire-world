#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FUnitDetails;

// EW: DP-HUD-UNIT
void AEWFrontierHUD::UnitPanel(const FUnitDetails& View)
{
	using namespace EW::Frontier::HUD;
	const auto& V=View;
	const auto Tint=V.Ally ? Gold : Enemy;
	Rect(0,0,1600,900,Ink(0x040a15,.72f));
	const auto Bounds=UnitBounds(!V.Grades.IsEmpty());
	const float Y=Bounds.Min.Y;
	Sheet(Bounds.Min.X,Y,Bounds.GetSize().X,Bounds.GetSize().Y,Tint);
	Label(481,Y+36,TEXT("유닛 상세"),21,Tint);
	if (V.Origin>=0)
	{
		Icon(8,970,Y+36,28);
		Label(996,Y+36,Num(V.Gold)+TEXT(" G"),18,Paper);
	}
	Button(1096,Y+16,34,34,TEXT("×"),EOrder::Close,-1,{});
	for (int I=0; I<V.Grades.Num(); ++I)
	{
		const auto& Grade=V.Grades[I];
		const bool Current=V.Tier==I+1;
		const float L=480+I*129;
		const bool Hover=FBox2D({L,188},{L+123,295}).IsInsideOrOn(Mouse);
		Box(L,188,123,107,Current ? Ink(0x313749) : Well,Current ? Tint : Hover ? Muted : Rule);
		UnitCard(Grade.Portrait,L+62,219,54,Current ? Tint : Rule);
		Label(L+17,205,TEXT("T")+Num(I+1),14,Current ? Tint : Muted,1);
		Label(L+62,258,Grade.Name,15,Current ? Tint : Paper,1);
		Label(L+62,280,TEXT("공 ")+Num(Grade.Stats.Attack)+TEXT("   체 ")+Num(Grade.Stats.Health),14,Muted,1);
		if (Hover)
			Hint=FString::Printf(TEXT("사거리 %d   ·   %.2f초 / 타   ·   지도력 %d"),Grade.Stats.Range,Grade.Stats.Interval,Grade.Weight);
	}
	Line(480,309,1120,309,Rule);
	EntityArt(V.Portrait,594,400,79,Tint);
	Label(594,504,V.Name,25,Paper,1);
	Label(594,539,V.Role,17,V.Ally ? Ally : Enemy,1);
	Line(715,329,715,560,Rule);
	Label(742,344,V.Source,18,Paper);
	if (V.Tier) Label(1059,344,TEXT("T")+Num(V.Tier)+TEXT("   +")+Num(V.Rank-1),17,Tint,1);
	Line(742,369,1119,369,Rule);
	const auto& U=V.Stats;
	auto Row=[&](int Y,const TCHAR* Title,FString Value,int Next=0)
	{
		Label(742,Y,Title,17,Muted);
		Label(929,Y,Value,18,Paper,1);
		if (Next && V.Cost)
		{
			Label(1002,Y,TEXT("→"),17,Gold,1);
			Label(1072,Y,Num(Next),19,Ally,1);
		}
	};
	Row(395,TEXT("공격력"),Num(U.Attack),V.Next.Attack);
	Row(428,TEXT("체력"),Num(U.Health),V.Next.Health);
	Row(461,TEXT("사거리"),Num(U.Range));
	Row(494,TEXT("공격 간격"),FString::Printf(TEXT("%.2f초"),U.Interval));
	if (V.Leadership) Row(527,TEXT("지도력"),Num(V.Leadership)+TEXT(" / 명"));
	Label(1071,477,Num(V.Count)+TEXT("명"),20,Tint,1);
	Label(1071,510,Num(V.Health)+TEXT(" HP"),16,Paper,1);
	Line(480,570,1120,570,Rule);
	if (V.Origin<0) { Label(800,613,V.Status,18,Muted,1); return; }
	Label(481,602,TEXT("유닛 강화"),18,Gold);
	for (int I=0; I<FCity::MaxRank; ++I) Gem(596+I*21,602,6,I<V.Rank ? Gold : Rule);
	Label(481,631,TEXT("출신 도시가 같은 모든 등급에 적용"),15,Muted);
	const FString Price=V.Cost ? TEXT("   ·   ")+Num(V.Cost)+TEXT(" G") : FString();
	Button(842,589,278,54,(V.CanBuy ? FString(TEXT("업그레이드")) : V.Status)+Price,EOrder::UpgradeUnit,V.Origin,{},true,V.CanBuy);
}
