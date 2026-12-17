#pragma once

#include "EW/Run/EWRunStateSubsystem.h"
#include "EWRun.hpp"

namespace EW::Run
{
class FTreasury final : public ga_Run::Engine_Treasury
{
	FEWResourceInventory& Inventory;
public:
	explicit FTreasury(FEWResourceInventory& Value) : Inventory(Value) {}
	ga_Run::Balance ReadBalance(const ga_Run::Currency&) const override;
	ga_Run::Receipt Replace(const ga_Run::Portfolio&) override;
	ga_Run::Balance SetBalance(const ga_Run::Amount&) override;
	ga_Run::Balance Credit(const ga_Run::Amount&) override;
	ga_Run::Receipt CanPay(const ga_Run::Portfolio&) const override;
	ga_Run::Receipt Debit(const ga_Run::Portfolio&) override;
	ga_Run::Receipt Reward(const ga_Run::Portfolio&) override;
};

class FWaveClock final : public ga_Run::Engine_WaveClock
{
	int32& Index;
	float& Remaining;
public:
	FWaveClock(int32& InIndex, float& InTime) : Index(InIndex), Remaining(InTime) {}
	ga_Run::WaveState Now() const override;
	ga_Run::WaveState SetIndex(const ga_Run::WaveNumber&) override;
	ga_Run::WaveState Increment() override;
	ga_Run::WaveState Schedule(const ga_Run::Duration&) override;
	ga_Run::WaveState Elapse(const ga_Run::Duration&) override;
};
}

struct UEWRunStateSubsystem::FBindings
{
	ga_Run::Actions Api;
	explicit FBindings(UEWRunStateSubsystem& Owner)
		: Api(ga_Run::bind({std::make_shared<EW::Run::FTreasury>(Owner.ResourceInventory),
			std::make_shared<EW::Run::FWaveClock>(Owner.CurrentWaveIndex, Owner.WaveTimeRemaining)})) {}
};
