#pragma once

#include "CoreMinimal.h"

namespace EW::Frontier
{
// Equidistant cylindrical projection. X is east, Y is south, in equatorial world units.
struct FGlobe
{
	static constexpr int Circumference = 19800;
	static constexpr double Radius = Circumference/(2.0*UE_DOUBLE_PI);
	static constexpr double Pole = Circumference/4.;
	static constexpr double TerrainHeight = 11200.;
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
}
