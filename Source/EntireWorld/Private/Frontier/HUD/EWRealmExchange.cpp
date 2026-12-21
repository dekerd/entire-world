#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

namespace
{
constexpr float BarLeft=520, BarWidth=560;
const FBox2D GarrisonArea({248,240},{1352,455});
int Limit(const FRealm& M,const HUD::FRealmPanel& Panel)
{
	const auto& D=Panel.Split;
	if (D.Slot<0 || D.Slot>=FCommander::Slots || M.Visitor(Panel.City,Panel.Visitor)!=Panel.Visitor) return 0;
	if (!D.Returning) return M.SlotLimit(Panel.City,Panel.Visitor,D.Tier,D.Slot);
	const auto& Stack=M.Leaders[Panel.Visitor].Army[D.Slot];
	return Stack.Fits(Panel.City,D.Tier) ? Stack.Count : 0;
}
}

void AEWFrontierHUD::RealmRoster(int Hero,float X,float Y,float Width,bool Editable)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto& H=M.Leaders[Hero];
	const auto& D=RealmUI.Split;
	const float Pitch=Width/FCommander::Slots,Height=Editable ? 145 : 112;
	for (int I=0;I<FCommander::Slots;++I)
	{
		const auto& Stack=H.Army[I];
		const float L=X+Pitch*I+4,W=Pitch-8,CX=L+W/2;
		const bool Hover=Editable && FBox2D({L,Y},{L+W,Y+Height}).IsInside(Mouse);
		const bool Valid=Editable && (D.Dragging() || D.Picked) && !D.Returning && M.SlotLimit(RealmUI.City,Hero,D.Tier,I)>0;
		const bool Chosen=Editable && D.Slot==I;
		Plate(L,Y,W,Height,Valid && Hover ? Teal : Well,Chosen || (Valid && Hover) ? Gold : Valid ? Ally : Rule,4);
		if (Stack.Count)
		{
			UnitCard(UnitArt(Stack.City,Stack.Tier),CX,Y+Height*.39f,Height*.68f,Border);
			Label(CX,Y+Height-15,Num(Stack.Count)+TEXT("명"),17,Ally,1);
		}
		else Label(CX,Y+Height*.5f,Valid ? TEXT("+") : Num(I+1),Valid ? 30 : 16,Valid ? Ally : Muted,1);
		if (Editable) RealmButton(L,Y,W,Height,{},RA::ArmySlot,I);
		else if (Stack.Count) RealmButton(L,Y,W,Height,{},RA::InspectUnit,Stack.City,Stack.Tier);
	}
}

void AEWFrontierHUD::RealmExchange()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const int Id=RealmUI.City,V=RealmUI.Visitor;
	const auto& C=M.Cities[Id];
	const auto& H=M.Leaders[V];
	const auto& D=RealmUI.Split;
	const bool Here=M.Visitor(Id,V)==V;
	const int Available=M.MaxPickup(Id,V);
	Sheet(207,136,1186,672,Gold);
	Label(254,188,TEXT("병력 교체"),28,Gold);
	RealmButton(1292,163,53,47,TEXT("×"),RA::Back);
	Rect(251,225,1098,1,Rule);
	Plate(248,240,1104,215,Well,D.Returning && (D.Dragging() || D.Picked) ? (GarrisonArea.IsInside(Mouse) ? Gold : Ally) : Rule,4);
	CastleView(Id,279,266,169,102);
	Label(364,407,C.Name,23,Paper,1);
	Label(484,285,TEXT("주둔군"),17,Muted);
	Label(663,285,Num(C.Guard)+TEXT("명"),21,Paper,1);
	Label(484,335,TEXT("원군 예약"),17,Muted);
	Label(663,335,Num(M.Defense.Battle.Levy[Id])+TEXT("명"),19,Gold,1);
	Label(484,404,TEXT("받을 수 있는 병력"),17,Muted);
	Label(674,404,Num(Available)+TEXT("명"),24,Ally,1);
	Rect(738,264,1,165,Rule);
	int Cards=0;
	for (int N:M.Works[Id].Garrison) if (N) ++Cards;
	if (!Cards) Label(1042,347,TEXT("주둔군 없음"),21,Muted,1);
	float X=1042-57*(Cards-1);
	for (int T=FCity::Tiers;T>0;--T)
	{
		const int N=M.Works[Id].Garrison[T-1];
		if (!N) continue;
		bool CanDrag=false;
		for (int I=0;Here && I<FCommander::Slots;++I)
			if (M.SlotLimit(Id,V,T,I)>0) { CanDrag=true; break; }
		const bool Hover=CanDrag && FBox2D({X-54,254},{X+54,444}).IsInside(Mouse);
		UnitCard(UnitArt(Id,T),X,315,104,Hover ? Ally : Border);
		Label(X,389,C.Unit(T).Name,15,Paper,1);
		Label(X,421,Num(N)+TEXT("명"),18,CanDrag ? Ally : Muted,1);
		RealmButton(X-54,254,108,190,{},CanDrag ? RA::GarrisonCard : RA::InspectUnit,CanDrag ? T : Id,T);
		X+=114;
	}
	Portrait(V,301,526,42,Ally);
	Label(369,525,H.Name,26,Paper);
	Label(511,525,TEXT("지도력    ")+Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),20,Ally);
	Meter(739,522,213,6,float(H.Total())/H.Capacity(),Ally);
	if (Here && !Available) Label(1182,526,H.Total()>=H.Capacity() ? TEXT("지도력 한도 도달") : M.Reserve(Id)>0 ? TEXT("빈칸 없음") : TEXT("배정 가능 인원 없음"),17,Gold,1);
	RealmRoster(V,248,600,1104,Here);
	if (D.Dragging()) UnitCard(UnitArt(Id,D.Tier),Mouse.X,Mouse.Y-25,86,Ally);
}

