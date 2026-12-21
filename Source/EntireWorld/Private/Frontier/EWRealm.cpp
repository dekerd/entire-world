#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
FRealm::FRealm(TConstArrayView<FCity> Towns,TConstArrayView<FSite> Camps,ERealmStart Start)
{
	check(Towns.Num()>=3 && Camps.Num()>=4);
	auto Add=[this,Towns](FString Name,int Tier,int Guard,float PeriodSeconds,bool Friendly)
	{
		FCity City;
		City.Name=Name;
		City.Family=Cities.Num();
		City.At=Towns[City.Family].At;
		City.Population=Tier;
		auto& Work=Works[City.Family];
		Work.Built=(1<<(Tier*2-1))-1;
		Work.Add(Tier,Guard);
		City.School=Tier<3 ? -1 : City.Family==0 ? 1 : 0;
		City.Guard=Guard;
		City.BasePeriod=PeriodSeconds;
		City.Friendly=Friendly;
		City.Fort=0;
		City.Health=City.MaxHealth();
		Cities.Add(City);
	};
	Add(TEXT("브랜포드"),Start==ERealmStart::Developed ? 4 : 1,46,5,true);
	Add(TEXT("달샘"),2,14,7,false);
	const bool Developed=Start==ERealmStart::Developed;
	Add(TEXT("돌마루"),3,Developed ? 32 : 18,6,Developed);
	HeroCount=Developed ? 2 : 1;
	Round=Developed ? 4 : 1;
	Leaders[0]={TEXT("레온"),FGlobe::Canonical(Cities[0].At+FVector2D(FMatch::HeroOffset,0)),{},{},8};
	Leaders[1]={TEXT("세린"),FGlobe::Canonical(Cities[2].At+FVector2D(-FMatch::HeroOffset,0)),{},{},6};
	if (!Developed) Leaders[0].Level=Leaders[1].Level=1;
	Leaders[1].Power=FCommander::EPower::Haste;
	Sites[0]={TEXT("제재소"),TEXT("건설 비용 20% 감소"),Camps[1].At};
	Sites[1]={TEXT("채석장"),TEXT("건설 시간 20% 감소"),Camps[2].At};
	Sites[2]={TEXT("별빛 성소"),TEXT("태양의 성배  ·  유물 +1"),Camps[0].At};
	Sites[3]={TEXT("늑대 소굴"),TEXT("중립 몬스터"),Camps[3].At};
	Defense.Name=Cities[0].Name+TEXT(" 방어전");
	Defense.Threat=FBattlefront::Threat(Round);
	Allocate(0,0,Developed ? 19 : 12);
	Allocate(2,0,6);
	RevealField();
}

int FRealm::Owned() const
{
	int N=0;
	for (const auto& C : Cities) N+=C.Friendly;
	return N;
}

