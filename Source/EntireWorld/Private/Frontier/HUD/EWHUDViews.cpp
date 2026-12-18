#include "EWHUDViews.h"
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

FResourceBar ReadResources(const FSession& Session)
{
	const auto Status = Session.Status();
	const auto& M = Session.View();
	FResourceBar View{M.Stock(),Status.income,Status.occupied,M.Towns().Num(),M.Speed(),M.Time(),M.Phase(),{},{}};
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
	const auto& Cities = Session.View().Towns();
	FWaveForecast View{Report.wave,FMath::CeilToInt(Report.remaining.value()),Report.total,Report.disrupted,
		Report.target,Report.troops,Report.watch,TEXT("침공 경로 미확인"),TEXT("적군")};
	if (Report.target>=0)
	{
		View.Direction = (Report.origin>=0 ? Cities[Report.origin].Name : FString(TEXT("?"))) + TEXT(" → ")+Cities[Report.target].Name;
		if (Report.kind!=int32(ERaidKind::Unknown)) View.Unit=FMatch::UnitName(ERaidKind(Report.kind));
	}
	return View;
}

FWorldMap::FWorldMap(const FMatch& M,int ColumnId)
	: Fog(M.Map()), Hero(M.Leader()), Deputy(M.Legions() ? &M.Deputy() : nullptr), Impacts(M.Hits()), Selected(M.Chosen())
{
	const auto& Cities = M.Towns();
	for (int I=0; I<Cities.Num(); ++I)
	{
		const auto& C=Cities[I];
		if (Fog.Known(C.At)) Towns.Add(FTown{I,C.At,C.Friendly,C.Besieged,C.Health,C.MaxHealth(),M.Legions() ? C.Unit : FString()});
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
		if (U.Tower) Picture=11;
		else if (U.Hero) Picture=U.Ally ? M.Leader().Id : 2;
		else if (U.Ally && A.Kind!=EClash::Defense) Picture=CityArt+M.Leader().Formation.Groups[U.Slot].Origin;
		else if (U.Ally || A.Kind==EClash::Siege) Picture=CityArt+A.Town;
		else if (A.Kind==EClash::Camp) Picture=3;
		else Picture=U.Range>200 ? 8 : 10;
		View.Portraits.Add(Picture);
	}
	return View;
}

FHeroPanel ReadHero(const FMatch& M)
{
	const auto& H=M.Leader();
	const int Count=FMath::Min(3,M.MaxRetinue-H.Retinue);
	const int Cost=M.Price(EOrder::Train);
	FHeroPanel View{H,M.Chosen(),0,0,M.MaxRetinue,Count,Cost,Count>0 && !H.Busy() && M.Stock()>=Cost,M.Towns()[M.Chosen()].Name};
	if (M.Legions())
	{
		View.Other=&M.Deputy();
		for (const auto& G : H.Formation.Groups)
			View.Units.Add(G.Count ? M.Towns()[G.Origin].Unit : FString());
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
	return {G,M.StrikeDamage(G),Known ? G.From : G.To,ReturnCity,Known,
		G.Friendly ? Source.Unit : TEXT("외부신 ")+FMatch::UnitName(G.Kind),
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

FDeployment ReadDeployment(const FMatch& M)
{
	const int From=M.Chosen();
	const auto& Home=M.Towns()[From];
	FDeployment View{{},Home.Repeat,From,Home.Guard};
	if (M.Legions())
	{
		View.Commander=&M.Leader();
		View.Other=&M.Deputy();
		View.OtherNearby=!M.Deputy().Busy() && FGlobe::Distance(M.Deputy().At,Home.At)<=960;
		View.Nearby=!M.Leader().Busy() && FGlobe::Distance(M.Leader().At,Home.At)<=960;
		View.Weight=FCompany{From,1,{},Home.Population}.Weight();
		for (const auto& G : M.Leader().Formation.Groups)
			{
				if (G.Origin==From) View.Available+=G.Count;
				View.Space|=!G.Count || (G.Origin==From && G.Tier==Home.Population && G.School==Home.School);
			}
		if (View.Space && View.Nearby)
			View.Limit=FMath::Min(Home.Guard,(M.Leader().Capacity()-M.Leader().Formation.Total(true))/View.Weight);
		return View;
	}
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
		M.Price(EOrder::Watch),M.Price(EOrder::School),M.HasWatch(),M.Legions(),{}};
	for (int I=0; I<4; ++I)
		View.Schools[I]={M.SchoolName(I),M.ResourceName(I),C.School<0 && M.Stock(I)>0 && View.Gold>=View.SchoolCost};
	return View;
}

FEnemyCityPanel ReadEnemy(const FMatch& M,int City)
{
	FEnemyCityPanel View{M.CounterDamage(City),M.Assembly(City),M.CaptureGold,M.Legions() ? &M.Leader() : nullptr,{}};
	for (int I=0; I<M.Towns().Num(); ++I)
	{
		const auto& Home=M.Towns()[I];
		if (Home.Friendly && M.Adjacent(I,City)) View.Origins.Add(FEnemyCityPanel::FOrigin{I,Home.Name,Home.Guard});
	}
	return View;
}
}
