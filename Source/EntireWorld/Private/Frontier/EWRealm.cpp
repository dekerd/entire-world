#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
FRealm::FRealm(TConstArrayView<FCity> Towns,TConstArrayView<FSite> Camps,ERealmStart Start,int32 Seed)
{
	check(Towns.Num()>=3 && Camps.Num()>=4);
	auto Add=[this,Towns](FString Name,int Tier,int Guard,bool Friendly)
	{
		FCity City;
		City.Name=Name;
		City.Family=Cities.Num();
		City.At=Towns[City.Family].At;
		City.Population=Tier;
		auto& Work=Works[City.Family];
		Work.Built=(1<<(Tier*2-1))-1;
		Work.Garrison.Put(0,{City.Family,Tier,Guard});
		City.School=Tier<3 ? -1 : City.Family==0 ? 1 : 0;
		City.Friendly=Friendly;
		City.Fort=0;
		City.Health=City.MaxHealth();
		Cities.Add(City);
	};
	Add(TEXT("브랜포드"),Start==ERealmStart::Developed ? 4 : 1,46,true);
	Add(TEXT("달샘"),2,14,false);
	const bool Developed=Start==ERealmStart::Developed;
	Add(TEXT("돌마루"),3,Developed ? 32 : 18,Developed);
	HeroCount=Developed ? 2 : 1;
	Round=Developed ? 4 : 1;
	Leaders[0]={TEXT("레온"),FGlobe::Canonical(Cities[0].At+FVector2D(FMatch::HeroOffset,0)),{},{},8};
	Leaders[1]={TEXT("세린"),FGlobe::Canonical(Cities[2].At+FVector2D(-FMatch::HeroOffset,0)),{},{},6};
	if (!Developed) Leaders[0].Level=Leaders[1].Level=1;
	Leaders[1].Power=FCommander::EPower::Haste;
	Sites[0]={TEXT("제재소"),TEXT("건설 비용 20% 감소"),Camps[1].At};
	Sites[1]={TEXT("채석장"),TEXT("건설 기간 1턴 단축"),Camps[2].At};
	Sites[2]={TEXT("별빛 성소"),TEXT("태양의 성배  ·  유물 +1"),Camps[0].At};
	Sites[3]={TEXT("늑대 소굴"),TEXT("중립 몬스터"),Camps[3].At};
	BuildRoads(Seed);
	Defense.Name=Cities[0].Name+TEXT(" 방어전");
	Defense.Threat=FBattlefront::Threat(Round);
	RevealField();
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

bool FRealm::Attack(int From,int Target,int Count)
{
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || Expedition || Contested(Target) || !Cities.IsValidIndex(Target) || Cities[Target].Friendly || !Territory.Known(Cities[Target].At) ||
		Count<=0) return false;
	if (!Cities.IsValidIndex(From) || !Cities[From].Friendly || Count>Guard(From)) return false;
	Source=From;
	Destination=Target;
	auto& Army=Works[Source].Garrison;
	Marching=Army.Pick(Count);
	Army.Subtract(Marching);
	Expedition=Count;
	March=12;
	return true;
}

void FRealm::CompleteMarch()
{
	auto& C=Cities[Destination];
	auto& Defenders=Works[Destination].Garrison;
	if (Expedition>Defenders.Total())
	{
		Marching.Subtract(Marching.Pick(Defenders.Total()));
		Defenders=Marching;
		Liberate(Destination);
		Notify(C.Name+TEXT(" 해방"));
	}
	else
	{
		Defenders.Subtract(Defenders.Pick(Expedition));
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
	return FMath::Max(1,FMath::CeilToInt(FGlobe::Distance(A,B)/FCommander::StepDistance));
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

void FRealm::RevealField()
{
	for (const auto& C : Cities) if (C.Friendly) Territory.Reveal(C.At,3300);
	for (int I=0;I<HeroCount;++I) Territory.Reveal(Leaders[I].At,2200);
}

bool FRealm::Travel(int Hero,FVector2D Point)
{
	if (Title || Phase!=ERoundStage::Manage || Transition.Active() || !HasHero(Hero) || EncounterHero==Hero || Point.ContainsNaN()) return false;
	auto& H=Leaders[Hero];
	Point=FGlobe::Canonical(Point);
	const double Cost=MoveCost(H.At,Point);
	if (Cost>.00001 && H.Movement<=0) { Notify(TEXT("이동력 소진")); return false; }
	if (Cost>H.Movement && Cost>.00001) Point=FGlobe::Along(H.At,Point,H.Movement/Cost);
	H.Site=H.Assault=H.Visiting=-1;
	H.Delivering=false;
	H.Move(Point,Cost<=.00001 ? 0 : TravelTime(H.At,Point));
	Started=true;
	return true;
}

void FRealm::Rest(int Hero)
{
	auto& H=Leaders[Hero];
	const int City=H.Visiting;
	H.Visiting=INDEX_NONE;
	if (!Cities.IsValidIndex(City) || !Cities[City].Friendly || !AtCity(City,H.At) || H.Movement>=FCommander::DailyMove) return;
	const uint32 Bit=1u<<City;
	if (H.Rested & Bit) return;
	H.Rested|=Bit;
	H.Movement=FCommander::DailyMove;
	Notify(H.Name+TEXT("   ·   이동력 회복"));
}

bool FRealm::Visit(int Hero,int City)
{
	if (!HasHero(Hero) || !Cities.IsValidIndex(City) || !Cities[City].Friendly ||
		!Travel(Hero,Approach(City,Leaders[Hero].At))) return false;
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
	return Site>=0 && Site<4 && !Sites[Site].Taken && (Site!=Den || EncounterHero<0) && Leaders[0].Site!=Site && Leaders[1].Site!=Site;
}

bool FRealm::Explore(int Hero,int Site)
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || !Available(Site)) return false;
	auto& H=Leaders[Hero];
	if (H.Site>=0 || H.Delivering || EncounterHero==Hero) return false;
	if (!Travel(Hero,Sites[Site].At)) return false;
	if (FGlobe::Distance(H.Goal(),Sites[Site].At)<.01)
	{
		H.Site=Site;
		if (!H.Remaining) H.Move(H.At,.01f);
	}
	return true;
}

