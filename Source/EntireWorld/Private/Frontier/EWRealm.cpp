#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
FRealm::FRealm(TConstArrayView<FCity> Towns,TConstArrayView<FSite> Camps,ERealmStart Start,int32 Seed)
	: FRealm(Atlas::Generate(Towns,Camps,Seed),Start,Seed)
{
}

FRealm::FRealm(Atlas::FPlan Plan,ERealmStart Start,int32 Seed)
	: Provinces(MoveTemp(Plan))
{
	check(Provinces.Places.Num()==Provinces.Size() && Provinces.Landmarks.Num()>=Landmarks);
	const bool Developed=Start==ERealmStart::Developed;
	for (int I=0;I<Provinces.Size();++I)
	{
		auto& City=Cities.AddDefaulted_GetRef();
		City.Family=Provinces.OriginAt(I);
		const auto& Type=Atlas::Origin(City.Family);
		const bool Home=I==0;
		City.Name=Type.Name;
		City.Role=Type.Role;
		City.At=Provinces.Places[I];
		const int Tier=Developed && Home ? 4 : Type.Tier;
		const int Soldiers=Developed && Home ? 46 : Developed && I==2 ? 32 : Type.Soldiers;
		const int Groups=Developed ? 1 : Type.Groups;
		City.Population=Tier;
		City.Friendly=Home || (Developed && I==2);
		City.School=Developed && Home ? 1 : Type.School;
		City.Fort=0;
		City.Health=City.MaxHealth();
		auto& Work=Works[I];
		Work.Inherited=Work.Built=(1<<(Tier*2-1))-1;
		Work.EverHeld=City.Friendly;
		for (int J=0;J<Groups;++J)
			Work.Garrison.Put(J,NativeStack(I,Tier,Soldiers/Groups+int(J<Soldiers%Groups)));
	}
	HeroSeed=Seed;
	Leaders.SetNum(2);
	HeroCount=Developed ? 2 : 1;
	Round=Developed ? 4 : 1;
	Leaders[0]={FHeroProfile::Get(EHeroId::Leon).Name,FRealmGlobe::Canonical(Cities[0].At+FVector2D(FMatch::HeroOffset,0)),{},{},8};
	Leaders[1]={FHeroProfile::Get(EHeroId::Serin).Name,FRealmGlobe::Canonical(Cities[2].At+FVector2D(-FMatch::HeroOffset,0)),{},{},6};
	if (!Developed) Leaders[0].Level=Leaders[1].Level=1;
	Leaders[1].Id=EHeroId::Serin;
	RefreshTaverns();
	Sites.SetNum(Landmarks);
	Sites[0]={TEXT("제재소"),TEXT("건설 비용 20% 감소"),Provinces.Landmarks[1]};
	Sites[1]={TEXT("채석장"),TEXT("2턴 공사 −6골드  ·  3턴 공사 −1턴"),Provinces.Landmarks[2]};
	Sites[2]={Atlas::Origin(0).Sanctuary,RelicName(0)+TEXT("  ·  유물 +1"),Provinces.Landmarks[0]};
	Sites[3]={TEXT("늑대 소굴"),TEXT("중립 몬스터"),Provinces.Landmarks[3]};
	BuildRoads(Seed);
	FRandomStream Opening(Seed^0x542bad);
	const auto Outpost=FindSite(Opening,0,true);
	BuildEstates(Seed,Outpost);
	BuildCamps(Seed,Outpost);
	BuildDiscoveries(Seed);
	BuildShrines(Seed);
	BuildBelfry(Seed);
	PlaceDen(Seed);
	if (Provinces.Size()==WorldCityCount)
	{
		BuildJourneys(Seed);
		BuildWonders(Seed);
		Terrain.SetPassages(Cities,Sites,Provinces);
		BuildLanterns(Seed);
		Terrain.Decorate(Seed,Cities,Sites);
	}
	Defense.Name=Cities[0].Name+TEXT(" 방어전");
	PlanRaid(1+(Seed&1));
	RevealField();
	if (Provinces.Size()==WorldCityCount) HintWonder(EProvince::March);
}

