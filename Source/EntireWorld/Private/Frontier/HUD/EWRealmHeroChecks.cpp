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
			const int Candidate=M.Taverns[0].Seats[0];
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
		ensure(RealmUI.Hero==M.FindHero(EHeroId::Yura));
		Hit(A::Character); break;
	case 14:
		ensure(RealmUI.Page==P::Character);
		Capture(TEXT("HeroCharacter.png"));
		Hit(A::Back); break;
	case 15: Hit(A::Forecast); break;
	case 16: Hit(A::HeroList); break;
	case 17: Capture(TEXT("HeroDefenders.png")); Hit(A::FocusHero,M.FindHero(EHeroId::Yura)); break;
	case 18:
		ensure(M.Defender==M.FindHero(EHeroId::Yura) && RealmUI.Page==P::Plan);
		Capture(TEXT("HeroPlan.png"));
		RealmUI={};
		M.Round=7; M.EndDay();
		break;
	case 20:
		ensure(M.Phase==ERoundStage::Draft);
		Capture(TEXT("HeroDeploy.png"));
		Hit(A::BeginFight); break;
	case 21: Hit(A::Cast); break;
	case 23:
		ensure(M.Engagement().SpellUsed && M.Engagement().LastPower==TEXT("불씨 비"));
		Capture(TEXT("HeroCast.png")); break;
	case 26: UE_LOG(LogTemp,Display,TEXT("Hero HUD verified")); break;
	}
}
