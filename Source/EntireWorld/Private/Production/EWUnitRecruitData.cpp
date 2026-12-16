#include "EW/Production/EWUnitRecruitData.h"

// EW: DP-RECRUIT
FEWUnitStack UEWUnitRecruitData::MakeUnitStack(int32 CountOverride) const
{
	FEWUnitStack Stack;
	Stack.UnitClass = UnitClass;
	Stack.UnitData = UnitData;
	Stack.Count = CountOverride > 0 ? CountOverride : FMath::Max(1, UnitsPerProduction);
	Stack.Tier = Tier;
	Stack.AttributeMask = AttributeMask;
	return Stack;
}
