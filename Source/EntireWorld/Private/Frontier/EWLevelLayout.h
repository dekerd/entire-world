#pragma once

#include "CoreMinimal.h"

namespace EW::Frontier
{
struct FLevelLayout
{
	static constexpr int Regions[][3]={{1,3,4},{2,5,6}};
	TArray<FVector2D> Cities, Camps;
	static TOptional<FLevelLayout> Build(const TArray<FVector2D>& Towns, const TArray<FVector2D>& Sites,
		int32 Seed, bool Generated);
};
}
