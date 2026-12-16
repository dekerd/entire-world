#include "EW/Run/EWRunStateSubsystem.h"

void UEWRunStateSubsystem::SetArmyRoster(const FEWArmyRoster& NewArmyRoster)
{
	ArmyRoster = NewArmyRoster;
	ArmyRoster.Compact();
}

void UEWRunStateSubsystem::ClearArmyRoster()
{
	ArmyRoster.Clear();
}

// EW: DP-ROSTER
int32 UEWRunStateSubsystem::AddUnitStack(const FEWUnitStack& UnitStack)
{
	return ArmyRoster.AddStack(UnitStack);
}

bool UEWRunStateSubsystem::RemoveUnitStack(const FEWUnitStack& UnitStack)
{
	return ArmyRoster.RemoveStack(UnitStack);
}

int32 UEWRunStateSubsystem::GetTotalUnitCount() const
{
	return ArmyRoster.GetTotalUnitCount();
}
