#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
FString FRealmFunds::RewardText() const
{
	FString Text;
	if (Gold) Text=FString::Printf(TEXT("+%d골드"),Gold);
	for (int I=0;I<Schools;++I)
	{
		if (!Tokens[I]) continue;
		if (!Text.IsEmpty()) Text+=TEXT("   ·   ");
		Text+=FString::Printf(TEXT("%s +%d"),Names[I],Tokens[I]);
	}
	return Text;
}

FRealmFunds FRealmSite::LiberationReward() const
{
	FRealmFunds Prize;
	if (!Estate()) return Prize;
	for (int I=0;I<FRealmFunds::Schools;++I)
		if (Kind==FRealmFunds::Sources[I])
		{
			Prize.Tokens[I]=1;
			return Prize;
		}
	// A field's stores support one recruit per five settlers, up to four.
	// Wounded guards do not change the reward for finally clearing the site.
	Prize.Gold=FCityWorks::RecruitGold*FMath::Min(4,Settlers/5);
	return Prize;
}

FRealmIncome FRealm::NextIncome() const
{
	FRealmIncome Day;
	Day.Growth.Init(0,Cities.Num());
	for (int City=0;City<Cities.Num();++City)
	{
		if (!Cities[City].Friendly) continue;
		const auto Daily=Yield(City);
		Day.Taxes+=Works[City].Income();
		Day.Funds.Gold+=Daily.Gold;
		Day.Growth[City]=Daily.Growth;
		for (int I=0;I<FRealmFunds::Schools;++I) Day.Funds.Tokens[I]+=Daily.Count(FRealmFunds::Sources[I]);
	}
	return Day;
}

void FRealm::Collect(const FRealmFunds& Funds)
{
	Wealth+=Funds.Gold;
	for (int I=0;I<FRealmFunds::Schools;++I) Tokens[I]+=Funds.Tokens[I];
}

bool FRealm::SupplyPost(int Site) const
{
	if (!Sites.IsValidIndex(Site)) return false;
	const auto& S=Sites[Site];
	return S.Estate() && S.Guards==0 && Territory.Known(S.At) &&
		(S.City==INDEX_NONE || (Cities.IsValidIndex(S.City) && Cities[S.City].Friendly));
}

int FRealm::SupplySite(int Hero) const
{
	if (!HasHero(Hero) || Title || EncounterHero>=0 || Phase!=ERoundStage::Manage || Transition.Active()) return INDEX_NONE;
	const auto& H=Leaders[Hero];
	if (H.Remaining>0 || H.Site>=0 || H.Assault>=0 || H.Delivering) return INDEX_NONE;
	for (int I=0;I<Cities.Num();++I) if (AtCity(I,H.At)) return INDEX_NONE;
	for (int I=0;I<Sites.Num();++I)
		if (SupplyPost(I) && Contact(Sites[I].At,H.At).Equals(H.At,.01)) return I;
	return INDEX_NONE;
}

int FRealm::ResourceSite(int Hero,int School) const
{
	if (!HasHero(Hero) || School<0 || School>=FRealmFunds::Schools) return INDEX_NONE;
	int Best=INDEX_NONE, Priority=MAX_int32;
	double Distance=DBL_MAX;
	for (int I=0;I<Sites.Num();++I)
	{
		const auto& S=Sites[I];
		if (S.City>=0 || S.Taken) continue;
		// Prefer repeatable production. A known one-time source is still useful
		// when the player has yet to find a matching estate.
		const int Rank=S.Kind==FRealmFunds::Sources[School] ? 0 :
			((School==2 && I==Den) || (School==3 && S.Shrine())) ? 1 :
			S.Discovery==EDiscovery::Tablet ? 2 : INDEX_NONE;
		if (Rank<0 || Rank>Priority || !Territory.Known(S.At)) continue;
		const double Gap=FRealmGlobe::Distance(Leaders[Hero].At,S.At);
		if (Rank<Priority || Gap<Distance) { Best=I; Distance=Gap; Priority=Rank; }
	}
	return Best;
}

int FRealm::FreightRate(int City,int Site) const
{
	if (!Cities.IsValidIndex(City) || !Sites.IsValidIndex(Site)) return 0;
	// The carrier travels between fixed points. Local movement or an equipped
	// mount cannot change the price of delivering to the same field.
	const double Distance=FRealmGlobe::Distance(Cities[City].At,Sites[Site].At);
	return DeliveryFee*(1+int(Distance>FreightRange+.01)+int(Distance>2.*FreightRange+.01));
}

