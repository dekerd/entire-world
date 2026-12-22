#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
namespace
{
int ThreatInSight(TConstArrayView<FFrontUnit> Army,const FFrontUnit& Caster)
{
	int Strongest=INDEX_NONE, Best=0;
	for (int I=0;I<Army.Num();++I)
	{
		const auto& U=Army[I];
		if (U.Friendly()==Caster.Friendly() || U.Company==ECompany::Warlord ||
			(U.At()-Caster.At()).SizeSquared()>FMath::Square(FCityTactic::GazeReach)) continue;
		const int Power=FMath::Min(U.Count(),FUnitProfile::FrontRank)*U.Stats.Attack;
		if (Power>Best) { Strongest=I; Best=Power; }
	}
	return Strongest;
}

bool LaneGuarded(TConstArrayView<FFrontUnit> Army,bool Allied,int Wing)
{
	for (const auto& U:Army)
		if (U.Friendly()!=Allied && U.Stats.Range<=150 && U.Y*Wing>=FBattlefront::HalfDepth-FCityTactic::LaneWidth)
			return true;
	return false;
}

// Preserve a physical approach to the rear. A nearby opponent or its bodyguard can still intercept.
int RearTarget(TConstArrayView<FFrontUnit> Army,const FFrontUnit& Rider)
{
	int Target=INDEX_NONE;
	double Nearest=TNumericLimits<double>::Max();
	for (int J=0;J<Army.Num();++J)
	{
		const auto& Other=Army[J];
		if (Other.Friendly()==Rider.Friendly()) continue;
		const double D=(Other.At()-Rider.At()).SizeSquared();
		if (D<=FMath::Square(Rider.Stats.Range+.01)) return J;
		if (Other.Stats.Range>150 && D<Nearest) { Target=J; Nearest=D; }
	}
	if (Target==INDEX_NONE) return Target;
	for (int J=0;J<Army.Num();++J)
	{
		const auto& Guard=Army[J];
		if (Guard.Friendly()!=Rider.Friendly() && Guard.Stats.Skill==ECitySkill::Hold &&
			(Guard.At()-Army[Target].At()).SizeSquared()<=FMath::Square(Guard.Stats.CoverReach())) return J;
	}
	return Target;
}

int NearbyAlly(TConstArrayView<FFrontUnit> Army,const FFrontUnit& Victim)
{
	int Target=INDEX_NONE;
	double Gap=FMath::Square(Victim.Stats.Range+.01);
	for (int I=0;I<Army.Num();++I)
	{
		const auto& Friend=Army[I];
		if (Friend.Friendly()!=Victim.Friendly() || &Friend==&Victim || Friend.Company==ECompany::Warlord) continue;
		const double D=(Friend.At()-Victim.At()).SizeSquared();
		if (D<=Gap) { Target=I; Gap=D; }
	}
	return Target;
}
}

int FBattlefront::UnitAtSlot(bool Allied,int Slot) const
{
	if (Slot==INDEX_NONE) return INDEX_NONE;
	return Units.IndexOfByPredicate([=](const FFrontUnit& U){ return U.Friendly()==Allied && U.Slot==Slot; });
}

