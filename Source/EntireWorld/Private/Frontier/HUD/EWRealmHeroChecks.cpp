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
			// The last candidates can occupy any seat after the first one empties.
			int Candidate=INDEX_NONE;
			for (int Id:M.Taverns[0].Seats) if (M.CanHire(0,Id)) { Candidate=Id; break; }
			ensure(M.Interact({Obj::Town(0),Obj::Actor(I)},ERealmIntent::Hire,M.Week(),Candidate)==ERealmEffect::Done);
		}
		Hit(A::Map);
		break;
	case 11: Hit(A::HeroList); break;
	case 12:
		ensure(M.HeroCount==FHeroProfile::Count && RealmUI.Page==P::HeroList);
		Capture(TEXT("HeroList.png"));
		Hit(A::FocusHero,M.FindHero(EHeroId::Yura)); break;
	case 13:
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
	case 14:
		ensure(RealmUI.Page==P::Character && ArmoryArt && HeadwearArt && TalentsArt);
		Hit(A::HeroGifts); break;
	case 15: Capture(TEXT("HeroLevel.png")); Hit(A::Back); break;
	case 16: Hit(A::HeroGifts); break;
	case 17: Capture(TEXT("HeroReturn.png")); Hit(A::ChooseGift,1); break;
	case 18:
		ensure(M.Leaders[RealmUI.Hero].HasSecondSpell());
		Capture(TEXT("HeroTreasure.png")); Hit(A::ChooseGift,0); break;
	case 19:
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
	case 21: Capture(TEXT("HeroCharacter.png")); Hit(A::Armory); break;
	case 22:
		ensure(RealmUI.Page==P::Armory && M.Leaders[RealmUI.Hero].WornCount()==6);
		Hit(A::PickGear,int(EHeroGear::BellHood)); break;
	case 23: Capture(TEXT("HeroArmory.png")); Hit(A::WearGear,int(EHeroGear::BellHood)); break;
	case 24:
		ensure(M.Leaders[RealmUI.Hero].Wears(EHeroGear::BellHood) && !M.Leaders[RealmUI.Hero].Wears(EHeroGear::OwlMask));
		Capture(TEXT("HeroReplaced.png")); Hit(A::WearGear,int(EHeroGear::BellHood)); break;
	case 25:
		ensure(M.Leaders[RealmUI.Hero].WornCount()==5);
		Hit(A::WearGear,int(EHeroGear::BellHood)); break;
	case 26: Hit(A::Back); break;
	case 27: Hit(A::HeroBook); break;
	case 28: Hit(A::PickLesson,int(EHeroId::Serin)); break;
	case 29: Capture(TEXT("HeroBook.png")); Hit(A::PrepareSpell,int(EHeroId::Serin)); break;
	case 30:
		ensure(M.Leaders[RealmUI.Hero].Growth.Prepared==EHeroId::Serin);
		Hit(A::Back); break;
	case 31: Hit(A::Back); break;
	case 32: M.Leaders[RealmUI.Hero].Gain(3); break;
	case 33: Capture(TEXT("HeroMapReward.png")); Hit(A::HeroGifts); break;
	case 34: Hit(A::ChooseGift,0); break;
	case 35: ensure(RealmUI.Page==P::Map); break;
	case 36: Hit(A::Forecast); break;
	case 37: Hit(A::HeroList); break;
	case 38: Capture(TEXT("HeroDefenders.png")); Hit(A::FocusHero,M.FindHero(EHeroId::Yura)); break;
	case 39:
		ensure(M.Defender==M.FindHero(EHeroId::Yura) && RealmUI.Page==P::Plan);
		Capture(TEXT("HeroPlan.png"));
		RealmUI={};
		M.Round=7; M.EndDay();
		break;
	case 41:
		ensure(M.Phase==ERoundStage::Draft);
		Capture(TEXT("HeroDeploy.png"));
		Hit(A::BeginFight); break;
	case 42: Capture(TEXT("HeroDualCast.png")); Hit(A::Cast,0); break;
	case 44:
		ensure(M.Engagement().SpellUsed && M.Engagement().LastPower==TEXT("불씨 비"));
		Capture(TEXT("HeroCast.png")); break;
	case 45:
		M.Engagement().Battle.FightSeconds+=3.f;
		break;
	case 46: Hit(A::Cast,1); break;
	case 47:
		ensure(M.Engagement().LastPower==TEXT("가속") && M.Engagement().Exhausted());
		Capture(TEXT("HeroSecondCast.png"));
		break;
	case 49: UE_LOG(LogTemp,Display,TEXT("Hero HUD verified")); FPlatformMisc::RequestExit(false); break;
	}
}
