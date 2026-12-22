#include "EWHUDViews.h"
#include "EW/Frontier/EWFrontierBoard.h"
#include "EWHUDStyle.h"
#include "EWFrontier.hpp"

namespace EW::Frontier::HUD
{
FString RouteLabel(const FMatch& M,int32 From,int32 To)
{
	const auto& Dest = M.Towns()[To];
	if (M.Map().Known(Dest.At)) return Dest.Name;
	const auto Heading = FGlobe::Heading(M.Towns()[From].At,Dest.At);
	const int Sector = FMath::RoundToInt(FMath::Atan2(Heading.Y,Heading.X)*4.0/UE_DOUBLE_PI);
	static const TCHAR* Directions[] = {TEXT("동쪽"),TEXT("남동쪽"),TEXT("남쪽"),TEXT("남서쪽"),
		TEXT("서쪽"),TEXT("북서쪽"),TEXT("북쪽"),TEXT("북동쪽")};
	return Directions[(Sector+8)%8];
}

FFrontBar ReadFrontBar(const FSession& Session)
{
	const auto Data=Session.FrontStatus();
	return {ERoundStage(Data.stage),float(Data.position.value()),float(Data.elapsed.value()),
		float(Data.remaining.value()),Data.round,int(Data.speed.value()),Data.paused};
}

FFrontView ReadFront(const FMatch& Game)
{
	const auto& Front=Game.Front();
	FFrontView V{Front.Stage,0,Front.AlliedLosses,Game.Incoming(),Front.Used(),Game.HasWatch()};
	for (int I=0;I<Game.Towns().Num();++I)
	{
		const auto& C=Game.Towns()[I];
		if (!C.Friendly) { ++V.HostileCities; continue; }
		V.Available+=C.Guard;
		V.Selected+=Front.Levy[I];
		V.Sources.Add({C.Name,C.RecruitName(),C.Family,C.Population,I,C.Guard,Front.Levy[I],
			Front.Ranks[I],Front.Fallen[I],C.Recruits().Attack});
	}
	return V;
}

FFieldView ReadField(const FMatch& Game)
{
	return ReadField(Game.Front(),Game.Towns());
}

FFieldView ReadField(const FBattlefront& Front,TConstArrayView<FCity> Cities)
{
	FFieldView V{Front.Units,Front.Strikes};
	for (int I=0;I<FBattlefront::Slots;++I)
	{
		if (!Front.SlotSize[I]) continue;
		const auto& C=Cities[Front.SlotOrigin[I]];
		V.Roster[I]={UnitArt(C.Family,Front.SlotTier[I] ? Front.SlotTier[I] : C.Population,Front.SlotCompany[I],Front.SlotSchool[I]),Front.SlotSize[I],0};
	}
	for (const auto& U : Front.Units)
	{
		const int Count=U.Count();
		if (U.Friendly())
		{
			V.Allies+=Count;
			V.Roster[U.Slot].Current=Count;
			V.Roster[U.Slot].Art=UnitArt(Cities[U.Origin].Family,U.Tier,U.Company,U.Stats.School);
		}
		else V.Enemies+=Count;
	}
	return V;
}

FResourceBar ReadResources(const FSession& Session)
{
	const auto Status = Session.Status();
	const auto& M = Session.View();
	FResourceBar View{M.Stock(),Status.income,Status.occupied,M.Towns().Num(),M.Speed(),M.Time(),M.Phase(),{},{}};
	View.Waiting=!M.Managing() && M.Front().Stage!=ERoundStage::Fight;
	for (int I=0; I<4; ++I)
	{
		View.Tokens[I]=M.Stock(I);
		View.Names[I]=M.ResourceName(I);
	}
	return View;
}

FWaveForecast ReadForecast(const FSession& Session)
{
	const auto Report = Session.Forecast();
	const auto& M=Session.View();
	FWaveForecast View{Report.wave,Report.watch};
	for (const auto& G : M.Marches())
	{
		if (G.Friendly || G.WaveNumber<=0 || G.Troops<=0 || !M.Towns()[G.To].Friendly) continue;
		View.Active.Add({M.Location(G),M.Towns()[G.To].At,G.Troops});
	}
	return View;
}

FWorldMap::FWorldMap(const FMatch& M,int ColumnId,bool ShowOtherHeroes)
	: Fog(M.Map()), Hero(M.Leader()), Deputy(ShowOtherHeroes ? M.Deputy() : nullptr), Impacts(M.Hits()), Selected(M.Chosen())
{
	const auto& Cities = M.Towns();
	for (int I=0; I<Cities.Num(); ++I)
	{
		const auto& C=Cities[I];
		if (Fog.Known(C.At)) Towns.Add(FTown{I,C.At,C.Friendly,C.Besieged,C.Health,C.MaxHealth(),M.Legions() ? C.RecruitName() : FString()});
	}
	for (int I=0; I<M.Camps().Num(); ++I)
	{
		const auto& S=M.Camps()[I];
		if (Fog.Known(S.At) && (!S.Taken || S.LostGear)) Camps.Add(FCamp{I,&S});
	}
	for (const auto Link : M.Links())
	{
		const auto& A=Cities[Link.X];
		const auto& B=Cities[Link.Y];
		const bool Built=M.BuiltRoads().Contains(FIntPoint(FMath::Min(Link.X,Link.Y),FMath::Max(Link.X,Link.Y)));
		Links.Add(FLink{A.At,B.At,Built,A.Friendly!=B.Friendly});
	}
	for (const auto& G : M.Marches())
	{
		if (!M.Visible(G)) continue;
		Marches.Add(FMarch{M.Location(G),&G});
		if (G.Id==ColumnId && G.Friendly && !G.Halted && !G.Attacking() && Fog.Known(Cities[G.To].At))
			SelectedRoute=FLink{Cities[G.From].At,Cities[G.To].At,false,false};
	}
}

FBattlePanel ReadBattle(const FSession& Session)
{
	const auto Report=Session.BattleReport();
	const auto& M=Session.View();
	const auto& A=M.Encounter();
	FBattlePanel View{A,Report.mana,Report.alive,Report.hostile,{}};
	for (const auto& U : A.Units)
	{
		// Defense and siege slots belong to a garrison, not the hero's formation.
		int Picture=2;
		if (U.Tower) Picture=CastleArtStart+A.Town;
		else if (U.Hero) Picture=U.Ally ? M.Leader().Id : 2;
		else if (U.Origin!=INDEX_NONE) Picture=UnitArt(U.Origin,U.Tier);
		else if (A.Kind==EClash::Camp) Picture=FieldArtStart;
		else
		{
			const auto* Raid=M.Marches().FindByPredicate([&](const auto& G){return G.Id==A.Enemy;});
			Picture=RaidArt(Raid ? Raid->Kind : ERaidKind::Unknown);
		}
		View.Portraits.Add(Picture);
	}
	return View;
}

TOptional<FUnitDetails> ReadUnit(const FSession& Session,const FUnitTarget& Target)
{
	const auto& M=Session.View();
	const auto& A=M.Encounter();
	if (!M.Legions() || Ended(M.Phase()) || A.Active()!=(Target.Source==EUnitSource::Battle)) return {};
	FUnitDetails V;
	const int I=Target.Index;
	if (Target.Source==EUnitSource::Battle)
	{
		if (!A.Units.IsValidIndex(I)) return {};
		const auto& U=A.Units[I];
		V.Name=U.Name;
		V.Tier=U.Tier;
		V.Rank=U.Rank;
		V.Ally=U.Ally;
		V.Role=U.Hero ? TEXT("영웅") : U.Tower ? TEXT("성벽") : TEXT("전투 부대");
		V.Source=V.Ally ? TEXT("아군") : TEXT("적군");
		V.Portrait=ReadBattle(Session).Portraits[I];
		V.Count=U.Count();
		V.Health=U.HP;
		V.Stats={U.Vitality,U.Attack,U.Range,FMath::RoundToInt(U.Interval*1000.f)};
		V.Status=A.Stage==EStage::Live ? TEXT("실시간 전투 진행 중") : TEXT("전장에서는 강화할 수 없습니다");
		return V;
	}
	if (Target.Source==EUnitSource::Raid)
	{
		for (const auto& G : M.Marches())
		{
			if (G.Id!=I || !M.Visible(G)) continue;
			V.Name=FMatch::UnitName(G.Kind);
			V.Role=TEXT("침공군");
			V.Portrait=RaidArt(G.Kind);
			V.Source=TEXT("제 ")+Num(G.WaveNumber)+TEXT("파");
			V.Count=G.Troops;
			V.Stats=G.Raider();
			V.Health=G.Troops*V.Stats.Health;
			V.Status=TEXT("적군 정보");
			return V;
		}
		return {};
	}
	const bool Company=Target.Source==EUnitSource::Company;
	if (Company && (I<0 || I>=FFormation::Slots)) return {};
	const FCompany* G=Company ? &M.Leader().Formation.Groups[I] : nullptr;
	if (G && !G->Count) return {};
	const int Id=G ? G->Origin : I;
	if (!M.Towns().IsValidIndex(Id)) return {};
	const auto& C=M.Towns()[Id];
	if (!G && !M.Map().Known(C.At)) return {};
	V.Ally=G || C.Friendly;
	V.Count=G ? G->Count : C.Guard;
	if (!G && Target.Stack!=INDEX_NONE)
	{
		const auto Stacks=C.GuardStacks();
		if (C.Friendly || !Stacks.IsValidIndex(Target.Stack)) return {};
		V.Count=Stacks[Target.Stack];
	}
	V.Tier=G ? G->Tier : C.Population;
	V.Portrait=UnitArt(Id,V.Tier);
	V.Name=C.Unit(V.Tier).Name;
	const int School=G ? G->School : C.School;
	V.Rank=V.Ally ? C.UnitRank : 1;
	V.Role=C.Role;
	V.Source=C.Name+TEXT("   ·   ")+(School<0 ? FString(TEXT("기본")) : M.SchoolName(School));
	for (int T=1;T<=FCity::Tiers;++T)
		V.Grades.Add({C.Unit(T).Name,C.Profile(T,School,V.Rank),UnitArt(Id,T),FCompany{Id,1,{},T,School}.Weight()});
	V.Stats=V.Grades[V.Tier-1].Stats;
	V.Health=V.Count*V.Stats.Health;
	V.Leadership=V.Grades[V.Tier-1].Weight;
	if (!C.Friendly) V.Status=V.Ally ? TEXT("출신 도시 탈환 필요") : TEXT("도시 점령 후 강화 가능");
	else
	{
		V.Origin=Id;
		V.Cost=C.UpgradeCost();
		V.Gold=M.Stock();
		if (!V.Cost) V.Status=TEXT("최고 강화 단계");
		else
		{
			V.Next=C.Profile(V.Tier,School,V.Rank+1);
			if (M.Phase()==EPhase::Paused) V.Status=TEXT("일시정지 중");
			else if (V.Gold<V.Cost) V.Status=GoldAmount(V.Cost-V.Gold)+TEXT(" 부족");
			else V.CanBuy=true;
		}
	}
	return V;
}

FHeroPanel ReadHero(const FMatch& M)
{
	const auto& H=M.Leader();
	const int Count=FMath::Min(3,M.MaxRetinue-H.Retinue);
	const int Cost=M.Price(EOrder::Train);
	FHeroPanel View{H,0,0,M.MaxRetinue,Count,Cost,Count>0 && !H.Busy() && M.Stock()>=Cost};
	if (M.Legions())
	{
		for (const auto& G : H.Formation.Groups)
		{
			View.Units.Add(G.Count ? M.Towns()[G.Origin].Unit(G.Tier).Name : FString());
			View.Ranks.Add(G.Count ? M.Towns()[G.Origin].UnitRank : 0);
		}
	}
	for (const auto& S : M.Camps())
	{
		View.Known+=M.Map().Known(S.At);
		View.Cleared+=S.Taken;
	}
	return View;
}

FArmyPanel ReadArmy(const FMatch& M,const FColumn& G)
{
	const auto& Source=M.Towns()[G.From];
	const auto& Dest=M.Towns()[G.To];
	const bool Known=M.Map().Known(Source.At);
	const int ReturnCity=Source.Friendly && G.Friendly ? G.From : M.Chosen();
	return {G,M.StrikeDamage(G),G.Friendly ? UnitArt(G.From,Source.Population) : RaidArt(G.Kind),ReturnCity,Known,
		G.Friendly ? Source.RecruitName() : TEXT("외부신 ")+FMatch::UnitName(G.Kind),
		G.Friendly ? M.SchoolName(G.School) : FString(TEXT("외부신")),
		Known ? Source.Name : FString(TEXT("미확인")),RouteLabel(M,G.From,G.To),M.Towns()[ReturnCity].Name,
		M.Map().Known(Dest.At) ? &Dest : nullptr,M.Legions()};
}

FCityPanel ReadCity(const FSession& Session)
{
	const auto Data=Session.Garrison();
	const auto& M=Session.View();
	const int Id=int(Data.city.value());
	return {M.Towns()[Id],Id,Data.moving,Data.halted,float(Data.recruitPeriod.value()),float(Data.remaining.value()),M.Legions()};
}

const FDeployment::FDirection* FDeployment::Find(int City) const
{
	return Routes.FindByPredicate([City](const FDirection& D){ return D.Id==City; });
}

FHeroCity ReadInteraction(const FMatch& M,FHeroCityPair Pair)
{
	check(Pair.Friendly && Pair.Matches(M));
	const auto& Home=M.Towns()[Pair.City];
	const auto& H=M.Leader();
	FHeroCity V{Home,Pair.City,H,H.Visiting(Home)};
	V.Weight=FCompany{Pair.City,1,{},Home.Population}.Weight();
	for (const auto& G : H.Formation.Groups)
	{
		if (G.Origin==Pair.City) V.Available+=G.Count;
		V.Space|=!G.Count || (G.Origin==Pair.City && G.Tier==Home.Population && G.School==Home.School);
	}
	if (V.Space && V.Nearby)
		V.Limit=FMath::Min(Home.Guard,(H.Capacity()-H.Formation.Total(true))/V.Weight);
	return V;
}

FSiegePanel ReadSiege(const FMatch& M,FHeroCityPair Pair)
{
	check(!Pair.Friendly && Pair.Matches(M));
	FSiegePanel V{M.Towns()[Pair.City],M.Leader()};
	V.Paused=M.Phase()==EPhase::Paused;
	for (int I=0;I<FFormation::Slots;++I)
	{
		const auto& G=V.Hero.Formation.Groups[I];
		if (!G.Count) continue;
		const auto& C=M.Towns()[G.Origin];
		V.Attackers.Add({C.Unit(G.Tier).Name,C.Role,UnitArt(G.Origin,G.Tier),G.Tier,G.Count,I,C.Profile(G.Tier,G.School,C.UnitRank)});
	}
	const auto& C=V.Town;
	const auto Stacks=C.GuardStacks();
	for (int I=0; I<Stacks.Num(); ++I)
		V.Defenders.Add({C.RecruitName(),C.Role,UnitArt(Pair.City,C.Population),C.Population,Stacks[I],I,C.Recruits()});
	return V;
}

FDeployment ReadDeployment(const FMatch& M)
{
	const int From=M.Chosen();
	const auto& Home=M.Towns()[From];
	FDeployment View{{},Home.Repeat,From,Home.Guard};
	for (int I=0; I<M.Towns().Num(); ++I)
	{
		if (!M.CanRoute(From,I)) continue;
		const auto& C=M.Towns()[I];
		View.Routes.Add(FDeployment::FDirection{I,RouteLabel(M,From,I),M.Map().Known(C.At),C.Friendly});
	}
	if (View.Repeat.IsSet() && !View.Find(View.Repeat->Destination)) View.Repeat.Reset();
	return View;
}

FManagement ReadManagement(const FMatch& M)
{
	const int Id=M.Chosen();
	const auto& C=M.Towns()[Id];
	FManagement View{C,M.CounterDamage(Id),M.Stock(),M.MaxPop,M.MaxWall,M.Price(EOrder::Grow),M.Price(EOrder::Wall),
		M.Price(EOrder::Watch),M.Price(EOrder::School),M.HasWatch(),M.Legions(),M.FrontEnabled(),{}};
	for (int I=0; I<4; ++I)
		View.Schools[I]={M.SchoolName(I),M.ResourceName(I),C.School<0 && M.Stock(I)>0 && View.Gold>=View.SchoolCost};
	return View;
}

FEnemyCityPanel ReadEnemy(const FMatch& M,int City)
{
	FEnemyCityPanel View{M.CounterDamage(City),M.Assembly(City),M.CaptureGold,M.FrontEnabled(),M.Legions(),{}};
	for (int I=0; I<M.Towns().Num(); ++I)
	{
		const auto& Home=M.Towns()[I];
		if (Home.Friendly && M.Adjacent(I,City)) View.Origins.Add(FEnemyCityPanel::FOrigin{I,Home.Name,Home.Guard});
	}
	return View;
}
}
