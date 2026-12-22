#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
void FRealm::ApplyHeroTraits(FDefense& Encounter) const
{
	const auto& H=Leaders[Encounter.Leader];
	auto& Front=Encounter.Battle;
	TSet<int> Origins;
	bool LargeEnemy=false;
	for (const auto& U:Front.Units)
	{
		if (U.Friendly()) Origins.Add(U.Origin);
		else if (U.Initial>=6 || U.Company==ECompany::Warlord) LargeEnemy=true;
	}
	const bool Night=&Encounter==&Defense, Siege=!Night && Encounter.Site<0;
	const bool United=Origins.Num()>=2;
	const int Strike=(Night ? H.Growth.Rank(EHeroTalent::Shelter) : Siege ? H.Growth.Rank(EHeroTalent::Breach) : 0)+
		2*int(LargeEnemy && H.Wears(EHeroGear::SiegeHammer));
	const int Health=8*int(Night && H.Wears(EHeroGear::GateShield))+6*int(United && H.Wears(EHeroGear::DarkMail))+
		(H.Wears(EHeroGear::WolfMantle) ? (H.Wears(EHeroGear::Fang) ? 6 : 3) : 0);
	for (auto& U:Front.Units)
	{
		if (!U.Friendly()) continue;
		auto& Stats=U.Stats;
		const int HomeSchool=Cities.IsValidIndex(U.Origin) ? Cities[U.Origin].School : INDEX_NONE;
		switch (H.Id)
		{
		case EHeroId::Leon: Stats.Attack+=int(Origins.Num()>=3); break;
		case EHeroId::Arin: if (Stats.Range>150) Stats.Range+=45; break;
		case EHeroId::Bor: if (Stats.Range<=150) Stats.Health+=5; break;
		case EHeroId::Yeonhwa: if (HomeSchool==2) Stats.Attack+=2; break;
		case EHeroId::Ciel: if (&Encounter==&Defense) Stats.Health+=FMath::Max(1,(Stats.Health*12+50)/100); break;
		case EHeroId::Toran: if (Encounter.Site<0 && &Encounter!=&Defense) Stats.Attack+=2; break;
		case EHeroId::Yura: if (U.Company==ECompany::Alchemist || Stats.Skill==ECitySkill::Ember) Stats.Attack+=3; break;
		case EHeroId::Vian: if (Stats.Skill==ECitySkill::Moonfall) Stats.ScaleInterval(82); break;
		case EHeroId::Orba: if (IsBeast(U.Company)) Stats.Attack+=3; break;
		case EHeroId::Reve: if (HomeSchool==3) Stats.ScaleInterval(85); break;
		default: break;
		}
		Stats.Attack+=Strike;
		Stats.Health+=Health;
		if (United && H.Growth.Rank(EHeroTalent::Unity))
			Stats.ScaleInterval(100-5*H.Growth.Rank(EHeroTalent::Unity));
		if (Stats.Range>150)
		{
			Stats.Attack+=int(H.Wears(EHeroGear::Windbow));
			Stats.Range+=20*H.Growth.Rank(EHeroTalent::Archery)+35*int(H.Wears(EHeroGear::Windbow))+15*int(H.Wears(EHeroGear::OwlMask));
		}
		else
		{
			Stats.Attack+=int(H.Wears(EHeroGear::RedHelm))+(Night ? 1 : 2)*int(H.Wears(EHeroGear::Sunblade));
			Stats.Health+=3*H.Growth.Rank(EHeroTalent::Shields)+4*int(H.Wears(EHeroGear::SteelSoles));
		}
		U.HP=U.Initial*Stats.Health;
	}
}

void FRealm::ApplyOpening(const FCommander& H,FDefense& Encounter) const
{
	const bool Hook=&Encounter!=&Defense && Encounter.Site<0 && H.Wears(EHeroGear::Hook);
	const float Slow=(H.Id==EHeroId::Heda ? 1.f : 0.f)+(H.Wears(EHeroGear::TideScale) ? 1.4f : 0.f);
	for (auto& U:Encounter.Battle.Units)
	{
		if (!U.Friendly()) U.Cooldown+=(Hook ? 1.5f : 0.f)+(U.Stats.Range>150 ? Slow : 0.f);
		else if (U.Stats.Skill==ECitySkill::Moonfall) U.Cooldown*=1.f-.12f*H.Growth.Rank(EHeroTalent::Scholar);
	}
}

int FCommander::EchoSeconds() const
{
	const bool Bell=Wears(EHeroGear::EchoBell);
	if (Wears(EHeroGear::Watch)) return Bell ? 3 : 8;
	return Bell ? int(FRealm::EchoDelay) : 0;
}