int FRealm::Reserve(int City) const
{
	return Cities[City].Guard-Defense.Battle.Levy[City];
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

bool FRealm::Allocate(int City,int Front,int Amount)
{
	if (Phase!=ERoundStage::Manage || !Cities.IsValidIndex(City) || !Cities[City].Friendly || Front!=0) return false;
	auto& B=Defense.Battle;
	if (Amount<0 || Amount>Reserve(City)+B.Levy[City]) return false;
	B.Levy[City]=Amount;
	B.Ranks[City]=Amount ? 1 : 0;
	return true;
}

bool FRealm::Attack(int From,int Target,int Count)
{
	if (Phase!=ERoundStage::Manage || Expedition || Contested(Target) || !Cities.IsValidIndex(Target) || Cities[Target].Friendly || !Territory.Known(Cities[Target].At) ||
		Count<=0 || Remaining<12) return false;
	if (!Cities.IsValidIndex(From) || !Cities[From].Friendly || Count>Reserve(From)) return false;
	Source=From;
	Destination=Target;
	MoveTroops(Source,Count,Marching);
	Expedition=Count;
	March=12;
	return true;
}

void FRealm::CompleteMarch()
{
	auto& C=Cities[Destination];
	if (Expedition>C.Guard)
	{
		const int Left=Expedition-C.Guard;
		ChangeGuard(Destination,-C.Guard);
		ChangeGuard(Destination,Left);
		Liberate(Destination);
		Notify(C.Name+TEXT(" 해방"));
	}
	else
	{
		ChangeGuard(Destination,-Expedition);
		Notify(C.Name+TEXT(" 원정 실패"));
	}
	Marching={};
	Expedition=0;
	March=0;
}

void FCommander::Move(FVector2D Destination,float Seconds)
{
	From=At;
	To=Destination;
	Duration=Remaining=Seconds;
}

static int TravelTime(FVector2D A,FVector2D B)
{
	return FMath::Max(1,FMath::CeilToInt(FGlobe::Distance(A,B)/480.));
}

bool FRealm::AtCity(int City,FVector2D Point) const
{
	return Cities.IsValidIndex(City) && FGlobe::Distance(Cities[City].At,Point)<=CityReach+.01;
}

FVector2D FRealm::Approach(int City,FVector2D From) const
{
	if (AtCity(City,From)) return From;
	const auto Center=Cities[City].At;
	return FGlobe::Along(Center,From,CityReach/FGlobe::Distance(Center,From));
}

int FRealm::ApproachSeconds(int City,FVector2D From) const
{
	return AtCity(City,From) ? 0 : TravelTime(From,Approach(City,From));
}

void FRealm::RevealField()
{
	for (const auto& C : Cities) if (C.Friendly) Territory.Reveal(C.At,3300);
	for (int I=0;I<HeroCount;++I) Territory.Reveal(Leaders[I].At,2200);
}

int FRealm::ExploreTime(int Hero,int Site) const
{
	return TravelTime(Leaders[Hero].At,Sites[Site].At);
}

bool FRealm::Travel(int Hero,FVector2D Point)
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || EncounterHero==Hero || Point.ContainsNaN()) return false;
	auto& H=Leaders[Hero];
	Point=FGlobe::Canonical(Point);
	H.Site=H.Front=H.Assault=-1;
	H.Delivering=false;
	H.Move(Point,FGlobe::Distance(H.At,Point)<.01 ? 0 : TravelTime(H.At,Point));
	Started=true;
	return true;
}

int FRealm::ETA(int Hero,int Front) const
{
	const auto& H=Leaders[Hero];
	if (H.Site>=0 || H.Delivering) return FMath::CeilToInt(H.Remaining)+ApproachSeconds(Defense.Gate,H.To);
	return H.Front==Front ? FMath::CeilToInt(H.Remaining) : ApproachSeconds(Defense.Gate,H.At);
}

bool FRealm::Available(int Site) const
{
	return Site>=0 && Site<4 && !Sites[Site].Taken && (Site!=Den || EncounterHero<0) && Leaders[0].Site!=Site && Leaders[1].Site!=Site;
}

bool FRealm::Explore(int Hero,int Site)
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || !Available(Site)) return false;
	auto& H=Leaders[Hero];
	if (H.Site>=0 || H.Delivering || EncounterHero==Hero) return false;
	H.Assault=-1;
	H.Site=Site;
	Started=true;
	H.Move(Sites[Site].At,ExploreTime(Hero,Site));
	return true;
}

bool FRealm::Assign(int Hero,int Front)
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || Front!=0) return false;
	auto& H=Leaders[Hero];
	if (Leaders[1-Hero].Front==Front) return false;
	if (H.Delivering || EncounterHero==Hero) return false;
	H.Assault=-1;
	H.Front=H.Front==Front ? -1 : Front;
	if (H.Site<0)
	{
		H.Remaining=0;
		if (H.Front>=0)
		{
			H.Move(Approach(Defense.Gate,H.At),ApproachSeconds(Defense.Gate,H.At));
		}
	}
	return true;
}

