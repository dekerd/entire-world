#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
int FRealm::GiftIcon(EDiscovery Kind,bool Equipment)
{
	check(Kind<EDiscovery::None);
	if (Kind<EDiscovery::Ferry) return TreasureIcon+int(Kind)+(Equipment ? 0 : 4);
	return JourneyBase+int(Kind)-int(EDiscovery::Ferry)+(Equipment ? JourneyCount : 0);
}

void FRealm::BuildJourneys(int32 Seed)
{
	using D=EDiscovery;
	FRandomStream R(Seed^0x102f35);
	auto Put=[&](D Kind,FVector2D Point,FVector2D Landing=FVector2D::ZeroVector)
	{
		auto& S=Sites.AddDefaulted_GetRef();
		S.Discovery=Kind;
		S.Name=DiscoveryInfo(Kind).Place;
		S.At=Point;
		S.Landing=Landing;
	};
	const auto Banks=Terrain.Banks([this](FVector2D At){ return SiteSpace(At,620.)>=1000.; });
	if (Banks.Num()==2)
	{
		const int Entrance=FGlobe::Distance(Cities[0].At,Banks[0])<FGlobe::Distance(Cities[0].At,Banks[1]) ? 0 : 1;
		Put(D::Ferry,Banks[Entrance],Banks[1-Entrance]);
	}

	// Reserve both riverbanks, including the unmarked landing. Neither a branch road
	// nor a nearby keep is allowed to obscure a visit marker.
	auto Clear=[&](FVector2D Point)
	{
		if (!Terrain.Dry(Point,200) || FMath::Abs(Point.Y)>7850.) return false;
		for (auto P:Banks) if (FGlobe::Distance(Point,P)<1000.) return false;
		return SiteSpace(Point,620.)>=1020.;
	};
	FVector2D Post=FVector2D::ZeroVector;
	double Best=-1.;
	for (const auto& Road:Roads)
	{
		if (Road.B<0) continue;
		for (int I=6;I<Road.Points.Num()-6;I+=2)
		{
			const auto P=Road.Points[I];
			const double Longitude=FMath::Abs(FGlobe::Longitude(P.X));
			if (Longitude>Best && Terrain.Ground(P)==ERealmGround::Road && Clear(P))
			{
				Post=P;
				Best=Longitude;
			}
		}
	}
	if (Best>=0) Put(D::Post,Post);

	// A province brings its own discovery. The wandering third can come from a
	// province missing on this roll, giving a reason to detour on a familiar route.
	auto Home=[](EProvince Area)
	{
		switch (Area)
		{
		case EProvince::Ocean: return D::Light;
		case EProvince::Foundry: return D::Anvil;
		case EProvince::Night: return D::Sleep;
		case EProvince::March: return D::Orchard;
		default: return D::Shelf;
		}
	};
	TArray<D> Deck={D::Hunt,Home(Provinces.Left)};
	Deck.AddUnique(Home(Provinces.Right));
	TArray<D> Rest;
	for (int I=int(D::Shelf);I<int(D::None);++I)
		if (!Deck.Contains(D(I))) Rest.Add(D(I));
	for (int I=Rest.Num()-1;I>0;--I) Swap(Rest[I],Rest[R.RandRange(0,I)]);
	while (Deck.Num()<4) Deck.Add(Rest.Pop());
	for (int N=0;N<Deck.Num();++N)
	{
		const D Kind=Deck[N];
		int Center=0;
		if (N==1 || N==2)
		{
			const auto Area=N==1 ? Provinces.Left : Provinces.Right;
			Center=Cities.IndexOfByPredicate([&](const FCity& C){ return C.Family==Atlas::Domain(Area).Families[1]; });
		}
		else if (N) Center=R.RandRange(1,Cities.Num()-1);
		Best=-DBL_MAX;
		FVector2D Chosen=FVector2D::ZeroVector;
		for (int I=0;I<144;++I)
		{
			const double T=(I%12+R.FRand())*UE_DOUBLE_PI/6.;
			const double Distance=R.FRandRange(2450.f,I<72 ? 4950.f : 7200.f);
			const auto P=FGlobe::Canonical(Cities[Center].At+FVector2D(FMath::Cos(T),FMath::Sin(T))*Distance);
			const auto Ground=Terrain.Ground(P);
			if (Kind==D::Hunt && Ground!=ERealmGround::Forest) continue;
			if (Ground==ERealmGround::Road || !Clear(P)) continue;
			const int City=EstateRegion(P);
			const bool Local=City==Center || (Center && Provinces.RegionOf(City)==Provinces.RegionOf(Center));
			const bool Match=(Kind==D::Anvil && Ground==ERealmGround::Ridge) ||
				(Kind==D::Sleep && Ground==ERealmGround::Forest) ||
				(Kind==D::Light && Terrain.Surface(P).Water>-315) ||
				(Kind==D::Orchard && Ground==ERealmGround::Plain);
			const double Score=(Local ? 8400. : 0.)+(Match ? 2300. : 0.)+FMath::Min(2200.,SiteSpace(P,620.))-.24*Distance;
			if (Score>Best) { Chosen=P; Best=Score; }
		}
		if (Best>-DBL_MAX) Put(Kind,Chosen);
	}
}

void FRealm::DeliverMail(FCommander& H)
{
	if (!H.Equipped(EDiscovery::Post)) return;
	for (int I=0;I<Cities.Num();++I)
	{
		if (!Cities[I].Friendly || !H.Carries(I) || Works[I].Offered) continue;
		H.Relics&=~(1u<<I);
		Works[I].Offered=true;
	}
}

