use std::{env, fs, io, path::Path};

fn main() -> io::Result<()> {
    let summary = include_str!(concat!(env!("OUT_DIR"), "/summary.txt"));
    let view = include_str!(concat!(env!("OUT_DIR"), "/architecture.txt"));
    match env::args().nth(1).as_deref() {
        Some("summary") => print!("{summary}"),
        None | Some("view") => print!("{view}"),
        Some("generate") => {
            let dir = Path::new(env!("CARGO_MANIFEST_DIR")).join("../Intermediate/Blueprint");
            fs::create_dir_all(&dir)?;
            for (name, data) in [
                ("architecture.txt", view),
                (
                    "frontier.coverage.txt",
                    include_str!(concat!(env!("OUT_DIR"), "/frontier.coverage.txt")),
                ),
                ("battle.traces.txt", include_str!(concat!(env!("OUT_DIR"), "/battle.traces.txt"))),
                (
                    "pipeline.txt",
                    include_str!(concat!(env!("OUT_DIR"), "/pipeline.txt")),
                ),
                (
                    "pipeline.mmd",
                    include_str!(concat!(env!("OUT_DIR"), "/pipeline.mmd")),
                ),
                (
                    "frontier.sources.txt",
                    include_str!(concat!(env!("OUT_DIR"), "/frontier.sources.txt")),
                ),
                (
                    "frontier.impact.txt",
                    include_str!(concat!(env!("OUT_DIR"), "/frontier.impact.txt")),
                ),
                (
                    "Frontier.plan",
                    include_str!(concat!(env!("OUT_DIR"), "/Frontier.plan")),
                ),
                ("summary.txt", summary),
                (
                    "EWFrontier.hpp",
                    include_str!(concat!(env!("OUT_DIR"), "/EWFrontier.hpp")),
                ),
                (
                    "EWWorld.hpp",
                    include_str!(concat!(env!("OUT_DIR"), "/EWWorld.hpp")),
                ),
                (
                    "EWRun.hpp",
                    include_str!(concat!(env!("OUT_DIR"), "/EWRun.hpp")),
                ),
            ] {
                let path = dir.join(name);
                if fs::read(&path).ok().as_deref() != Some(data.as_bytes()) {
                    fs::write(path, data)?;
                }
            }
        }
        _ => {
            return Err(io::Error::new(
                io::ErrorKind::InvalidInput,
                "expected summary, view or generate",
            ))
        }
    }
    Ok(())
}
