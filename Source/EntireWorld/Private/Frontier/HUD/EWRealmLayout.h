#pragma once

#include "CoreMinimal.h"

namespace EW::Frontier::HUD
{
// Keep rewards and the controls they fly to in the same virtual coordinates.
inline constexpr float RealmTokenX(int Index) { return 270+Index*80; }
inline int RealmHeroFirst(int Active) { return FMath::Max(Active,0)/2*2; }
inline FVector2D RealmHeroPortrait(int Id,int Count,int Active)
{
	const int First=RealmHeroFirst(Active);
	if (Id<First || Id>=First+2) return {397.,723.};
	return {Count==First+1 ? 397. : 356.+82*(Id-First),780.};
}
}
