#include "EW/Frontier/EWCampaign.h"

namespace EW::Frontier
{
// EW: DP-BATTLEFRONT
bool FBattlefront::HasOpeningChoice() const
{
	if (Stage!=ERoundStage::Draft) return false;
	bool Ally=false;
	int Enemies=0;
	for (const auto& U:Units)
	{
		if (U.HP<=0 || U.Slot<0 || U.Slot>=Slots) continue;
		if (U.Friendly()) Ally=true;
		else ++Enemies;
	}
	return Ally && Enemies>=2;
}

bool FBattlefront::ToggleOpening(int SourceSlot,int TargetSlot)
{
	if (SourceSlot<0 || SourceSlot>=Slots || TargetSlot<0 || TargetSlot>=Slots || !HasOpeningChoice()) return false;
	const int I=UnitAtSlot(true,SourceSlot), J=UnitAtSlot(false,TargetSlot);
	if (I==INDEX_NONE || J==INDEX_NONE || Units[I].HP<=0 || Units[J].HP<=0) return false;
	Opening=Opening.Source==SourceSlot && Opening.Target==TargetSlot ? FOpeningOrder{} : FOpeningOrder{SourceSlot,TargetSlot};
	return true;
}

int FBattlefront::OpeningTarget(const FFrontUnit& U,int TargetSlot) const
{
	const int J=UnitAtSlot(false,TargetSlot);
	if (!U.Friendly() || J==INDEX_NONE || Units[J].HP<=0) return INDEX_NONE;
	const int Aim=GuardedTarget(U,J);
	if ((U.AimAt(Units[Aim])-U.At()).SizeSquared()<=U.ReachSquared()) return Aim;

	// Walk towards the mark, but fight an enemy in contact instead of pushing through it.
	// Archers can pass up an earlier shot at range, not an opponent already at their feet.
	int BlockingIndex=INDEX_NONE;
	double Best=FMath::Square(FMath::Min(150,U.Stats.Range)+.01);
	for (int I=0;I<Units.Num();++I)
	{
		const auto& V=Units[I];
		if (V.Friendly() || V.HP<=0) continue;
		const double Gap=(U.AimAt(V)-U.At()).SizeSquared();
		if (Gap<=Best) { BlockingIndex=I; Best=Gap; }
	}
	return BlockingIndex==INDEX_NONE ? Aim : GuardedTarget(U,BlockingIndex);
}

void FBattlefront::ResolveOpening(const FFrontUnit& Victim,bool Forced,int Hits,int Damage)
{
	using Result=FOpeningOrder::EResult;
	Opening.Result=Victim.Friendly() ? Result::Betrayed : Victim.Slot==Opening.Target ? Result::Hit :
		Forced ? Result::Flanked : Result::Intercepted;
	Opening.ResolvedAt=FightSeconds;
	Opening.Impact=Victim.At();
	Opening.Hits=Hits;
	Opening.Damage=Damage;
}

void FBattlefront::OpeningLoss(const FFrontUnit& Dead)
{
	if (Dead.Slot!=(Dead.Friendly() ? Opening.Source : Opening.Target)) return;
	Opening.Result=Dead.Friendly() ? FOpeningOrder::EResult::SourceLost : FOpeningOrder::EResult::TargetLost;
	Opening.ResolvedAt=FightSeconds;
	Opening.Impact=Dead.At();
}
}