bool FRealm::CanOffer(int Hero) const
{
	const auto& H=Leaders[Hero];
	return Cities[0].Friendly && !Works[0].Offered && H.Chalice && !H.Remaining && H.Site<0 && !H.Delivering && AtCity(0,H.At);
}

bool FRealm::Offer(int Hero)
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero)) return false;
	auto& H=Leaders[Hero];
	if (!Cities[0].Friendly || Works[0].Offered || !H.Chalice || H.Site>=0 || H.Delivering) return false;
	if (CanOffer(Hero))
	{
		H.Chalice=false;
		Works[0].Offered=true;
		Notify(TEXT("태양의 성배 봉헌"));
	}
	else
	{
		H.Front=H.Assault=-1;
		H.Delivering=!AtCity(0,H.At);
		H.Move(Approach(0,H.At),ApproachSeconds(0,H.At));
	}
	return true;
}

void FRealm::UpdateHero(int Hero,float Seconds)
{
	auto& H=Leaders[Hero];
	if (H.Remaining<=0) return;
	const float Extra=FMath::Max(0.f,Seconds-H.Remaining);
	H.Remaining=FMath::Max(0.f,H.Remaining-Seconds);
	H.At=FGlobe::Along(H.From,H.To,1.-H.Remaining/H.Duration);
	Territory.Reveal(H.At,2200);
	if (H.Remaining>.0001f) return;
	H.Remaining=0;
	H.At=H.To;
	if (H.Site>=0)
	{
		const int Visited=H.Site;
		H.Site=-1;
		auto& S=Sites[Visited];
		if (Visited==Den)
		{
			H.Front=-1;
			EncounterHero=Hero;
			return;
		}
		S.Taken=true;
		if (Visited==2) { H.Chalice=true; ++Tokens[3]; }
		Award(Hero,Visited==2 ? 0 : 10+Visited,1,S.Name+TEXT("   ·   ")+S.Benefit);
	}
	if (H.Delivering) Notify(H.Name+TEXT("  ·  브랜포드 도착, 성배 봉헌 가능"));
	H.Delivering=false;
	if (H.Front>=0)
	{
		if (!AtCity(Defense.Gate,H.At))
		{
			H.Move(Approach(Defense.Gate,H.At),ApproachSeconds(Defense.Gate,H.At));
			if (Extra>0) UpdateHero(Hero,Extra);
		}
	}
}

void FRealm::Notify(FString Text)
{
	Notice=MoveTemp(Text);
	NoticeTime=3;
}

void FRealm::StartBattle()
{
	if (Phase!=ERoundStage::Manage || Transition.Active() || Title) return;
	Transition={Defense.Gate};
}

