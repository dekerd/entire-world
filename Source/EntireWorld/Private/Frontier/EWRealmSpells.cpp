#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
void FRealm::ApplyHeroTraits(FDefense& Encounter) const
{
	const auto& H=Leaders[Encounter.Leader];
	auto& Front=Encounter.Battle;
	TSet<int> Origins;
	for (const auto& U:Front.Units) if (U.Friendly()) Origins.Add(U.Origin);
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
		U.HP=U.Initial*Stats.Health;
	}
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

bool InvokePower(EHeroId Id,FDefense& L)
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
	if (Source<0 || Lead<0) return false;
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
	return true;
}
}

bool FRealm::Cast(int Front)
{
	if (Transition.Active() || Phase!=ERoundStage::Fight || Front!=0) return false;
	auto& L=Engagement();
	if (L.Battle.Stage!=ERoundStage::Fight || !HasHero(L.Leader) || L.Exhausted() || L.EchoWait()>0 ||
		L.LastStrike>0 || L.RetreatLeft>0) return false;
	const auto& Caster=Leaders[L.Leader];
	if (!InvokePower(Caster.Id,L)) return false;
	L.EchoAt=Caster.EchoBell && !L.SpellUsed ? L.Battle.FightSeconds+EchoDelay : 0.f;
	L.SpellUsed=true;
	if (Caster.Equipped(EDiscovery::Tablet))
		for (auto& U:L.Battle.Units) if (U.Friendly()) U.Cooldown=0;
	L.LastPower=Caster.PowerName();
	L.PowerFlash=2.2f;
	Notify(Caster.Name+TEXT("  ·  ")+L.LastPower);
	return true;
}
}