int FRealm::Owned() const
{
	int N=0;
	for (const auto& C : Cities) N+=C.Friendly;
	return N;
}

int FDefense::Sent() const
{
	int N=0;
	for (int Count : Battle.Levy) N+=Count;
	return N;
}

int FDefense::Survivors(bool Friendly) const
{
	int N=0;
	for (const auto& U : Battle.Units) if (U.Friendly()==Friendly) N+=U.Count();
	return N;
}

TOptional<FRealm::FDispatch> FRealm::PlanReinforcement(int From,int Target,int Count,int FromSlot,int ToSlot) const
{
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || Expedition || EncounterHero>=0 || From==Target ||
		!Cities.IsValidIndex(From) || !Cities[From].Friendly || !Cities.IsValidIndex(Target) || !Cities[Target].Friendly ||
		Contested(Target) || Count<=0 || Count>Guard(From)) return {};
	const auto& Army=Works[From].Garrison;
	FDispatch Plan;
	if (FromSlot==INDEX_NONE)
	{
		if (ToSlot!=INDEX_NONE) return {};
		Plan.Outbound=Army.Pick(Count);
	}
	else
	{
		if (!FRealmArmy::Valid(FromSlot) || Count>Army[FromSlot].Count) return {};
		Plan.Outbound[FromSlot]=Army[FromSlot].WithCount(Count);
	}
	Plan.AfterArrival=Works[Target].Garrison;
	if (!Plan.AfterArrival.Receive(Plan.Outbound,ToSlot)) return {};
	return Plan;
}

bool FRealm::Reinforce(int From,int Target,int Count,int FromSlot,int ToSlot)
{
	const auto Plan=PlanReinforcement(From,Target,Count,FromSlot,ToSlot);
	if (!Plan) return false;
	FRealmRoute Route;
	if (!Roads.ContainsByPredicate([&](const auto& R){ return R.Connects(From,Target); }))
	{
		Route=Terrain.Trace(Cities[From].At,Cities[Target].At);
		if (!Route.Reachable) return false;
	}
	SupplyRoute=MoveTemp(Route);
	Started=true;
	Source=From;
	Destination=Target;
	Marching=Plan->Outbound;
	ArrivalSlot=ToSlot;
	Works[Source].Garrison.Subtract(Marching);
	Expedition=Count;
	March=12;
	return true;
}

void FRealm::CompleteMarch()
{
	// The destination roster is reserved while travelling. The day cannot end in transit.
	verify(Works[Destination].Garrison.Receive(Marching,ArrivalSlot));
	Notify(Cities[Destination].Name+FString::Printf(TEXT(" 증원군 %d 합류"),Expedition));
	Marching={};
	ArrivalSlot=INDEX_NONE;
	Expedition=0;
	March=0;
}

void FCommander::Move(FVector2D Destination,float Seconds,FRealmRoute Path)
{
	Route=MoveTemp(Path);
	if (Route.Sections.IsEmpty()) Route.Start=At;
	Onward={};
	OnwardCity=OnwardSite=INDEX_NONE;
	Spent=0;
	From=At;
	To=Destination;
	Duration=Remaining=Seconds;
}

bool FRealm::AtCity(int City,FVector2D Point) const
{
	return Cities.IsValidIndex(City) && FRealmGlobe::Distance(Cities[City].At,Point)<=CityReach+.01;
}

FVector2D FRealm::Approach(int City,FVector2D From) const
{
	if (AtCity(City,From)) return From;
	const auto Center=Cities[City].At;
	return FRealmGlobe::Along(Center,From,CityReach/FRealmGlobe::Distance(Center,From));
}

void FRealm::RevealField()
{
	for (const auto& C : Cities) if (C.Friendly) Territory.Reveal(C.At,3300);
	for (int I=0;I<HeroCount;++I) Territory.Reveal(Leaders[I].At,Leaders[I].Sight());
}

FRealmRoute FRealm::RouteTo(int Hero,FVector2D Point,int City) const
{
	const auto& H=Leaders[Hero];
	if (!H.Onward.Sections.IsEmpty() && H.OnwardVersion==Terrain.Revision() &&
		H.Onward.Start.Equals(H.At,.001) && H.OnwardCity==City &&
		(City>=0 || H.Onward.End().Equals(Point,.001))) return H.Onward;
	return Terrain.Trace(H.At,Point,DBL_MAX,H.Gift(EWonder::Lantern));
}

