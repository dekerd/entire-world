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

	WaveInfo Forecast() const override
	{
		const auto Report = Match.MainReport();
		return WaveInfo(WaveInfo::Arg_wave{Match.Wave()}, WaveInfo::Arg_remaining{Seconds::parse(Match.UntilWave())},
			WaveInfo::Arg_total{Match.Incoming()}, WaveInfo::Arg_disrupted{Match.Disrupted()}, WaveInfo::Arg_watch{Match.HasWatch()},
			WaveInfo::Arg_origin{Report.IsSet() ? Report->From : INDEX_NONE}, WaveInfo::Arg_target{Report.IsSet() ? Report->To : INDEX_NONE},
			WaveInfo::Arg_troops{Report.IsSet() ? Report->Troops : 0}, WaveInfo::Arg_kind{int32(Report.IsSet() ? Report->Kind : ERaidKind::Unknown)});
	}

	MapAnchor Home() const override
	{
		return MapAnchor(MapAnchor::Arg_longitude{Coordinate::parse(Match.Towns()[0].At.X)});
	}

	CitySummary Garrison() const override
	{
		const int City = Match.Chosen();
		int Moving = 0, Halted = 0;
		for (const auto& G : Match.Marches())
			if (G.Friendly && G.From==City) (G.Halted ? Halted : Moving) += G.Troops;
		return CitySummary(CitySummary::Arg_city{CityIndex::parse(City)}, CitySummary::Arg_guard{Match.Towns()[City].Guard},
			CitySummary::Arg_moving{Moving}, CitySummary::Arg_halted{Halted});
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
	Screen_ResourceBar ResourceBar = screen_ResourceBar(Api);
	Screen_WaveForecast WaveForecast = screen_WaveForecast(Api);
	Screen_WorldMap WorldMap = screen_WorldMap(Api);
	Screen_Minimap Minimap = screen_Minimap(Api);
	Screen_CityPanel CityPanel = screen_CityPanel(Api);
	Screen_Deployment Deployment = screen_Deployment(Api);
	Screen_Management Management = screen_Management(Api);
	Screen_EnemyCityPanel EnemyCityPanel = screen_EnemyCityPanel(Api);
	Screen_HeroPanel HeroPanel = screen_HeroPanel(Api);
	Screen_ArmyPanel ArmyPanel = screen_ArmyPanel(Api);
	FBindings(std::shared_ptr<FCampaignEngine> Engine, std::function<void(const char*)> Observe)
		: Api(ga_Frontier::bind({std::move(Engine)},std::move(Observe))) {}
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
	return Bindings && Bindings->ResourceBar.Restart(Seed(Seed::Arg_value{RandomSeed})).accepted;
}

void FSession::Advance(float Delta)
{
	if (Bindings && Match.Run.IsValid() && FMath::IsFinite(Delta) && Delta>0)
		Bindings->Api.Simulate(Frame(Frame::Arg_delta{Seconds::parse(Delta)}));
}

CampaignState FSession::Status() const
{
	check(Bindings);
	return Bindings->ResourceBar.Status();
}

WaveInfo FSession::Forecast() const
{
	check(Bindings);
	return Bindings->WaveForecast.Forecast();
}

CitySummary FSession::Garrison() const
{
	check(Bindings);
	return Bindings->CityPanel.Garrison();
}

double FSession::HomeLongitude() const
{
	check(Bindings);
	return Bindings->Minimap.Home().longitude.value();
}

bool FSession::Dispatch(int32 Target,int32 Troops)
{
	if (!Bindings) return false;
	try
	{
		const MarchOrder Order(MarchOrder::Arg_index{CityIndex::parse(Target)},
			MarchOrder::Arg_troops{TroopCount::parse(Troops)});
		return match_RouteDecision(Bindings->Deployment.Route(Order),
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
		return Bindings->Deployment.AutoRoute(MarchOrder(MarchOrder::Arg_index{CityIndex::parse(Target)},
			MarchOrder::Arg_troops{TroopCount::parse(Troops)})).accepted;
	}
	catch (const std::range_error&) { return false; }
}

bool FSession::Submit(EOrder Action, int32 Index, FVector2D Point)
{
	if (!Bindings) return false;
	const auto& Screens = *Bindings;
	try
	{
		switch (Action)
		{
		case EOrder::PrepareFrom: return Screens.EnemyCityPanel.Origin(CityTarget(CityTarget::Arg_index{CityIndex::parse(Index)})).accepted;
		case EOrder::Pick: return Screens.WorldMap.City(CityTarget(CityTarget::Arg_index{CityIndex::parse(Index)})).accepted;
		case EOrder::Hold:
		case EOrder::Resume: return Screens.ArmyPanel.MarchToggle(MarchControl(MarchControl::Arg_id{Index},
			MarchControl::Arg_halted{Action==EOrder::Hold})).accepted;
		case EOrder::StopRepeat: return Screens.Deployment.CancelRoute().accepted;
		case EOrder::Grow: return Screens.Management.Population().accepted;
		case EOrder::Watch: return Screens.Management.Watchtower().accepted;
		case EOrder::Wall: return Screens.Management.Rampart().accepted;
		case EOrder::Train: return Screens.HeroPanel.Retinue().accepted;
		case EOrder::School: return Screens.Management.School(SchoolChoice(SchoolChoice::Arg_school{Doctrine::parse(Index)})).accepted;
		case EOrder::Travel: return Screens.WorldMap.DestinationMarker(Destination(Destination::Arg_x{Coordinate::parse(Point.X)},
			Destination::Arg_y{Coordinate::parse(Point.Y)})).accepted;
		case EOrder::Pace: return Screens.ResourceBar.SpeedToggle(SpeedChoice(SpeedChoice::Arg_rate{Pace::parse(Index)})).accepted;
		default: return false;
		}
	}
	catch (const std::range_error&)
	{
		return false;
	}
}
}
