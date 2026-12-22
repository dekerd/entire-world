#include "EW/Frontier/EWRealm.h"

namespace EW::Frontier
{
void FHeroGrowth::Add(EHeroSource Cause,int Level)
{
	check(Cause<EHeroSource::Count);
	Pending.Add({++NextNumber,Cause,Level,++Draws[int(Cause)]});
}

FHeroGrowth::FHand FHeroGrowth::Deal(int32 WorldSeed,EHeroId Owner) const
{
	FHand Hand;
	if (Pending.IsEmpty() || Owner>=EHeroId::Count) return Hand;
	const auto& Claim=Pending[0];
	const auto Seed=HashCombine(HashCombine(uint32(WorldSeed)^0x708e35bau,uint32(Owner)),
		HashCombine(uint32(Claim.Cause),uint32(Claim.Roll)));
	// Independent decks. Visiting the tavern, changing equipment, and casting
	// a spell cannot advance or reroll a pending hand.
	auto Shuffle=[&](auto& Deck,EHeroGift Kind)
	{
		FRandomStream Stream(int32(HashCombine(Seed,uint32(Kind))));
		for (int I=Deck.Num()-1;I>0;--I) Deck.Swap(I,Stream.RandRange(0,I));
	};
	using FDeck=TArray<int,TInlineAllocator<24>>;
	FDeck Items, Talents, Powers;
	for (int I=0;I<int(EHeroGear::Discovery);++I)
		if (!(Gear & (1u<<I))) Items.Add(I);
	Shuffle(Items,EHeroGift::Gear);
	const bool LevelUp=Claim.Cause==EHeroSource::Level;
	if (LevelUp)
	{
		for (int I=0;I<int(EHeroTalent::Count);++I)
			if (Ranks[I]<MaxRank) Talents.Add(I);
		for (int I=0;I<FHeroProfile::Count;++I)
			if (I!=int(Owner) && !Knows(EHeroId(I))) Powers.Add(I);
		Shuffle(Talents,EHeroGift::Talent);
		Shuffle(Powers,EHeroGift::Spell);
		if (Talents.Num()) Hand.Add({EHeroGift::Talent,Talents.Pop()});
		if (Powers.Num()) Hand.Add({EHeroGift::Spell,Powers.Pop()});
	}
	// Every source favors one part. Offer distinct parts before offering two
	// weapons (for example), and allow all remaining parts if a pool runs dry.
	const auto Preferred=FHeroCard::Favored(Claim.Cause);
	uint32 Selected=0;
	while (Items.Num() && Hand.Num()<Choices)
	{
		int Best=0, Priority=-1;
		for (int I=0;I<Items.Num();++I)
		{
			const auto Part=FHeroCard::Slot(EHeroGear(Items[I]));
			const int Score=4*int(!(Selected & (1u<<int(Part))))+2*int(!Selected && Preferred==Part);
			if (Score>Priority) { Best=I; Priority=Score; }
		}
		const auto Item=EHeroGear(Items[Best]);
		Selected|=1u<<int(FHeroCard::Slot(Item));
		Hand.Add(FHeroCard::Gear(Item));
		Items.RemoveAt(Best);
	}
	while (Hand.Num()<Choices && (Talents.Num() || Powers.Num()))
	{
		if (Talents.Num()) Hand.Add({EHeroGift::Talent,Talents.Pop()});
		else Hand.Add({EHeroGift::Spell,Powers.Pop()});
	}
	if (Hand.Num()<Choices)
	{
		FDeck Supplies={0,1,2,3,4};
		Shuffle(Supplies,EHeroGift::Supply);
		while (Hand.Num()<Choices) Hand.Add({EHeroGift::Supply,Supplies.Pop()});
	}
	return Hand;
}

bool FCommander::Owns(EHeroGear Item) const
{
	if (Item<EHeroGear::Discovery) return (Growth.Gear & (1u<<int(Item)))!=0;
	if (Item<EHeroGear::Fang) return (Equipment & (1<<(int(Item)-int(EHeroGear::Discovery))))!=0;
	if (Item==EHeroGear::Fang) return Fang;
	return Item==EHeroGear::EchoBell && EchoBell;
}

EHeroGear FCommander::ItemAt(EKitSlot Slot) const
{
	if (Slot>=EKitSlot::Count) return EHeroGear::Count;
	const int Value=Growth.Active[int(Slot)];
	if (Value<0) return EHeroGear::Count;
	if (Value>0) return Owns(EHeroGear(Value-1)) ? EHeroGear(Value-1) : EHeroGear::Count;
	// Compatibility with a commander assembled from original exploration flags.
	if (Equipment || Fang || EchoBell)
		for (int I=int(EHeroGear::Discovery);I<int(EHeroGear::Count);++I)
			if (FHeroCard::Slot(EHeroGear(I))==Slot && Owns(EHeroGear(I))) return EHeroGear(I);
	return EHeroGear::Count;
}

int FCommander::WornCount() const
{
	int Count=0;
	for (int I=0;I<int(EKitSlot::Count);++I) Count+=int(ItemAt(EKitSlot(I))!=EHeroGear::Count);
	return Count;
}

bool FCommander::Receive(EHeroGear Item)
{
	if (Item>=EHeroGear::Count || Owns(Item)) return false;
	const auto Slot=FHeroCard::Slot(Item);
	const auto Old=ItemAt(Slot);
	if (Item<EHeroGear::Discovery) Growth.Gear|=1u<<int(Item);
	else if (Item<EHeroGear::Fang) Equipment|=1<<(int(Item)-int(EHeroGear::Discovery));
	else if (Item==EHeroGear::Fang) Fang=true;
	else EchoBell=true;
	Growth.Active[int(Slot)]=int8(1+int(Old==EHeroGear::Count ? Item : Old));
	return true;
}

int FRealm::GearSite(EHeroGear Item) const
{
	if (Item<EHeroGear::Discovery || Item>=EHeroGear::Count) return INDEX_NONE;
	if (Item==EHeroGear::Fang) return Sites.IsValidIndex(Den) ? Den : INDEX_NONE;
	if (Item==EHeroGear::EchoBell)
		return Sites.IndexOfByPredicate([](const FRealmSite& S){return S.Belfry();});
	const auto Kind=EDiscovery(int(Item)-int(EHeroGear::Discovery));
	return Sites.IndexOfByPredicate([Kind](const FRealmSite& S){return S.Discovery==Kind;});
}

bool FRealm::CanLocateGear(EHeroGear Item) const
{
	const int Site=GearSite(Item);
	return Phase==ERoundStage::Manage && !DayBattle && !Title && Ending==ERealmEnding::None &&
		!Transition.Active() && Available(Site) &&
		Territory.Known(Sites[Site].At);
}

bool FRealm::CanOutfit(int Hero) const
{
	return HasHero(Hero) && !Title && Phase==ERoundStage::Manage && !DayBattle && !Transition.Active() &&
		EncounterHero<0 && Ending==ERealmEnding::None && Leaders[Hero].Remaining<=0;
}

bool FCommander::OverCapacityWithout(EHeroGear Item) const
{
	return FHeroCard::Slot(Item)==EKitSlot::Offhand && Equipped(EDiscovery::Beacon) && Total()>Capacity()-3;
}

bool FRealm::ToggleGear(int Hero,EHeroGear Item)
{
	if (!CanOutfit(Hero)) return false;
	auto& H=Leaders[Hero];
	if (!H.Owns(Item) || H.OverCapacityWithout(Item)) return false;
	const int Before=H.Sight();
	const bool Remove=H.Wears(Item);
	H.Growth.Active[int(FHeroCard::Slot(Item))]=Remove ? -1 : int8(1+int(Item));
	// Changing shoes must neither refill movement nor round off a partial point.
	H.Movement=FMath::Min(H.Movement,H.MaxMovement());
	if (H.Sight()>Before) Territory.Reveal(H.At,H.Sight());
	if (!Remove && Item==FHeroCard::Find(EDiscovery::Post)) DeliverMail(H);
	return true;
}

bool FRealm::PrepareSpell(int Hero,EHeroId Id)
{
	if (!CanOutfit(Hero)) return false;
	auto& H=Leaders[Hero];
	if (Id==H.Id || !H.Growth.Knows(Id)) return false;
	H.Growth.Prepared=Id;
	return true;
}

bool FRealm::ClaimGift(int Hero,int Number,int Index)
{
	if (!CanOutfit(Hero)) return false;
	auto& H=Leaders[Hero];
	auto& G=H.Growth;
	if (G.Pending.IsEmpty() || G.Pending[0].Number!=Number) return false;
	const auto Choices=G.Deal(HeroSeed,H.Id);
	if (!Choices.IsValidIndex(Index)) return false;
	const auto Card=Choices[Index];
	const int Before=H.Sight();
	FString Result=H.Name+TEXT("  ·  ")+Card.Title();
	switch (Card.Kind)
	{
	case EHeroGift::Talent:
		Result+=FString::Printf(TEXT("  %d단계"),++G.Ranks[Card.Index]);
		break;
	case EHeroGift::Gear:
		if (!H.Receive(EHeroGear(Card.Index))) return false;
		Result+=H.Wears(EHeroGear(Card.Index)) ? TEXT(" 장착") : TEXT(" 배낭 보관");
		break;
	case EHeroGift::Spell:
		G.Spells|=1u<<Card.Index;
		if (G.Prepared==EHeroId::Count) G.Prepared=EHeroId(Card.Index);
		Result+=G.Prepared==EHeroId(Card.Index) ? TEXT(" 준비") : TEXT(" 습득");
		break;
	case EHeroGift::Supply:
		if (Card.Index==0) Wealth+=18;
		else ++Tokens[Card.Index-1];
		break;
	}
	if (H.Sight()>Before) Territory.Reveal(H.At,H.Sight());
	G.Pending.RemoveAt(0);
	Notify(MoveTemp(Result));
	return true;
}

int FRealm::NextClaimant(int Preferred) const
{
	if (CanOutfit(Preferred) && !Leaders[Preferred].Growth.Pending.IsEmpty()) return Preferred;
	for (int I=0;I<HeroCount;++I)
		if (CanOutfit(I) && !Leaders[I].Growth.Pending.IsEmpty()) return I;
	return INDEX_NONE;
}
}
