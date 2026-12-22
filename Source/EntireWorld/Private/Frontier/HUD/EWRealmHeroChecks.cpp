#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "UnrealClient.h"

using namespace EW::Frontier;

void AEWFrontierHUD::RealmHeroChecks()
{
	using namespace EW::Frontier::HUD;
	using A=ERealmAction;
	using P=ERealmPage;
	using Obj=FRealmObject;
	auto& M=Board->Realm.GetValue();
	static int Frame=0;
	if (M.Transition.Active()) { M.Tick(3); return; }
	auto Hit=[&](A Action,int Value=INDEX_NONE)
	{
		for (const auto& T:RealmUI.Targets) if (T.Action==Action && (Value<0 || T.A==Value))
		{
			const auto Point=T.Bounds.GetCenter();
			RealmInput(EKeys::LeftMouseButton,Point);
			return;
		}
		ensureAlwaysMsgf(false,TEXT("Hero action %d missing at frame %d"),int(Action),Frame);
	};
	auto Capture=[](const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
	};
	auto CheckPart=[&](EKitSlot Part)
	{
		ensure(RealmUI.Page==P::GearIndex && RealmUI.PartPick==int(Part));
		for (int I=0;I<int(EHeroGear::Count);++I)
		{
			const bool Here=RealmUI.Targets.ContainsByPredicate([I](const auto& T){return T.Action==A::BrowseGear && T.A==I;});
			ensure(Here==(FHeroCard::Slot(EHeroGear(I))==Part));
		}
	};
	const auto& Map=Board->Session.View();
	switch (++Frame)
	{
	case 2:
		M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
		RealmUI={};
		RealmUI.Page=P::City;
		FogRevision=0;
		break;
	case 4: Hit(A::Tavern); break;
	case 5:
		ensure(RealmUI.Page==P::Tavern && HeroFaces);
		Capture(TEXT("HeroCandidates.png"));
		Hit(A::Hire,M.Taverns[0].Seats[1]); break;
	case 6:
		ensure(M.HeroCount==2 && RealmUI.ActiveHero==1 && M.Visitor(0,1)==1);
		Capture(TEXT("HeroHired.png"));
		Hit(A::Tavern); break;
	case 7:
		Capture(TEXT("HeroVacancy.png"));
		Hit(A::Hire,M.Taverns[0].Seats[2]); break;
	case 8:
		ensure(M.HeroCount==3 && RealmUI.ActiveHero==2);
		Hit(A::PickVisitor); break;
	case 9:
		ensure(RealmUI.ActiveHero==1);
		M.Wealth=2500;
		for (int I=M.HeroCount;I<FHeroProfile::Count;++I)
		{
			const int Candidate=M.Taverns[0].FirstCandidate();
			ensure(M.Interact({Obj::Town(0),Obj::Actor(I)},ERealmIntent::Hire,M.Week(),Candidate)==ERealmEffect::Done);
		}
		Hit(A::Map);
		break;
	case 10:
		ensure(FRealmVisitors(M).AtTown(0)==FHeroProfile::Count-1);
		Hit(A::CityHeroes,0); break;
	case 11:
		ensure(RealmUI.ListTown==0 && RealmUI.Page==P::HeroList);
		for (int I=0;I<M.HeroCount;++I)
		{
			const bool Visible=RealmUI.Targets.ContainsByPredicate([I](const auto& T){return T.Action==A::FocusHero && T.A==I;});
			ensure(Visible==M.IsVisitor(0,I));
		}
		Capture(TEXT("HeroGuests.png")); Hit(A::FocusHero,M.FindHero(EHeroId::Yura)); break;
	case 12:
		ensure(RealmUI.Page==P::Map && RealmUI.Hero==M.FindHero(EHeroId::Yura) && RealmUI.ListTown==INDEX_NONE);
		Capture(TEXT("HeroVisitors.png")); Hit(A::HeroList); break;
	case 13:
		ensure(M.HeroCount==FHeroProfile::Count && RealmUI.Page==P::HeroList);
		ensure(RealmUI.Targets.ContainsByPredicate([](const auto& T){return T.Action==A::FocusHero && T.A==0;}));
		Capture(TEXT("HeroList.png"));
		Hit(A::FocusHero,M.FindHero(EHeroId::Yura)); break;
	case 14:
	{
		ensure(RealmUI.Hero==M.FindHero(EHeroId::Yura));
		auto& H=M.Leaders[RealmUI.Hero];
		H.Army.Put(0,{0,3,7});
		H.Army.Put(1,{1,3,6,ECompany::Alchemist});
		H.Army.Put(2,{2,2,5,ECompany::Warden});
		H.Relics=4; H.Spells=3;
		H.Gain(3);
		H.Growth.Add(EHeroSource::Keep,H.Level);
		Hit(A::Character);
		break;
	}
	case 15:
		ensure(RealmUI.Page==P::Character && ArmoryArt && HeadwearArt && TalentsArt);
		Hit(A::HeroGifts); break;
	case 16: Capture(TEXT("HeroLevel.png")); Hit(A::Back); break;
	case 17: Hit(A::HeroGifts); break;
	case 18: Capture(TEXT("HeroReturn.png")); Hit(A::ChooseGift,1); break;
	case 19:
		ensure(M.Leaders[RealmUI.Hero].HasSecondSpell());
		Capture(TEXT("HeroTreasure.png")); Hit(A::ChooseGift,0); break;
	case 20:
	{
		auto& H=M.Leaders[RealmUI.Hero];
		ensure(RealmUI.Page==P::Character && H.Growth.Pending.IsEmpty() && H.WornCount()==1);
		for (auto Gear:{EHeroGear::OwlMask,EHeroGear::WolfMantle,EHeroGear::SailorBoots,EHeroGear::Watch,
			EHeroGear::EchoBell,EHeroGear::RedHelm,EHeroGear::BellHood,EHeroGear::SpiritStaff,EHeroGear::GateShield,
			EHeroGear::DarkMail,EHeroGear::Crescent,EHeroGear::ShadowBoots,EHeroGear::Fang,EHeroGear::Purse})
			H.Receive(Gear);
		for (int I:{0,4,7,9}) H.Receive(FHeroCard::Find(EDiscovery(I)));
		H.Growth.Spells|=(1u<<int(EHeroId::Serin))|(1u<<int(EHeroId::Vian))|(1u<<int(EHeroId::Leon));
		H.Growth.Prepared=EHeroId::Vian;
		H.Growth.Ranks[int(EHeroTalent::Scout)]=1;
		H.Growth.Ranks[int(EHeroTalent::Unity)]=2;
		H.Growth.Ranks[int(EHeroTalent::Drums)]=1;
		break;
	}
	case 22: Capture(TEXT("HeroCharacter.png")); Hit(A::Armory); break;
	case 23:
		ensure(RealmUI.Page==P::Armory && M.Leaders[RealmUI.Hero].WornCount()==6);
		Hit(A::PickGear,int(EHeroGear::BellHood)); break;
	case 24: Capture(TEXT("HeroArmory.png")); Hit(A::WearGear,int(EHeroGear::BellHood)); break;
	case 25:
		ensure(M.Leaders[RealmUI.Hero].Wears(EHeroGear::BellHood) && !M.Leaders[RealmUI.Hero].Wears(EHeroGear::OwlMask));
		Capture(TEXT("HeroReplaced.png")); Hit(A::WearGear,int(EHeroGear::BellHood)); break;
	case 26:
		ensure(M.Leaders[RealmUI.Hero].WornCount()==5);
		Hit(A::GearIndex,int(EKitSlot::Helm)); break;
	case 27:
		CheckPart(EKitSlot::Helm);
		Hit(A::BrowseGear,int(EHeroGear::GearCrown)); break;
	case 28:
		ensure(RealmUI.CatalogPick==int(EHeroGear::GearCrown) && !RealmUI.Targets.ContainsByPredicate([](const auto& T)
		{
			return T.Action==A::InspectOwned || T.Action==A::WearGear || T.Action==A::LocateGear;
		}));
		Capture(TEXT("HeroCatalog.png")); Hit(A::GearIndex,int(EKitSlot::Weapon)); break;
	case 29: CheckPart(EKitSlot::Weapon); Hit(A::GearIndex,int(EKitSlot::Armor)); break;
	case 30: CheckPart(EKitSlot::Armor); Hit(A::GearIndex,int(EKitSlot::Boots)); break;
	case 31: CheckPart(EKitSlot::Boots); Hit(A::GearIndex,int(EKitSlot::Charm)); break;
	case 32:
		CheckPart(EKitSlot::Charm);
		Capture(TEXT("HeroCharms.png")); Hit(A::GearIndex,int(EKitSlot::Offhand)); break;
	case 33:
		CheckPart(EKitSlot::Offhand);
		Hit(A::BrowseGear,int(EHeroGear::EchoBell)); break;
	case 34: Hit(A::InspectOwned,int(EHeroGear::EchoBell)); break;
	case 35:
		ensure(RealmUI.Page==P::Armory && RealmUI.GearPick==int(EHeroGear::EchoBell) &&
			M.Leaders[RealmUI.Hero].WornCount()==5);
		Hit(A::PickGear,int(EHeroGear::BellHood)); break;
	case 36: Hit(A::WearGear,int(EHeroGear::BellHood)); break;
	case 37: Hit(A::Back); break;
	case 38: Hit(A::HeroBook); break;
	case 39: Hit(A::PickLesson,int(EHeroId::Serin)); break;
	case 40: Capture(TEXT("HeroBook.png")); Hit(A::PrepareSpell,int(EHeroId::Serin)); break;
	case 41:
		ensure(M.Leaders[RealmUI.Hero].Growth.Prepared==EHeroId::Serin);
		Hit(A::Back); break;
	case 42: Hit(A::Back); break;
	case 43: M.Leaders[RealmUI.Hero].Gain(3); break;
	case 44: Capture(TEXT("HeroMapReward.png")); Hit(A::HeroGifts); break;
	case 45: Hit(A::ChooseGift,0); break;
	case 46: ensure(RealmUI.Page==P::Map); break;
	case 47: Hit(A::Forecast); break;
	case 48: Hit(A::HeroList); break;
	case 49: Capture(TEXT("HeroDefenders.png")); Hit(A::FocusHero,M.FindHero(EHeroId::Yura)); break;
	case 50:
		ensure(M.Defender==M.FindHero(EHeroId::Yura) && RealmUI.Page==P::Plan);
		Capture(TEXT("HeroPlan.png"));
		RealmUI={};
		M.Round=7; M.EndDay();
		break;
	case 52:
		ensure(M.Phase==ERoundStage::Draft);
		Capture(TEXT("HeroDeploy.png"));
		Hit(A::BeginFight); break;
	case 53: Capture(TEXT("HeroDualCast.png")); Hit(A::Cast,0); break;
	case 55:
		ensure(M.Engagement().SpellUsed && M.Engagement().LastPower==TEXT("불씨 비"));
		Capture(TEXT("HeroCast.png")); break;
	case 56:
		M.Engagement().Battle.FightSeconds+=3.f;
		break;
	case 57: Hit(A::Cast,1); break;
	case 58:
		ensure(M.Engagement().LastPower==TEXT("가속") && M.Engagement().Exhausted());
		Capture(TEXT("HeroSecondCast.png"));
		break;
	case 60:
	{
		M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
		RealmUI={};
		RealmUI.Hero=0; RealmUI.Page=P::Armory;
		const int Site=M.GearSite(FHeroCard::Find(EDiscovery::Beacon));
		if (ensure(M.Sites.IsValidIndex(Site))) M.Territory.Reveal(M.Sites[Site].At,600);
		FogRevision=0;
		break;
	}
	case 61: Hit(A::GearIndex,int(EKitSlot::Offhand)); break;
	case 62: Hit(A::BrowseGear,int(FHeroCard::Find(EDiscovery::Beacon))); break;
	case 63:
		Capture(TEXT("HeroLocate.png")); Hit(A::LocateGear,int(FHeroCard::Find(EDiscovery::Beacon))); break;
	case 64:
		ensure(RealmUI.Page==P::Map && RealmUI.Site==M.GearSite(FHeroCard::Find(EDiscovery::Beacon)) &&
			M.Leaders[0].Remaining==0 && M.Leaders[0].Site==INDEX_NONE && M.Leaders[0].WornCount()==0);
		Capture(TEXT("HeroLocated.png")); break;
	case 65: UE_LOG(LogTemp,Display,TEXT("Hero HUD verified")); FPlatformMisc::RequestExit(false); break;
	}
}
