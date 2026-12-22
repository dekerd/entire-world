#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;
using RA=EW::Frontier::HUD::ERealmAction;
using RP=EW::Frontier::HUD::ERealmPage;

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
	const int Guest=City && Editable && RealmUI.Page==RP::City ? M.Visitor(RealmUI.City,RealmUI.ActiveHero) : INDEX_NONE;
	if (M.HasHero(Guest))
	{
		Width-=254;
		const float L=X+Width+10,R=L+240;
		const FBox2D Bounds({L,Y},{R,Y+Height});
		const bool Hover=Bounds.IsInsideOrOn(Mouse);
		const auto Actor=FRealmObject::Actor(Guest);
		const auto& H=M.Leaders[Guest];
		const bool Choosing=D.Active() && !D.Amount;
		const int Target=Choosing ? D.VisitorSlot(M,Actor) : INDEX_NONE;
		const auto Tint=Choosing && Target<0 ? Muted : Ally;
		Plate(L,Y,240,Height,Hover && (!Choosing || Target>=0) ? Teal : Well,Tint,7);
		CommanderPortrait(Guest,L+53,Y+53,35,Tint);
		Label(L+103,Y+35,H.Name,22,Paper);
		Label(L+103,Y+70,Num(H.Total())+TEXT(" / ")+Num(H.Capacity()),19,Tint);
		Rect(L+18,Y+Height-49,204,1,Rule);
		Label(L+120,Y+Height-26,Choosing ? (Target>=0 ? TEXT("여기에 놓기") : TEXT("인계 불가")) : TEXT("병력 교환  ›"),20,Tint,1);
		RealmUI.Targets.Add({Bounds,RA::Exchange,Guest,0,0,Actor});
		if (Hover)
		{
			const auto Reason=H.Total()>=H.Capacity() ? TEXT("지도력이 가득 찼습니다.") : TEXT("병력 교환 창에서 두 부대를 맞바꿀 수 있습니다.");
			RealmTooltip(L,Y,240,Height,H.Name+TEXT("   ·   방문 중"),Choosing && Target<0 ? Reason :
				TEXT("주둔군을 이곳에 끌어 놓으면 영웅에게 보낼 수량을 정합니다."),Choosing ? (Target>=0 ? TEXT("클릭  수량 확인") : TEXT("Esc  선택 취소")) : TEXT("클릭  병력 교환"));
		}
	}
	const bool Detail=Height>=130;
	const float Pitch=Width/FRealmArmy::Size;
	for (int I=0;I<FRealmArmy::Size;++I)
	{
		const auto& S=(*Army)[I];
		const float L=X+Pitch*I+4,W=Pitch-8,CX=L+W/2;
		const bool Hover=FBox2D({L,Y},{L+W,Y+Height}).IsInsideOrOn(Mouse);
		const bool Selected=Editable && D.Pair.From==Holder && D.From==I;
		const bool Choosing=Editable && D.Active() && !D.Amount;
		const auto Move=Choosing ? M.PreviewMove({D.Pair.From,Holder},D.From,I) : FStackMove{};
		const bool Valid=Move.Limit>0;
		const bool Flash=City && M.Works[RealmUI.City].FlashSlot==I && M.Works[RealmUI.City].Flash>0;
		const bool Hire=City && RealmUI.Page==RP::City && !S.Count && !Choosing && M.RecruitSlot(RealmUI.City,I)>=0;
		const auto Edge=Selected || Flash ? Gold : Valid ? Ally : Hover && (S.Count || Hire) ? Paper : S.Count ? (Hostile ? Enemy : Border) : Rule;
		Plate(L,Y,W,Height,Selected || Flash || (Valid && Hover) ? Teal : Well,Edge,5);
		if (Selected || Flash || (Valid && Hover)) Rect(L+6,Y+Height-5,W-12,3,Edge);
		if (S.Count)
		{
			const FString Name=M.UnitName(S.City,S.Tier,S.Company,S.School);
			const bool ShowName=Detail && LabelWidth(Name,18)<=W-10;
			const float ArtHeight=FMath::Min(Height-(ShowName ? 67 : 40),W*1.12f);
			UnitCard(UnitArt(M.Cities[S.City].Family,S.Tier,S.Company,S.School),CX,Y+(Height-(ShowName ? 52 : 30))*.5f,ArtHeight,Edge);
			if (ShowName) Label(CX,Y+Height-48,Name,18,Paper,1);
			if (Reserves[I])
			{
				Plate(L+6,Y+6,56,28,Base,Ally,4);
				Label(L+34,Y+20,Reserves[I]==FDefense::ResidentRank ? TEXT("주민") : TEXT("주둔"),18,Ally,1);
			}
			const FString Count=Num(S.Count)+(M.IsBeast(S.Company) ? TEXT("마리") : TEXT("명"));
			Label(CX,Y+Height-20,LabelWidth(Count,20)<=W-6 ? Count : Num(S.Count),20,Hostile ? Enemy : Ally,1);
			if (Hover && !Choosing)
			{
				const auto Stats=M.UnitStats(S.City,S.Tier,!Hostile,S.Company,S.School);
				FString Skill=S.Company==ECompany::Regular ? Stats.Specialty() : M.CompanyInfo(S.Company).Skill;
				if (const auto* Branch=Lineage::Path(M.Cities[S.City].Family,S.School))
				{
					Skill+=TEXT("\n")+FMatch::SchoolName(S.School)+TEXT("  ·  ")+Branch->Ability+TEXT("  ·  ")+Lineage::Condition(Branch->When);
				}
				const FString Values=FString::Printf(TEXT("공격 %d    체력 %d    사거리 %d"),Stats.Attack,Stats.Health,Stats.Range);
				RealmTooltip(L,Y,W,Height,Name+TEXT("   ·   ")+Count, M.Cities[S.City].Name+TEXT("   ")+Num(S.Tier)+TEXT("단계\n")+Values+TEXT("\n")+Skill,
					Editable ? (City && Holder.TownId()==S.City && S.Company==ECompany::Regular ? TEXT("클릭 또는 끌기  부대 이동     우클릭  계보와 승급") : TEXT("클릭 또는 끌기  부대 이동     우클릭  유닛 상세")) : TEXT("클릭  유닛 상세"));
			}
		}
		else if (Valid || Hire)
		{
			const auto Color=Valid ? Ally : Hover ? Gold : Muted;
			Label(CX,Y+Height*.5f-(Hover ? 14 : 0),TEXT("+"),32,Color,1);
			if (Hover) Label(CX,Y+Height*.5f+22,Valid ? TEXT("이동") : TEXT("모집"),18,Color,1);
			if (Hover && Hire) RealmTooltip(L,Y,W,Height,TEXT("주둔군  ")+Num(I+1)+TEXT("번 칸"),TEXT("이 칸에 새 부대를 모집합니다."));
		}
		if (Hover && Choosing && D.Picked)
		{
			const FString Caption=Selected ? TEXT("이동 취소") : !Valid ? TEXT("이동할 수 없는 칸") : Move.Swap ? TEXT("두 부대 맞바꾸기") : S.Count ? TEXT("부대 합치기") : TEXT("부대 옮기기");
			const FString DetailText=!Valid || Move.Swap ? FString() : TEXT("최대 ")+Num(Move.Limit)+(M.IsBeast(D.Source.Company) ? TEXT("마리") : TEXT("명"));
			RealmTooltip(L,Y,W,Height,Caption,DetailText,Valid ? TEXT("클릭  이동 확인     Esc  취소") : TEXT("Esc  취소"));
		}
		if (Editable) RealmUI.Targets.Add({FBox2D({L,Y},{L+W,Y+Height}),City ? RA::GarrisonCard : RA::ArmySlot,I,0,0,Holder});
		else if (S.Count)
		{
			RealmButton(L,Y,W,Height,{},RA::InspectUnit,S.City,S.Tier,int(S.Company));
			RealmUI.Targets.Last().School=S.School;
		}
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
	Label(254,160,Meeting ? TEXT("영웅 간 병력 교환") : TEXT("병력 교환"),27,Gold);
	const bool Selecting=RealmUI.Split.Active() && !RealmUI.Split.Amount;
	Label(826,160,Selecting ? TEXT("옮길 칸 선택") : TEXT("부대를 클릭하거나 끌어서 옮기세요"),20,Selecting ? Ally : Paper,1);
	if (Selecting) RealmButton(1116,136,162,47,TEXT("선택 취소"),RA::SplitCancel);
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
		Label(658,250,TEXT("주둔군   ")+Num(M.Guard(Id))+TEXT("명"),21,Gold);
		const int Available=M.MaxPickup(Id,V);
		Label(1344,250,TEXT("인계 가능   ")+Num(Available)+TEXT("명"),20,Available ? Ally : Muted,2);
		RealmTooltip(1100,218,245,64,TEXT("인계 가능한 병력"),TEXT("영웅의 남은 지도력과 합칠 수 있는 부대, 빈칸을 함께 계산합니다."));
		RealmRoster(FRealmObject::Town(Id),248,302,1104,152,true);
		if (!Available && M.Guard(Id)) Label(1344,549,H.Total()>=H.Capacity() ? TEXT("지도력 한도 도달") : TEXT("빈칸 없음"),19,Gold,2);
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
		Label(800,786,TEXT("병력만 이동   ·   장비와 이동력 유지"),19,Ally,1);
		return;
	}
	const int Fighters=H.Army.Fighters();
	if (Fighters)
	{
		Label(800,786,TEXT("동시 공격  ")+Num(Fighters)+TEXT(" / ")+Num(H.Total())+TEXT("명"),19,Ally,1);
		RealmTooltip(597,762,406,49,TEXT("동시 공격"),TEXT("한 부대에서 한 번에 최대 ")+Num(FUnitProfile::FrontRank)+TEXT("명이 공격합니다. 빈칸에 나누면 더 많은 병력이 공격할 수 있습니다."));
	}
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
	const int Target=RealmUI.HitIndex(Mouse);
	if (Target<0) { D={}; return; }
	const auto* T=&RealmUI.Targets[Target];
	if (T->Action!=RA::ArmySlot && T->Action!=RA::GarrisonCard && !T->VisitorCard()) { D={}; return; }
	if (T->Object==D.Pair.From && T->A==D.From) { D.Picked=true; return; }
	D.Pair.To=T->Object;
	D.To=T->VisitorCard() ? D.VisitorSlot(M,T->Object) : T->A;
	const auto* Roster=M.Roster(T->Object);
	if (!Roster || !FRealmArmy::Valid(D.To)) { D={}; return; }
	D.Target=(*Roster)[D.To];
	D.Amount=D.Preview(M).Limit;
	if (!D.Amount) D={};
	RealmUI.Targets.Reset();
}

