use general_architecture::{blueprint, Blueprint};

pub fn orders() -> Blueprint {
    blueprint! {
        values { Axis: Real(-3.403e38,3.403e38); }
        records {
            PanAxis { x:Axis, y:Axis }
            WheelAxis { delta:Axis }
            Delivery { delivered:Bool }
            ControllerState { labels:Bool, waiting:Bool, dragging:Bool }
        }
        engines {
            PlayerOrders [owns ControllerState] {
                ReadInputState()->ControllerState [Read];
                PanCamera(PanAxis)->Delivery [Write];
                ZoomCamera(WheelAxis)->Delivery [Write];
                CenterCamera()->Delivery [Write];
                FocusBattle()->Delivery [Write];
                FocusHome()->Delivery [Write];
                FocusCapture()->Delivery [Write];
                SelectLeader()->Delivery [Write];
                MoveUnits()->Delivery [Write];
                ArmAttack()->Delivery [Write];
                StopUnits()->Delivery [Write];
                StartSelection()->Delivery [Write];
                FinishSelection()->Delivery [Write];
                ChooseBuilding()->Delivery [Write];
                PlaceBuilding()->Delivery [Write];
                ToggleBag()->Delivery [Write];
                ToggleQuest()->Delivery [Write];
                ToggleSkills()->Delivery [Write];
                Dismiss()->Delivery [Write];
                ToggleLabels()->Delivery [Write];
            }
        }
        requirements {
            Inspect [User ReadOnly] via ReadInputState;
            Pan [User MayWrite] via PanCamera;
            Zoom [User MayWrite] via ZoomCamera;
            Center [User MayWrite] via CenterCamera;
            LastBattle [User MayWrite] via FocusBattle;
            FirstCity [User MayWrite] via FocusHome;
            SecondCity [User MayWrite] via FocusCapture;
            Hero [User MayWrite] via SelectLeader;
            Move [User MayWrite] via MoveUnits;
            Attack [User MayWrite] via ArmAttack;
            Stop [User MayWrite] via StopUnits;
            Press [User MayWrite] via StartSelection;
            Release [User MayWrite] via FinishSelection;
            Build [User MayWrite] via ChooseBuilding;
            Place [User MayWrite] via PlaceBuilding;
            Inventory [User MayWrite] via ToggleBag;
            Quest [User MayWrite] via ToggleQuest;
            Skill [User MayWrite] via ToggleSkills;
            Close [User MayWrite] via Dismiss;
            Labels [User MayWrite] via ToggleLabels;
        }
        groups {
            View [Pan, Zoom, Center, LastBattle, FirstCity, SecondCity];
            Command [Hero, Move, Attack, Stop, Press, Release, Build, Place];
            Panels [Inventory, Quest, Skill, Close, Labels];
        }
        screens {
            WorldMap {
                Status => Inspect;
                PanButton => Pan;
                ZoomButton => Zoom;
                CenterButton => Center;
                LastBattleButton => LastBattle;
                FirstCityButton => FirstCity;
                SecondCityButton => SecondCity;
                HeroButton => Hero;
                MoveButton => Move;
                AttackButton => Attack;
                StopButton => Stop;
                PressButton => Press;
                ReleaseButton => Release;
                BuildButton => Build;
                PlaceButton => Place;
                InventoryButton => Inventory;
                QuestButton => Quest;
                SkillButton => Skill;
                CloseButton => Close;
                LabelsButton => Labels;
            }
        }
    }
}
