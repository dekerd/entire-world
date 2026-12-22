#pragma once

#include "CoreMinimal.h"

namespace EW::Frontier::HUD
{
// Keep rewards and the controls they fly to in the same virtual coordinates.
inline constexpr float RealmTokenX(int Index) { return 270+Index*80; }
inline FVector2D RealmHeroPortrait(int Id,int Count)
{
	return {Count==1 ? 397. : 356.+82*Id,782.};
}
}
