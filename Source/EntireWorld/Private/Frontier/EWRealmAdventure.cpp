#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
void FRealm::Liberate(int City)
{
	auto& Town=Cities[City];
	Town.Friendly=true;
	Territory.Reveal(Town.At,3300);
	if (Candidate()!=INDEX_NONE) JoinHero(City);
}

bool FRealm::CanHire(int City,int Hero) const
{
	return !Title && Phase==ERoundStage::Manage && !Transition.Active() && EncounterHero<0 &&
		Cities.IsValidIndex(City) && Cities[City].Friendly && Hero>=0 && Hero==Candidate() && Wealth>=HireGold;
}

void FRealm::JoinHero(int City)
{
	const int Hero=Candidate();
	auto& Newcomer=Leaders[Hero];
	const auto Center=Cities[City].At;
	const auto Side=FGlobe::Near(Leaders[0].At,Center.X).X<Center.X ? 550. : -550.;
	Newcomer.At=FGlobe::Canonical(Center+FVector2D(Side,0));
	++HeroCount;
	RewardHero=Hero;
	RewardIcon=14;
	Reward=Newcomer.Name+TEXT(" 합류");
	RewardTime=3;
}

void FRealm::Award(int Hero,int Icon,int XP,FString Text)
{
	auto& H=Leaders[Hero];
	const int Before=H.Level;
	H.Gain(XP);
	RewardHero=Hero;
	RewardIcon=Icon;
	RewardTime=3;
	Reward=MoveTemp(Text);
	Reward+=Before==H.Level ? FString::Printf(TEXT("   ·   경험치 +%d"),XP) : FString::Printf(TEXT("   ·   Lv. %d"),H.Level);
}

bool FRealm::ResolveDen(int Hero,bool Fight)
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || EncounterHero!=Hero || Sites[Den].Taken) return false;
	auto& H=Leaders[Hero];
	if (Fight && !H.Total()) return false;
	EncounterHero=-1;
	if (!Fight) return true;

	// Resolve one encounter using the same formation and combat steps as a siege.
	FDefense Skirmish;
	Skirmish.Leader=Hero;
	DeployParty(Skirmish);
	auto& Battle=Skirmish.Battle;
	const auto P=FBattlefront::Formation(0,1,false,false);
	Battle.EnemyTotal=Wolves;
	Battle.Stage=ERoundStage::Fight;
	Battle.Units.Add({INDEX_NONE,1,0,ERaidKind::Raiders,Wolf,float(P.X),Wolves*Wolf.Health,float(P.Y),Wolves});
	ApplyCommander(Skirmish);
	const auto Result=Battle.Step(60);
	H.Army={};
	for (const auto& Unit:Battle.Units)
		if (Unit.Friendly()) H.Army[Unit.Slot]={Unit.Origin,Unit.Tier,Unit.Count()};
	Wolves=Skirmish.Survivors(false);
	if (Result==EPhase::Won && H.Total())
	{
		Sites[Den].Taken=true;
		H.Fang=true;
		++Tokens[2];
		Award(Hero,100,3,TEXT("늑대 송곳니   ·   부적 +1"));
	}
	else Notify(FString::Printf(TEXT("교전 실패   ·   전사 %d명"),Battle.AlliedLosses));
	return true;
}

FString FRealm::SpellName(int Index)
{
	static const TCHAR* const Names[]={TEXT("수호의 빛"),TEXT("달의 칼날"),TEXT("진군")};
	return Names[Index];
}

FString FRealm::SpellEffect(int Index)
{
	static const TCHAR* const Effects[]={TEXT("지휘 시 아군 체력 +10%"),TEXT("지휘 시 아군 공격력 +2"),TEXT("지휘 시 공격 간격 −10%")};
	return Effects[Index];
}

bool FRealm::CanStudy(int City,int Hero,int Spell) const
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || Visitor(City,Hero)!=Hero || !Cities.IsValidIndex(Spell)) return false;
	return !(Leaders[Hero].Spells & (1<<Spell)) && (Spell==City || (Cities[City].Population>=4 && Spell==(City+1)%Cities.Num()));
}
}
