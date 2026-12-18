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
	if (View.Commander)
	{
		const auto& H=*View.Commander;
		const int Limit=bReturning ? View.Available : View.Limit;
		if (Draft.Source!=Sel) Draft={Sel,-1,1};
		Draft.Count=FMath::Clamp(Draft.Count,1,FMath::Max(1,Limit));
		const int N=Draft.Count;
		for (int I=0; I<2; ++I)
		{
			const bool Chosen=H.Id==I;
			const auto& Hero=Chosen ? H : *View.Other;
			const bool Here=Chosen ? View.Nearby : View.OtherNearby;
			const float L=945+I*148;
			const bool Hover=Hit(L,688,143,54,EOrder::Recipient,I,{});
			if (Chosen || Hover) Fade(L,688,143,54,Ink(0x29535d),Mist,true);
			Portrait(I,L+26,715,22,Chosen ? Ally : Hover ? Paper : Border);
			Label(L+53,714,Hero.Name(),18,Chosen ? Ally : Paper);
			Label(L+117,715,Hero.Busy() ? TEXT("회복") : Here ? Num(Hero.Retinue)+TEXT("명") : TEXT("원정"),15,Muted,1);
		}
		Tab(1271,694,138,TEXT("영웅에게"),EOrder::AllocationMode,0,!bReturning);
		Tab(1412,694,147,TEXT("도시로"),EOrder::AllocationMode,1,bReturning);
		if (!View.Nearby)
		{
			Button(952,777,600,62,H.Busy() ? H.Name()+TEXT(" 회복 중") : H.Name()+TEXT("  ·  이 도시로 호출"),
				EOrder::Target,Sel,{},true,!H.Busy());
			return;
		}
		if (Limit<=0)
		{
			const TCHAR* Reason=bReturning ? TEXT("이 도시 출신 병사가 없습니다") :
				!View.Guard ? TEXT("주둔군이 없습니다") : !View.Space ? TEXT("군단의 8칸이 모두 찼습니다") : TEXT("남은 지도력이 부족합니다");
			Label(1252,796,Reason,20,Paper,1);
			Label(1252,836,TEXT("주둔군 ")+Num(View.Guard)+TEXT("명     ·     ")+H.Name()+TEXT(" ")+Num(H.Retinue)+TEXT("명"),17,Muted,1);
			return;
		}
		const int Change=bReturning ? -N : N;
		int Load=H.Formation.Total(true);
		if (bReturning)
		{
			int Remaining=N;
			for (const auto& G : H.Formation.Groups)
				if (G.Origin==Sel)
				{
					const int Removed=FMath::Min(G.Count,Remaining);
					Load-=Removed*G.Weight();
					Remaining-=Removed;
				}
		}
		else Load+=N*View.Weight;
		Label(947,778,TEXT("주둔군   ")+Num(View.Guard)+TEXT(" → ")+Num(View.Guard-Change),18,Paper);
		Label(1144,778,H.Name()+TEXT("   ")+Num(H.Retinue)+TEXT(" → ")+Num(H.Retinue+Change),18,Ally);
		Label(1360,774,TEXT("지도력    ")+Num(Load)+TEXT(" / ")+Num(H.Capacity()),16,Muted);
		Meter(1360,791,200,4,float(Load)/H.Capacity(),Ally);
		Button(947,815,45,49,TEXT("−"),EOrder::Adjust,-1,{},false,N>1);
		Label(1040,839,Num(N)+TEXT("명"),23,Paper,1);
		Button(1087,815,45,49,TEXT("+"),EOrder::Adjust,1,{},false,N<Limit);
		Button(1146,815,68,49,TEXT("절반"),EOrder::SetCount,FMath::Max(1,Limit/2),{});
		Button(1221,815,91,49,TEXT("최대 ")+Num(Limit),EOrder::SetCount,Limit,{});
		const FString Confirm=bReturning ? TEXT("도시로 ")+Num(N)+TEXT("명 복귀") : H.Name()+TEXT("에게 ")+Num(N)+TEXT("명 배정");
		Button(1326,815,234,49,Confirm,EOrder::Transfer,Change,{},true);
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
