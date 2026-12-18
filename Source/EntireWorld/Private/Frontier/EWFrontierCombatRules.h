#pragma once

#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier::CombatRules
{
inline constexpr double SiegeRange = 640.;

inline bool Strike(float& Timer, float Delta)
{
	Timer += Delta;
	if (Timer+1.e-5f<StrikePeriod) return false;
	Timer = FMath::Max(0.f,Timer-StrikePeriod);
	return true;
}

// Only the front soldier can have partial health. Carry the remainder between blows.
inline void Hurt(int& Count, int& Wounds, int Damage)
{
	const int Remaining = FMath::Max(0,Count*SoldierHP-Wounds-Damage);
	Count = (Remaining+SoldierHP-1)/SoldierHP;
	Wounds = Count*SoldierHP-Remaining;
}
}
