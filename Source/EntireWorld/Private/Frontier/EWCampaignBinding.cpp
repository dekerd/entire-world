#include "EW/Frontier/EWCampaign.h"
#include "EW/Run/EWRunStateSubsystem.h"
#include "EWFrontier.hpp"

namespace EW::Frontier
{
using namespace core_architecture_Frontier;

static OrderResult Result(bool Ok) { return OrderResult(OrderResult::Arg_accepted{Ok}); }

static Batch Pack(FTransfer Group)
{
	return Batch(Batch::Arg_source{CityIndex::parse(Group.From)},Batch::Arg_target{CityIndex::parse(Group.To)},
		Batch::Arg_troops{Group.Count},Batch::Arg_wounds{Group.Wounds});
}

static FTransfer Unpack(const Batch& Group)
{
	return {int32(Group.source.value()),int32(Group.target.value()),Group.troops,Group.wounds};
}

class FCommand
{
protected:
	FMatch& Match;
	explicit FCommand(FMatch& Game) : Match(Game) {}
	bool Active() const
	{
		return Match.Run.IsValid() && !Match.Towns().IsEmpty() && Match.State!=EPhase::Won && Match.State!=EPhase::Lost;
	}
	bool CanPlay()
	{
		if (!Active()) return false;
		if (Match.State==EPhase::Paused) return Refuse(TEXT("일시정지를 해제하세요"));
		return true;
	}
	bool Refuse(const TCHAR* Message) { return Match.Tell(Message,true); }
	template<class Action>
	OrderResult Play(Action Apply)
	{
		if (!CanPlay() || !Apply()) return Result(false);
		Match.State = EPhase::Playing;
		return Result(true);
	}
};

template<class State>
class TCommand : public FCommand
{
protected:
	State& Data;
public:
	TCommand(FMatch& Game,State& Domain) : FCommand(Game),Data(Domain) {}
};

class FCampaignEngine final : public Engine_Campaign, public FCommand
{
	TWeakObjectPtr<UEWRunStateSubsystem> Owner;
	const TArray<FVector2D> Places;
	const TArray<FVector2D> Sites;
	ERules Rules;
	ELevelSource Source;

public:
	FCampaignEngine(FMatch& InMatch, UEWRunStateSubsystem* Run, const TArray<FVector2D>& Towns,
		const TArray<FVector2D>& Camps,ERules Mode,ELevelSource InSource)
		: FCommand(InMatch), Owner(Run), Places(Towns), Sites(Camps), Rules(Mode), Source(InSource) {}

	OrderResult Initialize(const Seed& Input) override
	{
		return Result(Match.Start(Owner.Get(),Places,Sites,Input.value,Rules,Source));
	}

	CampaignState Inspect() const override
	{
		return CampaignState(CampaignState::Arg_occupied{Match.Owned()},
			CampaignState::Arg_selected{CityIndex::parse(Match.Selected)},
			CampaignState::Arg_attack{Match.Incoming()},CampaignState::Arg_income{Match.Income()},
			CampaignState::Arg_time{Seconds::parse(Match.Elapsed)},
			CampaignState::Arg_garrison{Match.Towns()[Match.Selected].Guard},
			CampaignState::Arg_batch{Match.Towns()[Match.Selected].Repeat.IsSet() ? Match.Towns()[Match.Selected].Repeat->Count : 0},
			CampaignState::Arg_watch{Match.HasWatch()});
	}

	FrontSummary InspectFront() const override
	{
		const auto& Front=Match.Front();
		return FrontSummary(FrontSummary::Arg_stage{int32(Front.Stage)},FrontSummary::Arg_round{Match.Wave()},
			FrontSummary::Arg_remaining{Seconds::parse(Match.UntilWave())},
			FrontSummary::Arg_position{FrontPosition::parse(Front.Position)},
			FrontSummary::Arg_elapsed{Seconds::parse(Front.FightSeconds)},
			FrontSummary::Arg_paused{Match.Phase()==EPhase::Paused},FrontSummary::Arg_speed{Pace::parse(Match.Speed())});
	}

