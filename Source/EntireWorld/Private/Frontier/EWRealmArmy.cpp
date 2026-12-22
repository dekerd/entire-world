#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
int FRealmArmy::Total() const
{
	int N=0;
	for (const auto& S:Stacks) N+=S.Count;
	return N;
}

int FRealmArmy::Fighters() const
{
	int N=0;
	for (const auto& S:Stacks) N+=FMath::Min(FUnitProfile::FrontRank,S.Count);
	return N;
}

int FRealmArmy::Groups() const
{
	int N=0;
	for (const auto& S:Stacks) if (S.Count) ++N;
	return N;
}

int FRealmArmy::RegularsFrom(int City) const
{
	int N=0;
	for (const auto& S:Stacks) if (S.RegularFrom(City)) N+=S.Count;
	return N;
}

bool FRealmArmy::Accepts(int Slot,int Origin,int Tier,ECompany Kind,int Branch) const
{
	return Valid(Slot) && Stacks[Slot].Fits(Origin,Tier,Kind,Branch);
}

int FRealmArmy::FindSlot(int Origin,int Tier,ECompany Kind,int Branch) const
{
	int Free=INDEX_NONE;
	for (int I=0;I<Size;++I)
	{
		if (!Accepts(I,Origin,Tier,Kind,Branch)) continue;
		if (Stacks[I].Count) return I;
		if (Free==INDEX_NONE) Free=I;
	}
	return Free;
}

void FRealmArmy::Put(int Slot,FRealmStack Stack)
{
	check(Stack.Count>0 && Stack.City>=0 && Stack.Tier>=1 && Stack.Tier<=FCity::Tiers);
	Stack.School=Stack.Company==ECompany::Regular ? Lineage::Bound(Stack.Tier,Stack.School) : INDEX_NONE;
	check(Accepts(Slot,Stack.City,Stack.Tier,Stack.Company,Stack.School));
	Stack.Count+=Stacks[Slot].Count;
	Stacks[Slot]=Stack;
}

FRealmStack FRealmArmy::Take(int Slot,int Count)
{
	check(Valid(Slot) && Count>0 && Count<=Stacks[Slot].Count);
	auto& Source=Stacks[Slot];
	const auto Taken=Source.WithCount(Count);
	Source.Count-=Count;
	if (!Source.Count) Source={};
	return Taken;
}

FRealmArmy FRealmArmy::Pick(int Count) const
{
	// Preserve slot addresses. Equal ranks deploy from left to right.
	FRealmArmy Part;
	for (int Tier=FCity::Tiers;Tier>0 && Count>0;--Tier)
		for (int I=0;I<Size && Count>0;++I)
		{
			const auto& U=Stacks[I];
			if (!U.Count || U.Tier!=Tier) continue;
			Part[I]=U.WithCount(FMath::Min(U.Count,Count));
			Count-=Part[I].Count;
		}
	return Part;
}

void FRealmArmy::Subtract(const FRealmArmy& Part)
{
	for (int I=0;I<Size;++I) if (Part[I].Count)
	{
		check(Stacks[I].Fits(Part[I]));
		Take(I,Part[I].Count);
	}
}

bool FRealmArmy::Receive(const FRealmArmy& Part,int ArrivalSlot)
{
	if (ArrivalSlot!=INDEX_NONE && (!Valid(ArrivalSlot) || Part.Groups()!=1)) return false;
	auto Next=*this;
	for (const auto& Stack:Part.Stacks)
	{
		if (!Stack.Count) continue;
		const int Slot=ArrivalSlot==INDEX_NONE ? Next.FindSlot(Stack) : ArrivalSlot;
		if (!Valid(Slot) || !Next[Slot].Fits(Stack)) return false;
		Next.Put(Slot,Stack);
	}
	*this=Next;
	return true;
}