bool FRealm::Travel(int Hero,FVector2D Point,int City)
{
	if (Title || Phase!=ERoundStage::Manage || Transition.Active() || !HasHero(Hero) || EncounterHero==Hero || Point.ContainsNaN()) return false;
	auto& H=Leaders[Hero];
	Point=FRealmGlobe::Canonical(Point);
	const double Distance=FRealmGlobe::Distance(H.At,Point);
	if (Distance>.0001 && !H.Movement) { Notify(TEXT("이동력 소진")); return false; }
	const auto Full=RouteTo(Hero,Point,City);
	if (!Full.Reachable)
	{
		Notify(TEXT("통행 불가   ·   길이나 다리를 선택하세요"));
		return false;
	}
	auto Route=Full.Slice(0.,H.Reach());
	const double Effort=Route.Cost();
	Point=Route.End();
	H.Site=H.Assault=H.Visiting=-1;
	H.Delivering=false;
	const float Duration=Effort/(FCommander::StepDistance*FCommander::MovePerSecond);
	H.Move(Point,Effort<=.0001 ? 0.f : FMath::Max(.15f,Duration),MoveTemp(Route));
	if (Effort<Full.Cost())
	{
		H.Onward=Full.Slice(Effort);
		H.OnwardCity=City;
		H.OnwardVersion=Terrain.Revision();
	}
	Started=true;
	return true;
}

void FRealm::Rest(int Hero)
{
	auto& H=Leaders[Hero];
	const int City=H.Visiting;
	H.Visiting=INDEX_NONE;
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly || !AtCity(City,H.At)) return;
	const int Riding=(Works[City].Has(EDistrict::Stables) ? 3 : 0)+(UsesCraft(City,EGuild::Relay) ? 2 : 0);
	if (Riding<=H.Riding && H.Reach()>=H.MaxMovement()*FCommander::StepDistance) return;
	const uint32 Bit=1u<<City;
	if (H.Rested & Bit) return;
	H.Rested|=Bit;
	if (H.Equipped(EDiscovery::Orchard)) AdvanceWorks(City,1);
	H.Riding=FMath::Max(H.Riding,Riding);
	H.RefreshMovement();
	Notify(H.Name+TEXT("   ·   이동력 회복"));
}

bool FRealm::Visit(int Hero,int City)
{
	if (!HasHero(Hero) || !Cities.IsValidIndex(City) || !Cities[City].Friendly ||
		!Travel(Hero,Approach(City,Leaders[Hero].At),City)) return false;
	auto& H=Leaders[Hero];
	if (AtCity(City,H.Goal()))
	{
		H.Visiting=City;
		if (!H.Remaining) Rest(Hero);
	}
	return true;
}

bool FRealm::Available(int Site) const
{
	if (!Sites.IsValidIndex(Site) || EncounterHero>=0 || Sites[Site].Taken || Sites[Site].Reopens>Round ||
		(Sites[Site].Estate() && !Sites[Site].Guards)) return false;
	for (int I=0;I<HeroCount;++I) if (Leaders[I].Site==Site) return false;
	return true;
}

FVector2D FRealm::Contact(FVector2D Site,FVector2D From)
{
	const double Distance=FRealmGlobe::Distance(Site,From);
	return Distance>490 ? FRealmGlobe::Along(Site,From,490./Distance) : From;
}

FVector2D FRealm::ExplorePoint(int Site,FVector2D From) const
{
	const auto& S=Sites[Site];
	const auto Stop=S.Estate() || S.Camp() || S.OffersChoice() || S.ExpeditionSite() || ((S.Shrine() || S.Belfry()) && S.Guards) ? Contact(S.At,From) : S.At;
	if (Terrain.Passable(Stop)) return Stop;
	// An entrance by a rock face or a bank cannot be approached from inside the obstacle.
	for (int I=1;I<6;++I)
	{
		const auto P=FRealmGlobe::Along(Stop,S.At,I/6.);
		if (Terrain.Passable(P)) return P;
	}
	return S.At;
}