	OrderResult Advance(const Frame& Input) override
	{
		if (!Active() || Match.Phase()!=EPhase::Playing) return Result(false);
		if (!Match.Managing())
		{
			Match.FightRound(float(Input.delta.value()));
			return Result(false);
		}
		Match.Step(float(Input.delta.value()));
		return Result(Match.Phase()==EPhase::Playing);
	}

	OrderResult AdjustLevy(const LevyChoice& Input) override
	{
		return Result(Active() && Match.FrontEnabled() && Match.Battlefront.Adjust(Match.Towns(),int(Input.city.value()),Input.change));
	}

	OrderResult AdjustRanks(const LevyChoice& Input) override
	{
		return Result(Active() && Match.FrontEnabled() && Match.Battlefront.Divide(Match.Towns(),int(Input.city.value()),Input.change));
	}

	OrderResult AdvanceRound() override
	{
		return Result(Active() && Match.NextRoundStage());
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
		if (!Active() || !Match.Towns()[Index].Friendly) return Result(false);
		Match.Selected = Index;
		return Result(true);
	}

};

class FCityEngine final : public Engine_City, public TCommand<FCityState>
{
public:
	using TCommand::TCommand;
	CitySummary Garrison() const override
	{
		const int City = Match.Chosen();
		int Moving = 0, Halted = 0;
		for (const auto& G : Match.Marches())
			if (G.Friendly && G.From==City) (G.Halted ? Halted : Moving) += G.Troops;
		const double Period=1./Match.RecruitsPerSecond(City);
		const double Remaining=Period*(1.-Match.Towns()[City].RecruitCredit);
		return CitySummary(CitySummary::Arg_city{CityIndex::parse(City)}, CitySummary::Arg_guard{Match.Towns()[City].Guard},
			CitySummary::Arg_moving{Moving}, CitySummary::Arg_halted{Halted},CitySummary::Arg_recruitPeriod{Seconds::parse(Period)},
			CitySummary::Arg_remaining{Seconds::parse(Remaining)});
	}

	OrderResult Muster(const Frame& Input) override
	{
		Data.Muster(Match,float(Input.delta.value()));
		return Result(true);
	}

	Batch Reserve(const MarchOrder& Input) override
	{
		const int32 From=Match.Chosen(), To=int32(Input.index.value());
		if (!CanPlay()) return Pack({From,To,0,0});
		const auto Group=Data.Reserve(From,To,int32(Input.troops.value()));
		if (!Group.Count) Refuse(TEXT("주둔 병력 수를 확인하세요"));
		return Pack(Group);
	}

	OrderResult Restore(const Batch& Input) override
	{
		Data.Restore(Unpack(Input));
		return Result(true);
	}

