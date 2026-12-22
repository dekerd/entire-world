#pragma once

#include "CoreMinimal.h"

namespace EW::Frontier
{
// Equidistant cylindrical projection. X is east, Y is south, in equatorial world units.
struct FGlobe
{
	static constexpr int Circumference = 39600;
	static constexpr double Radius = Circumference/(2.0*UE_DOUBLE_PI);
	static constexpr double Pole = Circumference/4.;
	static constexpr double TerrainHeight = 22400.;
	static constexpr int Segments = 12;

	static double Longitude(double X)
	{
		const double R = FMath::Fmod(X,double(Circumference));
		return R>=Circumference*.5 ? R-Circumference : R<-Circumference*.5 ? R+Circumference : R;
	}

	static FVector2D Canonical(FVector2D P)
	{
		return {Longitude(P.X), FMath::Clamp(P.Y,-Pole,Pole)};
	}

	static FVector2D Near(FVector2D Point,double Center)
	{
		return {Center+Longitude(Point.X-Center),Point.Y};
	}

	static FVector Unit(FVector2D P)
	{
		const double Lon = Longitude(P.X)/Radius, Lat = -P.Y/Radius;
		const double CosLat = FMath::Cos(Lat);
		return {CosLat*FMath::Cos(Lon),CosLat*FMath::Sin(Lon),FMath::Sin(Lat)};
	}

	static double Distance(FVector2D A,FVector2D B)
	{
		const auto U=Unit(A), V=Unit(B);
		return Radius*FMath::Atan2((U^V).Size(),U|V);
	}

	static FVector2D Along(FVector2D A,FVector2D B,double Fraction)
	{
		if (Fraction<=0) return Canonical(A);
		if (Fraction>=1) return Canonical(B);
		const auto U=Unit(A), V=Unit(B);
		const double Angle = FMath::Atan2((U^V).Size(),U|V);
		if (Angle<1.e-12) return Canonical(B);
		FVector Tangent = V-U*(U|V);
		// Antipodes admit many shortest arcs. Pick a stable one in both directions.
		if (!Tangent.Normalize(1.e-24))
		{
			const FVector Axis = FMath::Abs(U.Z)<.9 ? FVector::UpVector : FVector::ForwardVector;
			Tangent = (Axis-U*(U|Axis)).GetSafeNormal();
		}
		const auto P = U*FMath::Cos(Angle*Fraction)+Tangent*FMath::Sin(Angle*Fraction);
		return Canonical({Radius*FMath::Atan2(P.Y,P.X),-Radius*FMath::Atan2(P.Z,P.Size2D())});
	}

	static FVector2D Heading(FVector2D From,FVector2D To)
	{
		return (Near(Along(From,To,.01),From.X)-From).GetSafeNormal();
	}
};

// The expedition is a single sphere with twice the circumference of the
// authored board. Angular math and the original test arena stay unchanged.
struct FRealmGlobe
{
	static constexpr int Scale=2;
	static constexpr int Circumference=Scale*FGlobe::Circumference;
	static constexpr double Radius=Scale*FGlobe::Radius;
	static constexpr double Pole=Scale*FGlobe::Pole;
	static constexpr double TerrainHeight=Scale*FGlobe::TerrainHeight;
	static double Longitude(double X) { return Scale*FGlobe::Longitude(X/Scale); }
	static FVector2D Canonical(FVector2D P) { return FGlobe::Canonical(P/Scale)*Scale; }
	static FVector2D Near(FVector2D P,double X) { return FGlobe::Near(P/Scale,X/Scale)*Scale; }
	static double Distance(FVector2D A,FVector2D B) { return Scale*FGlobe::Distance(A/Scale,B/Scale); }
	static FVector2D Along(FVector2D A,FVector2D B,double T) { return FGlobe::Along(A/Scale,B/Scale,T)*Scale; }
	static FVector2D Heading(FVector2D A,FVector2D B) { return FGlobe::Heading(A/Scale,B/Scale); }
};
}
