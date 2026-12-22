#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"

namespace EW::Frontier
{
namespace
{
constexpr double CombatSpacing=79.;

int OathKeeper(TConstArrayView<FFrontUnit> Army,int Target)
{
	const auto& Hit=Army[Target];
	if (Hit.Company==ECompany::Vowguard) return INDEX_NONE;
	int Keeper=INDEX_NONE;
	double Nearest=FMath::Square(double(FFrontUnit::OathRadius));
	for (int I=0;I<Army.Num();++I)
	{
		const auto& Guard=Army[I];
		if (Guard.Company!=ECompany::Vowguard || Guard.Friendly()!=Hit.Friendly()) continue;
		const auto D=(Guard.At()-Hit.At()).SizeSquared();
		if (D<=Nearest) { Nearest=D; Keeper=I; }
	}
	return Keeper;
}

bool CanLand(const FVector2D& P,const FFrontUnit& U,TConstArrayView<FFrontUnit> Army,TConstArrayView<FVector2D> Reserved)
{
	using Field=FBattlefront;
	if (P.X<75 || P.X>Field::Length-75 || FMath::Abs(P.Y)>Field::HalfDepth) return false;
	for (int Side:{-1,1}) if ((P-Field::Boulder(Side)).SizeSquared()<FMath::Square(Field::RockClearance)) return false;
	if (Reserved.ContainsByPredicate([&](auto At){ return (P-At).SizeSquared()<FMath::Square(Field::FriendlySpacing); })) return false;
	return !Army.ContainsByPredicate([&](const auto& V){
		return &V!=&U && (P-V.At()).SizeSquared()<FMath::Square(V.Friendly()==U.Friendly() ? double(Field::FriendlySpacing) : CombatSpacing);
	});
}

// Pick the direction with the most space from the nearest enemy, including near walls.
TOptional<FVector2D> MistExit(const FFrontUnit& U,TConstArrayView<FFrontUnit> Army,TConstArrayView<FVector2D> Reserved)
{
	TOptional<FVector2D> Best;
	double Clearance=FMath::Square(150.);
	for (int I=0;I<12;++I)
	{
		const double Angle=I*UE_DOUBLE_PI/6.;
		const auto P=U.At()+FVector2D((U.Friendly() ? -1. : 1.)*FMath::Cos(Angle),FMath::Sin(Angle))*215.;
		if (!CanLand(P,U,Army,Reserved)) continue;
		double Nearest=DBL_MAX;
		for (const auto& V:Army)
			if (V.Friendly()!=U.Friendly()) Nearest=FMath::Min(Nearest,(V.At()-P).SizeSquared());
		if (Nearest>Clearance) { Best=P; Clearance=Nearest; }
	}
	return Best;
}

int ArcTarget(TConstArrayView<FFrontUnit> Army,int Target)
{
	int Jump=INDEX_NONE;
	double Best=FMath::Square(190.);
	for (int I=0;I<Army.Num();++I)
	{
		if (I==Target || Army[I].Friendly()!=Army[Target].Friendly()) continue;
		const auto D=(Army[Target].At()-Army[I].At()).SizeSquared();
		if (D<=Best) { Jump=I; Best=D; }
	}
	return Jump;
}

const FFrontUnit* RiftTarget(const FFrontUnit& U,TConstArrayView<FFrontUnit> Army)
{
	const FFrontUnit* Last=nullptr;
	for (const auto& Other:Army)
		if (Other.Friendly()!=U.Friendly() && (!Last || (Other.At()-U.At()).SizeSquared()>(Last->At()-U.At()).SizeSquared()))
			Last=&Other;
	return Last;
}

TOptional<FVector2D> RiftExit(const FFrontUnit& U,TConstArrayView<FFrontUnit> Army,TConstArrayView<FVector2D> Reserved,const FFrontUnit* Last)
{
	if (!Last) return {};
	// Prefer a rear flank. Try both wings and the front if the enemy is against a wall.
	for (double Radius:{92.,130.,177.})
		for (int Index:{0,1,-1,2,-2,3,-3,4,-4,5,-5,6})
		{
			const double Angle=Index*UE_DOUBLE_PI/6.;
			const auto P=Last->At()+FVector2D((U.Friendly() ? 1. : -1.)*FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
			if (CanLand(P,U,Army,Reserved)) return P;
		}
	return {};
}

}

FVector2D FBattlefront::Formation(int Slot,int Total,bool Friendly,bool Ranged)
{
	const int Lines=Total>4 ? 2 : 1;
	const int Front=(Total+Lines-1)/Lines;
	const bool Rear=Slot>=Front;
	const int Size=Rear ? Total-Front : Front;
	const double Y=((Rear ? Slot-Front : Slot)-.5*(Size-1))*184.+(Rear ? 21 : -12);
	// A ranged group in the first line still needs room for melee troops behind it.
	const double Offset=Ranged ? (Lines>1 && !Rear ? 28. : 100.) : 0.;
	const double X=335-(Rear ? 142 : 0)-Offset;
	return {Friendly ? X : FBattlefront::Length-X,Y};
}

int FBattlefront::Used() const
{
	int Total=0;
	for (int N : Ranks) Total+=N;
	return Total;
}

bool FBattlefront::Divide(TConstArrayView<FCity> Cities,int Index,int Change)
{
	if (Stage!=ERoundStage::Draft || !Cities.IsValidIndex(Index) || !Cities[Index].Friendly ||
		(Change!=1 && Change!=-1)) return false;
	const int Next=Ranks[Index]+Change;
	if (Next<1 || Next>Levy[Index] || Used()+Change>Slots) return false;
	Ranks[Index]=Next;
	return true;
}

void FBattlefront::Prepare(TConstArrayView<FCity> Cities,int Round)
{
	*this=FBattlefront{};
	Stage=ERoundStage::Draft;
	EnemyTotal=Threat(Round);
	int Walls=0;
	for (int I=0;I<Cities.Num();++I)
	{
		if (!Cities[I].Friendly) continue;
		Levy[I]=Cities[I].Guard;
		Ranks[I]=Levy[I]>0 ? 1 : 0;
		Walls+=Cities[I].Fort;
	}
	Breakers=FMath::Max(0,Round-1-Walls);
}

bool FBattlefront::Adjust(TConstArrayView<FCity> Cities,int Index,int Change)
{
	if (Stage!=ERoundStage::Draft || !Cities.IsValidIndex(Index) || !Cities[Index].Friendly ||
		(Change!=1 && Change!=-1)) return false;
	const int Count=Levy[Index]+Change;
	if (Count<0 || Count>Cities[Index].Guard || (Count && !Ranks[Index] && Used()>=Slots)) return false;
	Ranks[Index]=Count ? FMath::Clamp(Ranks[Index],1,Count) : 0;
	Levy[Index]=Count;
	return true;
}

bool FBattlefront::Deploy(FCityState& City)
{
	if (Stage!=ERoundStage::Draft || Used()>Slots) return false;
	const auto& Cities=City.Towns();
	int Total=0,Available=0;
	for (int I=0;I<Cities.Num();++I)
	{
		const int Guard=Cities[I].Friendly ? Cities[I].Guard : 0;
		if (Levy[I]<0 || Levy[I]>Guard || Ranks[I]<0 || Ranks[I]>Levy[I] || (Levy[I]>0 && !Ranks[I])) return false;
		Available+=Guard;
		Total+=Levy[I];
	}
	if (!Total && Available) return false;
	for (int I=0;I<Cities.Num();++I)
		if (Levy[I]) City.Reserve(I,I,Levy[I]);
	Spawn(Cities);
	return true;
}

void FBattlefront::Spawn(TConstArrayView<FCity> Cities)
{
	int Slot=0;
	for (int I=0;I<Cities.Num();++I)
	{
		if (!Levy[I]) continue;
		const auto& C=Cities[I];
		const auto Stats=C.Recruits();
		for (int K=0;K<Ranks[I];++K,++Slot)
		{
			const int Count=Levy[I]/Ranks[I]+(K<Levy[I]%Ranks[I]);
			const auto P=Formation(Slot,Used(),true,Stats.Range>150);
			SlotOrigin[Slot]=I;
			SlotSize[Slot]=Count;
			SlotTier[Slot]=C.Population;
			Units.Add({I,C.Population,Slot,ERaidKind::Unknown,Stats,float(P.X),Count*Stats.Health,float(P.Y),Count});
		}
	}
	SpawnEnemies();
}

void FBattlefront::SpawnEnemies(int Reserved)
{
	const int Regular=EnemyTotal-Breakers;
	const int Groups=FMath::Min(Slots-Reserved-(Breakers>0),FMath::DivideAndRoundUp(Regular,4));
	const int EnemySlots=Groups+(Breakers>0);
	for (int I=0;I<EnemySlots;++I)
	{
		const bool Heavy=I==Groups;
		const int Count=Heavy ? Breakers : Regular/Groups+(I<Regular%Groups);
		const auto Stats=Heavy ? FUnitProfile{32,6,88,1150} : FUnitProfile{22,3,82,1000};
		const auto P=Formation(I,EnemySlots+Reserved,false,false);
		Units.Add({INDEX_NONE,1,I,Heavy ? ERaidKind::Breakers : ERaidKind::Infantry,Stats,float(P.X),Count*Stats.Health,float(P.Y),Count});
	}
	Stage=ERoundStage::Fight;
}

bool FMatch::NextRoundStage()
{
	if (!FrontEnabled() || Encounter().Active() || State==EPhase::Lost || State==EPhase::Won) return false;
	switch (Battlefront.Stage)
	{
	case ERoundStage::Manage:
		Battlefront.Prepare(Towns(),Wave());
		State=EPhase::Playing;
		return true;
	case ERoundStage::Draft:
		if (!Battlefront.Deploy(City)) return false;
		State=Battlefront.Units.ContainsByPredicate([](const auto& U){return U.Friendly();}) ? EPhase::Playing : EPhase::Lost;
		return true;
	case ERoundStage::Report:
		if (Owned()==Towns().Num()) State=EPhase::Won;
		else
		{
			Run->AdvanceWaveIndex();
			Invasion.PlanWave(*this);
			Battlefront=FBattlefront{};
			State=EPhase::Playing;
		}
		return true;
	default: return false;
	}
}

void FMatch::FightRound(float Seconds)
{
	if (Battlefront.Stage!=ERoundStage::Fight) return;
	const auto Outcome=Battlefront.Step(Seconds);
	if (Outcome==EPhase::Playing) return;
	// Settle once per city, even if several stacks came from that city.
	for (int I=0;I<Towns().Num();++I)
	{
		const int Returned=Battlefront.Levy[I]-Battlefront.Fallen[I];
		if (Returned>0) City.Restore({I,I,Returned,0});
	}
	Battlefront.Stage=ERoundStage::Report;
	Battlefront.Units.Reset();
	Battlefront.Strikes.Reset();
	if (Outcome==EPhase::Lost) State=EPhase::Lost;
}

// During deployment and combat use the same target selection, including bodyguards.
int FBattlefront::TargetFor(const FFrontUnit& U) const
{
	double Best=TNumericLimits<double>::Max();
	int Target=INDEX_NONE;
	for (int J=0;J<Units.Num();++J)
	{
		const auto& Other=Units[J];
		if (Other.Friendly()==U.Friendly()) continue;
		const double Gap=U.PriorityOf(Other);
		const bool Priority=U.Company==ECompany::Shade && Target!=INDEX_NONE &&
			(Other.Stats.Range>150)!=(Units[Target].Stats.Range>150);
		if (Priority ? Other.Stats.Range>150 : Gap<Best) { Target=J; Best=Gap; }
	}
	if (Target==INDEX_NONE || U.Stats.Range>150 || Units[Target].Stats.Skill==ECitySkill::Hold) return Target;
	const auto& Protected=Units[Target];
	double Distance=TNumericLimits<double>::Max();
	for (int J=0;J<Units.Num();++J)
	{
		const auto& Guard=Units[J];
		if (Guard.Friendly()==U.Friendly() || Guard.Stats.Skill!=ECitySkill::Hold ||
			(Guard.At()-Protected.At()).SizeSquared()>FMath::Square(Guard.Stats.CoverReach())) continue;
		const double Gap=(U.At()-Guard.At()).SizeSquared();
		if (Gap<Distance) { Target=J; Distance=Gap; }
	}
	return Target;
}

void FBattlefront::PrepareRanks()
{
	RealmBattle=true;
	for (auto& U:Units)
		if (U.Stats.Skill==ECitySkill::Moonfall) U.Cooldown=U.Stats.ChargeTime();
	Tactics=PlanTactics();
	BeginMonsters();
}

void FBattlefront::QueueDamage(TArrayView<FFrontIntent> Orders,const FFrontUnit& U,int J,int Raw,ECitySkill Skill)
{
	const auto& Hit=Units[J];
	const bool Allegiance=!Hit.Friendly();
	const bool Ranged=U.Stats.Range>150;
	bool Shielded=false;
	if (Ranged)
		for (const auto& Guard:Units)
			if (Guard.Company==ECompany::Warden && Guard.Friendly()==Hit.Friendly() &&
				(Guard.At()-Hit.At()).SizeSquared()<=175.*175.) { Shielded=true; break; }
	int Damage=Shielded ? (Raw*3+2)/5 : Raw;
	if (Ranged && Hit.Company==ECompany::QuartzGolem && Hit.HP*2>Hit.Initial*Hit.Stats.Health)
	{
		Damage=(Damage+1)/2;
		Shielded=true;
	}
	if (Monsters.Enabled) MonsterGuard(Orders,J,U,Damage,!Ranged && Skill!=ECitySkill::Echo);
	// A single living guard takes a share. No recursion, immunity or extra HP.
	const int Guard=Damage>=3 ? OathKeeper(Units,J) : INDEX_NONE;
	if (Guard>=0)
	{
		const auto& Knight=Units[Guard];
		const int Shared=FMath::Min(Damage/3,FMath::Max(0,Knight.HP+Knight.Barrier-Orders[Guard].Damage));
		if (Shared)
		{
			Damage-=Shared;
			Orders[Guard].Damage+=Shared;
			Strikes.Add({Hit.At(),Knight.At(),Shared,Allegiance,false,0,Knight.Company,false,0,false,true});
		}
	}
	if (Skill==ECitySkill::Sway)
		RecordFeat(Allegiance,Skill,1,Hit.HealthDamage(Orders[J].Damage+Damage)-Hit.HealthDamage(Orders[J].Damage));
	// Only contact damage remaining after protection triggers thorns. Never reflect a reflection.
	if (!Ranged && Skill!=ECitySkill::Echo && Hit.Company==ECompany::BriarBoar)
	{
		const int Contact=Hit.HealthDamage(Orders[J].Damage+Damage)-Hit.HealthDamage(Orders[J].Damage);
		const int Thorns=(Contact+2)/5;
		const int Source=UnitAtSlot(U.Friendly(),U.Slot);
		if (Thorns>0 && Source!=INDEX_NONE)
		{
			Orders[Source].Damage+=Thorns;
			Strikes.Add({Hit.At(),U.At(),Thorns,Hit.Friendly(),false,0,Hit.Company});
			Strikes.Last().Thorns=true;
		}
	}
	Orders[J].Damage+=Damage;
	if (Skill!=ECitySkill::Sway && U.Company==ECompany::Frost) Orders[J].Frost=true;
	Strikes.Add({U.At(),Hit.At(),Damage,Allegiance,Ranged,0,U.Company,Shielded,0,false,false,Skill});
}

EPhase FBattlefront::Tick()
{
	FightSeconds+=TickTime;
	for (auto& Hit : Strikes) Hit.Age+=TickTime;
	Strikes.RemoveAll([](const auto& Hit){ return Hit.Age>.55f; });

	// Read a single snapshot. Retaliation and incoming casualties resolve together.
	if (!Tactics.IsEmpty()) ReturnAshes(TickTime);
	TArray<FFrontIntent,TInlineAllocator<2*Slots>> Orders;
	Orders.SetNum(Units.Num());
	if (FightSeconds==TickTime && !Arts.IsEmpty()) ApplyOpening(Orders);
	if (!Tactics.IsEmpty()) TacticOrders(Orders,TickTime);
	TArray<FVector2D,TInlineAllocator<Slots>> Landings;
	ApplyPossession();
	for (int I=0;I<Units.Num();++I) Orders[I].At=Units[I].At();
	// Reserve both endpoints before any participant chooses movement or attacks.
	for (int I=0;I<Units.Num() && FightSeconds>=FFrontUnit::RiftDelay;++I)
	{
		auto& Blade=Units[I];
		if (Blade.Shifted || Orders[I].Waiting || Orders[I].Betray) continue;
		// Only a riftblade or this week's ancient instructor can initiate a gate.
		if (Blade.Company!=ECompany::Riftblade && !Arts.ContainsByPredicate([&](const auto& Art){
			return Art.Link.Visiting && Art.Link.School()==3 && Art.Link.Allied==Blade.Friendly() && Art.Link.Mentor==Blade.Slot;
		})) continue;
		FSchoolAction *Passage=nullptr,*Ambush=nullptr;
		const FFrontUnit* Partner=nullptr;
		for (auto& Art:Arts)
		{
			const auto& Link=Art.Link;
			if (Link.Allied!=Blade.Friendly() || Link.Mentor!=Blade.Slot) continue;
			Partner=InSlot(Link.Allied,Link.Partner);
			if (Art.Art==ETactic::Passage) Passage=&Art;
			if (Art.Art==ETactic::Ambush) Ambush=&Art;
		}
		const int P=Partner ? int(Partner-Units.GetData()) : INDEX_NONE;
		const bool Ready=P!=INDEX_NONE && !Orders[P].Waiting && !Orders[P].Betray;
		Blade.Shifted=true;
		if (!Ready && Blade.Company!=ECompany::Riftblade) continue;
		const int Flank=Ambush && Ready ? (Orders[P].Focus==INDEX_NONE ? TargetFor(*Partner) : Orders[P].Focus) : INDEX_NONE;
		const auto* Target=Flank>=0 ? &Units[Flank] : RiftTarget(Blade,Units);
		auto Jump=[&](int Index)
		{
			auto& Order=Orders[Index];
			if (Order.Displaced) return false;
			const auto& U=Units[Index];
			const auto Exit=RiftExit(U,Units,Landings,Target);
			if (!Exit) return false;
			Order.At=Exit.GetValue();
			Order.Displaced=true;
			Landings.Add(Order.At);
			Strikes.Add({U.At(),Order.At,0,U.Friendly(),false,0,ECompany::Riftblade,false,0,true});
			return true;
		};
		if (!Jump(I)) continue;
		if (Flank>=0)
		{
			Orders[Flank].AmbushDelay+=.2f*Ambush->Link.Strength;
			Ambush->Amount=200*Ambush->Link.Strength;
			Ambush->Uses=1;
			Ambush->Flash=.85f;
		}
		if (Passage && Ready && Jump(P))
		{
			Passage->Amount=Partner->Count();
			Passage->Uses=1;
			Passage->Flash=.85f;
		}
	}
	for (int I=0;I<Units.Num();++I)
	{
		auto& U=Units[I];
		U.Flash=FMath::Max(0.f,U.Flash-TickTime);
		U.Swing=FMath::Max(0.f,U.Swing-TickTime);
		U.Chilled=FMath::Max(0.f,U.Chilled-TickTime);
		U.Cooldown=FMath::Max(0.f,U.Cooldown-TickTime);
		auto& Intent=Orders[I];
		if (Intent.Displaced || (Intent.Waiting && !Intent.Betray)) continue;
		const int Target=Intent.Focus==INDEX_NONE ? TargetFor(U) : Intent.Focus;
		if (Target==INDEX_NONE) continue;
		const auto& Victim=Units[Target];
		const auto Aim=U.AimAt(Victim);
		const double NearestSquared=(U.At()-Aim).SizeSquared();
		U.Turned=(Victim.X<U.X)==U.Friendly();
		const bool Evade=U.Company==ECompany::MistStag && NearestSquared<=FMath::Square(132.);
		if (!Intent.Betray && !U.Shifted && Evade)
		{
			U.Shifted=true;
			if (auto Exit=MistExit(U,Units,Landings))
			{
				Orders[I].At=Exit.GetValue();
				Landings.Add(Orders[I].At);
				Strikes.Add({U.At(),Orders[I].At,0,U.Friendly(),false,0,U.Company,false,0,true});
				continue;
			}
		}
		if (NearestSquared<=FMath::Square(U.Stats.Range+.01))
		{
			if (U.Cooldown>1.e-5f) continue;
			if (U.Hesitate && !Intent.Betray)
			{
				U.Hesitate=false;
				U.Cooldown=2.f;
				Monsters.Signal(U.At(),U.At(),TEXT("풀잎 호루라기"),true);
				continue;
			}
			if (U.Company==ECompany::Warlord && !U.HasStruck)
			{
				// The first blow also gives the player a chance to see the impact area.
				U.HasStruck=true;
				U.Cooldown=FFrontUnit::Windup;
				continue;
			}
			U.Cooldown=U.Stats.AttackSeconds();
			U.Swing=.25f;
			const int Fighters=RealmBattle ? FMath::Min(FUnitProfile::FrontRank,U.Count()) : U.Count();
			int Power=U.Stats.Attack*Fighters;
			if (Intent.Betray)
			{
				// A redirected blow is a single ordinary attack, with neither a spell nor a second trigger.
				QueueDamage(Orders,U,Target,Power,ECitySkill::Sway);
				U.HasStruck=true;
				continue;
			}
			const bool Moon=U.Stats.Skill==ECitySkill::Moonfall;
			if (Moon) Power=(Power*11+2)/5;
			else if (U.Stats.Skill==ECitySkill::Crush)
			{
				// The lord's plate weighs as much as two full ranks, even when he fights alone.
				const int Mass=Victim.Company==ECompany::Warlord ? 2*FUnitProfile::FrontRank : Victim.Count();
				const int Weight=Mass+((U.Stats.Empowered && !U.HasStruck) ? 3 : 0);
				Power=(Power*(6+FMath::Min(24,Weight))+6)/12;
			}
			else
			{
				const bool Charge=U.Company==ECompany::Lancer && U.Distance>=300;
				const bool First=!U.HasStruck && (U.Company==ECompany::Ranger || Charge);
				const bool Giant=U.Company==ECompany::Hunter && Victim.Stats.Health>=60;
				const bool Distant=U.Company==ECompany::Astronomer && NearestSquared>=FMath::Square(FFrontUnit::FarShot);
				if (First || Giant || Distant) Power*=2;
				if (U.Company==ECompany::Medium)
					Power+=Power*FMath::Min(20,AlliedLosses+EnemyLosses)/20;
			}
			if (U.Company==ECompany::Priest)
			{
				// Heal the wounded front member of one living stack, never its dead members.
				int Patient=INDEX_NONE, Wound=0;
				for (int J=0;J<Units.Num();++J)
				{
					const auto& Ally=Units[J];
					if (Ally.Friendly()!=U.Friendly() || (Ally.At()-U.At()).SizeSquared()>360.*360.) continue;
					const int Missing=Ally.Count()*Ally.Stats.Health-Ally.HP-Orders[J].Healing;
					if (Missing>Wound) { Patient=J; Wound=Missing; }
				}
				if (Patient>=0)
				{
					const int Restored=FMath::Min(Wound,Fighters*(U.Tier+1));
					Orders[Patient].Healing+=Restored;
					Strikes.Add({U.At(),Units[Patient].At(),0,U.Friendly(),true,0,U.Company,false,Restored});
				}
			}
			if (Monsters.Enabled)
			{
				Power=MonsterPower(U,Victim,Power);
				Intent.StrikeAt=Target;
				Intent.Opening=!U.HasStruck;
				Intent.Strength=Power;
			}
			if (!Tactics.IsEmpty()) TacticStrike(U,Victim,Power,Orders[Target]);
			// A scribe's ordinary shot and a mesmerist's sword are not a second signature event.
			auto Effect=U.Stats.Skill;
			if (Effect>=ECitySkill::Flank && Effect<=ECitySkill::Sway &&
				(Effect!=ECitySkill::Flank || Orders[Target].Delay<=0)) Effect=ECitySkill::None;
			const int Extra=Arts.IsEmpty() ? 0 : SupportAttack(U,Target,Power,Orders);
			U.HasStruck=true;
			int Hits=0, DamageDone=0;
			const int Arc=U.Company==ECompany::StormHawk ? ArcTarget(Units,Target) : INDEX_NONE;
			for (int J=0;J<Units.Num();++J)
			{
				const auto& Hit=Units[J];
				if (Hit.Friendly()==U.Friendly()) continue;
				if (J!=Target && J!=Arc)
				{
					const bool Slam=U.Company==ECompany::Warlord;
					const double Radius=Slam ? FFrontUnit::SlamRadius : Moon ? FUnitProfile::MoonRadius : U.Company==ECompany::Alchemist ? 145. : 0.;
					if (!Radius || (Hit.At()-(Slam ? U : Victim).At()).SizeSquared()>FMath::Square(Radius)) continue;
				}
				const int Raw=J==Arc || (J!=Target && U.Company==ECompany::Alchemist) ? (Power+1)/2 : Power;
				const int PendingDamage=Orders[J].Damage;
				QueueDamage(Orders,U,J,Raw+(J==Target ? Extra : 0),Effect);
				// Ignore overkill, damage already assigned this tick and a bodyguard's separate share.
				const int Loss=Hit.HealthDamage(Orders[J].Damage)-Hit.HealthDamage(PendingDamage);
				if (Loss>0) { ++Hits; DamageDone+=Loss; }
				if (J==Arc) Strikes.Last().From=Victim.At();
			}
			if (Moon || (Effect==ECitySkill::Crush && (Victim.Count()>FUnitProfile::FrontRank || Victim.Company==ECompany::Warlord)))
				RecordFeat(U.Friendly(),Effect,Hits,DamageDone);
			continue;
		}
		FVector2D Dir=(Intent.Via.Get(Aim)-U.At()).GetSafeNormal();
		// Steer around the two outcrops and friendly ranks instead of queuing on a lane.
		auto Avoid=[&](FVector2D Center,double Radius)
		{
			const auto To=Center-U.At();
			const double Ahead=FVector2D::DotProduct(To,Dir);
			const FVector2D Side(-Dir.Y,Dir.X);
			const double Lateral=FVector2D::DotProduct(To,Side);
			if (Ahead>0 && Ahead<Radius*1.45 && FMath::Abs(Lateral)<Radius)
				Dir=(Dir+Side*(Lateral>0 ? -1. : 1.)*(1.5-FMath::Abs(Lateral)/Radius)).GetSafeNormal();
		};
		for (int Side : {-1,1}) Avoid(Boulder(Side),RockClearance);
		for (int J=0;J<Units.Num();++J)
			if (J!=I && Units[J].Friendly()==U.Friendly()) Avoid(Units[J].At(),CombatSpacing*.92);
		const float Speed=U.Company==ECompany::Shade ? 163.f : U.Company==ECompany::Lancer ? 149.f :
			U.Stats.Skill==ECitySkill::Flank || (!RealmBattle && U.Origin==3) ? 132.f : 95.f;
		Orders[I].At+=Dir*FMath::Min(double(Speed*(U.Chilled>0 ? .5f : 1.f)*TickTime),FMath::Sqrt(NearestSquared)-U.Stats.Range+.2);
	}
	if (Monsters.Enabled)
	{
		MonsterOrders(Orders,TickTime);
		MonsterBoon(Orders);
	}
	for (int Pass=0;Pass<3;++Pass)
	{
		for (int I=0;I<Orders.Num();++I)
		{
			auto& P=Orders[I].At;
			for (int J=I+1;J<Orders.Num();++J)
			{
				const auto D=P-Orders[J].At;
				// Friendly formations keep room for the rank behind them.
				const double Separation=Units[I].Friendly()==Units[J].Friendly() ? FriendlySpacing : CombatSpacing;
				if (D.SizeSquared()>=Separation*Separation) continue;
				const auto Shift=(D.IsNearlyZero() ? FVector2D(0,1) : D.GetSafeNormal())*(Separation-D.Size())*.5;
				P+=Shift;
				Orders[J].At-=Shift;
			}
			for (int Side : {-1,1})
			{
				const auto D=P-Boulder(Side);
				if (D.SizeSquared()<RockClearance*RockClearance) P=Boulder(Side)+D.GetSafeNormal()*RockClearance;
			}
			P.X=FMath::Clamp(P.X,75.,Length-75.);
			P.Y=FMath::Clamp(P.Y,-double(HalfDepth),double(HalfDepth));
		}
	}

	double Left=0,Right=Length;
	bool HaveAllies=false,HaveEnemies=false;
	for (int I=0;I<Units.Num();++I)
	{
		auto& U=Units[I];
		const int Before=U.Count();
		const int Saved=FMath::Min(U.Barrier,Orders[I].Damage);
		U.Barrier-=Saved;
		if (U.Friendly()) Absorbed+=Saved;
		U.HP=FMath::Max(0,U.HP+Orders[I].Healing-Orders[I].Damage+Saved);
		if (Orders[I].Frost) U.Chilled=2;
		const int Loss=Before-U.Count();
		if (U.Friendly()) { AlliedLosses+=Loss; Fallen[U.Origin]+=Loss; }
		else EnemyLosses+=Loss;
		if (!U.HP)
		{
			if (!Tactics.IsEmpty()) TacticLoss(U);
			continue;
		}
		if (Orders[I].Delay>0)
			RecordFeat(!U.Friendly(),ECitySkill::Flank,1,FMath::RoundToInt(Orders[I].Delay));
		U.Cooldown+=Orders[I].Delay+Orders[I].AmbushDelay;
		U.Barrier+=Orders[I].BarrierGrant;
		if (Orders[I].Damage>0) U.Flash=.16f;
		const float Travel=float(FVector2D::Distance(U.At(),Orders[I].At));
		U.Moving=Travel>.25f;
		if (!Orders[I].Displaced) U.Distance+=Travel;
		U.X=Orders[I].At.X;
		U.Y=Orders[I].At.Y;
		if (U.Friendly()) { HaveAllies=true; Left=FMath::Max(Left,double(U.X)); }
		else { HaveEnemies=true; Right=FMath::Min(Right,double(U.X)); }
	}
	Units.RemoveAll([](const auto& U){return U.HP<=0;});
	// Damage is simultaneous. Victory requires at least one surviving ally.
	if (!HaveAllies) { Position=0; return EPhase::Lost; }
	if (!HaveEnemies) { Position=100; return EPhase::Won; }
	Position=50.*(Left+Right)/Length;
	return EPhase::Playing;
}

EPhase FBattlefront::Step(float Seconds)
{
	Pending+=Seconds;
	while (Pending+1e-8>=.05)
	{
		Pending-=.05;
		const auto Result=Tick();
		if (Result!=EPhase::Playing) { Pending=0; return Result; }
	}
	return EPhase::Playing;
}
}