	RepeatResult SetRepeat(const MarchOrder& Input) override
	{
		const int32 From=Match.Chosen();
		const auto Order=Play([&]{ return Data.SetRepeat(Match,int32(Input.index.value()),int32(Input.troops.value())); });
		const auto Group=Order.accepted ? Data.SendReady(Match,From) : FTransfer{From,From,0,0};
		return RepeatResult(RepeatResult::Arg_accepted{Order.accepted},RepeatResult::Arg_release{Pack(Group)});
	}
	OrderResult ClearRepeat() override { return Play([&]{ return Data.ClearRepeat(Match.Chosen()); }); }
	OrderResult IncreasePopulation() override { return Play([&]{ return Data.Upgrade(Match,EOrder::Grow,-1); }); }
	OrderResult ImproveUnit(const CityTarget& Input) override
	{
		return Play([&]{ return Data.ImproveUnit(Match,int32(Input.index.value())); });
	}
	OrderResult Fortify() override { return Play([&]{ return Data.Upgrade(Match,EOrder::Wall,-1); }); }
	OrderResult Adopt(const SchoolChoice& Input) override
	{
		return Play([&]{ return Data.Upgrade(Match,EOrder::School,int32(Input.school.value())); });
	}
};

class FArmyEngine final : public Engine_Army, public TCommand<FArmyState>
{
public:
	using TCommand::TCommand;
	OrderResult Form(const Batch& Input) override
	{
		Data.Launch(Match,Unpack(Input),true);
		return Result(true);
	}
	RouteDecision SetRoute(const Batch& Input) override
	{
		const auto Group = Unpack(Input);
		const auto Order = Play([&] {
			if (!Match.CanRoute(Group.From,Group.To)) return Refuse(TEXT("출정 가능한 방향을 선택하세요"));
			Data.Launch(Match,Group,true);
			return true;
		});
		if (Order.accepted) return Case_RouteDecision_Routed{};
		return Case_RouteDecision_Refused{};
	}
	OrderResult SetMarchHalt(const MarchControl& Input) override
	{
		return Play([&]{ return Data.Halt(Input.id,Input.halted); });
	}
	OrderResult Move(const Frame& Input) override
	{
		Data.Move(Match,float(Input.delta.value()));
		return Result(true);
	}
};

class FCombatEngine final : public Engine_Combat, public TCommand<FBattleState>
{
public:
	using TCommand::TCommand;
	BattleInfo Snapshot() const override
	{
		const auto& A=Data.Encounter();
		return BattleInfo(BattleInfo::Arg_phase{int(A.Stage)},BattleInfo::Arg_mana{A.Mana},
			BattleInfo::Arg_alive{A.Survivors(true)},BattleInfo::Arg_hostile{A.Survivors(false)});
	}
	OrderResult Place(const Placement& P) override { return Result(Data.Arrange(P.unit,{P.point.x.value(),P.point.y.value()})); }
	OrderResult Fight() override { return Result(Data.Engage(Match)); }
	OrderResult Cast(const SpellCast& S) override { return Result(Data.Magic(S.spell,{S.point.x.value(),S.point.y.value()})); }
	OrderResult FastForward(const Selection& S) override { return Result(Data.Tempo(S.index)); }
	OrderResult BattleTick(const Frame& F) override { return Result(Data.Tick(float(F.delta.value()))); }
	OrderResult Settle() override { return Result(Data.Settle(Match)); }
	OrderResult Resolve(const Frame& Input) override
	{
		Data.ResolveRoads(Match,float(Input.delta.value()));
		return Result(true);
	}
};

bool FHeroCityPair::Matches(const FMatch& M) const
{
	return M.Legions() && !M.Encounter().Active() && M.Phase()!=EPhase::Won && M.Phase()!=EPhase::Lost &&
		M.Leader().Id==Hero && M.Towns().IsValidIndex(City) && M.Towns()[City].Friendly==Friendly &&
		M.Map().Known(M.Towns()[City].At);
}

static FHeroCityPair ResolvePair(const HeroCityTarget& T)
{
	return {T.hero,int32(T.city.value()),T.friendly};
}

class FHeroEngine final : public Engine_Hero, public TCommand<FHeroState>
{
public:
	using TCommand::TCommand;
	OrderResult SelectHero(const Selection& S) override { return Result(Active() && Data.Select(S.index)); }
	OrderResult Enlist(const ExchangeOrder& S) override
	{
		const auto Pair=ResolvePair(S.target);
		return Play([&]{return Pair.Friendly && Pair.Matches(Match) && Data.Enlist(Match,Pair.City,S.count);});
	}
	OrderResult Approach(const HeroCityTarget& T) override
	{
		const auto Pair=ResolvePair(T);
		return Play([&]{return Pair.Matches(Match) && Data.Travel(Match,Match.Towns()[Pair.City].At);});
	}
	OrderResult Divide(const Selection& S) override { return Result(Active() && Data.Regroup(S.index)); }
	OrderResult Travel(const Destination& Input) override
	{
		return Play([&]{ return Data.Travel(Match,{Input.x.value(),Input.y.value()}); });
	}
	OrderResult Recruit() override { return Play([&]{ return Data.Recruit(Match); }); }
	OrderResult StepHero(const Frame& Input) override
	{
		Data.StepHero(Match,float(Input.delta.value()));
		return Result(true);
	}
};

class FTerritoryEngine final : public Engine_Territory, public TCommand<FTerritoryState>
{
public:
	using TCommand::TCommand;
	MapAnchor Home() const override
	{
		return MapAnchor(MapAnchor::Arg_longitude{Coordinate::parse(Match.Towns()[0].At.X)});
	}

