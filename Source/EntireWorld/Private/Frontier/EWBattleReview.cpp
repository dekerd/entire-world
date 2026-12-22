#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
// EW: DP-BATTLEFRONT
void FBattleReview::Capture(const FDefense& Draft,const FCommander& Leader)
{
	*this={};
	// Preserve prepared ranks, actual equipment, old stats and the consumed second life.
	if (Draft.Battle.HasOpeningChoice()) Start=MakeShared<FSnapshot>(FSnapshot{Draft,Leader});
}

bool FRealm::CanReview() const
{
	return Phase==ERoundStage::Report && !Transition.Active() && Review.Available() && !Engagement().Retreated;
}

void FBattleReview::Record(float Seconds,int Page)
{
	if (Start && !Copy) Commands.Add({Seconds,Page});
}

bool FBattleReview::Open()
{
	if (!Start || (Copy && Copy->Battle.Stage==ERoundStage::Fight)) return false;
	Copy=Start->Fight;
	Next=Applied=0;
	Pending=0;
	return true;
}

bool FBattleReview::Play()
{
	if (!Copy || Copy->Battle.Stage!=ERoundStage::Draft) return false;
	Copy->Battle.Stage=ERoundStage::Fight;
	return true;
}

void FBattleReview::Advance(float Seconds)
{
	if (!Copy || Copy->Battle.Stage!=ERoundStage::Fight || Seconds<=0) return;
	auto& B=Copy->Battle;
	Pending+=Seconds*(DoubleSpeed ? 2 : 1);
	constexpr double Step=FBattlefront::TickSeconds;
	while (Pending+1.e-8>=Step)
	{
		Pending-=Step;
		// Never skip a spell during a long frame. The clock is the same fixed-step
		// simulation clock used by the original Cast, independent of replay speed.
		while (Commands.IsValidIndex(Next) && Commands[Next].At<=B.FightSeconds)
		{
			if (Copy->CastPower(Start->Leader,Commands[Next].Page)) ++Applied;
			++Next;
		}
		const auto Result=Copy->Advance(float(Step));
		if (Result==EPhase::Playing) continue;
		Copy->Won=Result==EPhase::Won;
		B.Stage=ERoundStage::Report;
		return;
	}
}
}