// Resolve spell hits in the same damage pass as normal strikes. Guards, range
// mitigation, monster reactions, a simultaneous kill and the city ledger still apply.
void FBattlefront::ResolveHeroBolts(TArrayView<FFrontIntent> Orders)
{
	for (const auto& Bolt:HeroBolts)
	{
		const int From=UnitAtSlot(true,Bolt.From), Target=UnitAtSlot(false,Bolt.Target);
		if (From<0 || Target<0) continue;
		auto Source=Units[From];
		Source.Company=ECompany::Regular;
		Source.Stats.Range=int(FFrontUnit::FarShot);
		QueueDamage(Orders,Source,Target,Bolt.Power,ECitySkill::None);
	}
	HeroBolts.Reset();
}

namespace
{
void AddVitality(FFrontUnit& U,int Bonus)
{
	// Adding maximum health keeps the number of survivors and the current wound.
	U.HP+=U.Count()*Bonus;
	U.Stats.Health+=Bonus;
}

bool InvokePower(EHeroId Id,FDefense& L,const FCommander& Caster)
{
	auto& B=L.Battle;
	auto& Units=B.Units;
	// Target ties are broken by original deployment slot, even after casualties.
	auto Select=[&](bool Friendly,auto Score,int Excluded=INDEX_NONE)
	{
		int Best=INDEX_NONE;
		for (int I=0;I<Units.Num();++I)
		{
			if (I==Excluded || Units[I].Friendly()!=Friendly || !Units[I].Count()) continue;
			if (Best<0 || Score(Units[I])>Score(Units[Best]) ||
				(Score(Units[I])==Score(Units[Best]) && Units[I].Slot<Units[Best].Slot)) Best=I;
		}
		return Best;
	};
	const auto Closest=[](const FFrontUnit& U){return -U.X;};
	const int Source=Select(true,[](const auto& U){return U.X;});
	const int Lead=Select(false,Closest);
	// Leon and Serin issue untargeted orders to their entire side. Their
	// command and echo timers are independent of individual unit targets.
	if ((Source<0 || Lead<0) && Id!=EHeroId::Leon && Id!=EHeroId::Serin) return false;
	auto Strike=[&](int Target,int Damage)
	{
		B.HeroBolts.Add({Units[Source].Slot,Units[Target].Slot,Damage});
	};
	auto Allies=[&](auto Apply)
	{
		for (auto& U:Units) if (U.Friendly()) Apply(U);
	};
	auto Enemies=[&](auto Apply)
	{
		for (auto& U:Units) if (!U.Friendly()) Apply(U);
	};
	auto Quicken=[](FFrontUnit& U,int Percent)
	{
		U.Stats.ScaleInterval(Percent);
		U.Cooldown*=Percent*.01f;
	};
	switch (Id)
	{
	case EHeroId::Leon:
		Enemies([](auto& U){U.Cooldown+=3;});
		break;
	case EHeroId::Serin:
		Allies([&](auto& U){Quicken(U,65);});
		break;
	case EHeroId::Arin:
		if (!Units.ContainsByPredicate([](const auto& U){return U.Friendly() && U.Stats.Range>150;})) return false;
		Allies([](auto& U){if (U.Stats.Range>150) { U.Cooldown=0; U.Stats.Range+=80; }});
		break;
	case EHeroId::Bor:
		if (!Units.ContainsByPredicate([](const auto& U){return U.Friendly() && U.Stats.Range<=150;})) return false;
		Allies([](auto& U){if (U.Stats.Range<=150) { U.Stats.Attack+=2; AddVitality(U,6); }});
		break;
	case EHeroId::Yeonhwa:
		Allies([&](auto& U){U.Stats.Attack+=1+FMath::Min(3,(B.AlliedLosses+B.EnemyLosses)/3);});
		break;
	case EHeroId::Kadir:
		Units[Select(false,[](const auto& U){return U.Count();})].Cooldown+=6;
		L.PromisedGold+=8;
		break;
	case EHeroId::Mire:
		if (Units[Lead].Company==ECompany::Warlord) Units[Lead].Cooldown+=3;
		else
		{
			auto& U=Units[Lead];
			const float End=FMath::Min(FBattlefront::Length-75,U.X+210);
			if (End<=U.X) return false;
			U.X=End;
		}
		break;
	case EHeroId::Somok:
		Enemies([](auto& U){U.Chilled=FMath::Max(7.f,U.Chilled); if (U.Stats.Range>150) U.Cooldown+=2;});
		break;
	case EHeroId::Ciel:
		Allies([](auto& U){AddVitality(U,12);});
		break;
	case EHeroId::Rakan:
		Allies([](auto& U){U.HP=U.Count()*U.Stats.Health;});
		Strike(Lead,18+FMath::Min(B.AlliedLosses+B.EnemyLosses,12)*3);
		break;
	case EHeroId::Noa:
	{
		const auto Ready=[](const auto& U){return -U.Cooldown;};
		const int A=Select(false,Ready), Z=Select(false,Ready,A);
		Units[A].Cooldown+=4.5f;
		if (Z>=0) Units[Z].Cooldown+=4.5f;
		break;
	}
	case EHeroId::Toran:
	{
		const int Target=Select(false,[](const auto& U){return U.HP;});
		const int Mass=Units[Target].Company==ECompany::Warlord ? 12 : FMath::Min(12,Units[Target].Count());
		Strike(Target,30+Mass*4);
		break;
	}
	case EHeroId::Yura:
	{
		auto Close=[](const FFrontUnit& U,const FFrontUnit& V){return (U.At()-V.At()).SizeSquared()<=170.*170.;};
		const int Target=Select(false,[&](const auto& U){
			int N=0;
			for (const auto& V:Units) N+=int(!V.Friendly() && Close(U,V));
			return N;
		});
		for (int I=0;I<Units.Num();++I) if (!Units[I].Friendly() && Close(Units[Target],Units[I])) Strike(I,24);
		break;
	}
	case EHeroId::Vian:
	{
		auto& U=Units[Select(true,[](const auto& V){return V.Cooldown;})];
		U.Cooldown=0;
		U.Stats.ScaleInterval(75);
		break;
	}
	case EHeroId::Orba:
		if (!Units.ContainsByPredicate([](const auto& U){return U.Friendly() && (U.Stats.Range<=150 || FRealm::IsBeast(U.Company));})) return false;
		Allies([&](auto& U){if (U.Stats.Range<=150) Quicken(U,70); if (FRealm::IsBeast(U.Company)) U.Cooldown=0;});
		break;
	case EHeroId::Heda:
		Enemies([](auto& U){U.Stats.ScaleInterval(130); U.Chilled=FMath::Max(U.Chilled,4.f);});
		break;
	case EHeroId::Reve:
		Allies([](auto& U){U.Cooldown=FMath::Max(0.f,U.Cooldown-2);});
		Enemies([](auto& U){U.Cooldown+=1.5f;});
		break;
	case EHeroId::Nisha:
	{
		const int Target=Select(false,[](const auto& V){return -double(V.HP)/(V.Stats.Health*FMath::Max(1,V.Initial));});
		const auto& U=Units[Target];
		Strike(Target,U.HP*2<=U.Initial*U.Stats.Health ? 72 : 36);
		break;
	}
	default: return false;
	}
	if (Source>=0 && Lead>=0 && Caster.Wears(EHeroGear::SpiritStaff))
		Strike(Lead,10+2*FMath::Min(B.AlliedLosses+B.EnemyLosses,10));
	if (Source>=0 && Caster.Wears(EHeroGear::Crescent))
	{
		auto& U=Units[Select(true,[](const auto& V){return V.Cooldown;})];
		U.Cooldown=FMath::Max(0.f,U.Cooldown-2);
	}
	if (Caster.Wears(EHeroGear::BellHood)) Enemies([](auto& U){U.Cooldown+=.7f;});
	const int Drums=Caster.Growth.Rank(EHeroTalent::Drums);
	Allies([&](auto& U)
	{
		if (Drums) U.Cooldown=FMath::Max(0.f,U.Cooldown-.4f*Drums);
		if (Caster.Wears(EHeroGear::Incense) && B.AlliedLosses) U.Stats.Attack+=2;
		if (Caster.Wears(EHeroGear::Salve)) U.HP=U.Count()*U.Stats.Health;
	});
	return true;
}
}