FFieldOrder FRealm::FieldOrder(int Hero,EFieldService Service,int City,int Amount) const
{
	FFieldOrder Order;
	Order.Service=Service;
	Order.Hero=Hero;
	Order.Site=SupplySite(Hero);
	Order.City=City;
	Order.Day=Round;
	if (Order.Site<0) { Order.Block=TEXT("해방한 영지에 도착해야 합니다"); return Order; }
	const auto& H=Leaders[Hero];
	if (H.SuppliedDay==Round) { Order.Block=TEXT("오늘 보급 완료"); return Order; }
	if (Sites[Order.Site].SuppliedDay==Round) { Order.Block=TEXT("이 영지는 내일 다시 보급 가능"); return Order; }
	if (Service==EFieldService::March && City==INDEX_NONE)
	{
		const int Allowance=Sites[Order.Site].City<0 ? FieldSteps : SettledSteps;
		Order.Limit=FMath::Min(Allowance,H.MaxMovement()-H.Movement);
		if (Order.Limit<=0) { Order.Block=TEXT("이동력 가득 참"); return Order; }
		if (Wealth<MarchRate) { Order.Block=TEXT("골드 부족"); return Order; }
		Order.Limit=FMath::Min(Order.Limit,Wealth/MarchRate);
		Order.Amount=Amount==0 ? Order.Limit : Amount;
		Order.Gold=FMath::Clamp(Order.Amount,0,Order.Limit)*MarchRate;
	}
	else if (Service==EFieldService::Muster && Cities.IsValidIndex(City) && Cities[City].Friendly && Graduate(City)!=ECompany::Regular)
	{
		const auto& C=Cities[City];
		Order.School=C.School;
		Order.Tier=C.Population;
		Order.Slot=H.Army.FindSlot(NativeStack(City,C.Population,1));
		const int Free=H.Capacity()-H.Total();
		const int AvailableCount=MaxOrder(City);
		Order.Freight=FreightRate(City,Order.Site);
		const int Cost=UnitCost(ECompany::Regular)+Order.Freight;
		if (!TierOpen(City,C.Population)) Order.Block=TEXT("해당 단계 훈련 시설 필요");
		else if (Order.Slot<0) Order.Block=TEXT("직속 부대 빈칸 필요");
		else if (Free<=0) Order.Block=TEXT("지도력 한도 도달");
		else if (Works[City].Building>=0) Order.Block=TEXT("건설 중에는 모집 불가");
		else if (Tokens[C.School]<=0) Order.Block=FString(FRealmFunds::Names[C.School])+TEXT(" 부족");
		else if (Wealth<Cost) Order.Block=TEXT("골드 부족");
		else if (RecruitSlot(City,INDEX_NONE)<0) Order.Block=TEXT("주둔군 모집 불가");
		else if (AvailableCount<=0) Order.Block=TEXT("모집 가능한 주민 없음");
		if (!Order.Block.IsEmpty()) return Order;
		Order.Limit=FMath::Min(FMath::Min3(Free,AvailableCount,FUnitProfile::FrontRank),FMath::Min(Tokens[C.School],Wealth/Cost));
		Order.Amount=Amount==0 ? Order.Limit : Amount;
		Order.Gold=FMath::Clamp(Order.Amount,0,Order.Limit)*Cost;
	}
	else { Order.Block=TEXT("학파를 세운 아군 도시 필요"); return Order; }
	if (Order.Amount<=0 || Order.Amount>Order.Limit) Order.Block=TEXT("수량을 다시 선택하세요");
	return Order;
}

bool FRealm::Supply(const FFieldOrder& Shown)
{
	if (!Shown.Ready() || Shown!=FieldOrder(Shown.Hero,Shown.Service,Shown.City,Shown.Amount)) return false;
	auto& H=Leaders[Shown.Hero];
	if (Shown.Service==EFieldService::March)
	{
		Wealth-=Shown.Gold;
		// A partly used point stays partly used, even at the daily limit.
		H.Movement+=Shown.Amount;
	}
	else
	{
		auto& W=Works[Shown.City];
		const auto PreviousFlash=W.Flash;
		const int PreviousSlot=W.FlashSlot;
		const int From=RecruitSlot(Shown.City);
		if (!Recruit(Shown.City,Shown.Amount,From)) return false;
		H.Army.Put(Shown.Slot,W.Garrison.Take(From,Shown.Amount));
		W.Flash=PreviousFlash;
		W.FlashSlot=PreviousSlot;
		Wealth-=Shown.Amount*Shown.Freight;
		Tokens[Shown.School]-=Shown.Amount;
	}
	H.SuppliedDay=Sites[Shown.Site].SuppliedDay=Round;
	Started=true;
	return true;
}
}