FVector2D FRealm::VisitPoint(int Hero,int Site) const
{
	const auto& H=Leaders[Hero];
	// The approach is chosen once. Repeated orders from one side of an
	// obstacle must not steer back to a different contact on the next day.
	if (H.OnwardSite==Site && !H.Onward.Sections.IsEmpty() && H.OnwardVersion==Terrain.Revision() &&
		H.Onward.Start.Equals(H.At,.001)) return H.Onward.End();
	return ExplorePoint(Site,H.At);
}

bool FRealm::Explore(int Hero,int Site)
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || !Available(Site)) return false;
	auto& H=Leaders[Hero];
	if (H.Site>=0 || H.Delivering || EncounterHero==Hero) return false;
	const auto Target=VisitPoint(Hero,Site);
	if (!Travel(Hero,Target)) return false;
	if (FRealmGlobe::Distance(H.Goal(),Target)<.01)
	{
		H.Site=Site;
		if (!H.Remaining) H.Move(H.At,.01f);
	}
	else H.OnwardSite=Site;
	return true;
}

bool FRealm::Assign(int Hero,int Front)
{
	if (Title || Phase!=ERoundStage::Manage || Transition.Active() || !HasHero(Hero) || Front!=0) return false;
	Defender=Hero;
	return true;
}

void FRealm::UpdateHero(int Hero,float Seconds)
{
	auto& H=Leaders[Hero];
	if (H.Remaining<=0) return;
	H.Remaining=FMath::Max(0.f,H.Remaining-Seconds);
	const double Spent=H.Route.Cost()*(H.Remaining>.0001f ? 1.-H.Remaining/double(H.Duration) : 1.);
	H.At=H.Remaining>.0001f ? H.Route.AtCost(Spent) : H.To;
	const double Effort=Spent-H.Spent;
	H.Spent=Spent;
	const int Cost=H.MoveCost(Effort);
	H.Movement-=Cost;
	H.StepProgress=H.Movement ? FMath::Max(0.,H.StepProgress+Effort-Cost*FCommander::StepDistance) : 0.;
	Territory.Reveal(H.At,H.Sight());
	if (H.Remaining>.0001f) return;
	H.Remaining=0;
	const int DestinationCity=H.Visiting;
	Rest(Hero);
	if (H.Site>=0)
	{
		const int Visited=H.Site;
		H.Site=-1;
		auto& S=Sites[Visited];
		if (Visited==Den || S.Guards || S.OffersChoice() || S.ExpeditionSite())
		{
			EncounterSite=Visited;
			EncounterHero=Hero;
			return;
		}
		if (S.Shrine()) TakeRelic(Hero,Visited);
		else
		{
			S.Taken=true;
			Award(Hero,Visited,10+Visited,1,S.Name+TEXT("   ·   ")+S.Benefit);
		}
	}
	if (H.Delivering && Cities.IsValidIndex(DestinationCity))
		Notify(H.Name+TEXT("   ")+Cities[DestinationCity].Name+TEXT(" 도착"));
	H.Delivering=false;

}

void FRealm::Notify(FString Text)
{
	Notice=MoveTemp(Text);
	NoticeTime=3;
}

bool FRealm::CanEndTurn() const
{
	if (Phase!=ERoundStage::Manage || Transition.Active() || Title || EncounterHero>=0 || Expedition || !HasHero(Defender)) return false;
	for (int I=0;I<HeroCount;++I) if (Leaders[I].Remaining>0) return false;
	return true;
}

void FRealm::EndDay()
{
	if (!CanEndTurn()) return;
	Started=true;
	if (!WaveTonight())
	{
		Transition.Sunrise=true;
		return;
	}
	Defense.Leader=Defender;
	Transition={Defense.Gate};
}

void FRealm::DeployDefense()
{
	FinalWave=Owned()==Cities.Num();
	NoticeTime=0;
	auto& B=Defense.Battle;
	auto Wave=PreviewInvasion();
	B.Stage=Phase=Wave.Stage;
	B.EnemyTotal=Wave.EnemyTotal;
	B.Breakers=Wave.Breakers;
	DeployParty(Defense);
	B.Units.Append(MoveTemp(Wave.Units));
	ApplyCommander(Defense);
}

