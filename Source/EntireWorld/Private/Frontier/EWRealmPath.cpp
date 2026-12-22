#include "EW/Frontier/EWRealmTerrain.h"
#include "Algo/Reverse.h"

namespace EW::Frontier
{
namespace
{
using Sphere=FRealmGlobe;
struct FFrontierStep
{
	int Tile;
	double Score,Estimate;
	bool operator<(const FFrontierStep& Other) const
	{
		return Estimate==Other.Estimate ? Tile<Other.Tile : Estimate<Other.Estimate;
	}
};
}

// A straight march may cross a river at a ford, never through a blocked
// corner. Test short spherical chords in the same wrapping grid as the artwork.
bool FRealmTerrain::OpenArc(FVector2D A,FVector2D B) const
{
	if (Tiles.IsEmpty()) return true;
	const int W=Width/2;
	const int N=FMath::Max(1,FMath::CeilToInt(Sphere::Distance(A,B)/(TileSize*.23)));
	int Prev=TileIndex(A);
	if (!Passable(Tiles[Prev])) return false;
	for (int I=1;I<=N;++I)
	{
		const int Next=TileIndex(Sphere::Along(A,B,double(I)/N));
		if (Prev==Next) continue;
		if (!Passable(Tiles[Next])) return false;
		const int Row=Prev/W,Col=Prev%W,Y=Next/W,X=Next%W;
		// At high latitude one chord can span more than one longitude bin.
		int Span=X-Col;
		if (Span>W/2) Span-=W;
		else if (Span<-W/2) Span+=W;
		const int StepX=Span<0 ? -1 : 1;
		for (int J=0;J<=FMath::Abs(Span);++J)
		{
			const int U=Col+StepX*J;
			if (!Passable(Tiles[TileIndex(U,Row)]) || !Passable(Tiles[TileIndex(U,Y)])) return false;
		}
		Prev=Next;
	}
	return true;
}

bool FRealmTerrain::RouteAround(FVector2D From,FVector2D To,TArray<FVector2D>& Path,bool ForestPath) const
{
	// Eight neighbours, wrapped longitude, no diagonal squeeze. Great-circle
	// distance is a lower bound, including on routes across the date line.
	const int W=Width/2,H=Height/2;
	const int Start=TileIndex(From),End=TileIndex(To);
	const FVector2D Target=CenterOf(End);
	TArray<int> Parent;
	TArray<double> Score;
	TArray<FFrontierStep> Queue;
	Parent.Init(INDEX_NONE,Tiles.Num());
	Score.Init(DBL_MAX,Tiles.Num());
	Score[Start]=0.;
	Queue.HeapPush(FFrontierStep{Start,0.,0.});
	while (!Queue.IsEmpty())
	{
		FFrontierStep Current;
		Queue.HeapPop(Current,EAllowShrinking::No);
		const int Id=Current.Tile;
		if (Current.Score>Score[Id]) continue;
		if (Id==End) break;
		const int X=Id%W,Y=Id/W;
		const auto A=CenterOf(Id);
		const double Rate=Resistance(Ground(A),ForestPath);
		for (int DY=-1;DY<=1;++DY) for (int DX=-1;DX<=1;++DX)
		{
			if ((!DX && !DY) || Y+DY<0 || Y+DY>=H) continue;
			const int N=TileIndex(X+DX,Y+DY);
			if (!Passable(Tiles[N]) || Score[N]<=Current.Score) continue;
			if (DX && DY && (!Passable(Tiles[TileIndex(X+DX,Y)]) || !Passable(Tiles[TileIndex(X,Y+DY)]))) continue;
			const auto B=CenterOf(N);
			const double G=Current.Score+Sphere::Distance(A,B)*.5*(Rate+Resistance(Ground(B),ForestPath));
			if (G>=Score[N]) continue;
			Parent[N]=Id;
			Score[N]=G;
			Queue.HeapPush(FFrontierStep{N,G,G+Sphere::Distance(B,Target)});
		}
	}
	if (End!=Start && Parent[End]==INDEX_NONE) return false;
	TArray<FVector2D> Corridor;
	Corridor.Add(To);
	for (int At=End;At!=INDEX_NONE;At=Parent[At]) Corridor.Add(CenterOf(At));
	Corridor.Add(From);
	Algo::Reverse(Corridor);
	// Keep bends at real passes. Shorten runs of cells only over open ground.
	for (int I=0;I<Corridor.Num()-1;)
	{
		int Furthest=I;
		const int Limit=FMath::Min(Corridor.Num()-1,I+24);
		for (int J=Limit;J>I;--J)
		{
			if (!OpenArc(Corridor[I],Corridor[J])) continue;
			Furthest=J;
			break;
		}
		if (Furthest==I) return false;
		Path.Add(Corridor[Furthest]);
		I=Furthest;
	}
	return true;
}

// Integrate exactly the same segments for previews, calendar and animation.
// A partial last section consumes exactly the remaining budget.
bool FRealmTerrain::WalkSegment(FRealmRoute& Path,FVector2D To,double Budget,bool ForestPath) const
{
	const auto From=Path.End();
	const double Distance=Sphere::Distance(From,To);
	const double Before=Path.Sections.IsEmpty() ? 0. : Path.Sections.Last().Distance;
	if (Distance<=.0001) return true;
	const double End=FMath::Min(Distance,Budget-Path.Cost());
	constexpr double Interval=Step/6.;
	const int Steps=FMath::CeilToInt(End/Interval);
	auto Rate=[&](double D){ return Resistance(Ground(Sphere::Along(From,To,D/Distance)),ForestPath); };
	double Start=0.,Factor=Rate(0.);
	auto Append=[&](double D)
	{
		const double Used=Path.Cost(), Cost=Used+(D-Start)*Factor;
		if (Cost>=Budget)
		{
			const double Last=Start+(Budget-Used)/Factor;
			Path.Sections.Add({Before+Last,Budget,Sphere::Along(From,To,Last/Distance)});
			return false;
		}
		if (D>Start) Path.Sections.Add({Before+D,Cost,Sphere::Along(From,To,D/Distance)});
		Start=D;
		return true;
	};
	for (int I=1;I<=Steps;++I)
	{
		double High=FMath::Min(End,I*Interval);
		const double Next=Rate(High);
		if (Next==Factor) continue;
		double Low=(I-1)*Interval;
		for (int J=0;J<16;++J)
		{
			const double Middle=(Low+High)*.5;
			if (Rate(Middle)==Factor) Low=Middle;
			else High=Middle;
		}
		if (!Append((Low+High)*.5)) return false;
		Factor=Next;
	}
	return Append(End) && End>=Distance;
}

FRealmRoute FRealmTerrain::Trace(FVector2D From,FVector2D To,double Budget,bool ForestPath) const
{
	FRealmRoute Path;
	Path.Start=From;
	if (!Passable(From) || !Passable(To))
	{
		Path.Reachable=false;
		return Path;
	}
	if (Budget<=0) return Path;
	if (OpenArc(From,To))
	{
		WalkSegment(Path,To,Budget,ForestPath);
		return Path;
	}
	Path.Detour=true;
	TArray<FVector2D> Stops;
	Path.Reachable=RouteAround(From,To,Stops,ForestPath);
	if (Path.Reachable)
		for (auto P:Stops) if (!WalkSegment(Path,P,Budget,ForestPath)) break;
	return Path;
}

FVector2D FRealmRoute::AtCost(double Spent) const
{
	if (Spent<=0) return Start;
	if (Spent>=Cost()) return End();
	FSection Last{0,0,Start};
	for (const auto& Part:Sections)
	{
		if (Spent<=Part.Cost)
			return Sphere::Along(Last.At,Part.At,(Spent-Last.Cost)/(Part.Cost-Last.Cost));
		Last=Part;
	}
	return End();
}

FRealmRoute FRealmRoute::Slice(double From,double To) const
{
	FRealmRoute Part;
	Part.Start=AtCost(From);
	Part.Reachable=Reachable;
	Part.Detour=Detour;
	if (From>=To || From>=Cost()) return Part;
	FSection Last{0,0,Start};
	double Offset=0.;
	for (const auto& Stop:Sections)
	{
		if (Stop.Cost>From)
		{
			if (Part.Sections.IsEmpty())
				Offset=FMath::Lerp(Last.Distance,Stop.Distance,(From-Last.Cost)/(Stop.Cost-Last.Cost));
			const double EndCost=FMath::Min(To,Stop.Cost);
			const double T=(EndCost-Last.Cost)/(Stop.Cost-Last.Cost);
			Part.Sections.Add({FMath::Lerp(Last.Distance,Stop.Distance,T)-Offset,EndCost-From,
				EndCost==Stop.Cost ? Stop.At : Sphere::Along(Last.At,Stop.At,T)});
			if (EndCost>=To) break;
		}
		Last=Stop;
	}
	return Part;
}
}
