#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWHUDViews.h"

using namespace EW::Frontier;
using EW::Frontier::HUD::FDeployment;

// EW: DP-HUD-DEPLOYMENT
void AEWFrontierHUD::OrdersPanel(float X,float W,const FDeployment& View)
{
	using namespace EW::Frontier::HUD;
	const int Sel=View.Source;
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
	Label(CountX+147,782,Num(N)+TEXT("명"),N>999 ? 17 : 24,Paper,1);
	Button(CountX+198,759,42,46,TEXT("+"),EOrder::Adjust,1,{});
	Button(CountX+246,759,49,46,TEXT("+5"),EOrder::Adjust,5,{});
	Label(CountX+147,840,Ready ? TEXT("출정 후 주둔  ")+Num(View.Guard-N)+TEXT("명") : Num(N-View.Guard)+TEXT("명 부족"),17,Ready ? Muted : Enemy,1);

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
		Label(X,Y+19,View.Find(Order.Destination)->Label+TEXT("  ·  ")+Num(Order.Count)+TEXT("명씩 자동"),16,Ally);
		Button(X+W-100,Y,100,38,TEXT("자동 해제"),EOrder::StopRepeat,-1,{});
	}
}
