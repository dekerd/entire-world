#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
ERealmEffect FRealm::Interact(FRealmPair Pair,ERealmIntent Intent,int Amount,int Tier,int Slot)
{
	using Kind=FRealmObject::EKind;
	using Action=ERealmIntent;
	using Result=ERealmEffect;
	const auto& A=Pair.From;
	const auto& B=Pair.To;
	const int I=A.Id,J=B.Id;
	const bool Actor=A.Kind==Kind::Actor && I>=0 && I<int(UE_ARRAY_COUNT(Leaders));
	const bool Click=Intent==Action::Select;
	const bool Command=Intent==Action::Command;
	auto Apply=[](bool Ok){return Ok ? Result::Done : Result::None;};
	if (Intent==Action::Invoke && Actor && B.Kind==Kind::Front && Defense.Leader==I) return Apply(Cast(J));
	if (Phase!=ERoundStage::Manage) return Result::None;
	if (B.Kind==Kind::Front)
	{
		if (Intent==Action::Reinforce && A.Kind==Kind::Town && Cities.IsValidIndex(I))
			return Apply(Allocate(I,J,Defense.Battle.Levy[I]+Amount));
		if (!Actor || Intent!=Action::Appoint || Leaders[I].Delivering) return Result::None;
		for (int K=0;K<int(UE_ARRAY_COUNT(Leaders));++K)
			if (K!=I && Leaders[K].Front==J) Assign(K,J);
		return Apply(Assign(I,J));
	}
	if (B.Kind==Kind::Actor && Click && J>=0 && J<int(UE_ARRAY_COUNT(Leaders))) return Result::Focus;
	if (B.Kind==Kind::Field && Command && Actor && Travel(I,B.At)) return Result::Moving;
	if (B.Kind==Kind::Site && J>=0 && J<int(UE_ARRAY_COUNT(Sites)) && Territory.Known(Sites[J].At))
	{
		if (Actor && (Command || Click) && Available(J) && Explore(I,J)) return Result::Moving;
		return Click ? Result::Inspect : Result::None;
	}
	if (B.Kind!=Kind::Town || !Cities.IsValidIndex(J)) return Result::None;
	const auto& C=Cities[J];
	if (!C.Friendly && !Territory.Known(C.At)) return Result::None;
	if (Intent==Action::Siege && A.Kind==Kind::Town && I==SourceFor(J)) return Apply(Attack(Amount,J));
	if (Click)
	{
		if (Actor && C.Friendly) return Result::Preview;
		if (A==B) return C.Friendly ? Result::Enter : Result::Scout;
		return Result::SelectTown;
	}
	if (!Actor) return Result::None;
	if (Command)
	{
		if (Visitor(J,I)!=I && !Travel(I,Gate(J))) return Result::None;
		return C.Friendly ? Result::Visiting : Result::Moving;
	}
	if (!C.Friendly) return Result::None;
	if (Intent==Action::Offer && J==0) return Apply(Offer(I));
	if (Visitor(J,I)!=I) return Result::None;
	if (Intent==Action::Exchange) return Result::Preview;
	if (Intent==Action::MoveStack) return Apply(Transfer(J,I,Tier,Slot,Amount));
	if (Intent==Action::Learn) return Apply(Learn(J,I));
	return Result::None;
}
}