bool FRealm::CanPlace(int Slot,FVector2D At) const
{
	if (Phase!=ERoundStage::Draft || Transition.Active() || At.ContainsNaN() || !DeploymentArea().IsInsideOrOn(At)) return false;
	for (int Side:{-1,1})
		if ((At-FBattlefront::Boulder(Side)).SizeSquared()<FMath::Square(FBattlefront::RockClearance)) return false;
	bool Found=false;
	for (const auto& U:Engagement().Battle.Units)
	{
		if (!U.Friendly()) continue;
		if (U.Slot==Slot) Found=true;
		else if ((At-U.At()).SizeSquared()<FMath::Square(FBattlefront::FriendlySpacing)) return false;
	}
	return Found;
}

bool FRealm::PlaceUnit(int Slot,FVector2D At)
{
	if (!CanPlace(Slot,At)) return false;
	auto& B=Engagement().Battle;
	for (auto& U:B.Units)
		if (U.Friendly() && U.Slot==Slot)
		{
			U.X=At.X;
			U.Y=At.Y;
			return true;
		}
	return false;
}

bool FRealm::OrderOpening(int SourceSlot,int TargetSlot)
{
	return Phase==ERoundStage::Draft && !Transition.Active() && Engagement().Battle.ToggleOpening(SourceSlot,TargetSlot);
}

bool FRealm::ConfirmDeployment()
{
	if (Phase!=ERoundStage::Draft || Transition.Active()) return false;
	auto& B=Engagement().Battle;
	B.Monsters.Boons=UnionMask();
	const int Leader=Engagement().Leader;
	if (HasHero(Leader))
	{
		auto& H=Leaders[Leader];
		B.Monsters.Magnet=H.Equipped(EDiscovery::Anvil);
		B.Monsters.Whistle=H.Equipped(EDiscovery::Hunt);
		B.Monsters.SecondLife=H.SecondLife;
		H.SecondLife=false;
	}
	B.PrepareRanks();
	if (HasHero(Leader)) ApplyOpening(Leaders[Leader],Engagement());
	if (HasHero(Leader)) Review.Capture(Engagement(),Leaders[Leader]);
	else Review={};
	B.Stage=Phase=ERoundStage::Fight;
	return true;
}

void FRealm::ApplyCommander(FDefense& Encounter)
{
	if (Encounter.Leader<0) return;
	const auto& Leader=Leaders[Encounter.Leader];
	int KnownFamilies=0;
	int Bookmark=INDEX_NONE;
	if (Leader.Equipped(EDiscovery::Shelf))
		for (int I=0;I<FRealmArmy::Size;++I)
			if (Leader.Army[I].Count && Leader.Army[I].Company==ECompany::Regular) { Bookmark=I; break; }
	for (int I=0;I<Cities.Num();++I)
		if (Leader.Spells & (1<<I)) KnownFamilies|=1<<Cities[I].Family;
	for (auto& U:Encounter.Battle.Units)
	{
		if (!U.Friendly()) continue;
		U.Stats.Attack+=Leader.Level/3+int(Leader.Wears(EHeroGear::Fang));
		if (Leader.Gift(EWonder::Nest) && U.Stats.Range<=150) U.Stats.Attack+=2;
		U.Stats.Empowered=U.Stats.Skill!=ECitySkill::None && Cities.IsValidIndex(U.Origin) && (U.Slot==Bookmark || (Leader.Spells & (1<<U.Origin)));
		if (KnownFamilies & (1<<1)) U.Stats.Attack+=2;
		if (KnownFamilies & (1<<2)) U.Stats.ScaleInterval(90);
		if (KnownFamilies & (1<<0))
		{
			U.Stats.Health+=FMath::Max(1,U.Stats.Health/10);
			U.HP=U.Initial*U.Stats.Health;
		}
	}
	ApplyHeroTraits(Encounter);
}

