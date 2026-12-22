#include "EW/Frontier/EWRealmAtlas.h"

namespace EW::Frontier
{
namespace
{
int GroveStrength(const FFrontUnit& U)
{
	return FMath::Min(FUnitProfile::FrontRank,U.Count())*U.Stats.Attack;
}

bool CrossesCircle(FVector2D A,FVector2D B,FVector2D Center,double Radius)
{
	const FVector2D D=B-A;
	const double T=FMath::Clamp(FVector2D::DotProduct(Center-A,D)/FMath::Max(1.,D.SizeSquared()),0.,1.);
	return (A+T*D-Center).SizeSquared()<=Radius*Radius;
}
}

void FBattlefront::ForestOrders(TArrayView<FFrontIntent> Orders)
{
	auto& M=Monsters;
	// Seed before the rewind so reversing the order of slots does not spoil a combo.
	for (int I=0;I<Units.Num();++I)
	{
		const auto& U=Units[I];
		const auto& O=Orders[I];
		if (U.Stats.Skill!=ECitySkill::Seed || O.StrikeAt<0 || !O.Opening || O.Betray) continue;
		int& Spent=M.Spent[int(U.Friendly())];
		constexpr int Bit=1<<(int(ECitySkill::Seed)-int(ECitySkill::Fold));
		if (Spent&Bit) continue;
		Spent|=Bit;
		const auto Center=Units[O.StrikeAt].At();
		M.Seeds.Add({Center,U.Friendly(),GroveStrength(U),U.Stats.Empowered ? 235. : 155.});
		M.Signal(U.At(),Center,TEXT("씨앗길"),U.Friendly());
	}
	for (int I=0;I<Units.Num();++I)
	{
		const auto& U=Units[I];
		auto& O=Orders[I];
		if (U.Stats.Skill!=ECitySkill::Backtrack || O.Betray || O.Waiting) continue;
		int& Spent=M.Spent[int(U.Friendly())];
		constexpr int Bit=1<<(int(ECitySkill::Backtrack)-int(ECitySkill::Fold));
		if (Spent&Bit) continue;
		int Walker=INDEX_NONE;
		double Best=260.*260.;
		for (int J=0;J<Units.Num();++J)
		{
			const auto& V=Units[J];
			if (U.Friendly()==V.Friendly() || V.Company==ECompany::Warlord || Orders[J].Displaced ||
				V.Distance<175.f || (V.At()-V.Branch.Start).SizeSquared()<175.*175.) continue;
			const double Distance=(V.At()-U.At()).SizeSquared();
			if (Distance<=Best) { Walker=J; Best=Distance; }
		}
		if (Walker<0) continue;
		auto& Foot=Orders[Walker];
		const auto To=Units[Walker].Branch.Start-Foot.At;
		Foot.At+=To.GetSafeNormal()*FMath::Min(To.Size(),U.Stats.Empowered ? 410. : 260.);
		Foot.Displaced=true;
		Spent|=Bit;
		O.NativeTarget=Walker;
		M.Signal(Units[Walker].At(),Foot.At,TEXT("거꾸로 난 발굽"),U.Friendly());
	}
	for (int I=0;I<Units.Num();++I)
	{
		const auto& U=Units[I];
		auto& O=Orders[I];
		if (U.Stats.Skill!=ECitySkill::Threshold || O.Betray || O.Waiting) continue;
		const int Side=int(U.Friendly());
		for (int J=0;J<Units.Num() && M.Mouths[Side]<3;++J)
		{
			const auto& V=Units[J];
			if (V.Friendly()==U.Friendly() || V.Slot<0 || V.Slot>=Slots || (M.Bitten[Side]&(1<<V.Slot))) continue;
			// Check the entire segment. A returning or harpooned enemy can pass
			// through a door without ending the step on its threshold.
			if (!CrossesCircle(V.At(),Orders[J].At,O.At,180.)) continue;
			M.Bitten[Side]|=1<<V.Slot;
			++M.Mouths[Side];
			if (O.NativeTarget==INDEX_NONE) O.NativeTarget=J;
			QueueDamage(Orders,U,J,(GroveStrength(U)+1)/2,ECitySkill::Threshold);
			Units[J].Cooldown+=U.Stats.Empowered ? 1.4f : .8f;
			M.Signal(U.At(),V.At(),TEXT("세 개의 입"),U.Friendly());
		}
	}
}

void FBattlefront::ForestBoon(TArrayView<FFrontIntent> Orders)
{
	auto& M=Monsters;
	auto Heal=[&](bool Side,FVector2D Center,double Radius,int Amount)
	{
		int Patient=INDEX_NONE,Worst=0;
		for (int I=0;I<Units.Num();++I)
		{
			const auto& U=Units[I];
			const auto& O=Orders[I];
			if (U.Friendly()!=Side || (Orders[I].At-Center).SizeSquared()>Radius*Radius) continue;
			const int Wound=U.Count()*U.Stats.Health-U.HP+O.Damage-O.Healing;
			if (Wound>Worst) { Patient=I; Worst=Wound; }
		}
		if (Patient<0) return false;
		const int Restored=FMath::Min(Amount,Worst);
		Orders[Patient].Healing+=Restored;
		Strikes.Add({Center,Orders[Patient].At,0,Side,true,0,ECompany::Regular,false,Restored,false,false,ECitySkill::Seed});
		M.Signal(Center,Orders[Patient].At,TEXT("발아"),Side);
		return true;
	};
	for (int I=M.Seeds.Num()-1;I>=0;--I)
	{
		const auto Seed=M.Seeds[I];
		bool Pollen=false;
		for (int J=0;J<Units.Num();++J)
		{
			if (Units[J].Friendly()==Seed.Allied || !Orders[J].Displaced) continue;
			if (CrossesCircle(Units[J].At(),Orders[J].At,Seed.Center,Seed.Radius)) { Pollen=true; break; }
		}
		if (Heal(Seed.Allied,Seed.Center,Pollen ? 2*Length : Seed.Radius,Seed.Power)) M.Seeds.RemoveAt(I);
	}
	if (M.Trail)
	{
		const auto Trail=M.Trail.GetValue();
		const int J=UnitAtSlot(!Trail.Allied,Trail.Slot);
		if (J==INDEX_NONE) M.Trail.Reset();
		else if (!Orders[J].Displaced && CrossesCircle(Units[J].At(),Orders[J].At,Trail.At,75.))
		{
			Units[J].Cooldown+=1.5f;
			Heal(Trail.Allied,Trail.At,2*Length,45);
			M.Signal(Trail.At,Units[J].At(),TEXT("귀로 · 재진입"),Trail.Allied);
			M.Trail.Reset();
		}
	}
	if (!M.Ready(EProvince::Grove)) return;
	for (int J=0;J<Units.Num();++J)
	{
		const auto& V=Units[J];
		if (V.Friendly() || !Orders[J].Displaced || (V.At()-Orders[J].At).SizeSquared()<100.*100.) continue;
		M.Trail=FMonsterBattle::FTrail{V.At(),true,V.Slot};
		M.Gift(EProvince::Grove,V.At());
		break;
	}
}
}