// Preview and execution share the same destination, slot and fallback. A full
// roster or a completed technology tree must never consume a visit for nothing.
FJourneyChoice FRealm::JourneyChoice(int Hero,int Site) const
{
	using D=EDiscovery;
	FJourneyChoice C;
	if (!HasHero(Hero) || !Sites.IsValidIndex(Site) || !Sites[Site].OffersChoice()) return C;
	const auto& S=Sites[Site];
	const auto& H=Leaders[Hero];
	C.Description=DiscoveryInfo(S.Discovery).Benefit;
	auto ChooseTown=[&](auto Eligible,bool Farthest=false)
	{
		double Best=DBL_MAX;
		int Id=INDEX_NONE;
		for (int I=0;I<Cities.Num();++I)
		{
			if (!Eligible(I)) continue;
			const double Dist=FGlobe::Distance(S.At,Cities[I].At)*(Farthest ? -1. : 1.);
			if (Dist<Best) { Id=I; Best=Dist; }
		}
		return Id;
	};
	switch (S.Discovery)
	{
	case D::Post:
		C.City=ChooseTown([&](int I){return Cities[I].Friendly;},true);
		if (C.City>=0) C.Description=Cities[C.City].Name+TEXT(" 성문으로 즉시 이동");
		break;
	case D::Hunt:
	{
		C.Source=ChooseTown([&](int I){return !Cities[I].Friendly;});
		if (C.Source<0) C.Source=EstateRegion(S.At);
		const auto Native=NativeStack(C.Source,Cities[C.Source].Population,1);
		C.City=ChooseTown([&](int I){return Cities[I].Friendly && Works[I].Garrison.FindSlot(Native)>=0;});
		if (C.City<0) { C.Description=TEXT("주둔군 만원 · 훈련비 60골드 수령"); break; }
		C.Slot=Works[C.City].Garrison.FindSlot(Native);
		C.Count=Terrain.Ground(H.At)==ERealmGround::Forest ? 4 : 3;
		C.Description=FString::Printf(TEXT("%s에 %s %d 합류"),*Cities[C.City].Name,*UnitName(Native.City,Native.Tier,Native.Company,Native.School),C.Count);
		break;
	}
	case D::Shelf:
		C.City=ChooseTown([&](int I){return !(H.Spells & (1<<I));});
		C.Description=C.City<0 ? TEXT("모든 주문 습득 · 경험치 추가 +2") : SpellName(C.City)+TEXT(" 즉시 습득");
		break;
	case D::Anvil:
		for (int I=0;I<FRealmArmy::Size;++I)
		{
			const auto& Stack=H.Army[I];
			if (Stack.Count<=C.Count) continue;
			const auto Next=NextTier(Stack,true);
			if (!Next.Count) continue;
			C.Count=Stack.Count;
			C.Slot=I;
			C.Description=FString::Printf(TEXT("%s %d → %s"),*UnitName(Stack.City,Stack.Tier,Stack.Company,Stack.School),C.Count,
				*UnitName(Next.City,Next.Tier,Next.Company,Next.School));
		}
		if (C.Slot<0) C.Description=TEXT("승급할 정규병 없음 · 60골드 수령");
		break;
	case D::Light:
		for (const auto& Shrine:Sites) if (Shrine.Shrine() && !Shrine.Taken && !Territory.Known(Shrine.At)) ++C.Count;
		C.Description=C.Count ? FString::Printf(TEXT("미발견 성물 %d곳과 주변 공개"),C.Count) : TEXT("이미 모두 발견 · 경험치 추가 +2");
		break;
	case D::Orchard:
		for (int I=0;I<Cities.Num();++I) if (Cities[I].Friendly && Works[I].Building>=0) ++C.Count;
		C.Description=C.Count ? FString::Printf(TEXT("아군 성 %d곳 공사 2턴 단축"),C.Count) :
			FString::Printf(TEXT("공사 없음 · 오늘 세수 %d골드 한 번 더"),Income());
		break;
	default: break;
	}
	return C;
}

bool FRealm::JourneyGift(int Hero,int Site,FString& Text)
{
	using D=EDiscovery;
	const auto& S=Sites[Site];
	auto& H=Leaders[Hero];
	const auto C=JourneyChoice(Hero,Site);
	Text=C.Description;
	switch (S.Discovery)
	{
	case D::Ferry: case D::Post:
		if (S.Discovery==D::Post && C.City<0) return false;
		H.At=S.Discovery==D::Ferry ? S.Landing : Approach(C.City,H.At);
		H.Move(H.At,0);
		if (S.Discovery==D::Ferry) H.RecoverSteps(4);
		Territory.Reveal(H.At,H.Sight());
		break;
	case D::Hunt:
		if (C.Slot<0) Wealth+=60;
		else Works[C.City].Garrison.Put(C.Slot,NativeStack(C.Source,Cities[C.Source].Population,C.Count));
		break;
	case D::Shelf:
		if (C.City<0) H.Gain(2);
		else H.Spells|=1<<C.City;
		break;
	case D::Light:
		if (!C.Count) H.Gain(2);
		for (const auto& Shrine:Sites) if (Shrine.Shrine() && !Shrine.Taken) Territory.Reveal(Shrine.At,1350);
		break;
	case D::Anvil:
		if (C.Slot<0) Wealth+=60;
		else H.Army[C.Slot]=NextTier(H.Army[C.Slot],true);
		break;
	case D::Sleep: H.SecondLife=true; break;
	case D::Orchard:
		if (!C.Count) Wealth+=Income();
		for (int I=0;I<Cities.Num();++I) if (Cities[I].Friendly) AdvanceWorks(I,2);
		break;
	default: return false;
	}
	return true;
}
}