// EW: DP-BATTLEFRONT
TArray<FCityTactic> FBattlefront::PlanTactics() const
{
	TArray<FCityTactic> Plans;
	for (const auto& U:Units)
	{
		const auto Skill=U.Stats.Skill;
		if (Skill<ECitySkill::Flank || Skill>ECitySkill::Sway) continue;
		FCityTactic Link;
		Link.Source=U.Slot;
		Link.Allied=U.Friendly();
		Link.Skill=Skill;
		auto Reserved=[&](int Key)
		{
			return Plans.ContainsByPredicate([&](const auto& Other)
			{
				return Other.Skill==Skill && Other.Allied==Link.Allied &&
					(Skill==ECitySkill::Flank ? Other.Wing==Key : Skill!=ECitySkill::Echo || Other.Target==Key);
			});
		};
		if (Skill==ECitySkill::Flank)
		{
			Link.Wing=U.Y<0 ? -1 : 1;
			if (Reserved(Link.Wing)) continue;
			Link.Point=FVector2D(Length*.5,Link.Wing*HalfDepth);
			Link.Remaining=FCityTactic::RideTime;
			Link.Done=LaneGuarded(Units,Link.Allied,Link.Wing);
		}
		else if (Skill==ECitySkill::Sway)
		{
			if (Reserved(0)) continue;
			Link.Remaining=U.Stats.GazeDuration();
			const int I=ThreatInSight(Units,U);
			if (I>=0) Link.Target=Units[I].Slot;
		}
		else
		{
			const bool Ash=Skill==ECitySkill::Rekindle;
			if (Ash && Reserved(0)) continue;
			// A garrison of only scribes can echo ordinary bolts. In a mixed army they cannot
			// substitute one another when another scribe has already claimed the source.
			const bool OnlyScribes=!Ash && !Units.ContainsByPredicate([&](const auto& Other)
			{
				return Other.Friendly()==Link.Allied && Other.Stats.Skill!=ECitySkill::Echo;
			});
			double Best=FMath::Square(FCityTactic::LinkReach);
			for (const auto& Friend:Units)
			{
				if (&Friend==&U || Friend.Friendly()!=U.Friendly() || Friend.Company==ECompany::Warlord) continue;
				if (Ash ? Friend.Initial<FCityTactic::EmberMinimum : (Friend.Company!=ECompany::Regular || Reserved(Friend.Slot) ||
					(!OnlyScribes && Friend.Stats.Skill==ECitySkill::Echo))) continue;
				const double D=(Friend.At()-U.At()).SizeSquared();
				if (D>Best) continue;
				Best=D;
				Link.Target=Friend.Slot;
			}
			if (Link.Target==INDEX_NONE) continue;
		}
		Plans.Add(MoveTemp(Link));
	}
	return Plans;
}

void FBattlefront::RecordFeat(bool Allied,ECitySkill Skill,int Targets,int Value)
{
	if (Targets<1 || Value<1) return;
	auto& Best=Allied ? FriendlyFeat : EnemyFeat;
	// Prefer an action that reached more groups. For the same feat break ties by its own value.
	if (Targets>Best.Targets || (Skill==Best.Skill && Targets==Best.Targets && Value>Best.Value))
		Best={Skill,Targets,Value};
}

FString FBattlefront::BattleHighlight(bool PreferEnemy) const
{
	if (!MonsterHighlight.IsEmpty()) return MonsterHighlight;
	const bool FromEnemy=PreferEnemy ? EnemyFeat.Targets>0 : FriendlyFeat.Targets==0;
	const auto& Event=FromEnemy ? EnemyFeat : FriendlyFeat;
	if (!Event.Targets) return {};
	const FString Side=FromEnemy ? TEXT("적의 ") : TEXT("아군의 ");
	switch (Event.Skill)
	{
	case ECitySkill::Moonfall:
		return Side+(Event.Targets>1 ? FString::Printf(TEXT("달빛 낙하   ·   한 발에 %d개 부대 적중"),Event.Targets) :
			FString::Printf(TEXT("달빛 낙하   ·   한 발에 %d 피해"),Event.Value));
	case ECitySkill::Crush:
		return Side+FString::Printf(TEXT("분쇄   ·   한 번에 %d 피해"),Event.Value);
	case ECitySkill::Flank:
		return Side+FString::Printf(TEXT("측면 돌파   ·   첫 표적의 공격을 %d초 지연"),Event.Value);
	case ECitySkill::Echo:
		return Side+FString::Printf(TEXT("별의 잔광   ·   같은 자리에 %d 추가 피해"),Event.Value);
	case ECitySkill::Rekindle:
		return Side+FString::Printf(TEXT("불씨   ·   전멸한 부대에서 %d명 복귀"),Event.Value);
	case ECitySkill::Sway:
		return Side+FString::Printf(TEXT("시선   ·   동료를 공격해 %d 피해"),Event.Value);
	default: return {};
	}
}