void AEWFrontierHUD::RealmAdjustQuantity(int Amount,bool Exact)
{
	const auto& M=Board->Realm.GetValue();
	auto& D=RealmUI.Split;
	const bool Moving=D.Amount>0;
	if (!Moving && RealmUI.Page!=RP::Recruit) return;
	const auto Move=Moving ? D.Preview(M) : FStackMove{};
	if (Move.Swap) return;
	const int Limit=Moving ? Move.Limit : M.MaxOrder(RealmUI.City,RealmUI.RecruitAt,RealmUI.Recruiting);
	if (Limit<1) return;
	int& Count=Moving ? D.Amount : RealmUI.Quantity;
	Count=FMath::Clamp(Exact ? Amount : Count+Amount,1,Limit);
}

void AEWFrontierHUD::RealmQuantityButtons(float BarX,float BarY,float Width,int Value,int Limit)
{
	using namespace EW::Frontier::HUD;
	const bool Recruiting=RealmUI.Page==RP::Recruit;
	if (Limit<=1)
	{
		Rect(BarX,BarY,Width,1,Rule);
		return;
	}
	RealmButton(BarX-70,BarY-24,48,48,TEXT("−"),RA::SplitAdjust,-1,0,0,Value>1);
	RealmButton(BarX+Width+22,BarY-24,48,48,TEXT("+"),RA::SplitAdjust,1,0,0,Value<Limit);
	const float Ratio=float(Value-1)/(Limit-1);
	Meter(BarX,BarY-4,Width,8,Ratio,Ally);
	Disc(BarX+Width*Ratio,BarY,14,Gold);
	Disc(BarX+Width*Ratio,BarY,7,Dark);
	RealmButton(BarX-16,BarY-26,Width+32,52,{},Recruiting ? RA::Slider : RA::SplitBar);
	RealmTooltip(BarX-16,BarY-26,Width+32,52,TEXT("수량 조절"),TEXT("클릭하거나 끌어서 지정합니다. 휠로 한 번에 하나씩 조절합니다."));
}

