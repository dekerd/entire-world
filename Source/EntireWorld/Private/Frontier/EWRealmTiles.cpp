#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
int FRealmTerrain::TileIndex(int X,int Y) const
{
	const int W=Width/2;
	return FMath::Clamp(Y,0,Height/2-1)*W+(X+W)%W;
}

int FRealmTerrain::TileIndex(FVector2D At) const
{
	return TileIndex(FMath::FloorToInt(Wrap(At.X)/TileSize)+Width/4,
		FMath::FloorToInt(At.Y/TileSize)+Height/4);
}

FVector2D FRealmTerrain::CenterOf(int Id) const
{
	const int W=Width/2;
	return {(Id%W+.5-Width/4)*TileSize,(Id/W+.5-Height/4)*TileSize};
}

ERealmGround FRealmTerrain::Tile(FVector2D At) const
{
	return Tiles.IsEmpty() ? ERealmGround::Plain : Tiles[TileIndex(At)];
}

bool FRealmTerrain::Passable(ERealmGround Kind)
{
	return Resistance(Kind)!=DBL_MAX;
}

// EW: DP-RANDOMMAP
void FRealmTerrain::SetPassages(TConstArrayView<FCity> Towns,TConstArrayView<FRealmSite> Sites,const Atlas::FPlan& Regions)
{
	using G=ERealmGround;
	using Geo=FRealmGlobe;
	const int W=Width/2,H=Height/2;
	Tiles.Init(G::Plain,W*H);
	// Low snow passes and the ash apron are traversable. High rock,
	// deep water and the interior of a caldera interrupt a straight order.
	for (int Id=0;Id<Tiles.Num();++Id)
	{
		const auto P=CenterOf(Id);
		const auto S=Surface(P);
		const int X=2*(Id%W),Y=2*(Id/W);
		const bool Road=Cells[Index(X,Y)].Road || Cells[Index(X+1,Y)].Road ||
			Cells[Index(X,Y+1)].Road || Cells[Index(X+1,Y+1)].Road;
		if (Road) continue;
		const double Lat=FMath::Abs(P.Y);
		const bool Wild=Lat<Geo::Pole-1900. && Geo::Distance(P,Towns[0].At)>3180.;
		auto& Tag=Tiles[Id];
		if (S.Water>=0)
		{
			if (Wild && S.Water>86) Tag=G::DeepWater;
			continue;
		}
		if (Wild && S.Cover<-.81f && S.Water<-110)
		{
			Tag=S.Tone<-.52f ? G::Lava : G::Cliff;
			continue;
		}
		if (Wild && S.Cover>.86f && S.Tone<-.54f) { Tag=G::Thorns; continue; }
		if (!Wild) continue;
		// Soft edges spread each province's ground into its hinterland.
		// This noise is periodic in longitude so the date line is invisible.
		const double R=P.X/Geo::Radius;
		const float Ripple=FMath::PerlinNoise3D(FVector(9.*FMath::Cos(R),9.*FMath::Sin(R),P.Y/1300.));
		if (Lat>12600.+2100.*Ripple) { Tag=G::Snow; continue; }
		double Best=FMath::Square(4520.+1530.*Ripple);
		int Nearest=0;
		for (int I=0;I<Towns.Num();++I)
		{
			if (FMath::Abs(Towns[I].At.Y-P.Y)>6100.) continue;
			const double D=(Geo::Near(Towns[I].At,P.X)-P).SizeSquared();
			if (D<Best) { Best=D; Nearest=I; }
		}
		if (Best<1000.*1000.) continue;
		switch (Regions.RegionOf(Nearest))
		{
		case EProvince::Peaks: Tag=G::Snow; break;
		case EProvince::Ocean: Tag=S.Water>-300 ? G::Marsh : G::Sand; break;
		case EProvince::Foundry: Tag=G::Ash; break;
		case EProvince::Night: Tag=G::Marsh; break;
		case EProvince::Crown: if (Ripple>-.14f) Tag=G::Sand; break;
		default: if (S.Water>-200) Tag=G::Marsh; break;
		}
	}
	// One small, visible outcrop teaches impassable terrain on the first
	// morning. Protect the two opening attacks and the round trips to
	// nearby fields and the starter camp, including the approach from rest.
	{
		const auto Home=Towns[0].At;
		const auto Leader=Geo::Canonical(Home+FVector2D(FMatch::HeroOffset,0));
		TArray<FVector2D> Access;
		auto Protect=[&](FVector2D From,FVector2D To)
		{
			const double Length=Geo::Distance(From,To);
			for (double D=0;D<FMath::Min(3480.,Length);D+=145.) Access.Add(Geo::Near(Geo::Along(From,To,D/Length),Home.X));
		};
		for (int Id:{1,2})
		{
			Protect(Leader,Towns[Id].At);
			Protect(Home,Towns[Id].At);
		}
		for (const auto& S:Sites)
		{
			if ((!S.Camp() && S.Kind!=EEstate::Wheat) || Geo::Distance(Home,S.At)>3300.) continue;
			Protect(Home,S.At);
			Protect(Leader,S.At);
		}
		const int Base=TileIndex(Home);
		double Best=-DBL_MAX;
		int Boulder=INDEX_NONE;
		for (int J=-7;J<=6;++J) for (int I=-15;I<=15;++I)
		{
			const int Candidate=TileIndex(Base%W+I,Base/W+J);
			const auto P=Geo::Near(CenterOf(Candidate),Home.X);
			const double D=Geo::Distance(Home,P);
			if (D<1530. || D>2670. || !Dry(P,280)) continue;
			if (Access.ContainsByPredicate([&](auto Q){return (P-Q).SizeSquared()<510.*510.;})) continue;
			if (Sites.ContainsByPredicate([&](const auto& S)
				{return (Geo::Near(S.At,P.X)-P).SizeSquared()<665.*665. ||
					((S.Discovery==EDiscovery::Ferry || S.Wonder==EWonder::Ark) && (Geo::Near(S.Landing,P.X)-P).SizeSquared()<650.*650.);})) continue;
			bool AlongRoad=false;
			for (int B=-1;B<=1;++B) for (int A=-1;A<=1;++A)
			{
				const auto GroundHere=Ground(P+FVector2D(A,B)*TileSize);
				AlongRoad|=GroundHere==G::Road || GroundHere==G::Bridge;
			}
			if (AlongRoad) continue;
			const double Score=1100.*FMath::Abs(Surface(P).Cover)-.4*FMath::Abs(D-2230.)-.22*FMath::Abs(P.Y-Home.Y);
			if (Score>Best) { Best=Score; Boulder=Candidate; }
		}
		if (Boulder>=0)
		{
			const auto Shape=Surface(CenterOf(Boulder)).Cover>.41f ? G::Thorns : G::Cliff;
			for (int B=-1;B<=1;++B) for (int A=-1;A<=1;++A)
			{
				const int Id=TileIndex(Boulder%W+A,Boulder/W+B);
				if (A*B!=1) Tiles[Id]=Shape;
			}
		}
	}
	// Reserve every gate and both ferry landings. Roads already have priority.
	TArray<FVector2D> Required;
	auto Clear=[&](int Id)
	{
		if (!Passable(Tiles[Id])) Tiles[Id]=G::Plain;
	};
	auto Reserve=[&](FVector2D Point,double Radius)
	{
		Required.Add(Point);
		const int Id=TileIndex(Point);
		const int X=Id%W,Y=Id/W;
		const int Rows=FMath::CeilToInt(Radius/TileSize)+1;
		const int Cols=FMath::Min(W/2,FMath::CeilToInt(Rows/FMath::Max(.1,FMath::Cos(Point.Y/Geo::Radius)))+1);
		for (int B=-Rows;B<=Rows;++B) for (int A=-Cols;A<=Cols;++A)
		{
			const int I=TileIndex(X+A,Y+B);
			if (!Passable(Tiles[I]) && Geo::Distance(CenterOf(I),Point)<Radius+TileSize*.72) Clear(I);
		}
	};
	for (const auto& C:Towns) Reserve(C.At,790.);
	for (const auto& S:Sites)
	{
		Reserve(S.At,210.);
		// Fields interrupt the surrounding sand, snow or marsh. Retain
		// nearby forest, cliffs and routes and expose the soil under crops.
		if (S.Kind==EEstate::Wheat || S.Kind==EEstate::Pasture)
		{
			const int Center=TileIndex(S.At);
			for (int J=-2;J<=2;++J) for (int I=-2;I<=2;++I)
			{
				auto& Tag=Tiles[TileIndex(Center%W+I,Center/W+J)];
				if (I*I+J*J<=5 && Passable(Tag)) Tag=G::Plain;
			}
		}
		if (S.Discovery==EDiscovery::Ferry || S.Wonder==EWonder::Ark) Reserve(S.Landing,210.);
	}

	// Find the connected land component. If an enclosed clearing contains a
	// destination, give it a narrow exit to its nearest accessible bank.
	TBitArray<> Seen(false,Tiles.Num());
	TArray<int> Queue;
	auto Flood=[&]()
	{
		Seen.Init(false,Tiles.Num());
		Queue.Reset();
		const int Start=TileIndex(Towns[0].At);
		Queue.Add(Start);
		Seen[Start]=true;
		for (int I=0;I<Queue.Num();++I)
		{
			const int X=Queue[I]%W,Y=Queue[I]/W;
			for (int N:{TileIndex(X-1,Y),TileIndex(X+1,Y),TileIndex(X,Y-1),TileIndex(X,Y+1)})
			{
				if (Seen[N] || !Passable(Tiles[N])) continue;
				Seen[N]=true;
				Queue.Add(N);
			}
		}
	};
	Flood();
	for (auto P:Required)
	{
		const int Id=TileIndex(P);
		if (Seen[Id]) continue;
		const int X=Id%W,Y=Id/W;
		int Nearest=INDEX_NONE,Best=MAX_int32;
		for (int N:Queue)
		{
			int DX=FMath::Abs(X-N%W);
			const int D=FMath::Min(DX,W-DX)+FMath::Abs(Y-N/W);
			if (D<Best) { Best=D; Nearest=N; }
		}
		int DX=Nearest%W-X;
		if (DX>W/2) DX-=W;
		else if (DX<-W/2) DX+=W;
		for (int K=0;K<=FMath::Abs(DX);++K) Clear(TileIndex(X+K*(DX<0 ? -1 : 1),Y));
		for (int K=FMath::Min(Y,Nearest/W);K<=FMath::Max(Y,Nearest/W);++K) Clear(TileIndex(Nearest%W,K));
		Flood();
	}
	// Ordinary ground clicks must also have a path back out.
	for (int Id=0;Id<Tiles.Num();++Id)
		if (!Seen[Id] && Passable(Tiles[Id])) Tiles[Id]=Surface(CenterOf(Id)).Water>=0 ? G::DeepWater : G::Cliff;
}

