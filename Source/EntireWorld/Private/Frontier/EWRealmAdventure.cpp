#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
void FRealm::Liberate(int City)
{
	auto& Town=Cities[City];
	auto& W=Works[City];
	if (!W.EverHeld) W.InheritedSchool=Town.Population>=Lineage::FirstTier && Lineage::Valid(Town.School);
	Town.Friendly=true;
	W.EverHeld=true;
	for (int I=0;I<HeroCount;++I) DeliverMail(Leaders[I]);
	Territory.Reveal(Town.At,3300);
	if (const auto* Sanctum=ShrineFor(City); Sanctum && !Sanctum->Taken)
		Territory.Reveal(Sanctum->At,995);
	HintWonder(Provinces.RegionOf(City));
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
	const auto Side=FRealmGlobe::Near(Leaders[0].At,Center.X).X<Center.X ? 550. : -550.;
	Newcomer.At=FRealmGlobe::Canonical(Center+FVector2D(Side,0));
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

bool FRealm::ResolveEncounter(int Hero,bool Fight)
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || EncounterHero!=Hero || !Sites.IsValidIndex(EncounterSite)) return false;
	if (Fight)
	{
		if (Sites[EncounterSite].OffersChoice() || !Leaders[Hero].Total() ||
			(Sites[EncounterSite].ExpeditionSite() && !Sites[EncounterSite].Guards)) return false;
		Transition={INDEX_NONE,false,false,Hero};
		Transition.Site=EncounterSite;
	}
	EncounterSite=EncounterHero=INDEX_NONE;
	return true;
}

void FRealm::DeployEncounter(int Hero,int Site)
{
	auto& S=Sites[Site];
	if (S.HasDepth() && DayBattle && DayBattle->Site==Site)
	{
		S.Guardians=WonderGuard(S.Wonder,++S.Chamber);
		S.Guards=S.Guardians.Total();
	}
	if (S.Belfry() && DayBattle && DayBattle->Site==Site)
	{
		S.Guardians=BellGuard(++S.BellFloor);
		S.Guards=S.Guardians.Total();
	}
	const int Count=Site==Den ? Wolves : S.Guards;
	auto& L=DayBattle.Emplace();
	L.Leader=Hero;
	L.Gate=INDEX_NONE;
	L.Site=Site;
	L.Name=S.Belfry() ? FString::Printf(TEXT("%s %d층"),*S.Name,S.BellFloor) : S.Name+TEXT(" 교전");
	L.Battle.Stage=Phase=ERoundStage::Draft;
	NoticeTime=RewardTime=0;
	DeployParty(L);
	if (S.Shrine() || S.Belfry() || S.ExpeditionSite())
	{
		DeployGuardians(L.Battle,S);
		ApplyCommander(L);
		return;
	}
	const auto Kind=S.Estate() ? S.Habitat() : S.Company;
	const auto Profile=Kind!=ECompany::Regular ? CompanyInfo(Kind).Grades[0] : Site==Den ? Wolf : FUnitProfile{18,3,82,1100};
	const auto P=FBattlefront::Formation(0,1,false,Profile.Range>150);
	L.Battle.EnemyTotal=Count;
	L.Battle.Units.Add({INDEX_NONE,1,0,ERaidKind::Raiders,Profile,float(P.X),Count*Profile.Health,float(P.Y),Count});
	L.Battle.Units.Last().Company=Site==Den ? ECompany::Wolf : Kind;
	ApplyCommander(L);
}

void FRealm::FinishEncounter(const FDefense& Fight)
{
	auto& Site=Sites[Fight.Site];
	if (Site.ExpeditionSite())
	{
		SettleWonder(Fight);
		return;
	}
	if (Site.Belfry())
	{
		SettleBelfry(Fight);
		return;
	}
	int& Count=Fight.Site==Den ? Wolves : Site.Guards;
	Count=Fight.Won ? 0 : FMath::Max(1,Fight.Survivors(false));
	if (Site.Shrine())
	{
		// A draw leaves a single defender in its original slot, just like a normal camp.
		const bool LastStand=!Fight.Won && Fight.Survivors(false)==0;
		FRealmArmy Living;
		for (const auto& U:Fight.Battle.Units)
			if (!U.Friendly()) Living.Put(U.Slot,{U.EnemyFamily,U.Tier,U.Count(),U.Company,U.Stats.School});
		if (LastStand) Living=Site.Guardians.Pick(1);
		Site.Guardians=Living;
		Count=Site.Guardians.Total();
		if (Fight.Won) TakeRelic(Fight.Leader,Site);
		return;
	}
	if (!Fight.Won) return;
	if (Site.Estate())
	{
		Leaders[Fight.Leader].Gain(1);
		return;
	}
	Site.Taken=true;
	if (Site.Camp())
	{
		Site.Recruits=CompanyLimit;
		Award(Fight.Leader,14,2,Site.Benefit+TEXT(" 가능"));
		return;
	}
	Leaders[Fight.Leader].Fang=true;
	++Tokens[2];
	Award(Fight.Leader,100,3,TEXT("늑대 송곳니   ·   부적 +1"));
}

FString FRealm::SpellName(int Index) const
{
	return Cities.IsValidIndex(Index) ? Atlas::Origin(Cities[Index].Family).Spell : TEXT("");
}

FString FRealm::SpellEffect(int Index) const
{
	return Cities.IsValidIndex(Index) ? Atlas::Origin(Cities[Index].Family).Mastery : TEXT("");
}

bool FRealm::CanStudy(int City,int Hero,int Spell) const
{
	if (Phase!=ERoundStage::Manage || !HasHero(Hero) || Visitor(City,Hero)!=Hero || !Cities.IsValidIndex(Spell)) return false;
	return !(Leaders[Hero].Spells & (1<<Spell)) && (Spell==City || (Cities[City].Population>=4 && Spell==(City+1)%Cities.Num()));
}
}
