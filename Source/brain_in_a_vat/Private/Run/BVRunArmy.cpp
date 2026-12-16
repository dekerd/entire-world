#include "EW/Run/BVRunStateSubsystem.h"

void UBVRunStateSubsystem::SetArmyRoster(const FBVArmyRoster& NewArmyRoster)
{
	ArmyRoster = NewArmyRoster;
	ArmyRoster.Compact();
}

void UBVRunStateSubsystem::ClearArmyRoster()
{
	ArmyRoster.Clear();
}

// EW: DP-ROSTER
int32 UBVRunStateSubsystem::AddUnitStack(const FBVUnitStack& UnitStack)
{
	return ArmyRoster.AddStack(UnitStack);
}

bool UBVRunStateSubsystem::RemoveUnitStack(const FBVUnitStack& UnitStack)
{
	return ArmyRoster.RemoveStack(UnitStack);
}

int32 UBVRunStateSubsystem::GetTotalUnitCount() const
{
	return ArmyRoster.GetTotalUnitCount();
}
