#include "EW/Frontier/EWRealmTerrain.h"
#include "EW/Frontier/EWRealm.h"
#include "Algo/Reverse.h"

namespace EW::Frontier
{
int FRealmTerrain::Index(int X,int Y) const
{
	return FMath::Clamp(Y,0,Height-1)*Width+(X+Width)%Width;
}

template<class F> void FRealmTerrain::Brush(FVector2D Center,double Radius,F Apply)
{
	const double X=Wrap(Center.X)/Step+Width*.5-.5,Y=Center.Y/Step+Height*.5-.5;
	for (int J=FMath::Max(0,FMath::CeilToInt(Y-Radius/Step));J<=FMath::Min(Height-1,FMath::FloorToInt(Y+Radius/Step));++J)
		for (int I=FMath::CeilToInt(X-Radius/Step);I<=FMath::FloorToInt(X+Radius/Step);++I)
		{
			const double D2=(FMath::Square(I-X)+FMath::Square(J-Y))*Step*Step;
			if (D2<=Radius*Radius) Apply(Cells[Index(I,J)],float(FMath::Sqrt(D2)));
		}
}

FRealmTerrain::FSurface FRealmTerrain::Surface(FVector2D At) const
{
	const double X=Wrap(At.X)/Step+Width*.5-.5,Y=At.Y/Step+Height*.5-.5;
	const int I=FMath::FloorToInt(X),J=FMath::FloorToInt(Y);
	const auto& A=Cells[Index(I,J)];
	const auto& B=Cells[Index(I+1,J)];
	const auto& C=Cells[Index(I,J+1)];
	const auto& D=Cells[Index(I+1,J+1)];
	const float U=float(X-I),V=float(Y-J);
	return {FMath::BiLerp(A.Cover,B.Cover,C.Cover,D.Cover,U,V),
		FMath::BiLerp(A.Water,B.Water,C.Water,D.Water,U,V),
		FMath::BiLerp(A.Tone,B.Tone,C.Tone,D.Tone,U,V)};
}

ERealmGround FRealmTerrain::Ground(FVector2D At) const
{
	using G=ERealmGround;
	const auto Tag=Tile(At);
	if (!Passable(Tag)) return Tag;
	const auto S=Surface(At);
	const int I=FMath::FloorToInt(Wrap(At.X)/Step)+Width/2;
	const int J=FMath::FloorToInt(At.Y/Step)+Height/2;
	if (Cells[Index(I,J)].Road) return S.Water>=0 ? G::Bridge : G::Road;
	if (S.Water>=0) return G::River;
	if (S.Cover>.42f) return G::Forest;
	if (S.Cover<-.42f) return G::Ridge;
	return Tag;
}

bool FRealmTerrain::Dry(FVector2D At,float Clearance) const
{
	return Surface(At).Water<-Clearance;
}

void FRealmTerrain::OpenRoad(const FRealmRoad& Road)
{
	++RoadCount;
	const double Radius=Road.B<0 ? 110. : 172.;
	for (int I=1;I<Road.Points.Num();++I)
	{
		const auto A=Road.Points[I-1],B=FRealmGlobe::Near(Road.Points[I],A.X);
		const int N=FMath::Max(1,FMath::CeilToInt((B-A).Size()/Step));
		for (int J=0;J<=N;++J)
		{
			const auto P=A+(B-A)*(double(J)/N);
			Brush(P,Radius,[](FCell& Cell,float){Cell.Road=true;});
			if (Tiles.IsEmpty()) continue;
			// An opened path also clears the corner cells crossed by its banks.
			for (int Y:{-1,0,1}) for (int X:{-1,0,1})
			{
				const int Id=TileIndex(P+FVector2D(X,Y)*Radius*.79);
				if (!Passable(Tiles[Id])) Tiles[Id]=ERealmGround::Plain;
			}
		}
	}
}


// Each landmark has a recognisable approach. Sculpt only the land layer;
// do not relocate a ford, conceal a road or move a reserved landing.
void FRealmTerrain::FrameWonders(TConstArrayView<FCity> Towns,TConstArrayView<FRealmSite> Sites)
{
	for (const auto& S:Sites)
	{
		if (!S.ExpeditionSite()) continue;
		auto Land=[&](FVector2D P,double Range,float HeightValue,float Tint)
		{
			Brush(P,Range,[=](FCell& C,float D)
			{
				if (C.Road || C.Water>-135) return;
				const float Part=FMath::SmoothStep(0.f,.53f,1.f-float(D/Range));
				C.Cover=FMath::Lerp(C.Cover,HeightValue,Part);
				C.Tone=FMath::Lerp(C.Tone,Tint,Part);
			});
		};
		switch (S.Wonder)
		{
		case EWonder::Hart:
		{
			// Only the back of the spring has cover. Following the road
			// straight into it and circling into the trees are different.
			const auto Back=FRealmGlobe::Heading(Towns[0].At,S.At);
			Land(S.At-Back*415.,510.,0.f,.18f);
			Land(S.At+Back*500.,760.,1.f,.32f);
			break;
		}
		case EWonder::Gate:
		{
			const auto D=FRealmGlobe::Heading(S.At,Towns[S.Ends.Y].At);
			const FVector2D Side(-D.Y,D.X);
			for (int I=-5;I<=5;++I)
			{
				const auto Point=FRealmGlobe::Canonical(S.At+D*(920.+170.*FMath::Cos(I*1.4))+Side*(I*340.));
				Land(Point,640.,-1.f,.93f);
			}
			break;
		}
		case EWonder::Nest:
			// Two visible mouths through an outer ring of hot rock.
			for (int I=0;I<18;++I)
			{
				if (I%9<2) continue;
				const double A=I*UE_DOUBLE_PI/9;
				Land(S.At+FVector2D(FMath::Cos(A),FMath::Sin(A))*1250.,490.,-1.f,-1.f);
			}
			break;
		case EWonder::Observatory:
			Land(S.At,790.,0.f,-.87f);
			break;
		case EWonder::Crown:
			Land(S.At,960.,0.f,.36f);
			break;
		default: break;
		}
	}
}

// Two stretches per province: the road stays open through the pass,
// while a straight march can cut through the landscape at its usual cost.
void FRealmTerrain::ShapeRegion(int32 Seed,EProvince Region,const FRealmRoad& Road,
	TConstArrayView<FCity> Towns,TConstArrayView<FVector2D> Landmarks)
{
	FRandomStream R(Seed^0x176b451^(Road.A*73+Road.B*317));
	FVector2D Gate=Road.At(.5);
	double Best=-DBL_MAX;
	for (int I=0;I<12;++I)
	{
		const auto P=Road.At(R.FRandRange(.32f,.68f));
		double Gap=FRealmGlobe::Pole-FMath::Abs(P.Y);
		for (const auto& City:Towns) Gap=FMath::Min(Gap,FRealmGlobe::Distance(P,City.At)-1080.);
		for (const auto Q:Landmarks) Gap=FMath::Min(Gap,FRealmGlobe::Distance(P,Q)-540.);
		const double Score=FMath::Min(2350.,Gap)+R.FRandRange(0.f,410.f);
		if (Score>Best) { Best=Score; Gate=P; }
	}
	const auto Forward=FRealmGlobe::Heading(Gate,Towns[Road.B].At);
	const auto Side=FVector2D(-Forward.Y,Forward.X)*(R.RandRange(0,1) ? 1. : -1.);
	auto Position=[&](double X,double Y){return FRealmGlobe::Canonical(Gate+Forward*X+Side*Y);};
	auto Patch=[&](FVector2D P,double Radius,float Cover,float Tone)
	{
		Brush(P,Radius,[=](FCell& C,float D)
		{
			const float Alpha=FMath::SmoothStep(.0f,.56f,1.f-float(D/Radius));
			C.Cover=FMath::Lerp(C.Cover,Cover,Alpha);
			C.Tone=FMath::Lerp(C.Tone,Tone,Alpha);
		});
	};
	const double Scale=R.FRandRange(.82f,1.13f);
	switch (Region)
	{
	case EProvince::Peaks:
		// Stagger two cliffs on either side of a saddle.
		for (int Sign:{1,-1})
			for (int I=0;I<8;++I)
			{
				const auto P=Position(Sign*(290.+I*133.)+R.FRandRange(-210.f,210.f),Sign*(830.+I*350.)*Scale);
				Patch(P,R.FRandRange(650.f,990.f),-1.f,.9f);
			}
		break;
	case EProvince::Ocean:
		// Two widening inlets with a narrow causeway between them.
		for (int Sign:{1,-1})
			for (int I=0;I<28;++I)
			{
				const double T=I/27.;
				const auto P=Position(520.*FMath::Sin(T*3.8)*Sign,Sign*T*2800.*Scale);
				const double InletRadius=(275.+T*T*(Sign<0 ? 975. : 685.))*Scale;
				if (FMath::Abs(P.Y)>FRealmGlobe::Pole-InletRadius-250.) break;
				if (Towns.ContainsByPredicate([&](const auto& C){return FRealmGlobe::Distance(C.At,P)<1080.+InletRadius;})) break;
				if (Landmarks.ContainsByPredicate([&](const auto Q){return FRealmGlobe::Distance(Q,P)<490.+InletRadius;})) break;
				Brush(P,InletRadius+320.,[&](FCell& C,float D){ C.Water=FMath::Max(C.Water,float(InletRadius)-D); });
			}
		break;
	case EProvince::Foundry:
		// A caldera with two gaps. The middle stays open.
		Patch(Gate,2040.*Scale,0.f,-.65f);
		for (int I=0;I<24;++I)
		{
			if (I%12<=1) continue;
			const double A=UE_DOUBLE_PI*I/12.;
			const auto P=Position(FMath::Cos(A)*1730.*Scale,FMath::Sin(A)*1350.);
			Patch(P,R.FRandRange(490.f,830.f),-1.f,-1.f);
		}
		break;
	case EProvince::Night:
		// Forest broken by a chain of clearings beside the main road.
		Patch(Gate,3040.*Scale,.9f,-.68f);
		for (int I=-3;I<=3;++I)
		{
			Patch(Position(I*610.,-1590.+R.FRandRange(-400.f,400.f)),R.FRandRange(680.f,1090.f),1.f,-.92f);
			Patch(Position(I*615.,1340.-I*I*135.),R.FRandRange(480.f,850.f),0.f,-.3f);
		}
		break;
	case EProvince::Grove:
		// A thorn horseshoe, a sunlit arena, and a dark cave by the trail.
		Patch(Gate,3450.*Scale,.74f,.37f);
		for (int I=-9;I<=9;++I)
		{
			const double A=I*UE_DOUBLE_PI/24.;
			Patch(Position(1770.*Scale*FMath::Cos(A),1590.*FMath::Sin(A)),
				R.FRandRange(480.f,690.f),1.f,-.91f);
		}
		Patch(Gate,1290.*Scale,.04f,.77f);
		Patch(Position(-1850.,-1380.),850.,-1.f,.64f);
		break;
	case EProvince::March:
		Patch(Gate,2650.*Scale,0.f,.25f);
		for (int Sign:{1,-1})
			Patch(Position(420.*Sign,1840.*Sign),1380.*Scale,.94f,.18f);
		break;
	case EProvince::Crown:
		for (int I=-4;I<=4;++I)
			Patch(Position(I*500.,R.FRandRange(-220.f,220.f)),1090.*Scale,0.f,.44f);
		break;
	default: break;
	}
}

// EW: DP-RANDOMMAP
FRealmTerrain FRealmTerrain::Build(int32 Seed,TConstArrayView<FCity> Towns,
	TConstArrayView<FVector2D> Landmarks,TConstArrayView<FRealmRoad> Roads,const Atlas::FPlan* Regions)
{
	return Regions ? Generate<FRealmGlobe>(Seed,Towns,Landmarks,Roads,Regions) :
		Generate<FGlobe>(Seed,Towns,Landmarks,Roads,nullptr);
}

template<typename Globe>
FRealmTerrain FRealmTerrain::Generate(int32 Seed,TConstArrayView<FCity> Towns,
	TConstArrayView<FVector2D> Landmarks,TConstArrayView<FRealmRoad> Roads,const Atlas::FPlan* Regions)
{
	FRealmTerrain Field;
	Field.Width=Globe::Circumference/Step;
	Field.Height=Field.Width/2;
	Field.Cells.SetNum(Field.Width*Field.Height);
	FRandomStream Wild(Seed^0x1e6b473);
	auto Grove=[&](FVector2D Center,float Radius,bool Stone)
	{
		Field.Brush(Center,Radius,[=](FCell& Cell,float D)
		{
			const float Strength=FMath::Min(1.f,(1.f-D/Radius)*1.75f);
			if (Strength>FMath::Abs(Cell.Cover)) Cell.Cover=Stone ? -Strength : Strength;
		});
	};
	// Long, broken ridges alternate with broad canopies and open pasture.
	for (int I=0;I<78*Field.MapScale()*Field.MapScale();++I)
	{
		const bool Rock=Wild.RandRange(0,3)==0;
		const float Heading=Wild.FRandRange(-3.14f,3.14f);
		const FVector2D Axis(FMath::Cos(Heading),FMath::Sin(Heading));
		const float X=Wild.FRandRange(-Globe::Circumference*.5f,Globe::Circumference*.5f);
		FVector2D P(X,Wild.FRandRange(-8500.f*Field.MapScale(),8500.f*Field.MapScale()));
		const int Length=Wild.RandRange(3,9);
		for (int K=0;K<Length && FMath::Abs(P.Y)<9000*Field.MapScale();++K)
		{
			Grove(P,Wild.FRandRange(540.f,1320.f)*(Rock ? .7f : 1.f),Rock);
			P+=Axis*Wild.FRandRange(380.f,790.f)+FVector2D(-Axis.Y,Axis.X)*Wild.FRandRange(-425.f,425.f);
		}
	}
	for (int I=0;I<Landmarks.Num();++I)
		Grove(Landmarks[I],Wild.FRandRange(780.f,1340.f),I==1);
	for (int I=0;I<Towns.Num();++I)
	{
		const double Angle=Wild.FRandRange(-3.14f,3.14f);
		for (int J=0;J<5;++J)
		{
			const double A=Angle+J*1.257;
			const double D=Wild.FRandRange(1680.f,3450.f);
			Grove(Towns[I].At+FVector2D(FMath::Cos(A),FMath::Sin(A))*D,Wild.FRandRange(780.f,1440.f),J%3==I%3);
		}
	}

	// A road crossing anchors the watershed. Keep the channel continuous
	// between a high spring and a broad mouth, with an optional island.
	FRandomStream Flow(Seed^0x738c15);
	const int Front=Flow.RandRange(0,1);
	const auto Start=Towns[0].At,End=Towns[Front+1].At;
	const double T=Flow.RandRange(0,1) ? Flow.FRandRange(.29f,.36f) : Flow.FRandRange(.64f,.71f);
	const auto Pivot=Roads.IsEmpty() ? Globe::Along(Start,End,T) : Roads[Front].At(T);
	const auto Across=Globe::Heading(Pivot,End);
	const auto Down=FVector2D(-Across.Y,Across.X)*(Flow.RandRange(0,1) ? 1. : -1.);
	const double Length=Flow.FRandRange(3900.f,7800.f);
	const double Wave=Flow.FRandRange(510.f,1090.f),Amplitude=Flow.FRandRange(240.f,620.f);
	const double Slope=Flow.FRandRange(-.36f,.36f);
	const double W=Flow.FRandRange(150.f,250.f);
	const double Island=Flow.RandRange(0,1) ? Flow.FRandRange(750.f,1370.f) : 0.;
	const double Mouth=Flow.FRandRange(340.f,850.f);
	auto Stream=[&](FVector2D P,double Radius)
	{
		Field.Brush(P,Radius+320.,[=](FCell& Cell,float D)
		{
			Cell.Water=FMath::Max(Cell.Water,float(Radius)-D);
		});
	};
	auto Clear=[&](FVector2D P,double Radius)
	{
		if (FMath::Abs(P.Y)>Globe::Pole-Radius-250) return false;
		for (const auto& Town:Towns)
			if (Globe::Distance(P,Town.At)<Radius+960) return false;
		for (const auto At:Landmarks)
			if (Globe::Distance(P,At)<Radius+430) return false;
		return true;
	};
	for (int Sign:{-1,1})
	{
		FVector2D Last=Pivot;
		for (double D=0;D<Length;D+=Step*.5)
		{
			const double U=Sign*D,V=D/Length;
			const double Bend=Amplitude*FMath::Sin(U/Wave)+120.*FMath::Sin(U/238.)+Slope*U;
			const auto P=Globe::Canonical(Pivot+Down*U+Across*Bend);
			const double Radius=W*(1.+.22*Sign*V+.14*FMath::Sin(U/440.));
			if (!Clear(P,Radius)) break;
			Stream(P,Radius);
			Field.Channel.Add(P);
			Last=P;
		}
		if (Sign<0)
		{
			Algo::Reverse(Field.Channel);
			Grove(Last,1100.f,true);
		}
		else if (Clear(Last,Mouth)) Stream(Last,Mouth);
	}
	if (Island>0 && Field.Channel.Num()>80)
	{
		const int A=Field.Channel.Num()/4, N=Field.Channel.Num()/2;
		TArray<FVector2D> Branch;
		for (int I=0;I<=N;++I)
		{
			const double Offset=Island*FMath::Square(FMath::Sin(UE_DOUBLE_PI*I/N));
			const auto P=Globe::Canonical(Field.Channel[A+I]+Across*Offset);
			if (!Clear(P,W)) break;
			Branch.Add(P);
		}
		if (Branch.Num()==N+1) for (const auto At:Branch) Stream(At,W*.72);
	}
	if (Regions && Regions->Size()==WorldCityCount)
		for (const auto& Road:Roads)
		{
			const auto Province=Regions->RegionOf(Road.A);
			if (Province!=EProvince::None && Province==Regions->RegionOf(Road.B))
				Field.ShapeRegion(Seed,Province,Road,Towns,Landmarks);
		}
	for (const auto& Town:Towns)
		Field.Brush(Town.At,1200.,[](FCell& C,float D){ C.Cover*=FMath::SmoothStep(790.f,1200.f,D); });
	for (const auto& Road:Roads) Field.OpenRoad(Road);
	return Field;
}

TArray<FVector2D> FRealmTerrain::Banks(TFunction<bool(FVector2D)> Clear,
	TFunction<double(FVector2D,FVector2D)> Opportunity) const
{
	TArray<FVector2D> Pair;
	double Best=-DBL_MAX;
	// Sample both halves of the river. Each shore can move inland
	// independently around a building without moving its opposite bank.
	auto Survey=[&](int I,int Half,double Slant)
	{
		const auto P=Channel[I];
		if ((Ground(P)!=ERealmGround::River && Ground(P)!=ERealmGround::DeepWater) || FMath::Abs(P.Y)>FRealmGlobe::Pole-2300.) return;
		const auto Tangent=(FRealmGlobe::Near(Channel[I+Half],Channel[I-Half].X)-Channel[I-Half]).GetSafeNormal();
		const auto Normal=(FVector2D(-Tangent.Y,Tangent.X)+Slant*Tangent).GetSafeNormal();
		auto Shore=[&](double Sign,FVector2D& Point)
		{
			for (double D:{690.,925.,1180.,1440.,1750.,2090.})
			{
				const auto Q=FRealmGlobe::Canonical(P+Normal*(Sign*D));
				if (FMath::Abs(Q.Y)>FRealmGlobe::Pole-2050. || !Dry(Q,230) || Ground(Q)==ERealmGround::Road) continue;
				if (FRealmGlobe::Distance(P,Q)<545. || (Clear && !Clear(Q))) continue;
				Point=Q;
				return D;
			}
			return 0.;
		};
		FVector2D A,B;
		const double Left=Shore(1.,A);
		if (!Left) return;
		const double Right=Shore(-1.,B);
		if (!Right || FRealmGlobe::Distance(A,B)<=1040.) return;
		// At high latitudes the short arc between the banks bows away from
		// the map's straight line. Check that it actually crosses open water.
		const auto Crossing=Ground(FRealmGlobe::Along(A,B,Left/(Left+Right)));
		if (Crossing!=ERealmGround::River && Crossing!=ERealmGround::DeepWater) return;
		const double FromEnd=FMath::Min3(1800.,FRealmGlobe::Distance(Channel[0],P),FRealmGlobe::Distance(Channel.Last(),P));
		const double Value=Opportunity ? Opportunity(A,B) : 0.;
		const double Score=Value+FromEnd/1200.+Surface(P).Water/500.-(Left+Right)/4600.;
		if (Score>Best) { Best=Score; Pair={A,B}; }
	};
	const int Stride=FMath::Max(1,Channel.Num()/24);
	for (int I=6;I+6<Channel.Num();I+=Stride)
	{
		Survey(I,6,0.);
		if (Opportunity) Survey(I,6,(I/Stride)%2 ? .52 : -.52);
	}
	// Tightly packed banks can require a diagonal crossing. Keep the same
	// clearance and water checks, including the unmarked destination.
	if (Pair.IsEmpty())
		for (int I=2;I+2<Channel.Num();I+=FMath::Max(1,Stride/2))
			for (double Slant:{-.65,0.,.65}) Survey(I,2,Slant);
	return Pair;
}

double FRealmTerrain::Resistance(ERealmGround Kind,bool ForestPath)
{
	switch (Kind)
	{
	case ERealmGround::Forest: return ForestPath ? 1. : 1.4;
	case ERealmGround::Ridge: return 1.8;
	case ERealmGround::River: return 3.;
	case ERealmGround::Snow: return 1.5;
	case ERealmGround::Sand: return 1.3;
	case ERealmGround::Ash: return 1.2;
	case ERealmGround::Marsh: return 2.;
	case ERealmGround::Cliff:
	case ERealmGround::DeepWater:
	case ERealmGround::Thorns:
	case ERealmGround::Lava: return DBL_MAX;
	default: return 1.;
	}
}
}
