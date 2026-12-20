use core_architecture::{blueprint, Blueprint, Scenario};

pub fn campaign() -> Blueprint {
    blueprint! {
        values {
            CityIndex: Int(0,6);
            TroopCount: Int(1,2147483647);
            Doctrine: Int(0,3);
            Pace: Int(0,2);
            FrontPosition: Real(0.0,100.0);
            Coordinate: Real(-1.0e15,1.0e15);
            Seconds: Real(0.0,3.403e38);
        }
        variants { RouteDecision { Routed; Refused; } }
        records {
            Selection { index:I32 }
            HeroCityTarget { hero:I32, city:CityIndex, friendly:Bool }
            ExchangeOrder { target:HeroCityTarget, count:I32 }
            Placement { unit:I32, point:Destination }
            SpellCast { spell:I32, point:Destination }
            Seed { value:I32 }
            CityTarget { index:CityIndex }
            MarchOrder { index:CityIndex, troops:TroopCount }
            MarchControl { id:I32, halted:Bool }
            SchoolChoice { school:Doctrine }
            LevyChoice { city:CityIndex, change:I32 }
            SpeedChoice { rate:Pace }
            Destination { x:Coordinate, y:Coordinate }
            Frame { delta:Seconds }
            OrderResult { accepted:Bool }
            WaveInfo { wave:I32, remaining:Seconds, total:I32, disrupted:I32, watch:Bool, origin:I32, target:I32, troops:I32, kind:I32 }
            MapAnchor { longitude:Coordinate }
            CitySummary { city:CityIndex, guard:I32, moving:I32, halted:I32, recruitPeriod:Seconds, remaining:Seconds }
            Batch { source:CityIndex, target:CityIndex, troops:I32, wounds:I32 }
            Town { at:Destination, friendly:Bool, guard:I32, wounds:I32, health:I32, population:I32, unitRank:I32, fort:I32, school:I32, production:Seconds, credit:Seconds, volley:Seconds, besieged:Bool, repeatTarget:I32, repeatCount:I32 }
            CityState { towns:List(Town,7) }
            Column { id:I32, group:Batch, friendly:Bool, school:I32, progress:Seconds, travel:Seconds, halted:Bool, initial:I32, combat:I32, swing:Seconds, wave:I32, kind:I32 }
            ArmyState { columns:List(Column,2147483647), nextId:I32 }
            Impact { origin:Destination, at:Destination, damage:I32, friendly:Bool, age:Seconds }
            StackInfo { city:I32, count:I32, atBattle:Destination, tier:I32, school:I32 }
            FighterInfo { stack:StackInfo, unitRank:I32, hp:I32, friendly:Bool, delay:Seconds, ward:Seconds, haste:Seconds }
            BattleState { impacts:List(Impact,2147483647), phase:I32, mode:I32, fighters:List(FighterInfo,18), mana:I32, clock:Seconds, cooldowns:List(Seconds,4), town:I32, enemy:I32, site:I32 }
            BattleInfo { phase:I32, mana:I32, alive:I32, hostile:I32 }
            HeroState { selected:I32, heroes:List(Commander,2) }
            Commander { id:I32, formation:List(StackInfo,8), atBattle:Destination, at:Destination, goal:Destination, retinue:I32, xp:I32, gear:I32, fighting:I32, battle:Seconds, recovery:Seconds, duel:I32, wounds:I32, swing:Seconds }
            Edge { origin:CityIndex, target:CityIndex }
            TerritoryState { fronts:List(Edge,21), roads:List(Edge,21), components:List(I32,7), unrolled:List(Coordinate,7) }
            Site { at:Destination, resource:I32, danger:I32, known:Bool, taken:Bool, lostGear:I32 }
            ExplorationState { sites:List(Site,2147483647), clarity:List(I32,2147483647), revision:I32 }
            Raid { route:Edge, troops:I32, kind:I32 }
            Line { route:Edge, delay:Seconds, interval:Seconds, remaining:I32, wave:I32, kind:I32 }
            InvasionState { lines:List(Line,42), raids:List(Raid,21), scouted:List(CityIndex,7), disrupted:I32, watch:Bool, dirty:Bool }
            FrontUnit { origin:I32, tier:I32, slot:I32, kind:I32, initial:I32, y:Coordinate, x:Coordinate, hp:I32, maxHp:I32, attack:I32, range:I32, interval:Seconds, cooldown:Seconds, swing:Seconds, flash:Seconds }
            FrontStrike { start:Destination, end:Destination, damage:I32, allied:Bool, ranged:Bool, age:Seconds }
            FrontLine { stage:I32, position:FrontPosition, fightSeconds:Seconds, units:List(FrontUnit,16), strikes:List(FrontStrike,128), alliedLosses:I32, enemyLosses:I32, levy:List(I32,7), ranks:List(I32,7), slotOrigins:List(I32,8), slotSizes:List(I32,8), fallen:List(I32,7), enemyTotal:I32, breakers:I32, pending:Coordinate }
            SessionState { front:FrontLine, phase:I32, selected:CityIndex, speed:Pace, time:Seconds, incomeTime:Seconds, seed:I32 }
            RepeatResult { accepted:Bool, release:Batch }
            FrontSummary { stage:I32, round:I32, remaining:Seconds, position:FrontPosition, elapsed:Seconds, paused:Bool, speed:Pace }
            CampaignState { occupied:I32, selected:CityIndex, attack:I32, income:I32, time:Seconds, garrison:I32, batch:I32, watch:Bool }
        }
        engines {
            Campaign [owns SessionState] {
                Initialize(Seed)->OrderResult [Write];
                Advance(Frame)->OrderResult [Write];
                Inspect()->CampaignState [Read];
                InspectFront()->FrontSummary [Read];
                SelectCity(CityTarget)->OrderResult [Write];
                ChangeSpeed(SpeedChoice)->OrderResult [Write];
                AdjustLevy(LevyChoice)->OrderResult [Write];
                AdjustRanks(LevyChoice)->OrderResult [Write];
                AdvanceRound()->OrderResult [Write];
            }
            City [owns CityState] {
                Garrison()->CitySummary [Read];
                Muster(Frame)->OrderResult [Write];
                Reserve(MarchOrder)->Batch [Write];
                Restore(Batch)->OrderResult [Write];
                IncreasePopulation()->OrderResult [Write];
                ImproveUnit(CityTarget)->OrderResult [Write];
                Fortify()->OrderResult [Write];
                SetRepeat(MarchOrder)->RepeatResult [Write];
                ClearRepeat()->OrderResult [Write];
                Adopt(SchoolChoice)->OrderResult [Write];
            }
            Army [owns ArmyState] {
                Form(Batch)->OrderResult [Write];
                SetRoute(Batch)->RouteDecision [Write];
                SetMarchHalt(MarchControl)->OrderResult [Write];
                Move(Frame)->OrderResult [Write];
            }
            Combat [owns BattleState] {
                Snapshot()->BattleInfo [Read];
                Place(Placement)->OrderResult [Write];
                Fight()->OrderResult [Write];
                Cast(SpellCast)->OrderResult [Write];
                FastForward(Selection)->OrderResult [Write];
                BattleTick(Frame)->OrderResult [Write];
                Settle()->OrderResult [Write];
                Resolve(Frame)->OrderResult [Write];
            }
            Hero [owns HeroState] {
                SelectHero(Selection)->OrderResult [Write];
                Enlist(ExchangeOrder)->OrderResult [Write];
                Approach(HeroCityTarget)->OrderResult [Write];
                Divide(Selection)->OrderResult [Write];
                Recruit()->OrderResult [Write];
                Travel(Destination)->OrderResult [Write];
                StepHero(Frame)->OrderResult [Write];
            }
            Territory [owns TerritoryState] {
                Home()->MapAnchor [Read];
                Connect()->OrderResult [Write];
            }
            Exploration [owns ExplorationState] {
                Explore()->OrderResult [Write];
            }
            Invasion [owns InvasionState] {
                Forecast()->WaveInfo [Read];
                EstablishWatch()->OrderResult [Write];
                Reinforce(Frame)->OrderResult [Write];
                Scout()->OrderResult [Write];
            }
        }
        requirements {
            Lead [User MayWrite] via SelectHero;
            VisitCity [User MayWrite] via Approach;
            Transfer [User MayWrite] via Enlist;
            SplitMerge [User MayWrite] via Divide;
            ReadBattle [User ReadOnly] via Snapshot;
            Arrange [User MayWrite] via Place;
            Engage [User MayWrite] via Fight;
            Invoke [User MayWrite] via Cast;
            BattleSpeed [User MayWrite] via FastForward;
            SimulateBattle [Tick MayWrite] via BattleTick;
            ReturnWorld [User MayWrite] via Settle;
            BeginMatch [Lifecycle MayWrite] via Initialize;
            RestartMatch [User MayWrite] via Initialize;
            Simulate [Tick MayWrite] using (Frame,OrderResult,[Advance,StepHero,Muster,Reinforce,Move,Resolve,Explore,Connect,Scout]);
            Observe [User ReadOnly] via Inspect;
            ReadFrontStatus [User ReadOnly] via InspectFront;
            ReadWave [User ReadOnly] via Forecast;
            LocateHome [User ReadOnly] via Home;
            ReadGarrison [User ReadOnly] via Garrison;
            Pick [User MayWrite] via SelectCity;
            Dispatch [User MayWrite] using (MarchOrder,RouteDecision,[Reserve,SetRoute,Restore]);
            Hold [User MayWrite] via SetMarchHalt;
            Grow [User MayWrite] via IncreasePopulation;
            UpgradeUnit [User MayWrite] via ImproveUnit;
            Wall [User MayWrite] via Fortify;
            Repeat [User MayWrite] using (MarchOrder,OrderResult,[SetRepeat,Form]);
            StopRepeat [User MayWrite] via ClearRepeat;
            Recon [User MayWrite] via EstablishWatch;
            Train [User MayWrite] via Recruit;
            ChooseSchool [User MayWrite] via Adopt;
            MoveHero [User MayWrite] via Travel;
            SetPace [User MayWrite] via ChangeSpeed;
            SetLevy [User MayWrite] via AdjustLevy;
            SetRanks [User MayWrite] via AdjustRanks;
            NextRound [User MayWrite] via AdvanceRound;
        }
        groups {
            Session [BeginMatch, RestartMatch, Simulate, Observe, ReadFrontStatus, SetPace, SetLevy, SetRanks, NextRound];
            Display [ReadWave, LocateHome, ReadGarrison];
            Front [Pick, Dispatch, Hold, Repeat, StopRepeat, Recon];
            Growth [Grow, Wall, ChooseSchool, UpgradeUnit];
            Leadership [Train, MoveHero, Lead, Transfer, VisitCity, SplitMerge];
            Encounter [ReadBattle, Arrange, Engage, Invoke, BattleSpeed, SimulateBattle, ReturnWorld];
        }
        screens {
            ResourceBar {
                Status => Observe;
                SpeedToggle => SetPace;
                Restart => RestartMatch;
            }
            Battlefront {
                Pressure => ReadFrontStatus;
                Allocation => SetLevy;
                Stacks => SetRanks;
                Confirm => NextRound;
            }
            WaveForecast {
                Forecast => ReadWave;
            }
            WorldMap {
                City => Pick;
                DestinationMarker => MoveHero;
            }
            Minimap {
                Home => LocateHome;
            }
            CityPanel {
                Garrison => ReadGarrison;
            }
            UnitDetails {
                Upgrade => UpgradeUnit;
            }
            HeroCity {
                Enlistment => Transfer;
                Visit => VisitCity;
            }
            SiegePanel {
                Attack => VisitCity;
            }
            Deployment {
                Route => Dispatch;
                AutoRoute => Repeat;
                CancelRoute => StopRepeat;
            }
            Management {
                Population => Grow;
                Rampart => Wall;
                Watchtower => Recon;
                School => ChooseSchool;
            }
            EnemyCityPanel {
                Origin => Pick;
            }
            HeroPanel {
                Captain => Lead;
                Reorganize => SplitMerge;
                Retinue => Train;
            }
            BattlePanel {
                Report => ReadBattle;
                Formation => Arrange;
                BeginFight => Engage;
                Magic => Invoke;
                Tempo => BattleSpeed;
                ContinueWorld => ReturnWorld;
            }
            ArmyPanel {
                MarchToggle => Hold;
            }
        }
    }
    .scenarios(&[
        Scenario::new("unexplored", "Dispatch", ()).expects("Routed"),
        Scenario::new("beyond_reach", "Dispatch", ()).expects("Refused").preserves(),
        Scenario::new("adjacent", "Dispatch", ()).expects("Routed"),
        Scenario::new("disconnected", "Dispatch", ())
            .expects("Refused")
            .preserves(),
        Scenario::new("insufficient", "Dispatch", ())
            .expects("Refused")
            .preserves(),
    ])
}
