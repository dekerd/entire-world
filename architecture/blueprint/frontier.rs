use general_architecture::{blueprint, Blueprint, Scenario};

pub fn campaign() -> Blueprint {
    blueprint! {
        values {
            CityIndex: Int(0,6);
            TroopCount: Int(1,2147483647);
            Doctrine: Int(0,3);
            Tenths: Int(0,10);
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
            Deployment { destination:CityIndex, share:Tenths }
            SchoolChoice { school:Doctrine }
            SpeedChoice { rate:Pace }
            Destination { x:Coordinate, y:Coordinate }
            Frame { delta:Seconds }
            OrderResult { accepted:Bool }
            CampaignState { occupied:I32, selected:CityIndex, attack:I32, income:I32, time:Seconds, reserve:Tenths, watch:Bool }
        }
        engines {
            Campaign [owns CampaignState] {
                Initialize(Seed)->OrderResult [Write];
                Advance(Frame)->CampaignState [Write];
                Inspect()->CampaignState [Read];
                SelectCity(CityTarget)->OrderResult [Write];
                SetRoute(MarchOrder)->RouteDecision [Write];
                SetMarchHalt(MarchControl)->OrderResult [Write];
                IncreasePopulation()->OrderResult [Write];
                Fortify()->OrderResult [Write];
                AssignProduction(Deployment)->OrderResult [Write];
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
            Pick [User MayWrite] via SelectCity;
            Dispatch [User MayWrite] via SetRoute;
            Hold [User MayWrite] via SetMarchHalt;
            Grow [User MayWrite] via IncreasePopulation;
            Wall [User MayWrite] via Fortify;
            Allocate [User MayWrite] via AssignProduction;
            Recon [User MayWrite] via EstablishWatch;
            Train [User MayWrite] via Recruit;
            ChooseSchool [User MayWrite] via Adopt;
            MoveHero [User MayWrite] via Travel;
            SetPace [User MayWrite] via ChangeSpeed;
        }
        groups {
            Session [BeginMatch, RestartMatch, Simulate, Observe, SetPace];
            Front [Pick, Dispatch, Hold, Allocate, Recon];
            Growth [Grow, Wall, ChooseSchool];
            Hero [Train, MoveHero];
        }
        screens {
            CommandDeck {
                Status => Observe;
                City => Pick;
                Route => Dispatch;
                MarchToggle => Hold;
                Population => Grow;
                Rampart => Wall;
                Split => Allocate;
                Watchtower => Recon;
                Retinue => Train;
                School => ChooseSchool;
                DestinationMarker => MoveHero;
                SpeedToggle => SetPace;
                Restart => RestartMatch;
            }
        }
    }
    .scenarios(&[
        Scenario::new("unexplored", "Dispatch", ()).expects("Refused").preserves(),
        Scenario::new("adjacent", "Dispatch", ()).expects("Routed"),
        Scenario::new("disconnected", "Dispatch", ())
            .expects("Refused")
            .preserves(),
        Scenario::new("insufficient", "Dispatch", ())
            .expects("Refused")
            .preserves(),
    ])
}
