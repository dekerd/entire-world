#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

namespace
{
constexpr float BarLeft=520, BarWidth=560;
}

void AEWFrontierHUD::RealmRoster(FRealmObject Holder,float X,float Y,float Width,float Height,bool Editable,bool Hostile)
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const auto* Army=M.Roster(Holder);
	if (!Army) return;
	int Reserves[FRealmArmy::Size]{};
	FRealmArmy Night;
	if (RealmUI.Page==RP::Plan && Holder==FRealmObject::Actor(M.Defender))
	{
		Night=M.NightFormation(M.Defender,Reserves);
		Army=&Night;
	}
	const auto& D=RealmUI.Split;
	const bool City=Holder==FRealmObject::Town(RealmUI.City);
	FRealmArmy Besieged;
	if (City && Hostile && RealmUI.Page==RP::Assault)
	{
		Besieged=M.SiegePlan(RealmUI.Hero,RealmUI.City).Defenders;
		Army=&Besieged;
	}
	const bool Detail=Height>=130;
	const float Pitch=Width/FRealmArmy::Size;
	for (int I=0;I<FRealmArmy::Size;++I)
	{
		const auto& S=(*Army)[I];
		const float L=X+Pitch*I+4,W=Pitch-8,CX=L+W/2;
		const bool Hover=FBox2D({L,Y},{L+W,Y+Height}).IsInside(Mouse);
		const bool Selected=Editable && D.Pair.From==Holder && D.From==I;
		const bool Choosing=Editable && D.Active() && !D.Amount;
		const bool Valid=Choosing && M.PreviewMove({D.Pair.From,Holder},D.From,I).Limit>0;
		const bool Flash=City && M.Works[RealmUI.City].FlashSlot==I && M.Works[RealmUI.City].Flash>0;
		const bool Hire=City && RealmUI.Page==RP::City && !S.Count && !Choosing && M.RecruitSlot(RealmUI.City,I)>=0;
		const auto Edge=Selected || Flash ? Gold : Valid ? Ally : Hover && (S.Count || Hire) ? Paper : S.Count ? (Hostile ? Enemy : Border) : Rule;
		Plate(L,Y,W,Height,Selected || Flash || (Valid && Hover) ? Teal : Well,Edge,5);
		if (S.Count)
		{
			const float ArtHeight=FMath::Min(Height-(Detail ? 62 : 34),W*1.16f);
			UnitCard(UnitArt(M.Cities[S.City].Family,S.Tier,S.Company),CX,Y+10+ArtHeight*.5f,ArtHeight,Edge);
			if (Detail)
			{
				Label(CX,Y+Height-41,M.UnitName(S.City,S.Tier,S.Company),16,Paper,1);
				Label(L+8,Y+14,TEXT("T")+Num(S.Tier),13,Gold);
				if (Reserves[I]) Label(L+W-8,Y+14,Reserves[I]==FDefense::ResidentRank ? TEXT("주민") : TEXT("주둔"),14,Ally,2);
			}
			Label(CX,Y+Height-17,Num(S.Count)+(M.IsBeast(S.Company) ? TEXT("마리") : TEXT("명")),Detail ? 20 : 17,Hostile ? Enemy : Ally,1);
		}
		else
		{
			Label(CX,Y+Height*.5f,Valid || (Hire && Hover) ? TEXT("+") : Num(I+1),
				Valid || (Hire && Hover) ? 32 : 16,Valid ? Ally : (Hire && Hover) ? Gold : Muted,1);
			if (Hire && Hover) Label(CX,Y+Height-25,TEXT("모집"),16,Gold,1);
		}
		if (Editable) RealmUI.Targets.Add({FBox2D({L,Y},{L+W,Y+Height}),City ? RA::GarrisonCard : RA::ArmySlot,I,0,0,Holder});
		else if (S.Count) RealmButton(L,Y,W,Height,{},RA::InspectUnit,S.City,S.Tier,int(S.Company));
	}
}