void FRealm::DeployDefense()
{
	EncounterHero=-1;
	FinalWave=Owned()==Cities.Num();
	// A voluntary early start recalls troops that have not reached the siege.
	MoveTroops(Source,-Expedition,Marching);
	Expedition=0;
	Phase=ERoundStage::Fight;
	NoticeTime=0;
	{
		constexpr int I=0;
		auto& L=Defense;
		auto& B=L.Battle;
		for (int H=0;H<HeroCount;++H)
			if (Leaders[H].Front==I && !ETA(H,I)) L.Leader=H;

		B.EnemyTotal=L.Threat;
		B.Breakers=4;
		// Reserve one slot per distinct trained tier. A ninth stack remains at home.
		int Slots=0;
		for (int City=0; City<Cities.Num(); ++City)
		{
			int Left=B.Levy[City];
			B.Ranks[City]=0;
			for (int Tier=FCity::Tiers-1;Tier>=0 && Left && Slots<FBattlefront::Slots;--Tier)
			{
				const int N=FMath::Min(Left,Works[City].Garrison[Tier]);
				if (!N) continue;
				Left-=N;
				++B.Ranks[City];
				++Slots;
			}
			B.Levy[City]-=Left;
		}
		B.Spawn(Cities);
		int Taken[FCity::Families]{};
		for (auto& U:B.Units)
		{
			if (!U.Friendly()) continue;
			const int Id=U.Origin;
			auto& W=Works[Id];
			U.Tier=W.ReadyTier();
			U.Initial=FMath::Min(B.Levy[Id]-Taken[Id],W.Garrison[U.Tier-1]);
			Taken[Id]+=U.Initial;
			U.Stats=Cities[Id].Profile(U.Tier,U.Tier>=3 ? Cities[Id].School : -1,1);
			U.HP=U.Initial*U.Stats.Health;
			B.SlotSize[U.Slot]=U.Initial;
			B.SlotTier[U.Slot]=U.Tier;
			ChangeGuard(Id,-U.Initial);
		}
		// Each hostile city can replace one stack without increasing wave size.
		for (const auto& EnemyCity:Cities)
		{
			if (EnemyCity.Friendly) continue;
			for (auto& U:B.Units)
			{
				if (U.Friendly() || U.EnemyFamily>=0 || U.Kind!=ERaidKind::Infantry || U.Initial>EnemyCity.Guard) continue;
				ChangeGuard(EnemyCity.Family,-U.Initial);
				U.EnemyFamily=EnemyCity.Family;
				U.Tier=EnemyCity.Population;
				U.Stats=EnemyCity.Recruits();
				U.HP=U.Stats.Health*U.Initial;
				U.X+=120;
				break;
			}
		}
		for (auto& U : B.Units)
		{
			if (!U.Friendly() && U.EnemyFamily<0)
			{
				U.Stats.Health*=3;
				U.Stats.Attack*=3;
				U.HP=U.Stats.Health*U.Initial;
			}
		}
		ApplyCommander(L);
	}
}

void FRealm::ApplyCommander(FDefense& Encounter)
{
	if (Encounter.Leader<0) return;
	const auto& Leader=Leaders[Encounter.Leader];
	for (auto& U:Encounter.Battle.Units)
	{
		if (!U.Friendly()) continue;
		U.Stats.Attack+=Leader.Level/3+(Leader.Fang ? 1 : 0);
		if (Leader.Spells & 2) U.Stats.Attack+=2;
		if (Leader.Spells & 4) U.Stats.Interval*=.9f;
		if (Leader.Spells & 1)
		{
			U.Stats.Health+=FMath::Max(1,U.Stats.Health/10);
			U.HP=U.Initial*U.Stats.Health;
		}
	}
}

bool FRealm::Cast(int Front)
{
	if (Transition.Active() || Phase!=ERoundStage::Fight || Front!=0) return false;
	auto& L=Siege ? Siege.GetValue() : Defense;
	if (L.Battle.Stage!=ERoundStage::Fight || L.Leader<0 || L.SpellUsed) return false;
	L.SpellUsed=true;
	const auto& Caster=Leaders[L.Leader];
	const bool Slow=Caster.Power==FCommander::EPower::Delay;
	for (auto& U : L.Battle.Units)
	{
		if (Slow && !U.Friendly()) U.Cooldown+=3;
		if (!Slow && U.Friendly()) U.Stats.Interval*=.65f;
	}
	Notify(Caster.Name+(Slow ? TEXT("  ·  적 공격 3초 지연") : TEXT("  ·  아군 공격 간격 35% 감소")));
	return true;
}

void FRealm::MarkLost(int City)
{
	auto& W=Works[City];
	W.Queue.Reset();
	W.Trained=W.BuildLeft=0;
	W.Building=-1;
	W.Flash=0;
	Cities[City].Friendly=false;
}

