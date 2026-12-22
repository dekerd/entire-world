#pragma once

#include "CoreMinimal.h"

namespace EW::Frontier
{
// Identity is stable. Army slots, the visiting hero and the defender use recruitment order.
enum class EHeroId : uint8
{
	Leon, Serin, Arin, Bor, Yeonhwa, Kadir, Mire, Somok, Ciel, Rakan,
	Noa, Toran, Yura, Vian, Orba, Heda, Reve, Nisha, Count
};

struct FTavern
{
	int Week=0;
	static constexpr int SeatCount=3;
	int Seats[SeatCount]={INDEX_NONE,INDEX_NONE,INDEX_NONE};
	TArray<int,TInlineAllocator<int(EHeroId::Count)>> Order;
	int FirstCandidate() const
	{
		// Unaffected seats keep their position even when the supply runs out.
		for (int Seat:Seats) if (Seat>0) return Seat;
		return INDEX_NONE;
	}
	bool Contains(int Id) const
	{
		for (int Seat:Seats) if (Id==Seat && Id>=0) return true;
		return false;
	}
};

struct FHeroProfile
{
	const TCHAR* Name;
	const TCHAR* Title;
	const TCHAR* Trait;
	const TCHAR* Spell;
	const TCHAR* Effect;
	static constexpr int Count=int(EHeroId::Count);
	static const FHeroProfile& Get(EHeroId Id);
};
}