void AEWFrontierHUD::RealmExchange()
{
	using namespace EW::Frontier::HUD;
	const auto& M=Board->Realm.GetValue();
	const bool Meeting=RealmUI.Page==RP::Meeting;
	const int Id=RealmUI.City,V=Meeting ? RealmUI.Hero : RealmUI.Visitor;
	const int Other=RealmUI.Visitor;
	if (Meeting ? !M.Together(V,Other) : !M.HasHero(V) || M.Visitor(Id,V)!=V) { RealmUI.CloseWindow(); return; }
	const auto& H=M.Leaders[V];
	Sheet(207,110,1186,708,Gold);
	Label(254,160,TEXT("병력 교환"),27,Gold);
	Label(826,160,Meeting ? TEXT("병력만 이동합니다. 영웅의 장비와 이동력은 그대로입니다.") :
		TEXT("한 부대의 동시 공격 한도   ")+Num(FUnitProfile::FrontRank),17,Muted,1);
	RealmButton(1292,136,53,47,TEXT("×"),RA::Back);
	Rect(251,200,1098,1,Rule);
	const auto HeroRow=[&](int Index,float Y,float Cards)
	{
		const auto& Leader=M.Leaders[Index];
		CommanderPortrait(Index,291,Y,37,Ally);
		Label(351,Y,Leader.Name,26,Paper);
		Label(658,Y,TEXT("지도력   ")+Num(Leader.Total())+TEXT(" / ")+Num(Leader.Capacity()),20,Ally);
		Meter(875,Y-3,187,6,float(Leader.Total())/Leader.Capacity(),Ally);
		if (Meeting) Label(1300,Y,TEXT("남은 이동력   ")+Num(Leader.Movement),18,Gold,2);
		RealmRoster(FRealmObject::Actor(Index),248,Cards,1104,152,true);
	};
	if (Meeting) HeroRow(Other,250,302);
	else
	{
		CastleView(M.Cities[Id].Family,254,217,110,66);
		Label(386,250,M.Cities[Id].Name,25,Paper);
		Label(658,250,TEXT("성 병력   ")+Num(M.Guard(Id)),20,Gold);
		const int Available=M.MaxPickup(Id,V);
		Label(1240,250,TEXT("받을 수 있는 병력   ")+Num(Available),20,Available ? Ally : Muted,2);
		RealmRoster(FRealmObject::Town(Id),248,302,1104,152,true);
		if (!Available && M.Guard(Id)) Label(1264,549,H.Total()>=H.Capacity() ? TEXT("지도력 한도 도달") : TEXT("빈칸 없음"),17,Gold,2);
	}
	for (int D:{-1,1})
	{
		const int X=800+D*11;
		Line(X,488-14*D,X,488+14*D,Gold,2);
		for (int J:{-1,1}) Line(X,488+14*D,X+8*J,488+6*D,Gold,2);
	}
	Rect(252,488,509,1,Rule); Rect(839,488,509,1,Rule);
	HeroRow(V,549,605);
	if (Meeting)
	{
		Label(800,786,TEXT("부대를 상대 영웅의 칸으로 끌어 놓으면 인원을 정하거나 두 부대를 맞바꿀 수 있습니다."),17,Ally,1);
		return;
	}
	const int Fighters=H.Army.Fighters();
	const auto Tip=Fighters<H.Total() && H.Army.Groups()<FRealmArmy::Size ? TEXT("   ·   부대를 빈칸에 끌어 놓으면 나눌 수 있습니다") : TEXT("");
	if (Fighters) Label(800,786,TEXT("현재 동시에 공격할 수 있는 병력   ")+Num(Fighters)+Tip,17,Ally,1);
}

void AEWFrontierHUD::RealmRelease(FVector2D Pixel)
{
	auto& D=RealmUI.Split;
	Mouse=(Pixel-FVector2D(Left,Top))/Scale;
	if (RealmUI.DeploySlot>=0)
	{
		auto& Realm=Board->Realm.GetValue();
		if (RealmUI.MovingStack(Mouse))
			Realm.PlaceUnit(RealmUI.DeploySlot,EW::Frontier::HUD::FRealmField::Unproject(Mouse+RealmUI.GrabOffset));
		else if (!Realm.Transition.Active() && Realm.Engagement().Battle.HasOpeningChoice())
			RealmUI.OpeningSlot=RealmUI.DeploySlot;
		RealmUI.DeploySlot=INDEX_NONE;
		return;
	}
	if (D.Adjusting) { RealmSplitAmount(Mouse.X); D.Adjusting=false; return; }
	if (!D.Dragging()) return;
	const auto& M=Board->Realm.GetValue();
	const auto* T=RealmUI.Targets.FindByPredicate([&](const auto& Hit)
	{
		return (Hit.Action==RA::ArmySlot || Hit.Action==RA::GarrisonCard) && Hit.Bounds.IsInside(Mouse);
	});
	if (!T) { D={}; return; }
	if (T->Object==D.Pair.From && T->A==D.From) { D.Picked=true; return; }
	D.Pair.To=T->Object;
	D.To=T->A;
	D.Target=(*M.Roster(T->Object))[D.To];
	D.Amount=D.Preview(M).Limit;
	if (!D.Amount) D={};
	RealmUI.Targets.Reset();
}

void AEWFrontierHUD::RealmSplitAmount(double X)
{
	const int Max=RealmUI.Split.Preview(Board->Realm.GetValue()).Limit;
	RealmUI.Split.Amount=FMath::Clamp(FMath::RoundToInt((X-BarLeft)/BarWidth*Max),1,FMath::Max(1,Max));
}