void FRealm::Settle()
{
	auto& L=Defense;
	for (const auto& U:L.Battle.Units)
		if (U.Friendly()) ChangeGuard(U.Origin,U.Count(),U.Tier);
	if (!L.Held)
	{
		auto& C=Cities[L.Gate];
		const int Pressure=L.Survivors(false);
		L.Breached=Pressure>C.Guard;
		if (L.Breached) MarkLost(L.Gate);
		ChangeGuard(L.Gate,FMath::Abs(C.Guard-Pressure)-C.Guard);
	}
	if (!Owned()) Ending=ERealmEnding::Defeat;
	else if (FinalWave && L.Held && Owned()==Cities.Num()) Ending=ERealmEnding::Victory;
	if (L.Leader>=0 && L.Held) Leaders[L.Leader].Gain(1);
	Phase=ERoundStage::Report;
}

void FRealm::NextWave()
{
	if (Phase!=ERoundStage::Report || Siege || Ending!=ERealmEnding::None || !Owned() || Transition.Active()) return;
	Transition={Defense.Gate,true,Defense.Breached};
}

void FRealm::ResumeManagement()
{
	const int Old=Defense.Gate;
	const auto Previous=MoveTemp(Defense.Battle);
	Defense=FDefense{};
	for (int I=1;I<=Cities.Num();++I)
	{
		const int Id=(Old+I)%Cities.Num();
		if (Cities[Id].Friendly) { Defense.Gate=Id; break; }
	}
	Defense.Name=Cities[Defense.Gate].Name+TEXT(" 방어전");
	Defense.Threat=FBattlefront::Threat(++Round);
	Remaining=60;
	Phase=ERoundStage::Manage;
	for (auto& Leader:Leaders) Leader.Front=-1;
	for (int I=0;I<Cities.Num();++I) Allocate(I,0,FMath::Min(Cities[I].Guard,Previous.Levy[I]));
}

void FRealm::Tick(float Seconds)
{
	if (Title || Seconds<=0) return;
	if (Transition.Active())
	{
		const float Before=Transition.Elapsed;
		Transition.Elapsed+=Seconds;
		if (Before<FRealmTransition::Cover && Transition.Elapsed>=FRealmTransition::Cover)
		{
			if (Transition.Offensive())
			{
				if (Transition.Returning)
				{
					Siege.Reset();
					Phase=ERoundStage::Manage;
				}
				else DeploySiege(Transition.Attacker,Transition.City);
			}
			else if (Transition.Returning) ResumeManagement();
			else DeployDefense();
		}
		// Never spend a reveal frame on combat or on the following countdown.
		if (Transition.Elapsed>=Transition.Duration()) Transition={};
		return;
	}
	if (!Started || Phase==ERoundStage::Report) return;
	NoticeTime-=Seconds;
	RewardTime=FMath::Max(0.f,RewardTime-Seconds);
	if (Phase==ERoundStage::Fight)
	{
		auto& L=Siege ? Siege.GetValue() : Defense;
		const auto Result=L.Battle.Step(Seconds);
		if (Result==EPhase::Playing && L.Battle.FightSeconds<60) return;
		L.Held=Result==EPhase::Won;
		L.Battle.Stage=ERoundStage::Report;
		if (Siege) ResolveSiege();
		else Settle();
		return;
	}
	Seconds=FMath::Min(Seconds,Remaining);
	for (const auto& H:Leaders)
		if (H.Assault>=0) Seconds=FMath::Min(Seconds,H.Remaining);
	Remaining-=Seconds;
	for (int I=0;I<Cities.Num();++I)
		if (Cities[I].Friendly) AdvanceCity(I,Seconds);
	const int Paid=FMath::FloorToInt(Taxes);
	Wealth+=Paid;
	Taxes-=Paid;
	for (int I=0;I<HeroCount;++I) UpdateHero(I,Seconds);
	if (Expedition && (March-=Seconds)<=0) CompleteMarch();
	for (int I=0;I<HeroCount;++I)
	{
		if (Leaders[I].Assault<0 || Leaders[I].Remaining>0) continue;
		BeginSiege(I);
		if (Transition.Active()) return;
	}
	if (Remaining<=0) StartBattle();
}
}
