#include "EW/Run/EWRunStateSubsystem.h"
#include "EWRunContracts.h"

namespace EW::Run
{
using namespace core_architecture_Run;

WaveState FWaveClock::Now() const
{
	return WaveState(WaveState::Arg_index{Index},WaveState::Arg_remaining{Seconds::parse(Remaining)});
}

WaveState FWaveClock::SetIndex(const WaveNumber& Input)
{
	Index = FMath::Max(1, Input.index);
	return Now();
}

WaveState FWaveClock::Increment()
{
	if (Index < MAX_int32) ++Index;
	return Now();
}

WaveState FWaveClock::Schedule(const Duration& Input)
{
	Remaining = static_cast<float>(Input.seconds.value());
	return Now();
}

WaveState FWaveClock::Elapse(const Duration& Input)
{
	Remaining = FMath::Max(0.f, Remaining - static_cast<float>(Input.seconds.value()));
	return Now();
}

static Duration Interval(float Value)
{
	const float Finite = FMath::IsFinite(Value) ? FMath::Max(Value, 0.f) : 0.f;
	return Duration(Duration::Arg_seconds{Seconds::parse(Finite)});
}
}

int32 UEWRunStateSubsystem::GetCurrentWaveIndex() const
{
	return Contracts().Api.Clock().index;
}

float UEWRunStateSubsystem::GetWaveTimeRemaining() const
{
	return static_cast<float>(Contracts().Api.Clock().remaining.value());
}

void UEWRunStateSubsystem::SetCurrentWaveIndex(int32 NewWaveIndex)
{
	Contracts().Api.LoadWave(core_architecture_Run::WaveNumber(core_architecture_Run::WaveNumber::Arg_index{NewWaveIndex}));
}

int32 UEWRunStateSubsystem::AdvanceWaveIndex()
{
	return Contracts().Api.NextWave().index;
}

void UEWRunStateSubsystem::SetWaveTimeRemaining(float NewTimeRemaining)
{
	Contracts().Api.PlanWave(EW::Run::Interval(NewTimeRemaining));
}

void UEWRunStateSubsystem::ResetWaveCountdown()
{
	SetWaveTimeRemaining(DefaultWaveIntervalSeconds);
}

// EW: DP-CLOCK
bool UEWRunStateSubsystem::ConsumeWaveTime(float DeltaSeconds)
{
	return Contracts().Api.Countdown(EW::Run::Interval(DeltaSeconds)).remaining.value() <= 0.;
}
