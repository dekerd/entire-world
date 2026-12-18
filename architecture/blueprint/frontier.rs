use general_architecture::{blueprint, Blueprint, Scenario};

pub fn campaign() -> Blueprint {
    blueprint! {
        values {
            CityIndex: Int(0,6);
            TroopCount: Int(1,2147483647);
            Doctrine: Int(0,3);
            Pace: Int(0,2);
            Coordinate: Real(-1.0e15,1.0e15);
            Seconds: Real(0.0,3.403e38);
        }
        variants { RouteDecision { Routed; Refused; } }
        records {
            Seed { value:I32 }
            CityTarget { index:CityIndex }
            MarchOrder { index:CityIndex, troops:TroopCount }
            MarchControl { id:I32, halted:Bool }
            SchoolChoice { school:Doctrine }
            SpeedChoice { rate:Pace }
            Destination { x:Coordinate, y:Coordinate }
            Frame { delta:Seconds }
            OrderResult { accepted:Bool }
            WaveInfo { wave:I32, remaining:Seconds, total:I32, disrupted:I32, watch:Bool, origin:I32, target:I32, troops:I32, kind:I32 }
            MapAnchor { longitude:Coordinate }
            CitySummary { city:CityIndex, guard:I32, moving:I32, halted:I32 }
            CampaignState { occupied:I32, selected:CityIndex, attack:I32, income:I32, time:Seconds, garrison:I32, batch:I32, watch:Bool }
        }
        engines {
            Campaign [owns CampaignState] {
                Initialize(Seed)->OrderResult [Write];
                Advance(Frame)->CampaignState [Write];
                Inspect()->CampaignState [Read];
                Forecast()->WaveInfo [Read];
                Home()->MapAnchor [Read];
                Garrison()->CitySummary [Read];
                SelectCity(CityTarget)->OrderResult [Write];
                SetRoute(MarchOrder)->RouteDecision [Write];
                SetMarchHalt(MarchControl)->OrderResult [Write];
                IncreasePopulation()->OrderResult [Write];
                Fortify()->OrderResult [Write];
                SetRepeat(MarchOrder)->OrderResult [Write];
                ClearRepeat()->OrderResult [Write];
                EstablishWatch()->OrderResult [Write];
                Recruit()->OrderResult [Write];
                Adopt(SchoolChoice)->OrderResult [Write];
                Travel(Destination)->OrderResult [Write];
                ChangeSpeed(SpeedChoice)->OrderResult [Write];
            }
        }
        requirements {
            BeginMatch [Lifecycle MayWrite] via Initialize;
            RestartMatch [User MayWrite] via Initialize;
            Simulate [Tick MayWrite] via Advance;
            Observe [User ReadOnly] via Inspect;
            ReadWave [User ReadOnly] via Forecast;
            LocateHome [User ReadOnly] via Home;
            ReadGarrison [User ReadOnly] via Garrison;
            Pick [User MayWrite] via SelectCity;
            Dispatch [User MayWrite] via SetRoute;
            Hold [User MayWrite] via SetMarchHalt;
            Grow [User MayWrite] via IncreasePopulation;
            Wall [User MayWrite] via Fortify;
            Repeat [User MayWrite] via SetRepeat;
            StopRepeat [User MayWrite] via ClearRepeat;
            Recon [User MayWrite] via EstablishWatch;
            Train [User MayWrite] via Recruit;
            ChooseSchool [User MayWrite] via Adopt;
            MoveHero [User MayWrite] via Travel;
            SetPace [User MayWrite] via ChangeSpeed;
        }
        groups {
            Session [BeginMatch, RestartMatch, Simulate, Observe, SetPace];
            Display [ReadWave, LocateHome, ReadGarrison];
            Front [Pick, Dispatch, Hold, Repeat, StopRepeat, Recon];
            Growth [Grow, Wall, ChooseSchool];
            Hero [Train, MoveHero];
        }
        screens {
            ResourceBar {
                Status => Observe;
                SpeedToggle => SetPace;
                Restart => RestartMatch;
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
                Retinue => Train;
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
