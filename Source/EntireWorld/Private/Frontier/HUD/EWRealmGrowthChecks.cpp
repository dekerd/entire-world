#include "EW/Frontier/EWFrontierBoard.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING
void AEWFrontierHUD::RealmGrowthChecks()
{
	using namespace EW::Frontier;
	using Action=HUD::ERealmAction;
	using Page=HUD::ERealmPage;
	auto& M=Board->Realm.GetValue();
	static int Step=0;
	if (M.Transition.Active()) { M.Tick(4); return; }
	auto Capture=[](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false); };
	auto Hit=[&](Action Act,int Id=INDEX_NONE,int Branch=INDEX_NONE,FKey Key=EKeys::LeftMouseButton)
	{
		for (const auto& Target:RealmUI.Targets)
			if (Target.Action==Act && (Id==INDEX_NONE || Target.A==Id) && (Branch==INDEX_NONE || Target.B==Branch))
			{
				const auto Where=Target.Bounds.GetCenter();
				RealmInput(Key,Where);
				return;
			}
		ensureAlwaysMsgf(false,TEXT("City growth UI action %d/%d missing at %d"),int(Act),Id,Step);
	};
	constexpr int Guild=FCityBlueprint::Guild;
	if (FParse::Param(FCommandLine::Get(),TEXT("EWTechChecks")))
	{
		auto Button=[&](Action Act,int Node=INDEX_NONE,int Branch=INDEX_NONE)
		{
			return RealmUI.Targets.FindByPredicate([&](const auto& T)
			{
				return T.Action==Act && (Node<0 || T.A==Node) && (Branch<0 || T.B==Branch);
			});
		};
		auto CheckTree=[&]()
		{
			ensureAlways(RealmUI.Page==Page::Tech);
			int BaseCount=0;
			for (int Node:{0,1,2,3,5,7}) if (Button(Action::Node,Node)) ++BaseCount;
			ensureAlways(BaseCount==6);
			for (int Branch=0;Branch<4;++Branch)
			{
				double LastX=0,RowY=0;
				for (int Node:{4,6,8})
				{
					const auto* Card=Button(Action::Node,Node,Branch);
					if (!ensureAlways(Card)) return;
					const auto At=Card->Bounds.GetCenter();
					const int Index=RealmUI.HitIndex(At);
					ensureAlways(Index>=0 && Card==&RealmUI.Targets[Index] && At.X>LastX && (!RowY || At.Y==RowY));
					if (const auto* Prev=Branch ? Button(Action::Node,Node,Branch-1) : nullptr)
						ensureAlways(Prev->Bounds.Max.Y<Card->Bounds.Min.Y);
					LastX=At.X;
					RowY=At.Y;
				}
			}
		};
		++Step;
		if (Step>=21 && Step<=33)
		{
			CheckTree();
			const int N=Step-21;
			if (N>0)
			{
				ensureAlways(RealmUI.Node==4+2*((N-1)%3) && RealmUI.School==(N-1)/3 &&
					M.Cities[0].School<0 && M.Wealth==77 && M.Tokens[1]==1 && M.Works[0].Building<0);
				if (RealmUI.School==2) ensureAlways(!Button(Action::Build));
			}
			if (N==7) Capture(TEXT("Tree03Ritual.png"));
			if (N==12) Capture(TEXT("Tree04Relic.png"));
			else Hit(Action::Node,4+2*(N%3),N/3,N%2 ? EKeys::RightMouseButton : EKeys::LeftMouseButton);
			return;
		}
		switch (Step)
		{
		case 2:
		{
			const auto& Map=Board->Session.View();
			M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
			RealmUI={}; RealmUI.FocusTown=true; FogRevision=0;
			break;
		}
		case 4: Hit(Action::OpenCity); break;
		case 6: Hit(Action::Tech); break;
		case 8: CheckTree(); Hit(Action::Build,1); break;
		case 10: Hit(Action::Tech); break;
		case 12:
			CheckTree();
			ensureAlways(M.Works[0].Has(1) && !M.Works[0].Has(2) && RealmUI.Node==2);
			Capture(TEXT("Tree01Branford.png")); Hit(Action::Build,2); break;
		case 14: Hit(Action::Tech); break;
		case 16: Hit(Action::Build,3); break;
		case 18: Hit(Action::Tech); break;
		case 20:
			CheckTree();
			ensureAlways(RealmUI.Node==4 && RealmUI.School==INDEX_NONE && !Button(Action::Build));
			Capture(TEXT("Tree02Choice.png")); break;
		case 34: Hit(Action::Node,4,1,EKeys::RightMouseButton); break;
		case 35:
			ensureAlways(RealmUI.Node==4 && RealmUI.School==1 && M.Cities[0].School<0 && Button(Action::Build,4,1));
			Hit(Action::Node,4,1); break;
		case 37:
			ensureAlways(RealmUI.Node==4 && RealmUI.School==1 && M.Cities[0].School<0 && M.Wealth==77 && M.Tokens[1]==1);
			Capture(TEXT("Tree05Faith.png")); Hit(Action::Build,4,1); break;
		case 39:
			ensureAlways(M.Wealth==37 && M.Tokens[1]==0 && M.Tokens[0]==2 && M.Tokens[3]==3 &&
				M.Cities[0].School==1 && M.Cities[1].School==INDEX_NONE && M.Works[0].Building==4);
			Hit(Action::Tech); break;
		case 41:
			CheckTree(); ensureAlways(RealmUI.Node==4 && RealmUI.School==1);
			Capture(TEXT("Tree06Building.png")); Hit(Action::Back); break;
		case 43: Hit(Action::Map); break;
		case 45: Hit(Action::EndDay); break;
		case 46: RealmUI.FocusTown=true; break;
		case 47: Hit(Action::OpenCity); break;
		case 49: Hit(Action::Tech); break;
		case 51:
			CheckTree();
			ensureAlways(M.Cities[0].Population==3 && M.Works[0].Has(4) && Button(Action::Build,5,1));
			Capture(TEXT("Tree07FaithBuilt.png")); Hit(Action::Node,6,3); break;
		case 53:
			CheckTree();
			ensureAlways(!Button(Action::Build) && RealmUI.School==3 && M.Cities[0].School==1);
			Capture(TEXT("Tree08Locked.png")); Hit(Action::Node,5); break;
		case 55:
			ensureAlways(RealmUI.School==INDEX_NONE && Button(Action::Build,5,1));
			Hit(Action::Build,5,1); break;
		case 57:
			ensureAlways(M.Cities[0].School==1 && M.Works[0].Building==5);
			RealmUI={}; RealmUI.City=M.Provinces.Slot(EProvince::Ocean,1);
			M.Works[RealmUI.City].Garrison={}; M.Liberate(RealmUI.City); M.RewardTime=0;
			RealmUI.Page=Page::City; break;
		case 59: Hit(Action::Tech); break;
		case 61: CheckTree(); Hit(Action::Node,8,1); break;
		case 63:
			ensureAlways(RealmUI.Node==8 && RealmUI.School==1);
			Capture(TEXT("Tree09Harbor.png")); break;
		case 64:
			Hit(Action::Node,6,(M.Cities[RealmUI.City].School+1)%Lineage::Schools,EKeys::RightMouseButton);
			break;
		case 65:
			ensureAlways(!Button(Action::Build) && M.CanAdopt(RealmUI.City,RealmUI.School));
			Capture(TEXT("Tree10Inherited.png")); break;
		default:
		{
			// Show each real city's four landmarks side by side for the label audit.
			const int Town=Step-66;
			if (Town<0) break;
			if (Town>0) CheckTree();
			if (Town==M.Cities.Num())
			{
				UE_LOG(LogTemp,Display,TEXT("CITY-TREE 6 shared, 4 x 3 branch targets in %d cities; both mouse buttons, construction and conquest passed"),Town);
				FPlatformMisc::RequestExit(false);
				break;
			}
			RealmUI.City=Town;
			if (!M.Cities[Town].Friendly) M.Liberate(Town);
			RealmUI.PreviewBuilding(8,Town%Lineage::Schools);
			break;
		}
		}
		return;
	}
	// Capture a normal opening at 20 fps. Drive the same hit targets as a player.
	if (FParse::Param(FCommandLine::Get(),TEXT("EWCityReel")))
	{
		const int Frame=++Step-6;
		if (Frame==-4)
		{
			const auto& Map=Board->Session.View();
			M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
			FogRevision=0;
			RealmUI={};
			RealmUI.FocusTown=true;
		}
		if (Frame==-2) Hit(Action::OpenCity);
		if (Frame<0) return;
		if (Frame>=260)
		{
			ensure(M.Works[0].Has(1) && M.Works[0].Has(2) && M.Works[0].Has(Guild) && M.Round==1);
			UE_LOG(LogTemp,Display,TEXT("CITY-REEL 260 frames, real first-day budget, three construction cues"));
			FPlatformMisc::RequestExit(false);
			return;
		}
		Capture(*FString::Printf(TEXT("CityMotion%03d.png"),Frame));
		if (Frame==19) Hit(Action::Landmark,1);
		if (Frame==43) Hit(Action::Build,1);
		if (Frame==92) Hit(Action::Landmark,2);
		if (Frame==112) Hit(Action::Build,2);
		if (Frame==161) Hit(Action::Landmark,Guild);
		if (Frame==184) Hit(Action::Build,Guild);
		if (Frame==234) Hit(Action::Lots);
		if (Frame==44 || Frame==113 || Frame==185)
			UE_LOG(LogTemp,Display,TEXT("CITY-CHIME frame %d time %.3f"),Frame,GetWorld()->GetTimeSeconds());
		return;
	}
	switch (++Step)
	{
	case 2:
	{
		const auto& Map=Board->Session.View();
		M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
		FogRevision=0;
		RealmUI={};
		RealmUI.FocusTown=true;
		break;
	}
	case 4: Hit(Action::OpenCity); break;
	case 6:
		ensure(RealmUI.Page==Page::City && RealmUI.RevealNode<0 && M.Works[0].Built==1);
		Capture(TEXT("Growth01Start.png")); Hit(Action::Landmark,1); break;
	case 8:
		ensure(RealmUI.Page==Page::Tech && RealmUI.Node==1);
		Capture(TEXT("Growth02Technology.png")); Hit(Action::Build,1); break;
	case 10:
		ensure(RealmUI.Page==Page::City && RealmUI.RevealNode==1 && !M.Works[0].Unseen);
		RealmUI.RevealStart=GetWorld()->GetTimeSeconds()-.29;
		break;
	case 11: Capture(TEXT("Growth03Raising.png")); break;
	case 12: RealmUI.RevealStart=GetWorld()->GetTimeSeconds()-.85; break;
	case 13:
		Capture(TEXT("Growth04Windmill.png")); Hit(Action::Landmark,1);
		ensure(RealmUI.Page==Page::Tech && RealmUI.Node==1); break;
	case 15: Hit(Action::Back); break;
	case 16:
		RealmUI.RevealStart=0;
		Hit(Action::Landmark,2); break;
	case 18: Hit(Action::Build,2); break;
	case 20: Hit(Action::Tech); break;
	case 22: Hit(Action::Guilds); break;
	case 24:
		ensure(RealmUI.Page==Page::Guilds);
		Capture(TEXT("Growth05Guilds.png")); Hit(Action::Build,Guild); break;
	case 26:
		ensure(M.GuildCraft(0)==EGuild::Settlers && M.Yield(0).Growth==9);
		Hit(Action::Tech); break;
	case 28: Hit(Action::Node,4,0); break;
	case 30: Hit(Action::Build,4); break;
	case 32:
		ensure(M.Works[0].Building==4 && M.Works[0].BuildLeft==1 && !M.Works[0].Has(4));
		Capture(TEXT("Growth06Site.png")); Hit(Action::Map); break;
	case 34: Hit(Action::EndDay); break;
	case 36:
		ensure(M.Works[0].Has(4) && M.Works[0].Unseen==(1<<4));
		RealmUI.FocusTown=true;
		break;
	case 38: Hit(Action::OpenCity); break;
	case 40:
		ensure(RealmUI.RevealNode==4 && !M.Works[0].Unseen);
		RealmUI.RevealStart=GetWorld()->GetTimeSeconds()-.88; break;
	case 41:
		Capture(TEXT("Growth07Observatory.png")); Hit(Action::Map); break;
	case 43:
		// Use the normal first-day budget through the academy. Later poses isolate the late game.
		M.Wealth=1000;
		M.Tokens[0]=4;
		M.Works[1].Garrison={};
		M.Liberate(1); M.RewardTime=0;
		RealmUI={}; RealmUI.City=1; RealmUI.Page=Page::City;
		break;
	case 45:
		ensure(M.Works[1].Built==7 && RealmUI.RevealNode==INDEX_NONE && M.Works[1].Original(2));
		Hit(Action::Lots); break;
	case 47: Capture(TEXT("Growth08Moonwell.png")); Hit(Action::Landmark,2); break;
	case 49:
		ensure(RealmUI.Node==2 && RealmUI.Page==Page::Tech);
		Capture(TEXT("Growth09Inherited.png")); Hit(Action::Guilds); break;
	case 51: Hit(Action::Build,Guild+1); break;
	case 53: Hit(Action::Landmark,Guild+1); break;
	case 55:
		ensure(RealmUI.Page==Page::Guilds && M.GuildCraft(1)==EGuild::Focus);
		Hit(Action::Pact,0); break;
	case 57:
		ensure(M.Partner(0)==1 && M.Partner(1)==0);
		Capture(TEXT("Growth10Pact.png")); Hit(Action::Back); break;
	case 59:
		M.Works[2].Garrison={}; M.Liberate(2);
		RealmUI={}; RealmUI.City=2; RealmUI.Page=Page::City;
		break;
	case 61:
		Capture(TEXT("Growth11Stonecrest.png"));
		ensure(M.Construct(2,Guild+1,0) && !M.Works[2].Has(Guild+1));
		M.EndDay(); M.Tick(1); break;
	case 63:
		ensure(M.GuildCraft(2)==EGuild::Alloy && RealmUI.RevealNode==Guild+1);
		RealmUI.RevealStart=GetWorld()->GetTimeSeconds()-.84; break;
	case 64: Capture(TEXT("Growth12Foundry.png")); break;
	case 66:
	{
		for (const int Node:{3,5,6,7,8,int(EDistrict::Granary)})
		{
			M.Works[0].Offered=true;
			ensure(M.Construct(0,Node,0));
			for (int Day=0;Day<3 && M.Works[0].Building>=0;++Day)
			{
				M.Round=1;
				M.EndDay();
				M.Tick(1);
			}
		}
		while (M.Works[0].RevealBuilding()!=INDEX_NONE) {}
		RealmUI={}; RealmUI.Page=Page::City;
		break;
	}
	case 68: Capture(TEXT("Growth13Capital.png")); Hit(Action::Lots); break;
	case 70:
		ensure(M.Cities[0].Population==5);
		Capture(TEXT("Growth14Labels.png"));
		break;
	case 72:
	{
		const auto& Map=Board->Session.View();
		M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
		RealmUI={}; RealmUI.Page=Page::City;
		break;
	}
	case 74: Hit(Action::FieldOffice); break;
	case 76:
		ensure(RealmUI.Page==Page::FieldOffice && RealmUI.FieldSite==INDEX_NONE);
		Capture(TEXT("Growth15Outskirts.png")); Hit(Action::Develop,int(EDevelopment::Produce)); break;
	case 78:
		ensure(M.Works[0].Crew.Active() && M.Works[0].Available()==15);
		Capture(TEXT("Growth16Working.png")); Hit(Action::Map); break;
	case 80:
		M.Works[0].Garrison={}; M.EndDay(); M.Tick(1); break;
	case 82:
		ensure(M.RaidPreview().Result==EOutskirtsResult::Grain);
		Capture(TEXT("Growth17Alert.png")); Hit(Action::RaidWatch); break;
	case 84:
		ensure(RealmUI.Page==Page::FieldOffice && RealmUI.InCity());
		Capture(TEXT("Growth18Readiness.png")); Hit(Action::Back);
		ensure(RealmUI.Page==Page::Map); break;
	case 86:
		M.EndDay(); M.Tick(1);
		ensure(M.RaidPreview().Result==EOutskirtsResult::Grain);
		break;
	case 88:
		M.EndDay(); M.Tick(1); break;
	case 90:
		ensure(M.LastOutskirts.Result==EOutskirtsResult::Grain);
		Capture(TEXT("Growth19Raid.png"));
		break;
	case 92:
		M.Tick(4); RealmUI={}; RealmUI.Page=Page::City;
		break;
	case 94:
		ensure(M.Works[0].Outskirts.Level==1 && M.Works[0].Available()>20 &&
			RealmUI.RevealLand && !M.Works[0].NewOutskirts);
		RealmUI.RevealStart=GetWorld()->GetTimeSeconds()-.89; break;
	case 95: Capture(TEXT("Growth20Harvest.png")); Hit(Action::FieldOffice); break;
	case 96:
		Capture(TEXT("Growth21Upgrade.png")); Hit(Action::Back); break;
	case 98:
		ensure(RealmUI.Page==Page::City);
		Hit(Action::Skyline); break;
	case 100:
		ensure(RealmUI.Page==Page::Skyline);
		Capture(TEXT("Growth22Story.png")); Hit(Action::Back); break;
	case 102:
		ensure(RealmUI.Page==Page::City);
		Hit(Action::Tech); break;
	case 104: Hit(Action::Node,4,2); break;
	case 106:
		ensure(RealmUI.Node==4 && RealmUI.School==2 && M.Cities[0].School<0);
		Capture(TEXT("Growth23School.png")); break;
	case 108:
		M.Territory.Reveal(M.Cities[1].At,3000);
		RealmUI={}; RealmUI.Page=Page::City; RealmUI.City=1;
		break;
	case 110:
		ensure(!M.Cities[1].Friendly && RealmUI.Targets.ContainsByPredicate([](const auto& Item){return Item.Action==Action::Ledger;}) &&
			!RealmUI.Targets.ContainsByPredicate([](const auto& Item)
		{
			return Item.Action==Action::Build || Item.Action==Action::Tech || Item.Action==Action::Guilds ||
				Item.Action==Action::Pact || Item.Action==Action::Develop || Item.Action==Action::Landmark;
		}));
		Capture(TEXT("Growth24BeforeConquest.png")); break;
	case 112:
	{
		const auto& Map=Board->Session.View();
		M=FRealm(Map.Towns(),Map.Camps(),ERealmStart::NewGame,310);
		RealmUI={};
		M.Works[0].Garrison={};
		M.EndDay(); M.Tick(1);
		M.EndDay(); M.Tick(1);
		break;
	}
	case 114: Hit(Action::RaidWatch); break;
	case 116:
		ensure(RealmUI.Page==Page::FieldOffice && M.RaidPreview().Shortfall()==3);
		Capture(TEXT("Growth25UnderAttack.png")); Hit(Action::MusterWatch,3); break;
	case 118:
		ensure(M.Guard(0)==3 && !M.RaidPreview().Shortfall() && M.RaidPreview().Result==EOutskirtsResult::Protected);
		Capture(TEXT("Growth26Guarded.png")); Hit(Action::Back); break;
	case 120:
		ensure(RealmUI.Page==Page::Map);
		[[fallthrough]];
	case 124:
	case 128:
	{
		const EProvince Province=Step==120 ? EProvince::Ocean : Step==124 ? EProvince::Grove : EProvince::Foundry;
		const int City=M.Provinces.Slot(Province,Province==EProvince::Foundry ? 0 : 1);
		if (!ensure(M.Cities.IsValidIndex(City) && M.Cities[City].Family==M.Provinces.OriginAt(City))) return;
		M.Works[City].Garrison={};
		M.Liberate(City); M.RewardTime=0;
		RealmUI={}; RealmUI.Page=Page::City; RealmUI.City=City;
		break;
	}
	case 122:
	case 126:
	case 130:
		ensure(RealmUI.Page==Page::City && RealmUI.RevealNode<0 && M.Works[RealmUI.City].Original(2));
		Capture(Step==122 ? TEXT("Growth27Harbor.png") : Step==126 ? TEXT("Growth28Grove.png") : TEXT("Growth29Caldera.png"));
		break;
	case 132:
		UE_LOG(LogTemp,Display,TEXT("CITY-GROWTH cityscape, guilds, cooperation, outskirts, raid and inherited landmarks passed"));
		FPlatformMisc::RequestExit(false);
		break;
	}
}
#else
void AEWFrontierHUD::RealmGrowthChecks() {}
#endif