void AEWFrontierHUD::RealmRelease(FVector2D Pixel)
{
	auto& D=RealmUI.Split;
	Mouse=(Pixel-FVector2D(Left,Top))/Scale;
	if (D.Adjusting) { RealmSplitAmount(Mouse.X); D.Adjusting=false; return; }
	if (!D.Dragging()) return;
	for (const auto& T:RealmUI.Targets)
		if (T.Bounds.IsInside(Mouse) && ((D.Returning && T.Action==RA::ArmySlot && T.A==D.Slot) ||
			(!D.Returning && T.Action==RA::GarrisonCard && T.A==D.Tier)))
		{
			D.Picked=true;
			return;
		}
	if (!D.Returning)
	{
		for (const auto& T:RealmUI.Targets)
			if (T.Action==RA::ArmySlot && T.Bounds.IsInside(Mouse)) { D.Slot=T.A; break; }
	}
	else if (!GarrisonArea.IsInside(Mouse)) { D={}; return; }
	D.Amount=Limit(Board->Realm.GetValue(),RealmUI);
	if (D.Amount<=0) D={};
	RealmUI.Targets.Reset();
}

void AEWFrontierHUD::RealmSplitAmount(double X)
{
	const int Max=Limit(Board->Realm.GetValue(),RealmUI);
	RealmUI.Split.Amount=FMath::Clamp(FMath::RoundToInt((X-BarLeft)/BarWidth*Max),1,FMath::Max(1,Max));
}

void AEWFrontierHUD::RealmSplitDialog()
{
	using namespace EW::Frontier::HUD;
	auto& D=RealmUI.Split;
	const auto& M=Board->Realm.GetValue();
	const int Max=Limit(M,RealmUI);
	RealmUI.Targets.Reset();
	if (Max<=0) { D={}; return; }
	if (D.Adjusting) RealmSplitAmount(Mouse.X);
	D.Amount=FMath::Clamp(D.Amount,1,Max);
	Rect(0,0,1600,900,Ink(0x030914,.72f));
	Sheet(412,253,776,403,Gold);
	const auto& C=M.Cities[RealmUI.City];
	const auto& H=M.Leaders[RealmUI.Visitor];
	UnitCard(UnitArt(RealmUI.City,D.Tier),500,340,100,Border);
	Label(570,318,C.Unit(D.Tier).Name,24,Paper);
	Label(570,364,D.Returning ? H.Name+TEXT("   ")+Num(D.Slot+1)+TEXT("번 칸   →   ")+C.Name : C.Name+TEXT("   →   ")+H.Name+TEXT("   ")+Num(D.Slot+1)+TEXT("번 칸"),18,Muted);
	Label(1022,340,Num(D.Amount)+TEXT(" / ")+Num(Max)+TEXT("명"),29,Ally,1);
	RealmButton(453,422,49,48,TEXT("-"),RA::SplitAdjust,-1,0,0,D.Amount>1);
	RealmButton(1098,422,49,48,TEXT("+"),RA::SplitAdjust,1,0,0,D.Amount<Max);
	const float Ratio=float(D.Amount)/Max;
	Meter(BarLeft,442,BarWidth,8,Ratio,Ally);
	Disc(BarLeft+BarWidth*Ratio,446,13,Gold);
	RealmButton(BarLeft-13,418,BarWidth+26,56,{},RA::SplitBar);
	Label(800,503,Num(FMath::RoundToInt(Ratio*100))+TEXT("%"),19,Paper,1);
	RealmButton(459,559,203,57,TEXT("취소"),RA::SplitCancel);
	RealmButton(680,559,461,57,Num(D.Amount)+(D.Returning ? TEXT("명 돌려보내기") : TEXT("명 배정")),RA::Transfer,0,0,0,true,true);
}