bool FRealm::Retreat()
{
	if (!DayBattle || Phase!=ERoundStage::Fight || Transition.Active() || DayBattle->RetreatLeft>0 ||
		DayBattle->Battle.Stage!=ERoundStage::Fight) return false;
	DayBattle->RetreatLeft=HasHero(DayBattle->Leader) ? Leaders[DayBattle->Leader].RetreatSeconds() : 3.f;
	return true;
}

void FRealm::MarkLost(int City)
{
	auto& W=Works[City];
	W.BuildLeft=0;
	W.Building=-1;
	W.Flash=0;
	W.Unseen=0;
	W.NewOutskirts=false;
	Pacts.RemoveAll([City](const auto& Pact){ return Pact.Other(City)!=INDEX_NONE; });
	Cities[City].Friendly=false;
}

void FRealm::Settle()
{
	auto& L=Defense;
	auto& H=Leaders[L.Leader];
	ReturnCompany(L);
	L.CityLost=!L.Won;
	if (L.CityLost) MarkLost(L.Gate);
	if (!Owned()) Ending=ERealmEnding::Defeat;
	else if (L.CityLost) Occupy(L);
	else if (FinalWave && L.Won && Owned()==Cities.Num()) Ending=ERealmEnding::Victory;
	Remember(L.CityLost ? ERealmWitness::Loss : ERealmWitness::Defense,L.Gate,1,L.Leader);
	Remember(ERealmWitness::Draft,L.Gate,L.Conscripted,L.Leader);
	if (HasHero(L.Leader) && L.Won)
	{
		H.Gain(1);
		if (Ending==ERealmEnding::None) H.Growth.Add(EHeroSource::Defense,H.Level);
	}
	Phase=ERoundStage::Report;
}

void FRealm::NextWave()
{
	if (Review.Current()) return;
	if (Phase!=ERoundStage::Report || DayBattle || Ending!=ERealmEnding::None || !Owned() || Transition.Active()) return;
	Transition={Defense.Gate,true,!Defense.Won};
}

void FRealm::ResumeManagement()
{
	const int Old=Defense.Gate;
	const int Fallen=Defense.CityLost ? Old : INDEX_NONE;
	Defense=FDefense{};
	for (int I=1;I<=Cities.Num();++I)
	{
		const int Id=(Old+I)%Cities.Num();
		if (Cities[Id].Friendly) { Defense.Gate=Id; break; }
	}
	Defense.Name=Cities[Defense.Gate].Name+TEXT(" 방어전");
	Phase=ERoundStage::Manage;
	Dawn(Fallen);
}

void FRealm::Dawn(int Fallen)
{
	if (Round==RaidNight) ResolveOutskirts();
	if (LanternGoal!=INDEX_NONE)
	{
		LanternHero=LanternGoal=INDEX_NONE;
		Notify(TEXT("등불이 꺼졌습니다   ·   두 잎문 중 어디서든 다시 출발할 수 있습니다"));
	}
	if (TurnsToWave()==4) SendRaid();
	++Round;
	if ((Round-1)%DaysPerWeek==0)
	{
		RefreshTaverns();
		ResupplyRaid();
		PlanRaid(Fallen!=INDEX_NONE ? Fallen : RaidCity+1);
		if (Fallen!=INDEX_NONE && !RaidCount()) PlanRaid(Fallen+1);
		for (auto& S:Sites)
		{
			if (S.Camp() && S.Taken) S.Recruits=CompanyLimit;
			if (S.City>=0 && IsBeast(S.Habitat())) S.Recruits=HabitatLimit;
		}
	}
	for (int I=0;I<HeroCount;++I)
	{
		Leaders[I].Riding=0;
		Leaders[I].RefreshMovement();
		Leaders[I].Rested=0;
	}
	const auto IncomeToday=NextIncome();
	Collect(IncomeToday.Funds);
	for (int I=0;I<Cities.Num();++I) if (Cities[I].Friendly) AdvanceCity(I,IncomeToday.Growth[I]);
	if (Round==RaidNight+1 && LastOutskirts.Result!=EOutskirtsResult::None)
	{
		if (LastOutskirts.Result==EOutskirtsResult::Grain) Works[0].Residents-=LastOutskirts.Lost;
		if (LastOutskirts.Result==EOutskirtsResult::Cargo) Wealth-=LastOutskirts.Lost;
		Notify(Cities[LastOutskirts.City].Name+TEXT(" 정찰대   ·   ")+LastOutskirts.Outcome());
	}
}