bool FRealm::Cast(int Front,int Page)
{
	if (Transition.Active() || Phase!=ERoundStage::Fight || Front!=0) return false;
	auto& L=Engagement();
	if (!HasHero(L.Leader)) return false;
	const auto& Caster=Leaders[L.Leader];
	if (!L.CastPower(Caster,Page)) return false;
	Review.Record(L.Battle.FightSeconds,Page);
	Notify(Caster.Name+TEXT("  ·  ")+L.LastPower);
	return true;
}

// A rehearsal may cast on its own copy of a fight with the original loadout.
// This never consults the world, awards money, or changes a hero.
bool FDefense::CastPower(const FCommander& Caster,int Page)
{
	if (Battle.Stage!=ERoundStage::Fight || Exhausted() || EchoWait()>0 || LastStrike>0 || RetreatLeft>0) return false;
	if (Page!=0 && (Page!=1 || !Caster.HasSecondSpell())) return false;
	const auto Id=Page==0 ? Caster.Id : Caster.Growth.Prepared;
	if (!InvokePower(Id,*this,Caster)) return false;
	const int Wait=Caster.EchoSeconds();
	EchoAt=Wait && !SpellUsed ? Battle.FightSeconds+Wait : 0.f;
	SpellUsed=true;
	if (Caster.Equipped(EDiscovery::Tablet))
		for (auto& U:Battle.Units) if (U.Friendly()) U.Cooldown=0;
	LastPower=FHeroProfile::Get(Id).Spell;
	PowerFlash=2.2f;
	return true;
}
}
