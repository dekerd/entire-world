#include "EW/Production/BVUnitRecruitData.h"

// EW: DP-RECRUIT
FBVUnitStack UBVUnitRecruitData::MakeUnitStack(int32 CountOverride) const
{
	FBVUnitStack Stack;
	Stack.UnitClass = UnitClass;
	Stack.UnitData = UnitData;
	Stack.Count = CountOverride > 0 ? CountOverride : FMath::Max(1, UnitsPerProduction);
	Stack.Tier = Tier;
	Stack.AttributeMask = AttributeMask;
	return Stack;
}