void FBattlefront::TacticOrders(TArrayView<FFrontIntent> Orders,float Delta)
{
	for (auto& Link:Tactics)
	{
		if (Link.Done) continue;
		const int I=UnitAtSlot(Link.Allied,Link.Source);
		if (I==INDEX_NONE) { Link.Done=true; continue; }
		const auto& Caster=Units[I];
		if (Link.Skill==ECitySkill::Flank)
		{
			if (!Link.Triggered)
			{
				if (LaneGuarded(Units,Link.Allied,Link.Wing)) { Link.Done=true; continue; }
				Link.Remaining-=Delta;
				Link.Triggered=Link.Remaining<=1.e-5f;
			}
			// Ride up the edge, then turn in. A rock or another group can force the rider off the path.
			const bool Approaching=Caster.Friendly() ? Caster.X<Length*.5-30 : Caster.X>Length*.5+30;
			if (Approaching && FightSeconds<6.f) Orders[I].Via=Link.Point;
			if (Link.Triggered) Orders[I].Focus=RearTarget(Units,Caster);
		}
		else if (Link.Skill==ECitySkill::Echo && Link.Triggered)
		{
			Link.Remaining-=Delta;
			if (Link.Remaining>1.e-5f) continue;
			Link.Done=true;
			int Hits=0, Damage=0;
			auto Repeat=[&](int J)
			{
				const int Before=Orders[J].Damage;
				QueueDamage(Orders,Caster,J,Link.Power,ECitySkill::Echo);
				const int Taken=FMath::Min(Orders[J].Damage,Units[J].HP)-FMath::Min(Before,Units[J].HP);
				if (Taken>0) { ++Hits; Damage+=Taken; }
			};
			int Nearest=INDEX_NONE;
			double Distance=FMath::Square(FCityTactic::EchoReach);
			for (int J=0;J<Units.Num();++J)
			{
				const auto& Other=Units[J];
				if (Other.Friendly()==Link.Allied) continue;
				const double D=(Other.At()-Link.Point).SizeSquared();
				if (Link.Radius>0)
				{
					if (D<=FMath::Square(Link.Radius)) Repeat(J);
				}
				else if (D<=Distance) { Nearest=J; Distance=D; }
			}
			if (Nearest>=0) Repeat(Nearest);
			RecordFeat(Link.Allied,ECitySkill::Echo,Hits,Damage);
		}
		else if (Link.Skill==ECitySkill::Sway)
		{
			if (Link.Target==INDEX_NONE)
			{
				const int Chosen=ThreatInSight(Units,Caster);
				if (Chosen==INDEX_NONE) continue;
				Link.Target=Units[Chosen].Slot;
			}
			const int J=UnitAtSlot(!Link.Allied,Link.Target);
			if (J==INDEX_NONE) { Link.Done=true; continue; }
			const auto& Victim=Units[J];
			if (!Link.Triggered)
			{
				if ((Victim.At()-Caster.At()).SizeSquared()>FMath::Square(FCityTactic::GazeReach))
				{
					Link.Done=true;
					continue;
				}
				Orders[I].Waiting=true;
				// Leon's command and an enemy flank delay the channel, just like a regular attack.
				if (Caster.Cooldown>Delta+1.e-5f) continue;
				Link.Remaining-=Delta;
				if (Link.Remaining>1.e-5f) continue;
				Link.Triggered=true;
				Link.Remaining=FCityTactic::TurnTime;
			}
			if (Victim.Cooldown<=Delta+1.e-5f)
			{
				const int Other=NearbyAlly(Units,Victim);
				if (Other!=INDEX_NONE)
				{
					Orders[J].Focus=Other;
					Orders[J].Betray=true;
					Link.Done=true;
				}
			}
			Link.Remaining-=Delta;
			if (Link.Remaining<=1.e-5f) Link.Done=true;
		}
	}
}