int FRealm::MaxPickup(int City,int Hero) const
{
	if (Phase!=ERoundStage::Manage || !Cities.IsValidIndex(City) || !Cities[City].Friendly || !HasHero(Hero)) return 0;
	const auto& H=Leaders[Hero];
	const auto& Army=Works[City].Garrison;
	int Free=FRealmArmy::Size-H.Army.Groups(), Possible=0;
	// Multiple stacks of the same unit can share one destination slot.
	TArray<int,TInlineAllocator<FRealmArmy::Size>> NewStacks;
	for (int I=0;I<FRealmArmy::Size;++I)
	{
		const auto& U=Army[I];
		if (!U.Count) continue;
		int N=0;
		for (int J=0;J<FRealmArmy::Size;++J)
		{
			if (!Army[J].Count || !Army[J].Fits(U)) continue;
			if (J<I) break;
			N+=Army[J].Count;
		}
		if (!N) continue;
		bool Merge=false;
		for (const auto& S:H.Army.Stacks) if (S.Count && S.Fits(U)) { Merge=true; break; }
		if (Merge) Possible+=N;
		else NewStacks.Add(N);
	}
	NewStacks.Sort();
	while (Free>0 && !NewStacks.IsEmpty()) { Possible+=NewStacks.Pop(); --Free; }
	return FMath::Max(0,FMath::Min(Possible,H.Capacity()-H.Total()));
}

const FRealmArmy* FRealm::Roster(FRealmObject Owner) const
{
	using K=FRealmObject::EKind;
	if (Owner.Kind==K::Actor && HasHero(Owner.Id)) return &Leaders[Owner.Id].Army;
	if (Owner.Kind==K::Town && Cities.IsValidIndex(Owner.Id)) return &Works[Owner.Id].Garrison;
	return nullptr;
}

FStackMove FRealm::PreviewMove(FRealmPair Pair,int From,int To) const
{
	using K=FRealmObject::EKind;
	const auto& A=Pair.From;
	const auto& B=Pair.To;
	const auto* SourceArmy=Roster(A);
	const auto* TargetArmy=Roster(B);
	if (Title || Transition.Active() || Phase!=ERoundStage::Manage || !SourceArmy || !TargetArmy ||
		!FRealmArmy::Valid(From) || !FRealmArmy::Valid(To)) return {};
	const bool Same=A==B;
	const bool FromTown=A.Kind==K::Town, ToTown=B.Kind==K::Town;
	if (Same ? From==To : FromTown && ToTown) return {};
	const bool Meeting=!Same && !FromTown && !ToTown;
	if (Meeting && !Together(A.Id,B.Id)) return {};
	const int Town=FromTown ? A.Id : B.Id;
	const int Hero=FromTown ? B.Id : A.Id;
	if ((FromTown || ToTown) && (!Cities[Town].Friendly || (Expedition && Destination==Town))) return {};
	if (!Same && !Meeting && Visitor(Town,Hero)!=Hero) return {};

	const auto& U=(*SourceArmy)[From];
	const auto& V=(*TargetArmy)[To];
	if (!U.Count) return {};
	const bool Swap=!V.Fits(U);
	if (Same) return {U.Count,Swap};

	const auto Room=[&](int Id){ return Leaders[Id].Capacity()-Leaders[Id].Total(); };
	if (Swap)
	{
		if (!FromTown && V.Count-U.Count>Room(A.Id)) return {};
		if (!ToTown && U.Count-V.Count>Room(B.Id)) return {};
		return {U.Count,true};
	}
	return {ToTown ? U.Count : FMath::Clamp(Room(B.Id),0,U.Count),false};
}

void FRealm::FlashSlot(int City,int Slot)
{
	Works[City].Flash=.3f;
	Works[City].FlashSlot=Slot;
}

bool FRealm::MoveStack(FRealmPair Pair,int From,int To,int Count)
{
	const auto Move=PreviewMove(Pair,From,To);
	if (Count<=0 || Count>Move.Limit || (Move.Swap && Count!=Move.Limit)) return false;
	using K=FRealmObject::EKind;
	auto Army=[&](const FRealmObject& O)->FRealmArmy&
	{
		return O.Kind==K::Town ? Works[O.Id].Garrison : Leaders[O.Id].Army;
	};
	auto& A=Army(Pair.From);
	auto& B=Army(Pair.To);
	if (Pair.From.Kind==K::Actor && Pair.To.Kind==K::Actor && Pair.From!=Pair.To)
	{
		auto HandOver=[&](const FRealmStack& Unit,int Amount,int FromHero,int ToHero)
		{
			if (Unit.Company==ECompany::Regular)
				Remember(ERealmWitness::Transfer,Unit.City,Amount,FromHero,ToHero);
		};
		HandOver(A[From],Count,Pair.From.Id,Pair.To.Id);
		if (Move.Swap) HandOver(B[To],B[To].Count,Pair.To.Id,Pair.From.Id);
	}
	if (Move.Swap) Swap(A[From],B[To]);
	else B.Put(To,A.Take(From,Count));
	if (Pair.To.Kind==K::Town) FlashSlot(Pair.To.Id,To);
	return true;
}
}
