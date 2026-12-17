#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EWFrontier.hpp"

namespace EW::Frontier
{
using namespace ga_Frontier;

class FCampaignEngine final : public Engine_Campaign
{
	FMatch& Match;
	TWeakObjectPtr<UEWRunStateSubsystem> Owner;
	const TArray<FVector2D> Places;
	const TArray<FVector2D> Sites;

	static OrderResult Result(bool Ok) { return OrderResult(OrderResult::Arg_accepted{Ok}); }
	bool Active() const
	{
		return Owner.IsValid() && !Match.Cities.IsEmpty() && Match.State!=EPhase::Won && Match.State!=EPhase::Lost;
	}

	template<class Action>
	OrderResult Play(Action Apply)
	{
		if (!Active()) return Result(false);
		if (Match.State==EPhase::Paused) return Result(Match.Tell(TEXT("일시정지를 해제하세요"),true));
		if (!Apply()) return Result(false);
		Match.State = EPhase::Playing;
		return Result(true);
	}

public:
	FCampaignEngine(FMatch& InMatch, UEWRunStateSubsystem* Run, const TArray<FVector2D>& Towns,
		const TArray<FVector2D>& Camps)
		: Match(InMatch), Owner(Run), Places(Towns), Sites(Camps) {}

	OrderResult Initialize(const Seed& Input) override
	{
		return Result(Match.Start(Owner.Get(),Places,Sites,Input.value));
	}

	CampaignState Inspect() const override
	{
		return CampaignState(CampaignState::Arg_occupied{Match.Owned()},
			CampaignState::Arg_selected{CityIndex::parse(Match.Selected)},
			CampaignState::Arg_attack{Match.Incoming()},CampaignState::Arg_income{Match.Income()},
			CampaignState::Arg_time{Seconds::parse(Match.Elapsed)},
			CampaignState::Arg_garrison{Match.Cities[Match.Selected].Guard},
			CampaignState::Arg_batch{Match.Cities[Match.Selected].Repeat.IsSet() ? Match.Cities[Match.Selected].Repeat->Count : 0},
			CampaignState::Arg_watch{Match.HasWatch()});
	}

	CampaignState Advance(const Frame& Input) override
	{
		Match.Advance(static_cast<float>(Input.delta.value()));
		return Inspect();
	}

	OrderResult ChangeSpeed(const SpeedChoice& Input) override
	{
		if (!Active()) return Result(false);
		const int32 Rate = static_cast<int32>(Input.rate.value());
		if (Rate > 0) Match.Rate = Rate;
		Match.State = Rate ? EPhase::Playing : EPhase::Paused;
		return Result(true);
	}

	OrderResult SelectCity(const CityTarget& Input) override
	{
		const int32 Index = static_cast<int32>(Input.index.value());
		if (!Active() || !Match.Cities[Index].Friendly) return Result(false);
		Match.Selected = Index;
		return Result(true);
	}

	RouteDecision SetRoute(const MarchOrder& Input) override
	{
		const auto ResultCode = Play([&]{ return Match.Dispatch(static_cast<int32>(Input.index.value()),static_cast<int32>(Input.troops.value())); });
		if (ResultCode.accepted) return Case_RouteDecision_Routed{};
		return Case_RouteDecision_Refused{};
	}

	OrderResult SetMarchHalt(const MarchControl& Input) override
	{
		return Play([&] {
			auto* Column = Match.Columns.FindByPredicate([&](const FColumn& G){ return G.Id==Input.id && G.Friendly; });
			if (!Column || Column->Halted==Input.halted) return false;
			Column->Halted = Input.halted;
			return true;
		});
	}

	OrderResult Travel(const Destination& Input) override
	{
		return Play([&] {
			auto& Hero = Match.Hero;
			if (Hero.Busy()) return Match.Tell(TEXT("영웅이 전투 또는 회복 중입니다"),true);
			Hero.Goal = FGlobe::Canonical({Input.x.value(),Input.y.value()});
			return true;
		});
	}