void AEWFrontierHUD::RealmQuantityPresets(float X,float Y,int Value,int Limit)
{
	const int Half=(Limit+1)/2;
	if (Limit>2) RealmButton(X,Y,89,43,TEXT("절반"),RA::SplitAdjust,Half,1,0,Value!=Half);
	RealmButton(X+99,Y,89,43,TEXT("최대"),RA::SplitAdjust,Limit,1,0,Value!=Limit);
}

void AEWFrontierHUD::RealmSplitAmount(double X)
{
	using Panel=EW::Frontier::HUD::FRealmPanel;
	const int Max=RealmUI.Split.Preview(Board->Realm.GetValue()).Limit;
	RealmUI.Split.Amount=Panel::SliderCount(X,Max,Panel::SplitBarLeft,Panel::SplitBarWidth);
}

void AEWFrontierHUD::RealmSplitDialog()
{
	using namespace EW::Frontier::HUD;
	auto& D=RealmUI.Split;
	const auto& M=Board->Realm.GetValue();
	const auto Move=D.Preview(M);
	const int Max=Move.Limit;
	RealmLayer();
	if (Max<=0) { D={}; return; }
	if (D.Adjusting) RealmSplitAmount(Mouse.X);
	D.Amount=FMath::Clamp(D.Amount,1,Max);
	Rect(0,0,1600,900,Ink(0x030914,.72f));
	Sheet(388,194,824,523,Gold);
	auto OwnerName=[&](FRealmObject Holder)
	{
		if (Holder.TownId()>=0) return M.Cities[Holder.TownId()].Name;
		return M.Leaders[Holder.ActorId()].Name;
	};
	const auto* Counter=M.IsBeast(D.Source.Company) ? TEXT("마리") : TEXT("명");
	const auto Source=M.UnitName(D.Source.City,D.Source.Tier,D.Source.Company,D.Source.School);
	const auto From=OwnerName(D.Pair.From)+TEXT("  ")+Num(D.From+1)+TEXT("번 칸");
	const auto To=OwnerName(D.Pair.To)+TEXT("  ")+Num(D.To+1)+TEXT("번 칸");
	Label(449,246,Move.Swap ? TEXT("부대 교환") : D.Pair.From==D.Pair.To && !D.Target.Count ? TEXT("부대 나누기") : TEXT("병력 이동"),28,Gold);
	Label(1151,246,From+TEXT("    →    ")+To,20,Paper,2);
	Rect(448,285,704,1,Rule);
	UnitCard(UnitArt(M.Cities[D.Source.City].Family,D.Source.Tier,D.Source.Company,D.Source.School),503,356,95,Border);
	Label(573,338,Source,24,Paper);
	Label(573,376,Num(D.Source.Count)+Counter,21,Gold);
	RealmButton(453,617,199,58,TEXT("취소"),RA::SplitCancel);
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
		if (!First.IsEmpty()) Label(800,Second.IsEmpty() ? 588 : 565,First,18,Ally,1);
		if (!Second.IsEmpty()) Label(800,591,Second,18,Ally,1);
	}
	if (Move.Swap)
	{
		Label(1090,355,To,19,Ally,1);
		UnitCard(UnitArt(M.Cities[D.Target.City].Family,D.Target.Tier,D.Target.Company,D.Target.School),503,494,95,Border);
		Label(573,478,M.UnitName(D.Target.City,D.Target.Tier,D.Target.Company,D.Target.School),24,Paper);
		Label(573,516,Num(D.Target.Count)+(M.IsBeast(D.Target.Company) ? TEXT("마리") : TEXT("명")),21,Gold);
		Label(1090,494,From,19,Ally,1);
		RealmButton(673,617,474,58,TEXT("두 부대 맞바꾸기"),RA::Transfer,0,0,0,true,true);
		return;
	}
	Label(Max>1 ? 939 : 1147,355,(Max>1 ? Num(D.Amount)+TEXT(" / ")+Num(Max) : Num(D.Amount))+Counter,27,Ally,2);
	if (Max>1) RealmQuantityPresets(961,333,D.Amount,Max);
	RealmQuantityButtons(FRealmPanel::SplitBarLeft,FRealmPanel::SplitBarY,FRealmPanel::SplitBarWidth,D.Amount,Max);
	const int Remaining=D.Source.Count-D.Amount, Combined=D.Target.Count+D.Amount;
	Label(626,512,From+TEXT("   ")+Num(Remaining)+Counter,21,Paper,1);
	Label(800,512,TEXT("→"),24,Gold,1);
	Label(975,512,To+TEXT("   ")+Num(Combined)+Counter,21,Ally,1);
	if (D.Pair.From==D.Pair.To)
	{
		const int Rank=FUnitProfile::FrontRank;
		const int Before=FMath::Min(Rank,D.Source.Count)+FMath::Min(Rank,D.Target.Count);
		const int After=FMath::Min(Rank,Remaining)+FMath::Min(Rank,Combined);
		Label(800,564,TEXT("동시 공격   ")+Num(Before)+TEXT("   →   ")+Num(After),19,After>=Before ? Ally : Gold,1);
	}
	else
	{
		FString Preview;
		for (const auto Recipient:{D.Pair.From,D.Pair.To})
		{
			if (!M.HasHero(Recipient.ActorId())) continue;
			const auto& Leader=M.Leaders[Recipient.ActorId()];
			const int After=Leader.Total()+(Recipient==D.Pair.To ? D.Amount : -D.Amount);
			if (!Preview.IsEmpty()) Preview+=TEXT("       ");
			Preview+=Leader.Name+TEXT(" 지도력   ")+Num(After)+TEXT(" / ")+Num(Leader.Capacity());
		}
		Label(800,552,Preview,19,Ally,1);
	}
	RealmButton(673,617,474,58,Num(D.Amount)+Counter+TEXT(" 이동"),RA::Transfer,0,0,0,true,true);
}
