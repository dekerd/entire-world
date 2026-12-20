#pragma once

#include "EW/Run/EWRunStateSubsystem.h"
#include "EWRun.hpp"

namespace EW::Run
{
class FTreasury final : public core_architecture_Run::Engine_Treasury
{
	FEWResourceInventory& Inventory;
public:
	explicit FTreasury(FEWResourceInventory& Value) : Inventory(Value) {}
	core_architecture_Run::Balance ReadBalance(const core_architecture_Run::Currency&) const override;
	core_architecture_Run::Receipt Replace(const core_architecture_Run::Portfolio&) override;
	core_architecture_Run::Balance SetBalance(const core_architecture_Run::Amount&) override;
	core_architecture_Run::Balance Credit(const core_architecture_Run::Amount&) override;
	core_architecture_Run::Receipt CanPay(const core_architecture_Run::Portfolio&) const override;
	core_architecture_Run::Receipt Debit(const core_architecture_Run::Portfolio&) override;
	core_architecture_Run::Publication_CompareGold CompareGold(const core_architecture_Run::Balance&) const override;
	core_architecture_Run::Receipt Reward(const core_architecture_Run::Portfolio&) override;
};

class FWaveClock final : public core_architecture_Run::Engine_WaveClock
{
	int32& Index;
	float& Remaining;
public:
	FWaveClock(int32& InIndex, float& InTime) : Index(InIndex), Remaining(InTime) {}
	core_architecture_Run::WaveState Now() const override;
	core_architecture_Run::WaveState SetIndex(const core_architecture_Run::WaveNumber&) override;
	core_architecture_Run::WaveState Increment() override;
	core_architecture_Run::WaveState Schedule(const core_architecture_Run::Duration&) override;
	core_architecture_Run::WaveState Elapse(const core_architecture_Run::Duration&) override;
};
}

struct UEWRunStateSubsystem::FBindings
{
	core_architecture_Run::Actions Api;
	explicit FBindings(UEWRunStateSubsystem& Owner);
	FBindings(const FBindings&) = delete;
	FBindings& operator=(const FBindings&) = delete;
};
