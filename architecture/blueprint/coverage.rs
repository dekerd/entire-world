use core_architecture::{analysis::*, Pipeline};
use Fields::{All, Only};

pub fn audit(flow: &Pipeline) -> String {
    // These are game-thread pulls per draw. No asynchronous subscriptions.
    let reads = [
        (
            "Frontier.Inspect",
            "Frontier.Observe",
            "Frontier.ResourceBar.Status",
            Only(&[("occupied", "I32"), ("income", "I32")]),
        ),
        (
            "Frontier.InspectFront",
            "Frontier.ReadFrontStatus",
            "Frontier.Battlefront.Pressure",
            All,
        ),
        (
            "Frontier.Forecast",
            "Frontier.ReadWave",
            "Frontier.WaveForecast.Forecast",
            Only(&[("wave", "I32"), ("watch", "Bool")]),
        ),
        (
            "Frontier.Home",
            "Frontier.LocateHome",
            "Frontier.Minimap.Home",
            All,
        ),
        (
            "Frontier.Garrison",
            "Frontier.ReadGarrison",
            "Frontier.CityPanel.Garrison",
            Only(&[
                ("city", "CityIndex"),
                ("moving", "I32"),
                ("halted", "I32"),
                ("recruitPeriod", "Seconds"),
                ("remaining", "Seconds"),
            ]),
        ),
        (
            "Frontier.Snapshot",
            "Frontier.ReadBattle",
            "Frontier.BattlePanel.Report",
            Only(&[("mana", "I32"), ("alive", "I32"), ("hostile", "I32")]),
        ),
    ];
    let mut usage = Vec::from(reads.map(|(op, ..)| (op, Slot::Result, All)));
    usage.extend([
        (
            "Frontier.InspectFront",
            Slot::ReadState,
            Only(&[
                ("front.stage", "I32"),
                ("front.position", "FrontPosition"),
                ("front.fightSeconds", "Seconds"),
                ("phase", "I32"),
                ("speed", "Pace"),
            ]),
        ),
        (
            "Frontier.Inspect",
            Slot::ReadState,
            Only(&[("selected", "CityIndex"), ("time", "Seconds")]),
        ),
        ("Frontier.Advance", Slot::Input, All),
        ("Frontier.Advance", Slot::Result, All),
        ("World.ReadInputState", Slot::ReadState, All),
        ("World.ReadInputState", Slot::Result, All),
        (
            "Frontier.Snapshot",
            Slot::ReadState,
            Only(&[
                ("phase", "I32"),
                ("mana", "I32"),
                ("fighters", "FighterInfo"),
            ]),
        ),
        ("World.PanCamera", Slot::Input, All),
        ("World.ZoomCamera", Slot::Input, All),
        ("Run.UpdateDisplay", Slot::Input, All),
        ("Run.UpdateDisplay", Slot::Result, All),
        ("Run.Now", Slot::ReadState, All),
        ("Run.Now", Slot::Result, All),
    ]);
    for op in ["Frontier.AdjustLevy", "Frontier.AdjustRanks"] {
        let writes = match op {
            "Frontier.AdjustLevy" => Only(&[("front.levy", "I32"), ("front.ranks", "I32")]),
            _ => Only(&[("front.ranks", "I32")]),
        };
        usage.extend([
            (op, Slot::Input, All),
            (op, Slot::Result, All),
            (
                op,
                Slot::ReadState,
                Only(&[
                    ("phase", "I32"),
                    ("front.stage", "I32"),
                    ("front.levy", "I32"),
                    ("front.ranks", "I32"),
                ]),
            ),
            (op, Slot::WriteState, writes),
        ]);
    }
    for op in [
        "Run.Schedule",
        "Run.Elapse",
        "Run.SetIndex",
        "Run.Increment",
    ] {
        let field = match op {
            "Run.Schedule" | "Run.Elapse" => Only(&[("remaining", "Seconds")]),
            _ => Only(&[("index", "I32")]),
        };
        // Each write returns Now(), reading both fields of the clock.
        usage.extend([
            (op, Slot::ReadState, All),
            (op, Slot::WriteState, field),
            (op, Slot::Result, All),
        ]);
        if op != "Run.Increment" {
            usage.push((op, Slot::Input, All));
        }
    }
    let screens = reads.map(|(_, source, id, fields)| {
        (
            ConsumerKind::Screen,
            Consumer {
                id,
                source,
                mode: Mode::Once,
                fields,
            },
        )
    });
    let plan = flow
        .plan_with_consumers(&usage, &screens)
        .unwrap()
        .with_dependency_reads(&[DependencyRead {
            caller: "Run.UpdateDisplay",
            source: "Run.BroadcastGold",
            fields: All,
        }])
        .unwrap();
    let mut paths = String::new();
    for (op, fr, id, fields) in reads {
        assert_eq!(
            plan.required_path(op, fields, &[fr, id]).unwrap(),
            RequiredPath::Declared,
            "unverified HUD path {op} -> {fr} -> {id}"
        );
        paths.push_str(&format!("{op} -> {fr} -> {id} {fields:?}\n"));
    }
    assert!(
        !plan
            .impact("Frontier.Inspect", Only(&[("attack", "I32")]))
            .unwrap()
            .screens
            .contains("Frontier.ResourceBar.Status"),
        "attack is not a resource bar input"
    );
    let report = plan.coverage();
    let limits = GraphLimits {
        max_unknown: None,
        max_unobserved: Some(0),
        min_screen_consumers: Some(reads.len()),
    };
    assert!(report.violations(limits).is_empty(), "{report:#?}");
    format!(
        "{paths}\n{} unknown field scopes of {}\n{report:#?}",
        report.unknown.len(),
        report.projections
    )
}