void FBattlefront::TacticStrike(const FFrontUnit& Attacker,const FFrontUnit& Victim,int Power,FFrontIntent& Order)
{
	for (auto& Link:Tactics)
	{
		if (Link.Done || Link.Allied!=Attacker.Friendly()) continue;
		if (Link.Skill==ECitySkill::Flank && Link.Source==Attacker.Slot)
		{
			if (Link.Triggered) Order.Delay=FMath::Max(Order.Delay,Attacker.Stats.Interruption());
			Link.Done=true;
		}
		if (Link.Skill!=ECitySkill::Echo || Link.Target!=Attacker.Slot || Link.Triggered) continue;
		const int I=UnitAtSlot(Link.Allied,Link.Source);
		if (I==INDEX_NONE) { Link.Done=true; continue; }
		const auto& Scribe=Units[I];
		const int Front=FMath::Min(Attacker.Count(),FUnitProfile::FrontRank);
		const int Copies=FMath::Min(Scribe.Count(),Front);
		// A lone scribe records one soldier's share, never an entire six-soldier volley.
		Link.Power=FMath::Max(1,(Power*Copies*Scribe.Stats.EchoPercent()+50*Front)/(100*Front));
		Link.Point=Victim.At();
		Link.Radius=Attacker.Stats.Skill==ECitySkill::Moonfall ? FUnitProfile::MoonRadius : 0.;
		Link.Remaining=FCityTactic::EchoWait;
		Link.Triggered=true;
	}
}

void FBattlefront::TacticLoss(const FFrontUnit& Dead)
{
	for (auto& Link:Tactics)
	{
		if (Link.Done || Link.Allied!=Dead.Friendly()) continue;
		if (Link.Source==Dead.Slot) { Link.Done=true; continue; }
		if (Link.Target!=Dead.Slot || Link.Triggered) continue;
		if (Link.Skill==ECitySkill::Echo) { Link.Done=true; continue; }
		if (Link.Skill!=ECitySkill::Rekindle) continue;
		const int I=UnitAtSlot(Link.Allied,Link.Source);
		if (I==INDEX_NONE) { Link.Done=true; continue; }
		Link.Ash=Dead;
		Link.Point=Dead.At();
		Link.Remaining=Units[I].Stats.AshDelay();
		Link.Triggered=true;
	}
}

namespace
{
TOptional<FVector2D> RekindlePoint(FVector2D Origin,TConstArrayView<FFrontUnit> Army)
{
	// Falling at a choke point must not resurrect two units in the same spot.
	for (double Radius:{0.,110.,160.,220.})
		for (int K=0;K<(Radius>0 ? 12 : 1);++K)
		{
			const double Angle=K*UE_DOUBLE_PI/6.;
			const auto P=Origin+FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*Radius;
			if (P.X<75 || P.X>FBattlefront::Length-75 || FMath::Abs(P.Y)>FBattlefront::HalfDepth) continue;
			if ((P-FBattlefront::Boulder(-1)).SizeSquared()<FMath::Square(FBattlefront::RockClearance) ||
				(P-FBattlefront::Boulder(1)).SizeSquared()<FMath::Square(FBattlefront::RockClearance)) continue;
			if (!Army.ContainsByPredicate([P](const auto& U)
				{ return (P-U.At()).SizeSquared()<FMath::Square(FBattlefront::FriendlySpacing); })) return P;
		}
	return {};
}
}

void FBattlefront::ReturnAshes(float Delta)
{
	for (auto& Link:Tactics)
	{
		if (Link.Done || !Link.Ash.IsSet()) continue;
		Link.Remaining-=Delta;
		if (Link.Remaining>1.e-5f) continue;
		Link.Done=true;
		const int I=UnitAtSlot(Link.Allied,Link.Source);
		if (I==INDEX_NONE || UnitAtSlot(Link.Allied,Link.Target)!=INDEX_NONE) continue;
		const auto Place=RekindlePoint(Link.Point,Units);
		if (!Place) continue;
		auto U=Link.Ash.GetValue();
		const int Restored=FMath::Min(3,U.Initial*3/10);
		U.X=Place->X; U.Y=Place->Y;
		U.HP=U.Stats.Health*Restored;
		U.Chilled=U.Swing=U.Flash=0;
		U.HasStruck=U.Shifted=true;
		U.Cooldown=U.Stats.AttackSeconds();
		// Restore the original roster slot. Infirmaries subsequently see only the outstanding losses.
		if (U.Friendly()) { AlliedLosses-=Restored; Fallen[U.Origin]-=Restored; }
		else EnemyLosses-=Restored;
		Strikes.Add({Units[I].At(),U.At(),0,Link.Allied,true,0,ECompany::Regular,false,Restored,false,false,ECitySkill::Rekindle});
		RecordFeat(Link.Allied,ECitySkill::Rekindle,1,Restored);
		Units.Add(U);
	}
}
}