bool FRealm::Assign(int Hero,int Front)
{
	if (Title || Phase!=ERoundStage::Manage || Transition.Active() || !HasHero(Hero) || Front!=0) return false;
	Defender=Hero;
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
		if (!Visit(Hero,0)) return false;
		H.Delivering=H.Visiting==0;
	}
	return true;
}

void FRealm::UpdateHero(int Hero,float Seconds)
{
	auto& H=Leaders[Hero];
	if (H.Remaining<=0) return;
	const auto Before=H.At;
	H.Remaining=FMath::Max(0.f,H.Remaining-Seconds);
	H.At=FGlobe::Along(H.From,H.To,1.-H.Remaining/H.Duration);
	H.Movement=FMath::Max(0.,H.Movement-MoveCost(Before,H.At));
	if (H.Movement<.0001) H.Movement=0;
	Territory.Reveal(H.At,2200);
	if (H.Remaining>.0001f) return;
	H.Remaining=0;
	H.At=H.To;
	Rest(Hero);
	if (H.Site>=0)
	{
		const int Visited=H.Site;
		H.Site=-1;
		auto& S=Sites[Visited];
		if (Visited==Den)
		{
			EncounterHero=Hero;
			return;
		}
		S.Taken=true;
		if (Visited==2) { H.Chalice=true; ++Tokens[3]; }
		Award(Hero,Visited==2 ? 0 : 10+Visited,1,S.Name+TEXT("   ·   ")+S.Benefit);
	}
	if (H.Delivering) Notify(H.Name+TEXT("  ·  브랜포드 도착, 성배 봉헌 가능"));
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

void FRealm::StartBattle()
{
	if (!CanEndTurn()) return;
	Started=true;
	Defense.Leader=Defender;
	Transition={Defense.Gate};
}

FInvasion FRealm::PreviewInvasion() const
{
	FInvasion Plan;
	auto& B=Plan.Force;
	B.EnemyTotal=Defense.Threat;
	B.Breakers=FMath::Min(Round,4);
	B.SpawnEnemies();
	// Each hostile city can replace one stack without increasing wave size.
	for (const auto& EnemyCity:Cities)
	{
		if (EnemyCity.Friendly) continue;
		for (auto& U:B.Units)
		{
			if (U.Friendly() || U.EnemyFamily>=0 || U.Kind!=ERaidKind::Infantry) continue;
			const auto& Army=Works[EnemyCity.Family].Garrison;
			int Slot=INDEX_NONE;
			for (int K=0;K<FRealmArmy::Size;++K)
				if (Army[K].Count>=U.Initial && (Slot<0 || Army[K].Tier>Army[Slot].Tier)) Slot=K;
			if (Slot<0) continue;
			const auto& Group=Army[Slot];
			Plan.Drafts.Add({EnemyCity.Family,Slot,U.Initial});
			const auto& Origin=Cities[Group.City];
			U.EnemyFamily=Group.City;
			U.Tier=Group.Tier;
			U.Stats=Origin.Profile(U.Tier,U.Tier>=3 ? Origin.School : -1,1);
			U.HP=U.Stats.Health*U.Initial;
			U.X+=120;
			break;
		}
	}
	for (auto& U : B.Units)
	{
		if (!U.Friendly() && U.EnemyFamily<0)
		{
			// The night army is now limited to one hero's leadership.
			const float Strength=1.f+.1f*FMath::Min(10,Round-1);
			U.Stats.Health=FMath::RoundToInt(U.Stats.Health*Strength);
			U.Stats.Attack=FMath::RoundToInt(U.Stats.Attack*Strength);
			U.HP=U.Stats.Health*U.Initial;
		}
	}
	B.Stage=ERoundStage::Draft;
	return Plan;
}

void FRealm::DeployDefense()
{
	FinalWave=Owned()==Cities.Num();
	NoticeTime=0;
	auto Plan=PreviewInvasion();
	for (const auto& D:Plan.Drafts) Works[D.City].Garrison.Take(D.Slot,D.Count);
	auto& B=Defense.Battle;
	B.Stage=Phase=ERoundStage::Draft;
	B.EnemyTotal=Plan.Force.EnemyTotal;
	B.Breakers=Plan.Force.Breakers;
	DeployParty(Defense);
	B.Units.Append(MoveTemp(Plan.Force.Units));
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
	auto& B=Siege ? Siege->Battle : Defense.Battle;
	for (auto& U:B.Units)
		if (U.Friendly() && U.Slot==Slot)
		{
			U.X=At.X;
			U.Y=At.Y;
			return true;
		}
	return false;
}

bool FRealm::ConfirmDeployment()
{
	if (Phase!=ERoundStage::Draft || Transition.Active()) return false;
	auto& B=Siege ? Siege->Battle : Defense.Battle;
	B.Stage=Phase=ERoundStage::Fight;
	return true;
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
	W.BuildLeft=0;
	W.Building=-1;
	W.Flash=0;
	Cities[City].Friendly=false;
}

void FRealm::Settle()
{
	auto& L=Defense;
	auto& H=Leaders[L.Leader];
	H.Army={};
	for (const auto& U:L.Battle.Units)
		if (U.Friendly()) H.Army.Put(U.Slot,{U.Origin,U.Tier,U.Count()});
	L.CityLost=!L.Won;
	if (L.CityLost) MarkLost(L.Gate);
	if (!Owned()) Ending=ERealmEnding::Defeat;
	else if (FinalWave && L.Won && Owned()==Cities.Num()) Ending=ERealmEnding::Victory;
	if (L.Leader>=0 && L.Won) Leaders[L.Leader].Gain(1);
	Phase=ERoundStage::Report;
}

void FRealm::NextWave()
{
	if (Phase!=ERoundStage::Report || Siege || Ending!=ERealmEnding::None || !Owned() || Transition.Active()) return;
	Transition={Defense.Gate,true,!Defense.Won};
}

void FRealm::ResumeManagement()
{
	const int Old=Defense.Gate;
	Defense=FDefense{};
	for (int I=1;I<=Cities.Num();++I)
	{
		const int Id=(Old+I)%Cities.Num();
		if (Cities[Id].Friendly) { Defense.Gate=Id; break; }
	}
	Defense.Name=Cities[Defense.Gate].Name+TEXT(" 방어전");
	Defense.Threat=FBattlefront::Threat(++Round);
	Phase=ERoundStage::Manage;
	for (int I=0;I<HeroCount;++I)
	{
		Leaders[I].Movement=FCommander::DailyMove;
		Leaders[I].Rested=0;
	}
	Taxes+=Income();
	const int Paid=FMath::FloorToInt(Taxes);
	Wealth+=Paid;
	Taxes-=Paid;
	for (int I=0;I<Cities.Num();++I) if (Cities[I].Friendly) AdvanceCity(I);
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
		// Combat and movement resume only after the reveal.
		if (Transition.Elapsed>=Transition.Duration()) Transition={};
		return;
	}
	if (!Started || Phase==ERoundStage::Draft || Phase==ERoundStage::Report) return;
	NoticeTime-=Seconds;
	RewardTime=FMath::Max(0.f,RewardTime-Seconds);
	if (Phase==ERoundStage::Fight)
	{
		auto& L=Siege ? Siege.GetValue() : Defense;
		const auto Result=L.Battle.Step(Seconds);
		if (Result==EPhase::Playing && L.Battle.FightSeconds<60) return;
		L.Won=Result==EPhase::Won;
		L.Battle.Stage=ERoundStage::Report;
		if (Siege) ResolveSiege();
		else Settle();
		return;
	}
	for (auto& W:Works) W.Flash=FMath::Max(0.f,W.Flash-Seconds);
	for (const auto& H:Leaders)
		if (H.Assault>=0) Seconds=FMath::Min(Seconds,H.Remaining);
	for (int I=0;I<HeroCount;++I) UpdateHero(I,Seconds);
	if (Expedition && (March-=Seconds)<=0) CompleteMarch();
	for (int I=0;I<HeroCount;++I)
	{
		if (Leaders[I].Assault<0 || Leaders[I].Remaining>0) continue;
		BeginSiege(I);
		if (Transition.Active()) return;
	}
}
}
