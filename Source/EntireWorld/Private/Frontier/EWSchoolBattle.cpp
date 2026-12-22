#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
const FFrontUnit* FBattlefront::InSlot(bool Allied,int Slot) const
{
	const int Index=UnitAtSlot(Allied,Slot);
	return Index==INDEX_NONE ? nullptr : &Units[Index];
}

void FBattlefront::BindSchools(TConstArrayView<FSchoolLink> Links)
{
	check(Arts.IsEmpty());
	for (const auto& Link:Links)
	{
		for (int Index=0;Index<int(ETactic::Count);++Index)
		{
			const auto Technique=ETactic(Index);
			if (!Link.Active(Technique)) continue;
			auto& Art=Arts.Add_GetRef({Link,Technique});
			if (Technique!=ETactic::Aegis) continue;
			for (auto& U:Units)
			{
				if (U.Friendly()!=Link.Allied || U.Slot!=Link.Partner) continue;
				Art.Amount=12*Link.Strength;
				U.Barrier+=Art.Amount;
				Art.Uses=1;
				Art.Flash=.85f;
				break;
			}
		}
	}
}

// Compare the previewed targets before any unit moves. The volley is a single spell,
// so a guest's melee thorns, frost, first-strike multiplier or splash cannot propagate.
void FBattlefront::ApplyOpening(TArrayView<FFrontIntent> Orders)
{
	for (auto& Art:Arts)
	{
		if (Art.Art!=ETactic::Refraction || Art.Uses) continue;
		const auto& L=Art.Link;
		const auto* Mentor=InSlot(L.Allied,L.Mentor);
		const auto* Partner=InSlot(L.Allied,L.Partner);
		if (!Mentor || !Partner) continue;
		const int Other=TargetFor(*Mentor), Main=TargetFor(*Partner);
		if (Other<0 || Main<0 || Main==Other) continue;
		const int Power=Partner->Stats.Attack*FMath::Min(Partner->Count(),FUnitProfile::FrontRank);
		Art.Amount=FMath::Min((Power*3+2)/5,12*L.Strength);
		Art.Uses=1;
		Art.Flash=.85f;
		auto Spell=*Mentor;
		Spell.Stats.Range=int(FFrontUnit::FarShot);
		Spell.Company=ECompany::Astronomer;
		QueueDamage(Orders,Spell,Other,Art.Amount,ECitySkill::None);
	}
}

void FBattlefront::ApplyPossession()
{
	for (auto& Art:Arts)
	{
		Art.Flash=FMath::Max(0.f,Art.Flash-TickTime);
		if (Art.Art!=ETactic::Possession) continue;
		const auto& L=Art.Link;
		// Enemy casualties already settled in earlier simultaneous hits. Save unused time for the next attack.
		const int Credit=600*FMath::Min(L.Strength,L.Allied ? EnemyLosses : AlliedLosses)-Art.Amount;
		if (Credit<=0 || !InSlot(L.Allied,L.Mentor)) continue;
		for (auto& U:Units)
		{
			if (U.Friendly()!=L.Allied || U.Slot!=L.Partner || U.Cooldown<=TickTime) continue;
			const int Saved=FMath::Min(Credit,FMath::RoundToInt((U.Cooldown-TickTime)*1000));
			if (!Saved) break;
			U.Cooldown-=Saved*.001f;
			Art.Amount+=Saved;
			++Art.Uses;
			Art.Flash=.85f;
			break;
		}
	}
}

void FBattlefront::ApplyChorus(const FFrontUnit& Singer,FSchoolAction& Art,TArrayView<FFrontIntent> Orders)
{
	TArray<int,TInlineAllocator<Slots>> Friends;
	for (int J=0;J<Units.Num();++J)
		if (Units[J].Friendly()==Singer.Friendly() && (Units[J].At()-Singer.At()).SizeSquared()<=225.*225.) Friends.Add(J);
	Friends.Sort([&](int A,int B){
		const auto X=(Units[A].At()-Singer.At()).SizeSquared(),Y=(Units[B].At()-Singer.At()).SizeSquared();
		return X==Y ? Units[A].Slot<Units[B].Slot : X<Y;
	});
	const int Cover=6*Art.Link.Strength;
	for (int I=0;I<FMath::Min(3,Friends.Num());++I)
	{
		Orders[Friends[I]].BarrierGrant+=Cover;
		Art.Amount+=Cover;
	}
	++Art.Uses;
	Art.Flash=.85f;
}

int FBattlefront::SupportAttack(const FFrontUnit& Attacker,int Target,int Power,TArrayView<FFrontIntent> Orders)
{
	int Extra=0;
	for (auto& Art:Arts)
	{
		const auto& L=Art.Link;
		if (Attacker.Friendly()!=L.Allied || Attacker.Slot!=L.Partner) continue;
		if (Art.Uses && Art.Art!=ETactic::Offering) continue;
		const auto* Mentor=InSlot(L.Allied,L.Mentor);
		if (!Mentor) continue;
		int Bonus=0;
		switch (Art.Art)
		{
		case ETactic::Focus:
			if (TargetFor(*Mentor)!=Target) continue;
			Bonus=FMath::Min(Power,9*L.Strength);
			Extra+=Bonus;
			break;
		case ETactic::Chorus:
			if (Attacker.HasStruck) ApplyChorus(Attacker,Art,Orders);
			continue;
		case ETactic::Offering:
		{
			const int Souls=FMath::Min(L.Strength,L.Allied ? AlliedLosses : EnemyLosses)-Art.Spent;
			if (Souls<=0) continue;
			Art.Spent+=Souls;
			Bonus=Souls*10;
			Extra+=Bonus;
			break;
		}
		default: continue;
		}
		++Art.Uses;
		Art.Flash=.85f;
		Art.Amount+=Bonus;
	}
	return Extra;
}
}
