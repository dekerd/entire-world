#pragma once

#include "CoreMinimal.h"

namespace EW::Production
{
	// EW: DP-POPULATION
	inline float Cooldown(float BaseSeconds, int32 Population, float BonusPerPerson)
	{
		const float Bonus = FMath::Max(Population, 1) - 1;
		const float Rate = 1.f + Bonus * FMath::Max(0.f, BonusPerPerson);
		return FMath::Max(0.1f, BaseSeconds / Rate);
	}

	inline int32 Advance(float& Progress, float Elapsed, float Period)
	{
		if (Elapsed <= 0.f || Period <= 0.f || !FMath::IsFinite(Elapsed)) return 0;
		const double Total = static_cast<double>(Progress) + Elapsed;
		const double Cycles = Total / Period;
		if (Cycles >= MAX_int32)
		{
			Progress = 0.f;
			return MAX_int32;
		}
		const int32 Completed = static_cast<int32>(Cycles);
		Progress = static_cast<float>(Total - static_cast<double>(Completed) * Period);
		return Completed;
	}
}
