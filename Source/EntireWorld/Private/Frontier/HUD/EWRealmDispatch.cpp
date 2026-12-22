#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"

using namespace EW::Frontier;

int HUD::FRealmPanel::DispatchLimit(const FRealm& M) const
{
	if (!M.Cities.IsValidIndex(City) || !M.Cities[City].Friendly) return 0;
	if (SendFrom==INDEX_NONE) return M.Guard(City);
	return FRealmArmy::Valid(SendFrom) ? M.Works[City].Garrison[SendFrom].Count : 0;
}

void HUD::FRealmPanel::DispatchAmount(const FRealm& M,int Value,bool Exact)
{
	const int Limit=DispatchLimit(M);
	Troops=Limit<=1 ? Limit : FMath::Clamp(Exact ? Value : Troops+Value,1,Limit);
}

void AEWFrontierHUD::RealmDispatch()
{
	using namespace EW::Frontier::HUD;
	using Action=ERealmAction;
	const auto& M=Board->Realm.GetValue();
	const int Target=RealmUI.ExpeditionTarget;
	const int From=RealmUI.City;
	if (From==Target || !M.Cities.IsValidIndex(Target) || !M.Cities.IsValidIndex(From) ||
		!M.Cities[From].Friendly || !M.Cities[Target].Friendly) { RealmUI.CloseWindow(true); return; }

	const auto& SourceArmy=M.Works[From].Garrison;
	const auto& TargetArmy=M.Works[Target].Garrison;
	const int Picked=RealmUI.SendFrom, Drop=RealmUI.SendTo;
	const bool Manual=FRealmArmy::Valid(Picked);
	RealmUI.DispatchAmount(M,0);
	const int Count=RealmUI.Troops, Max=RealmUI.DispatchLimit(M);
	const auto Plan=M.PlanReinforcement(From,Target,Count,Picked,Drop);
	const int Departing=Plan ? Count : 0;
	const auto& After=Plan ? Plan->AfterArrival : TargetArmy;
	TArray<int,TInlineAllocator<WorldCityCount>> Sources;
	for (int I=0;I<M.Cities.Num();++I)
		if (I!=Target && M.Cities[I].Friendly && M.Guard(I)>0) Sources.Add(I);
	const int PageSize=FRealmPanel::SupplyPageSize;
	const int Pages=FMath::Max(1,FMath::DivideAndRoundUp(Sources.Num(),PageSize));
	RealmUI.SourcePage=FMath::Clamp(RealmUI.SourcePage,0,Pages-1);
	const int Page=RealmUI.SourcePage;

	Sheet(94,93,1412,766,Gold);
	Label(135,139,TEXT("증원 편성"),28,Gold);
	Label(305,140,M.Cities[From].Name+TEXT("     →     ")+M.Cities[Target].Name,24,Paper);
	Label(884,140,TEXT("도착까지 12초"),18,Muted,1);
	RealmButton(1423,114,48,44,TEXT("×"),Action::Back);
	if (Pages>1)
	{
		RealmButton(1153,119,52,39,TEXT("◀"),Action::OriginPage,Page-1,0,0,Page>0);
		Label(1266,139,Num(Page+1)+TEXT(" / ")+Num(Pages),17,Paper,1);
		RealmButton(1327,119,52,39,TEXT("▶"),Action::OriginPage,Page+1,0,0,Page+1<Pages);
	}
	Label(135,192,TEXT("출발지"),18,Muted);
	for (int N=0;N<PageSize && Sources.IsValidIndex(Page*PageSize+N);++N)
	{
		const int I=Sources[Page*PageSize+N];
		RealmButton(241+N*206,171,198,42,M.Cities[I].Name+TEXT("   ")+Num(M.Guard(I)),Action::Origin,I,0,0,!M.Expedition,I==From);
	}
	if (Sources.IsEmpty()) Label(241,192,TEXT("병력이 주둔 중인 다른 성이 없습니다"),18,Enemy);

	auto Row=[&](bool Arrival)
	{
		const float Y=Arrival ? 544 : 269;
		const int Id=Arrival ? Target : From;
		const auto& Army=Arrival ? TargetArmy : SourceArmy;
		const int Next=Arrival ? After.Total() : SourceArmy.Total()-Departing;
		Label(135,Y-27,(Arrival ? TEXT("도착   ·   ") : TEXT("출발   ·   "))+M.Cities[Id].Name,22,Paper);
		const FString Instruction=Arrival ? Manual ? TEXT("같은 부대에 합치거나 빈칸을 골라 따로 주둔") : TEXT("같은 부대에 먼저 합칩니다") :
			Manual ? TEXT("다른 부대를 누르면 선택이 바뀝니다") : TEXT("높은 단계부터 출발합니다   ·   부대를 눌러 직접 선택");
		Label(793,Y-25,Instruction,17,Muted,1);
		Label(1465,Y-27,(Arrival ? TEXT("도착 후  ") : TEXT("잔류  "))+Num(Army.Total())+TEXT(" → ")+Num(Next),21,Plan ? Ally : Muted,2);
		for (int I=0;I<FRealmArmy::Size;++I)
		{
			const float X=135+167*I, CX=X+79;
			const auto& Before=Army[I];
			const auto& Shown=Arrival ? After[I] : Before;
			const int Moved=Arrival ? Shown.Count-Before.Count : Plan ? Plan->Outbound[I].Count : 0;
			const bool Selected=Arrival ? Drop==I : Picked==I;
			const bool Valid=Arrival ? Manual && Max && Before.Fits(SourceArmy[Picked]) : Before.Count>0;
			const bool Clickable=Valid && !M.Expedition;
			const bool Hover=FBox2D({X,Y},{X+158,Y+133}).IsInsideOrOn(Mouse);
			const auto Edge=Hover && Clickable ? Paper : Selected ? Gold : Moved ? Ally : Clickable ? Border : Rule;
			Plate(X,Y,158,133,Selected ? Ink(0x272621) : Moved ? Ink(0x0e302f) : Hover && Clickable ? Ink(0x173648) : Well,Edge,6);
			RealmButton(X,Y,158,133,{},Action::SendSlot,I,int(Arrival),0,Clickable);
			Label(X+12,Y+16,Num(I+1),15,Muted);
			if (!Shown.Count)
			{
				if (Clickable) Label(CX,Y+62,TEXT("+"),29,Ally,1);
				Label(CX,Y+(Clickable ? 99 : 70),Clickable ? TEXT("따로 주둔") : TEXT("빈칸"),17,Muted,1);
				continue;
			}
			const auto& Origin=M.Cities[Shown.City];
			const FString Name=M.UnitName(Shown.City,Shown.Tier,Shown.Company,Shown.School);
			UnitCard(UnitArt(Origin.Family,Shown.Tier,Shown.Company,Shown.School),CX,Y+39,65,Edge);
			Label(X+146,Y+16,TEXT("T")+Num(Shown.Tier),15,Gold,2);
			Label(CX,Y+86,Name,LabelWidth(Name,17)>150 ? 14 : 17,Paper,1);
			const int Remaining=Before.Count+(Arrival ? Moved : -Moved);
			const FString Numbers=Moved ? Num(Before.Count)+TEXT(" → ")+Num(Remaining) : Num(Shown.Count);
			Label(CX,Y+114,Numbers,20,Moved ? Ally : Muted,1);
			if (Hover)
			{
				const FString Help=!Arrival ? TEXT("이 부대만 보내기") : !Manual ? TEXT("출발할 부대를 먼저 고르세요") :
					!Valid ? TEXT("출신·학파·단계가 같은 병력만 합류 가능") : Before.Count ? TEXT("이 칸에 합치기") : TEXT("별도 부대로 유지");
				RealmTooltip(X,Y,158,133,Name,Origin.Name+TEXT("   ·   ")+Num(Shown.Tier)+TEXT("단계"),Help);
			}
		}
	};
	Row(false);
	Rect(134,418,1331,1,Rule);
	RealmButton(135,434,201,44,TEXT("자동 편성"),Action::SendSlot,INDEX_NONE,0,0,!M.Expedition && Manual,!Manual);
	Label(365,457,Manual ? TEXT("선택한 부대") : TEXT("주둔군 전체"),17,Muted);
	if (Max>1 && !M.Expedition)
	{
		RealmButton(516,431,53,50,TEXT("−"),Action::Count,-1,0,0,Count>1);
		RealmButton(775,431,53,50,TEXT("+"),Action::Count,1,0,0,Count<Max);
		RealmButton(845,434,104,44,TEXT("절반"),Action::Count,(Max+1)/2,1,0,Count!=(Max+1)/2);
		RealmButton(958,434,104,44,TEXT("최대"),Action::Count,Max,1,0,Count<Max);
		RealmTooltip(575,431,194,50,TEXT("출발 수량"),TEXT("휠로 한 명씩 바꿉니다"));
	}
	Label(672,456,Num(Count)+TEXT(" / ")+Num(Max),25,Gold,1);
	if (Manual) RealmButton(1224,434,241,44,Drop<0 ? TEXT("도착 칸 자동 선택 중") : TEXT("도착 칸 자동 선택"),Action::SendSlot,INDEX_NONE,1,0,Drop>=0 && !M.Expedition);
	Rect(134,494,1331,1,Rule);
	Row(true);
	Rect(134,692,1331,1,Rule);

	FString Note;
	if (M.Expedition) Note=M.Cities[M.Destination].Name+TEXT("에 증원군이 이동 중입니다");
	else if (!Max) Note=TEXT("주둔군이 있는 출발지를 선택하세요");
	else if (!Plan) Note=M.Contested(Target) ? TEXT("교전 중인 도시입니다") : TEXT("도착할 칸이 부족합니다   ·   합칠 수 있는 부대를 선택하세요");
	else
	{
		Note=TEXT("도착 후  ")+Num(After.Groups())+TEXT("부대   ·   첫 전열  ")+Num(After.Fighters());
		if (Manual)
		{
			const auto& Unit=SourceArmy[Picked];
			const int Slot=Drop==INDEX_NONE ? TargetArmy.FindSlot(Unit) : Drop;
			Note+=TEXT("     /     ")+Num(Slot+1)+TEXT("번 칸에 ")+(TargetArmy[Slot].Count ? TEXT("합류") : TEXT("따로 주둔"));
			if (Unit.Company==ECompany::Regular && M.Cities[Unit.City].RealmProfile(Unit.Tier,Unit.School).Skill==ECitySkill::Hook)
			{
				int Largest=0;
				for (const auto& Stack:After.Stacks) if (Stack.Count && Stack.City==Unit.City && Stack.Company==Unit.Company) Largest=FMath::Max(Largest,Stack.Count);
				Note+=TEXT("     /     꼬리손  ")+Num(Largest)+TEXT("보다 작은 적을 당김");
			}
		}
	}
	RealmCopy(800,722,1300,Note,19,Plan ? Ally : Gold,1);
	RealmButton(134,761,385,62,TEXT("돌아가기"),Action::Map);
	Label(767,790,TEXT("출발하면 취소할 수 없습니다"),17,Muted,1);
	RealmButton(1015,761,450,62,M.Expedition ? TEXT("이동 중   ")+Num(FMath::CeilToInt(M.March))+TEXT("초") :
		TEXT("증원 출발   ·   ")+Num(Count),Action::Reinforce,0,0,0,Plan.IsSet(),true);
}
