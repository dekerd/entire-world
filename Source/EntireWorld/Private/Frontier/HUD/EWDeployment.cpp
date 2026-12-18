#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using namespace EW::Frontier::HUD;

// EW: DP-HUD-DEPLOYMENT
void AEWFrontierHUD::OrdersPanel(float X,float W,const FDeployment& View)
{
	const int Sel=View.Source;
	if (View.Commander)
	{
		const auto& H=*View.Commander;
		const int Free=H.Capacity()-H.Formation.Total(true);
		const int Max=FMath::Min(Free/View.Weight,View.Guard);
		if (Draft.Source!=Sel) Draft={Sel,-1,1};
		Section(X,280,733,*(H.Name()+TEXT(" 군단")));
		Label(X,780,TEXT("지도력  ")+Num(H.Capacity()-Free)+TEXT(" / ")+Num(H.Capacity()),20,Teal);
		Label(X,831,TEXT("이 도시 출신  ")+Num(View.Available)+TEXT("명"),17,Muted);
		if (!View.Nearby)
		{
			Button(X+370,764,475,59,H.Name()+TEXT("  ·  이 도시로 이동"),EOrder::Target,Sel,{},true,!H.Busy());
			return;
		}
		const int Count=Draft.Count;
		Label(X+460,733,TEXT("1명당 지도력 ")+Num(View.Weight),19,Dark,1);
		Button(X+300,762,50,45,TEXT("−5"),EOrder::Adjust,-5,{});
		Button(X+355,762,45,45,TEXT("−"),EOrder::Adjust,-1,{});
		Label(X+460,784,Num(Count)+TEXT("명"),21,Dark,1);
		Button(X+520,762,45,45,TEXT("+"),EOrder::Adjust,1,{});
		Button(X+570,762,50,45,TEXT("+5"),EOrder::Adjust,5,{});
		Button(X+300,818,320,42,TEXT("최대 ")+Num(Max)+TEXT("명 합류"),EOrder::Transfer,Max,{},false,Max>0);
		Button(X+658,734,294,53,TEXT("군단 합류  +")+Num(Count),EOrder::Transfer,Count,{},Count<=Max,Count<=Max);
		Button(X+658,800,294,53,TEXT("주둔 복귀  −")+Num(Count),EOrder::Transfer,-Count,{},false,View.Available>=Count);
		return;
	}
	const auto& Routes=View.Routes;
	if (Routes.IsEmpty())
	{
		Section(X,W,731,TEXT("출정 방향"));
		Label(X+W/2,803,TEXT("연결된 도시 없음"),21,Muted,1);
		return;
	}
	if (Draft.Source!=Sel || !View.Find(Draft.Destination))
	{
		const auto* Known = Routes.FindByPredicate([](const FDeployment::FDirection& D){ return D.Known; });
		Draft = View.Repeat.IsSet() ? FDispatchDraft{Sel,View.Repeat->Destination,View.Repeat->Count}
			: FDispatchDraft{Sel,Known ? Known->Id : Routes[0].Id,FMath::Max(1,View.Guard/2)};
	}
	Section(X,305,731,TEXT("출정 방향"));
	const int Cols=Routes.Num()>3 ? 2 : 1;
	const float Span = (305.f+8)/Cols;
	for (int N=0; N<Routes.Num(); ++N)
	{
		const int I=Routes[N].Id;
		const auto& Other=Routes[N];
		const bool bUnexplored = !Other.Known;
		const float L=X+(N%Cols)*Span, Y=753+(N/Cols)*40;
		const bool Selected = I==Draft.Destination;
		const bool Hover = Hit(L,Y,Span-8,35,EOrder::Target,I,bUnexplored ? TEXT("진군하며 안개를 밝힙니다") : TEXT(""));
		Plate(L,Y,Span-8,35,Selected ? Teal : Hover ? Ink(0xffdf9b) : Paper,Selected ? Teal : Border);
		Icon(bUnexplored ? 9 : Other.Friendly ? 12 : 14,L+21,Y+17,24);
		Label(L+42,Y+17,Other.Label,18,Selected ? Paper : Dark);
		if (Cols==1) Label(L+Span-50,Y+17,bUnexplored ? TEXT("미탐험") : Other.Friendly ? TEXT("지원") : TEXT("공격"),16,Selected ? Paper : Muted,1);
	}

	const int N = Draft.Count;
	const bool Ready = View.Guard>=N;
	const float CountX=X+338;
	Section(CountX,205,731,TEXT("출정 인원"));
	Button(CountX+217,714,78,34,TEXT("전원"),EOrder::Adjust,0,{},false,View.Guard>0);
	Button(CountX,759,49,46,TEXT("−5"),EOrder::Adjust,-5,{},false,N>1);
	Button(CountX+55,759,42,46,TEXT("−"),EOrder::Adjust,-1,{},false,N>1);
	Label(CountX+147,782,Num(N)+TEXT("명"),N>999 ? 17 : 24,Dark,1);
	Button(CountX+198,759,42,46,TEXT("+"),EOrder::Adjust,1,{});
	Button(CountX+246,759,49,46,TEXT("+5"),EOrder::Adjust,5,{});
	Label(CountX+147,840,Ready ? TEXT("출정 후 주둔  ")+Num(View.Guard-N)+TEXT("명") : Num(N-View.Guard)+TEXT("명 부족"),17,Ready ? Muted : Red,1);

	X+=667;
	W-=667;
	const bool Active = View.Repeat.IsSet() && View.Repeat->Destination==Draft.Destination && View.Repeat->Count==N;
	Button(X,719,W,48,TEXT("지금 ")+Num(N)+TEXT("명 출정"),EOrder::Dispatch,-1,{},Ready,Ready);
	if (!Active)
		Button(X,777,W,46,Num(N)+TEXT("명마다 자동 출정"),EOrder::Repeat,-1,
			View.Repeat.IsSet() ? TEXT("기존 자동 출정 변경") : TEXT("인원이 충분하면 즉시 한 부대 출정"));
	if (View.Repeat.IsSet())
	{
		const auto& Order=View.Repeat.GetValue();
		const float Y=Active ? 779 : 831;
		Label(X,Y+19,View.Find(Order.Destination)->Label+TEXT("  ·  ")+Num(Order.Count)+TEXT("명씩 자동"),16,Teal);
		Button(X+W-100,Y,100,38,TEXT("자동 해제"),EOrder::StopRepeat,-1,{});
	}
}