void FRealm::Tick(float Seconds)
{
	if (Title || Seconds<=0 || EncounterHero>=0) return;
	if (Phase==ERoundStage::Report && Review.Current()) { Review.Advance(Seconds); return; }
	if (Phase==ERoundStage::Report && Transition.Active()) Review={};
	if (Transition.Active())
	{
		const float Before=Transition.Elapsed;
		Transition.Elapsed+=Seconds;
		if (Before<FRealmTransition::Cover && Transition.Elapsed>=FRealmTransition::Cover)
		{
			if (Transition.Sunrise) Dawn();
			else if (Transition.Offensive())
			{
				if (Transition.Returning)
				{
					if (Transition.Site>=0 && Sites[Transition.Site].Belfry() && !DayBattle->Won)
					{
						auto& Tower=Sites[Transition.Site];
						Tower.BellFloor=1;
						Tower.Guardians=BellGuard(1);
						Tower.Guards=Tower.Guardians.Total();
					}
					DayBattle.Reset();
					Phase=ERoundStage::Manage;
				}
				else if (Transition.Site>=0) DeployEncounter(Transition.Attacker,Transition.Site);
				else DeploySiege(Transition.Attacker,Transition.City);
			}
			else if (Transition.Returning) ResumeManagement();
			else DeployDefense();
		}
		// Combat and movement resume only after the reveal.
		if (Transition.Elapsed>=Transition.Duration()) Transition={};
		return;
	}
	if (!Started || Phase==ERoundStage::Draft || Phase==ERoundStage::Report) return;
	NoticeTime-=Seconds;
	RewardTime=FMath::Max(0.f,RewardTime-Seconds);
	if (Phase==ERoundStage::Fight)
	{
		auto& L=Engagement();
		// Let the final impact play out without another simulation step.
		if (L.LastStrike>0)
		{
			for (auto& Hit:L.Battle.Strikes) Hit.Age+=Seconds;
			L.Battle.Strikes.RemoveAll([](const auto& Hit){return Hit.Age>.55f;});
			for (auto& Unit:L.Battle.Units)
			{
				Unit.Swing=FMath::Max(0.f,Unit.Swing-Seconds);
				Unit.Flash=FMath::Max(0.f,Unit.Flash-Seconds);
			}
			L.LastStrike=FMath::Max(0.f,L.LastStrike-Seconds);
			if (!L.LastStrike) ResolveDayBattle();
			return;
		}
		L.PowerFlash=FMath::Max(0.f,L.PowerFlash-Seconds);
		const bool Leaving=L.RetreatLeft>0;
		const float Elapsed=Leaving ? FMath::Min(L.RetreatLeft,Seconds) : Seconds;
		const auto Result=L.Advance(Elapsed);
		if (Leaving) L.RetreatLeft-=Elapsed;
		if (Result==EPhase::Playing)
		{
			if (!Leaving || L.RetreatLeft>0) return;
			L.Retreated=true;
		}
		L.Won=Result==EPhase::Won;
		L.Battle.Stage=ERoundStage::Report;
		if (L.Site>=0) L.LastStrike=.55f;
		else if (DayBattle) ResolveDayBattle();
		else Settle();
		return;
	}
	for (auto& W:Works) W.Flash=FMath::Max(0.f,W.Flash-Seconds);
	for (const auto& H:Leaders)
		if (H.Assault>=0) Seconds=FMath::Min(Seconds,H.Remaining);
	for (int I=0;I<HeroCount;++I)
	{
		UpdateHero(I,Seconds);
		if (EncounterHero>=0) return;
	}
	if (Expedition && (March-=Seconds)<=0) CompleteMarch();
	for (int I=0;I<HeroCount;++I)
	{
		if (Leaders[I].Assault<0 || Leaders[I].Remaining>0) continue;
		BeginSiege(I);
		if (Transition.Active()) return;
	}
}
}
