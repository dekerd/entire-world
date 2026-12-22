#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
bool FRealm::CanMeet(int From,int To) const
{
	return !Title && !Transition.Active() && Phase==ERoundStage::Manage && EncounterHero==INDEX_NONE &&
		From!=To && HasHero(From) && HasHero(To) && !Leaders[To].Remaining &&
		Leaders[To].Site==INDEX_NONE && Leaders[To].Assault==INDEX_NONE;
}

bool FRealm::MeetingPlanned(int From,int To) const
{
	return CanMeet(From,To) && FRealmGlobe::Distance(Leaders[From].Goal(),Leaders[To].At)<.01;
}

bool FRealm::Together(int From,int To) const
{
	return MeetingPlanned(From,To) && !Leaders[From].Remaining &&
		Leaders[From].Site==INDEX_NONE && Leaders[From].Assault==INDEX_NONE;
}

ERealmEffect FRealm::Interact(FRealmPair Pair,ERealmIntent Intent,int Amount,int Index,int Slot)
{
	using Kind=FRealmObject::EKind;
	using Action=ERealmIntent;
	using Result=ERealmEffect;
	if (Transition.Active()) return Result::None;
	const auto& A=Pair.From;
	const auto& B=Pair.To;
	const int I=A.Id,J=B.Id;
	const bool Actor=A.Kind==Kind::Actor && I>=0 && I<HeroCount;
	const bool Click=Intent==Action::Select;
	const bool Command=Intent==Action::Command;
	auto Apply=[](bool Ok){return Ok ? Result::Done : Result::None;};
	if (Intent==Action::Ascend && Actor && B.Kind==Kind::Site) return Apply(Ascend(I,J));
	if (Intent==Action::Invoke && Actor && B.Kind==Kind::Front && Engagement().Leader==I) return Apply(Cast(J,Amount));
	if (Phase!=ERoundStage::Manage) return Result::None;
	if (Intent==Action::Hire)
	{
		// The target is the next army slot. The profile comes from the selected card.
		if (A.Kind!=Kind::Town || B.Kind!=Kind::Actor || J!=HeroCount || !Taverns.IsValidIndex(I) ||
			(Amount!=0 && Amount!=Week())) return Result::None;
		const int Profile=Index==0 ? Taverns[I].FirstCandidate() : Index;
		if (!CanHire(I,Profile)) return Result::None;
		Wealth-=HireGold;
		JoinHero(I,EHeroId(Profile));
		Started=true;
		return Result::Done;
	}
	if (Intent==Action::MoveStack) return Apply(MoveStack(Pair,Index,Slot,Amount));
	if (B.Kind==Kind::Front && Actor && Intent==Action::Appoint) return Apply(Assign(I,J));
	if (B.Kind==Kind::Actor && Click && J>=0 && J<HeroCount) return Result::Focus;
	if (Actor && Command && B.Kind==Kind::Actor && I!=J && HasHero(J))
	{
		if (!CanMeet(I,J))
		{
			if (Leaders[J].Remaining) Notify(Leaders[J].Name+TEXT(" 이동 중"));
			return Result::None;
		}
		if (!Together(I,J) && !Travel(I,Leaders[J].At)) return Result::None;
		return MeetingPlanned(I,J) ? Result::Meeting : Result::Moving;
	}
	if (B.Kind==Kind::Field && Command && Actor && Travel(I,B.At)) return Result::Moving;
	if (B.Kind==Kind::Site && Sites.IsValidIndex(J) && Territory.Known(Sites[J].At))
	{
		if (Actor && Intent==Action::Choose)
			return Apply(Sites[J].ExpeditionSite() ? ChooseWonder(I,J,Amount) : ChooseGift(I,J,Amount));
		if (Actor && J==EncounterSite && (Intent==Action::Engage || Intent==Action::Withdraw))
			return Apply(ResolveEncounter(I,Intent==Action::Engage));
		if (Actor && Command && Available(J) && Explore(I,J)) return Result::Moving;
		if (Actor && Command && EncounterHero<0 && SupplyPost(J) && Leaders[I].Site<0 && !Leaders[I].Delivering &&
			Travel(I,ExplorePoint(J,Leaders[I].At))) return Result::Moving;
		return Click ? Result::Inspect : Result::None;
	}
	if (B.Kind!=Kind::Town || !Cities.IsValidIndex(J)) return Result::None;
	const auto& C=Cities[J];
	if (!C.Friendly && !Territory.Known(C.At)) return Result::None;
	if (Intent==Action::Settle && A.Kind==Kind::Site) return Apply(Annex(I,J));
	if (Click) return Result::SelectTown;
	if (A.Kind==Kind::Town && Cities.IsValidIndex(I) && Cities[I].Friendly)
	{
		if (Intent==Action::Reinforce) return Apply(Reinforce(I,J,Amount));
		if (Intent==Action::SendStack && FRealmArmy::Valid(Index)) return Apply(Reinforce(I,J,Amount,Index,Slot));
		if (Command) return A==B || !C.Friendly ? Result::Enter : Result::Reinforce;
	}
	if (!Actor) return Result::None;
	if (!C.Friendly)
	{
		if (Command) return Result::AssaultPreview;
		if (Intent!=Action::Siege) return Result::None;
		return StartAssault(I,J) ? Result::Moving : Result::AssaultPreview;
	}
	if (Command)
	{
		if (!Visit(I,J)) return Result::None;
		if (!AtCity(J,Leaders[I].Goal())) return Result::Moving;
		return Result::Visiting;
	}
	if (Intent==Action::Offer) return Apply(Offer(I,J));
	if (Visitor(J,I)!=I) return Result::None;
	if (Intent==Action::Exchange) return Result::Preview;
	if (Intent==Action::Learn) return Apply(Learn(J,I,Index-1));
	return Result::None;
}
}
