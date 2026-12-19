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
	if (!View.Recipients.IsEmpty())
	{
		const bool Back=Troops && Troops->FromHero>=0;
		const bool OverCount=Hit(479,801,138,76,EOrder::Transfer,-1,{});
		const bool OverTown=Hit(904,677,266,163,EOrder::Transfer,-1,{}) || OverCount;
		Label(1121,715,Num(View.Guard)+TEXT("명"),View.Guard>999 ? 18 : 24,Gold,1);
		if (OverCount) Box(479,801,138,76,Ink(0xffcb72,.07f),Gold);
		if (OverTown || Back) Box(904,677,266,163,Ink(0xffcb72,.07f),Gold);
		const bool AllHere=!View.Recipients.ContainsByPredicate([](const FDeployment::FRecipient& R){return !R.Nearby;});
		Label(1241,652,AllHere ? TEXT("주둔 영웅") : TEXT("영웅"),18,Ally);
		const bool Pair=View.Recipients.Num()>1;
		FString Help=TEXT("주둔군을 영웅에게 드래그   ·   반대로 끌면 복귀");
		if (!View.Guard) Help=TEXT("주둔군 모집 중");
		if (Troops) Help=TEXT("휠로 인원 조절    ·    우클릭 취소");
		for (const auto& R : View.Recipients)
		{
			const auto& H=*R.Hero;
			const float Y=677+(Pair ? H.Id*85 : 0), Height=Pair ? 78 : 163;
			const float Mid=Y+Height/2;
			const bool Hover=Hit(1241,Y,322,Height,EOrder::Recipient,H.Id,{});
			const int Delta=DropCount(View,H.Id);
			const bool Preview=Delta && (Back ? OverTown : Hover);
			const auto Tint=Preview ? Gold : R.Nearby ? Ally : Muted;
			Box(1241,Y,322,Height,Preview ? Teal : Well,Hover || Delta ? Tint : Border);
			Portrait(H.Id,1241+(Pair ? 42 : 60),Mid,Pair ? 30 : 45,Tint);
			const float L=Pair ? 1323 : 1357;
			const int Load=H.Formation.Total(true);
			Label(L,Mid-(Pair ? 14 : 36),H.Name(),Pair ? 18 : 23,Paper);
			Label(1510,Mid-(Pair ? 14 : 36),Num(H.Retinue)+TEXT("명"),21,Tint,1);
			if (R.Nearby)
			{
				int After=Load;
				if (Preview)
				{
					After+=FMath::Max(0,Delta)*View.Weight;
					int Remaining=-Delta;
					for (const auto& G : H.Formation.Groups)
						if (Remaining>0 && G.Origin==Sel)
						{
							const int Returned=FMath::Min(G.Count,Remaining);
							After-=Returned*G.Weight();
							Remaining-=Returned;
						}
					Help=TEXT("주둔군 ")+Num(View.Guard)+TEXT(" → ")+Num(View.Guard-Delta)+TEXT("     ·     ")+H.Name()+TEXT(" ")+Num(H.Retinue)+TEXT(" → ")+Num(H.Retinue+Delta)+TEXT("     ·     휠로 인원 조절");
				}
				const float Row=Mid+(Pair ? 11 : 0);
				Label(L,Row,TEXT("지도력   ")+Num(After)+TEXT(" / ")+Num(H.Capacity()),16,Muted);
				Meter(L,Row+16,1542-L,5,float(After)/H.Capacity(),Tint);
				const FString Info=!R.Space ? TEXT("편성 8칸 가득 참") : R.Limit || !View.Guard ?
					TEXT("최대 ")+Num(R.Limit)+TEXT("명 배정 가능") : TEXT("지도력 부족");
				if (!Pair) Label(L,Mid+43,Preview ? Num(FMath::Abs(Delta))+(Back ? TEXT("명 복귀") : TEXT("명 배정")) : Info,16,Tint);
				if (Hover && !Preview && !R.Limit && !Back) Help=Info;
			}
			else
			{
				if (!Pair) Help=TEXT("도시 근처에 있는 영웅에게 병력을 배정할 수 있습니다");
				if (H.Busy()) Label(L,Mid+14,TEXT("회복 중"),17,Muted);
				else Button(L,Mid+(Pair ? -1 : 1),1542-L,Pair ? 36 : 45,TEXT("도시로 호출"),EOrder::Target,H.Id,{});
			}
		}
		const float A=Back ? 1223 : 1186, B=Back ? 1186 : 1223;
		const auto Arrow=Troops ? Gold : Ally;
		Line(A,757,B,757,Arrow,2);
		Line(B,757,(A+B*2)/3,747,Arrow,2);
		Line(B,757,(A+B*2)/3,767,Arrow,2);
		Label(1233,862,Help,16,Muted,1);
		if (Troops)
		{
			const int Slot=TroopSlot(Mouse);
			const int RecipientId=Back ? Troops->FromHero : Slot;
			const int Moved=FMath::Abs(DropCount(View,RecipientId));
			const float Px=FMath::Clamp(float(Mouse.X)-62,4.f,1472.f);
			const float Py=FMath::Clamp(float(Mouse.Y)-66,4.f,CityTop-61);
			if (Mouse.Y>CityTop) Line(Px+62,Py+54,Mouse.X,Mouse.Y,Gold,1.5f);
			Plate(Px,Py,124,54,Dark,Gold);
			Portrait(CityArt+Sel,Px+29,Py+27,21,Gold);
			Label(Px+86,Py+27,Num(Moved ? Moved : Troops->Count)+TEXT("명"),19,Paper,1);
		}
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
