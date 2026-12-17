use general_architecture::{blueprint, Blueprint, Scenario};

pub fn campaign() -> Blueprint {
    blueprint! {
        values {
            CityIndex: Int(0,6);
            Doctrine: Int(0,3);
            Pace: Int(0,2);
            Coordinate: Real(-1.0e15,1.0e15);
            Seconds: Real(0.0,3.403e38);
        }
        variants { RouteDecision { Routed; Refused; } }
        records {
            Seed { value:I32 }
            CityTarget { index:CityIndex }
            SchoolChoice { school:Doctrine }
            SpeedChoice { rate:Pace }
            Destination { x:Coordinate, y:Coordinate }
            Frame { delta:Seconds }
            OrderResult { accepted:Bool }
            CampaignState { occupied:I32, selected:CityIndex, attack:I32, income:I32, time:Seconds }
        }
        engines {
            Campaign [owns CampaignState] {
                Initialize(Seed)->OrderResult [Write];
                Advance(Frame)->CampaignState [Write];
                Inspect()->CampaignState [Read];
                SelectCity(CityTarget)->OrderResult [Write];
                SetRoute(CityTarget)->RouteDecision [Write];
                Garrison()->OrderResult [Write];
                IncreasePopulation()->OrderResult [Write];
                Fortify()->OrderResult [Write];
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
            Hold [User MayWrite] via Garrison;
            Grow [User MayWrite] via IncreasePopulation;
            Wall [User MayWrite] via Fortify;
            Train [User MayWrite] via Recruit;
            ChooseSchool [User MayWrite] via Adopt;
            MoveHero [User MayWrite] via Travel;
            SetPace [User MayWrite] via ChangeSpeed;
        }
        groups {
            Session [BeginMatch, RestartMatch, Simulate, Observe, SetPace];
            Front [Pick, Dispatch, Hold];
            Growth [Grow, Wall, ChooseSchool];
            Hero [Train, MoveHero];
        }
        screens {
            CommandDeck {
                Status => Observe;
                City => Pick;
                Route => Dispatch;
                Reserve => Hold;
                Population => Grow;
                Rampart => Wall;
                Retinue => Train;
                School => ChooseSchool;
                DestinationMarker => MoveHero;
                SpeedToggle => SetPace;
                Restart => RestartMatch;
            }
        }
    }
    .scenarios(&[
        Scenario::new("adjacent", "Dispatch", ()).expects("Routed"),
        Scenario::new("disconnected", "Dispatch", ())
            .expects("Refused")
            .preserves(),
        Scenario::new("cycle", "Dispatch", ())
            .expects("Refused")
            .preserves(),
    ])
}