// A separate art stream never consumes a placement or combat draw. Sample
// the final terrain and reserve actual marker footprints before dressing it.
void FRealmTerrain::Decorate(int32 Seed,TConstArrayView<FCity> Towns,TConstArrayView<FRealmSite> Sites)
{
	using G=ERealmGround;
	const int W=Width/2;
	FRandomStream R(Seed^0x6018a51);
	TBitArray<> Occupied(false,Tiles.Num());
	auto Avoid=[&](int Id,int Gap)
	{
		const int X=Id%W,Y=Id/W;
		for (int B=-Gap;B<=Gap;++B) for (int A=-Gap;A<=Gap;++A)
			if (A*A+B*B<=Gap*Gap) Occupied[TileIndex(X+A,Y+B)]=true;
	};
	for (const auto& C:Towns) Avoid(TileIndex(C.At),5);
	for (const auto& S:Sites)
	{
		Avoid(TileIndex(S.At),S.ExpeditionSite() ? 4 : 2);
		if (S.Discovery==EDiscovery::Ferry || S.Wonder==EWonder::Ark) Avoid(TileIndex(S.Landing),2);
	}
	Accents.Reset();
	Clumps.Reset();
	TArray<int> Ridges,Plants;
	for (int Id=0;Id<Tiles.Num();++Id)
	{
		if (Occupied[Id]) continue;
		const int X=Id%W,Y=Id/W;
		if (!Passable(Tiles[Id]))
		{
			int Like=0;
			for (int B=-1;B<=1;++B) for (int A=-1;A<=1;++A)
				Like+=int(Tiles[TileIndex(X+A,Y+B)]==Tiles[Id]);
			if (Like>=5) Ridges.Add(Id);
			continue;
		}
		if (R.FRand()>.11f) continue;
		const auto P=CenterOf(Id);
		const auto Kind=Ground(P);
		if (Kind!=G::Forest && Kind!=G::Ridge && Kind!=G::Snow && Kind!=G::Marsh &&
			Kind!=G::Ash && Kind!=G::Sand) continue;
		if (Kind!=G::Forest && R.FRand()>.56f) continue;
		if (Cells[Index(2*X,2*Y)].Road || Cells[Index(2*X+1,2*Y)].Road ||
			Cells[Index(2*X,2*Y+1)].Road || Cells[Index(2*X+1,2*Y+1)].Road) continue;
		Plants.Add(Id);
	}
	auto Shuffle=[&](TArray<int>& Ids)
	{
		for (int I=Ids.Num()-1;I>0;--I) Ids.Swap(I,R.RandRange(0,I));
	};
	Shuffle(Ridges);
	for (const int Id:Ridges)
	{
		if (Occupied[Id]) continue;
		Accents.Add(CenterOf(Id));
		Avoid(Id,Tiles[Id]==G::DeepWater ? 8 : R.RandRange(4,5));
	}
	Shuffle(Plants);
	for (const int Id:Plants)
	{
		if (Occupied[Id]) continue;
		const auto At=CenterOf(Id);
		Clumps.Add(At);
		Avoid(Id,Ground(At)==G::Forest ? 2 : 4);
	}
	auto NorthFirst=[](FVector2D A,FVector2D B){return A.Y<B.Y;};
	Accents.Sort(NorthFirst);
	Clumps.Sort(NorthFirst);
}
}