	OrderResult Connect() override
	{
		Data.Connect(Match);
		return Result(true);
	}
};

class FExplorationEngine final : public Engine_Exploration, public TCommand<FExplorationState>
{
public:
	using TCommand::TCommand;
	OrderResult Explore() override
	{
		Data.Explore(Match);
		return Result(true);
	}
};

class FInvasionEngine final : public Engine_Invasion, public TCommand<FInvasionState>
{
public:
	using TCommand::TCommand;
	WaveInfo Forecast() const override
	{
		const auto Report = Match.MainReport();
		return WaveInfo(WaveInfo::Arg_wave{Match.Wave()}, WaveInfo::Arg_remaining{Seconds::parse(Match.UntilWave())},
			WaveInfo::Arg_total{Match.Incoming()}, WaveInfo::Arg_disrupted{Match.Disrupted()}, WaveInfo::Arg_watch{Match.HasWatch()},
			WaveInfo::Arg_origin{Report.IsSet() ? Report->From : INDEX_NONE}, WaveInfo::Arg_target{Report.IsSet() ? Report->To : INDEX_NONE},
			WaveInfo::Arg_troops{Report.IsSet() ? Report->Troops : 0}, WaveInfo::Arg_kind{int32(Report.IsSet() ? Report->Kind : ERaidKind::Unknown)});
	}