	OrderResult SetRepeat(const MarchOrder& Input) override
	{
		return Play([&]{ return Match.SetRepeat(int32(Input.index.value()),int32(Input.troops.value())); });
	}
	OrderResult ClearRepeat() override { return Play([&]{ return Match.ClearRepeat(); }); }
	OrderResult EstablishWatch() override { return Play([&]{ return Match.Buy(EOrder::Watch,-1); }); }
	OrderResult IncreasePopulation() override { return Play([&]{ return Match.Buy(EOrder::Grow,-1); }); }
	OrderResult Fortify() override { return Play([&]{ return Match.Buy(EOrder::Wall,-1); }); }
	OrderResult Recruit() override { return Play([&]{ return Match.Buy(EOrder::Train,-1); }); }
	OrderResult Adopt(const SchoolChoice& Input) override
	{
		return Play([&]{ return Match.Buy(EOrder::School,static_cast<int32>(Input.school.value())); });
	}
};

struct FSession::FBindings
{
	Actions Api;
	Screen_CommandDeck Deck;
	FBindings(std::shared_ptr<FCampaignEngine> Engine, std::function<void(const char*)> Observe)
		: Api(ga_Frontier::bind({std::move(Engine)},std::move(Observe))), Deck(screen_CommandDeck(Api)) {}
};

bool FSession::Start(UEWRunStateSubsystem* Run, const TArray<FVector2D>& Places,
	const TArray<FVector2D>& Sites, int32 RandomSeed,
	std::function<void(const char*)> ObserveWrite)
{
	auto Candidate = MakeShared<FBindings>(std::make_shared<FCampaignEngine>(Match,Run,Places,Sites),std::move(ObserveWrite));
	if (!Candidate->Api.BeginMatch(Seed(Seed::Arg_value{RandomSeed})).accepted) return false;
	Bindings = MoveTemp(Candidate);
	return true;
}

bool FSession::Restart(int32 RandomSeed)
{
	return Bindings && Bindings->Deck.Restart(Seed(Seed::Arg_value{RandomSeed})).accepted;
}

void FSession::Advance(float Delta)
{
	if (Bindings && Match.Run.IsValid() && FMath::IsFinite(Delta) && Delta>0)
		Bindings->Api.Simulate(Frame(Frame::Arg_delta{Seconds::parse(Delta)}));
}

CampaignState FSession::Status() const
{
	check(Bindings);
	return Bindings->Deck.Status();
}

bool FSession::Dispatch(int32 Target,int32 Troops)
{
	if (!Bindings) return false;
	try
	{
		const MarchOrder Order(MarchOrder::Arg_index{CityIndex::parse(Target)},
			MarchOrder::Arg_troops{TroopCount::parse(Troops)});
		return match_RouteDecision(Bindings->Deck.Route(Order),
			[]{ return true; },[]{ return false; });
	}
	catch (const std::range_error&)
	{
		return false;
	}
}

bool FSession::SetRepeat(int32 Target,int32 Troops)
{
	if (!Bindings) return false;
	try
	{
		return Bindings->Deck.AutoRoute(MarchOrder(MarchOrder::Arg_index{CityIndex::parse(Target)},
			MarchOrder::Arg_troops{TroopCount::parse(Troops)})).accepted;
	}
	catch (const std::range_error&) { return false; }
}

bool FSession::Submit(EOrder Action, int32 Index, FVector2D Point)
{
	if (!Bindings) return false;
	const auto& Deck = Bindings->Deck;
	try
	{
		switch (Action)
		{
		case EOrder::Pick: return Deck.City(CityTarget(CityTarget::Arg_index{CityIndex::parse(Index)})).accepted;
		case EOrder::Hold:
		case EOrder::Resume: return Deck.MarchToggle(MarchControl(MarchControl::Arg_id{Index},
			MarchControl::Arg_halted{Action==EOrder::Hold})).accepted;
		case EOrder::StopRepeat: return Deck.CancelRoute().accepted;
		case EOrder::Grow: return Deck.Population().accepted;
		case EOrder::Watch: return Deck.Watchtower().accepted;
		case EOrder::Wall: return Deck.Rampart().accepted;
		case EOrder::Train: return Deck.Retinue().accepted;
		case EOrder::School: return Deck.School(SchoolChoice(SchoolChoice::Arg_school{Doctrine::parse(Index)})).accepted;
		case EOrder::Travel: return Deck.DestinationMarker(Destination(Destination::Arg_x{Coordinate::parse(Point.X)},
			Destination::Arg_y{Coordinate::parse(Point.Y)})).accepted;
		case EOrder::Pace: return Deck.SpeedToggle(SpeedChoice(SpeedChoice::Arg_rate{Pace::parse(Index)})).accepted;
		default: return false;
		}
	}
	catch (const std::range_error&)
	{
		return false;
	}
}
}
