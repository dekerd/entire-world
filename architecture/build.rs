mod blueprint;
use core_architecture::{Blueprint, Change, Direction};
use std::{env, fs, path::PathBuf};

fn main() {
    println!("cargo:rerun-if-changed=blueprint");
    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    let programs = [
        ("Frontier", blueprint::frontier::campaign()),
        ("World", blueprint::world::orders()),
        ("Run", blueprint::run::run()),
    ];
    let names = programs.each_ref().map(|(name, _)| *name);
    let graph = Blueprint::connect(programs).unwrap_or_else(|error| panic!("{error}"));
    let flow = graph
        .pipeline(&[("Frontier.Campaign", "CampaignState")])
        .unwrap_or_else(|error| panic!("{error}"));
    fs::write(out.join("frontier.coverage.txt"), blueprint::coverage::audit(&flow)).unwrap();
    fs::write(out.join("pipeline.txt"), flow.text()).unwrap();
    fs::write(out.join("pipeline.mmd"), flow.mermaid()).unwrap();
    fs::write(
        out.join("frontier.sources.txt"),
        [
            "SessionState", "CityState", "ArmyState", "BattleState", "HeroState",
            "TerritoryState", "ExplorationState", "InvasionState", "CampaignState",
        ]
        .iter()
        .map(|state| flow.sources(&format!("Frontier.{state}")))
        .collect::<Vec<_>>()
        .join("\n"),
    )
    .unwrap();
    fs::write(
        out.join("frontier.impact.txt"),
        flow.impact("Frontier.Repeat.in"),
    )
    .unwrap();
    let traces = [
        flow.structural("Frontier.Cast", Change::Rule),
        flow.data("Frontier.Invoke.in", Direction::Impact),
        flow.rendering("Frontier.BattlePanel.Report", Direction::Sources),
    ];
    for trace in &traces {
        assert!(trace.ids.len() > 1, "unresolved battle trace {trace:?}");
    }
    fs::write(out.join("battle.traces.txt"), format!("{traces:#?}")).unwrap();
    let mut summary = String::new();
    for name in names {
        let program = graph.get(name).unwrap();
        summary.push_str(&format!("[{name}]\n{}\n", program.summary()));
        fs::write(out.join(format!("EW{name}.hpp")), graph.cpp(name).unwrap()).unwrap();
    }
    let frontier = graph.get("Frontier").unwrap();
    fs::write(out.join("Frontier.plan"), frontier.scenario_plan()).unwrap();
    fs::write(out.join("architecture.txt"), graph.view()).unwrap();
    fs::write(out.join("summary.txt"), summary).unwrap();
}