void AEWFrontierHUD::RealmSplitDialog()
{
	using namespace EW::Frontier::HUD;
	auto& D=RealmUI.Split;
	const auto& M=Board->Realm.GetValue();
	const auto Move=D.Preview(M);
	const int Max=Move.Limit;
	RealmUI.Targets.Reset();
	if (Max<=0) { D={}; return; }
	if (D.Adjusting) RealmSplitAmount(Mouse.X);
	D.Amount=FMath::Clamp(D.Amount,1,Max);
	Rect(0,0,1600,900,Ink(0x030914,.72f));
	Sheet(412,253,776,403,Gold);
	auto OwnerName=[&](FRealmObject Holder)
	{
		return Holder.TownId()!=INDEX_NONE ? M.Cities[Holder.TownId()].Name : M.Leaders[Holder.ActorId()].Name;
	};
	UnitCard(UnitArt(M.Cities[D.Source.City].Family,D.Source.Tier,D.Source.Company),500,340,100,Border);
	Label(570,318,M.UnitName(D.Source.City,D.Source.Tier,D.Source.Company),24,Paper);
	Label(570,364,OwnerName(D.Pair.From)+TEXT("  ")+Num(D.From+1)+TEXT("번   →   ")+OwnerName(D.Pair.To)+TEXT("  ")+Num(D.To+1)+TEXT("번"),18,Muted);
	const auto* Counter=M.IsBeast(D.Source.Company) ? TEXT("마리") : TEXT("명");
	Label(1022,340,Num(D.Amount)+TEXT(" / ")+Num(Max)+Counter,29,Ally,1);
	RealmButton(459,559,203,57,TEXT("취소"),RA::SplitCancel);
	if (D.Pair.From!=D.Pair.To)
	{
		// Count each hero's own escort. The same garrison cannot be rescued twice.
		auto Rescues=[&](int City) -> FString
		{
			if (!M.Cities.IsValidIndex(City) || M.Cities[City].Friendly || !M.Works[City].EverHeld) return {};
			const int Net=(D.Source.RegularFrom(City) ? D.Amount : 0)-
				(Move.Swap && D.Target.RegularFrom(City) ? D.Target.Count : 0);
			if (Net==0) return {};
			FString Changes;
			auto Preview=[&](FRealmObject Holder,int Delta)
			{
				if (Holder.ActorId()==INDEX_NONE) return;
				const auto& H=M.Leaders[Holder.ActorId()];
				const auto Plan=M.SiegePlan(Holder.ActorId(),City);
				const int Before=Plan.StoodDown.Total();
				const int After=FMath::Clamp(H.Army.RegularsFrom(City)+Delta,0,Plan.CanSave);
				if (Before!=After) Changes+=FString::Printf(TEXT("    %s  %d → %d명"),*H.Name,Before,After);
			};
			Preview(D.Pair.From,-Net);
			Preview(D.Pair.To,Net);
			return Changes.IsEmpty() ? FString() : M.Cities[City].Name+TEXT(" 구출 가능")+Changes;
		};
		const FString First=Rescues(D.Source.City);
		const FString Second=Move.Swap && D.Target.City!=D.Source.City ? Rescues(D.Target.City) : FString();
		if (!First.IsEmpty()) Label(800,Second.IsEmpty() ? 531 : 516,First,17,Ally,1);
		if (!Second.IsEmpty()) Label(800,First.IsEmpty() ? 531 : 539,Second,17,Ally,1);
	}
	if (Move.Swap)
	{
		UnitCard(UnitArt(M.Cities[D.Target.City].Family,D.Target.Tier,D.Target.Company),500,459,100,Border);
		Label(570,459,M.UnitName(D.Target.City,D.Target.Tier,D.Target.Company)+TEXT("   ")+Num(D.Target.Count)+(M.IsBeast(D.Target.Company) ? TEXT("마리") : TEXT("명")),23,Gold);
		RealmButton(680,559,461,57,TEXT("두 부대 맞바꾸기"),RA::Transfer,0,0,0,true,true);
		return;
	}
	RealmButton(453,422,49,48,TEXT("-"),RA::SplitAdjust,-1,0,0,D.Amount>1);
	RealmButton(1098,422,49,48,TEXT("+"),RA::SplitAdjust,1,0,0,D.Amount<Max);
	const float Ratio=float(D.Amount)/Max;
	Meter(BarLeft,442,BarWidth,8,Ratio,Ally);
	Disc(BarLeft+BarWidth*Ratio,446,13,Gold);
	RealmButton(BarLeft-13,418,BarWidth+26,56,{},RA::SplitBar);
	const int Remaining=D.Source.Count-D.Amount, Combined=D.Target.Count+D.Amount;
	Label(800,495,Num(Remaining)+Counter+TEXT(" 남음     →     ")+Num(Combined)+Counter,20,Paper,1);
	if (D.Pair.From==D.Pair.To)
	{
		const int Rank=FUnitProfile::FrontRank;
		const int Before=FMath::Min(Rank,D.Source.Count)+FMath::Min(Rank,D.Target.Count);
		const int After=FMath::Min(Rank,Remaining)+FMath::Min(Rank,Combined);
		Label(800,530,TEXT("두 부대의 동시 공격 수    ")+Num(Before)+TEXT("   →   ")+Num(After),17,After>=Before ? Ally : Gold,1);
	}
	RealmButton(680,559,461,57,Num(D.Amount)+Counter+TEXT(" 이동"),RA::Transfer,0,0,0,true,true);
}