	OrderResult EstablishWatch() override { return Play([&]{ return Data.EstablishWatch(Match); }); }
	OrderResult Reinforce(const Frame& Input) override
	{
		Data.Reinforce(Match,float(Input.delta.value()));
		return Result(true);
	}
	OrderResult Scout() override
	{
		Data.ScoutWave(Match);
		return Result(true);
	}
};

struct FSimulate final : Handler_Simulate
{
	OrderResult run(const Frame& Input,const Deps_Simulate& Ops) override
	{
		const auto Step=Ops.Advance(Input);
		if (Step.accepted)
		{
			Ops.StepHero(Input);
			Ops.Muster(Input);
			Ops.Reinforce(Input);
			Ops.Move(Input);
			Ops.Resolve(Input);
			Ops.Explore();
			Ops.Connect();
			Ops.Scout();
		}
		return Step;
	}
};

struct FDispatch final : Handler_Dispatch
{
	RouteDecision run(const MarchOrder& Input,const Deps_Dispatch& Ops) override
	{
		const auto Group=Ops.Reserve(Input);
		if (!Group.troops) return Case_RouteDecision_Refused{};
		const auto Decision=Ops.SetRoute(Group);
		if (std::holds_alternative<Case_RouteDecision_Refused>(Decision))
			Ops.Restore(Group);
		return Decision;
	}
};

struct FRepeat final : Handler_Repeat
{
	OrderResult run(const MarchOrder& Input,const Deps_Repeat& Ops) override
	{
		const auto Order=Ops.SetRepeat(Input);
		if (Order.release.troops) return Ops.Form(Order.release);
		return Result(Order.accepted);
	}
};

struct FSession::FBindings
{
	Actions Api;
	Screen_Battlefront Battlefront = screen_Battlefront(Api);
	Screen_ResourceBar ResourceBar = screen_ResourceBar(Api);
	Screen_WaveForecast WaveForecast = screen_WaveForecast(Api);
	Screen_WorldMap WorldMap = screen_WorldMap(Api);
	Screen_Minimap Minimap = screen_Minimap(Api);
	Screen_CityPanel CityPanel = screen_CityPanel(Api);
	Screen_UnitDetails UnitDetails = screen_UnitDetails(Api);
	Screen_HeroCity HeroCity = screen_HeroCity(Api);
	Screen_SiegePanel SiegePanel = screen_SiegePanel(Api);
	Screen_Deployment Deployment = screen_Deployment(Api);
	Screen_Management Management = screen_Management(Api);
	Screen_EnemyCityPanel EnemyCityPanel = screen_EnemyCityPanel(Api);
	Screen_BattlePanel BattlePanel = screen_BattlePanel(Api);
	Screen_HeroPanel HeroPanel = screen_HeroPanel(Api);
	Screen_ArmyPanel ArmyPanel = screen_ArmyPanel(Api);
	FBindings(FMatch& Game,std::shared_ptr<FCampaignEngine> Engine, std::function<void(const char*)> Observe)
		: Api(core_architecture_Frontier::bind({std::move(Engine),
			std::make_shared<FCityEngine>(Game,Game.City),
			std::make_shared<FArmyEngine>(Game,Game.Army),
			std::make_shared<FCombatEngine>(Game,Game.Battle),
			std::make_shared<FHeroEngine>(Game,Game.Champion),
			std::make_shared<FTerritoryEngine>(Game,Game.Land),
			std::make_shared<FExplorationEngine>(Game,Game.Exploration),
			std::make_shared<FInvasionEngine>(Game,Game.Invasion),
			std::make_shared<FSimulate>(),std::make_shared<FDispatch>(),std::make_shared<FRepeat>()},std::move(Observe))) {}
};

bool FSession::Start(UEWRunStateSubsystem* Run, const TArray<FVector2D>& Places,
	const TArray<FVector2D>& Sites, int32 RandomSeed,
	std::function<void(const char*)> ObserveWrite,ERules Rules,ELevelSource Source)
{
	auto Candidate = MakeShared<FBindings>(Match,std::make_shared<FCampaignEngine>(Match,Run,Places,Sites,Rules,Source),std::move(ObserveWrite));
	if (!Candidate->Api.BeginMatch(Seed(Seed::Arg_value{RandomSeed})).accepted) return false;
	Bindings = MoveTemp(Candidate);
	return true;
}

bool FSession::Restart(int32 RandomSeed)
{
	return Bindings && !Match.Encounter().Active() && Bindings->ResourceBar.Restart(Seed(Seed::Arg_value{RandomSeed})).accepted;
}

void FSession::Advance(float Delta)
{
	if (!Bindings || !Match.Run.IsValid() || !FMath::IsFinite(Delta)) return;
	if (Match.Encounter().Active())
	{
		if (Delta>0 && Match.Encounter().Stage==EStage::Live)
			Bindings->Api.SimulateBattle(Frame(Frame::Arg_delta{Seconds::parse(Delta)}));
		return;
	}
	double Left = Delta * double(Match.Speed());
	while (Left>0 && !Match.Encounter().Active() && Match.Phase()==EPhase::Playing)
	{
		if (!Match.Managing() && Match.Front().Stage!=ERoundStage::Fight) break;
		const double Slice=FMath::Min(Left,0.05);
		Bindings->Api.Simulate(Frame(Frame::Arg_delta{Seconds::parse(Slice)}));
		Left -= Slice;
	}
}

CampaignState FSession::Status() const
{
	check(Bindings);
	return Bindings->ResourceBar.Status();
}

FrontSummary FSession::FrontStatus() const
{
	check(Bindings);
	return Bindings->Battlefront.Pressure();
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
	if (!Bindings || Match.Legions()) return false;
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
	if (!Bindings || Match.Legions()) return false;
	try
	{
		return Bindings->Deployment.AutoRoute(MarchOrder(MarchOrder::Arg_index{CityIndex::parse(Target)},
			MarchOrder::Arg_troops{TroopCount::parse(Troops)})).accepted;
	}
	catch (const std::range_error&) { return false; }
}

BattleInfo FSession::BattleReport() const
{
	return Bindings->BattlePanel.Report();
}

bool FSession::Tactical(EOrder Action,int32 Index,FVector2D Target)
{
	if (!Bindings || !Match.Encounter().Active()) return false;
	const auto& Panel=Bindings->BattlePanel;
	if (!FEncounter::Valid(Target)) return false;
	const Destination Point(Destination::Arg_x{Coordinate::parse(Target.X)},Destination::Arg_y{Coordinate::parse(Target.Y)});
	switch (Action)
	{
	case EOrder::Arrange: return Panel.Formation(Placement(Placement::Arg_unit{Index},Placement::Arg_point{Point})).accepted;
	case EOrder::Engage: return Panel.BeginFight().accepted;
	case EOrder::Magic: return Panel.Magic(SpellCast(SpellCast::Arg_spell{Index},SpellCast::Arg_point{Point})).accepted;
	case EOrder::Tempo: return Panel.Tempo(Selection(Selection::Arg_index{Index})).accepted;
	case EOrder::ContinueWorld: return Panel.ContinueWorld().accepted;
	default: return false;
	}
}

static HeroCityTarget PairTarget(FHeroCityPair Pair)
{
	return HeroCityTarget(HeroCityTarget::Arg_hero{Pair.Hero},HeroCityTarget::Arg_city{CityIndex::parse(Pair.City)},
		HeroCityTarget::Arg_friendly{Pair.Friendly});
}

bool FSession::Exchange(FHeroCityPair Pair,int32 Count)
{
	if (!Bindings || !Match.Managing() || !Pair.Friendly || !Pair.Matches(Match)) return false;
	return Bindings->HeroCity.Enlistment(ExchangeOrder(ExchangeOrder::Arg_target{PairTarget(Pair)},
		ExchangeOrder::Arg_count{Count})).accepted;
}

bool FSession::Visit(FHeroCityPair Pair)
{
	if (!Bindings || !Match.Managing() || !Pair.Matches(Match)) return false;
	const auto Target=PairTarget(Pair);
	return Pair.Friendly ? Bindings->HeroCity.Visit(Target).accepted : Bindings->SiegePanel.Attack(Target).accepted;
}

bool FSession::Submit(EOrder Action, int32 Index, FVector2D Point)
{
	if (!Bindings || Match.Encounter().Active()) return false;
	const auto& Screens = *Bindings;
	if (Action==EOrder::RoundNext) return Screens.Battlefront.Confirm().accepted;
	if (Action==EOrder::SplitRank || Action==EOrder::MergeRank)
	{
		if (!Match.Towns().IsValidIndex(Index)) return false;
		return Screens.Battlefront.Stacks(LevyChoice(LevyChoice::Arg_city{CityIndex::parse(Index)},
			LevyChoice::Arg_change{Action==EOrder::SplitRank ? 1 : -1})).accepted;
	}
	if (Action==EOrder::LevyMore || Action==EOrder::LevyLess)
	{
		if (!Match.Towns().IsValidIndex(Index)) return false;
		return Screens.Battlefront.Allocation(LevyChoice(LevyChoice::Arg_city{CityIndex::parse(Index)},
			LevyChoice::Arg_change{Action==EOrder::LevyMore ? 1 : -1})).accepted;
	}
	if (!Match.Managing() && (Action!=EOrder::Pace || Match.Front().Stage!=ERoundStage::Fight)) return false;
	if (Match.Legions())
	{
		const Selection Input(Selection::Arg_index{Index});
		switch (Action)
		{
		case EOrder::Lead: return Screens.HeroPanel.Captain(Input).accepted;
		case EOrder::Regroup: return Screens.HeroPanel.Reorganize(Input).accepted;
		case EOrder::Train: return false;
		default: break;
		}
	}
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
		case EOrder::UpgradeUnit: return Screens.UnitDetails.Upgrade(CityTarget(CityTarget::Arg_index{CityIndex::parse(Index)})).accepted;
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
