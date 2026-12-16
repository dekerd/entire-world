"""Validate the FR → DP → system → implementation index and render an offline view."""
from pathlib import Path
import argparse
import json
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ARCH = ROOT / "architecture"
MODULE = "brain_in_a_vat"
CODE = {".h", ".hpp", ".inl", ".cpp", ".c", ".cs", ".cc"}


def read_json(path):
    def unique(items):
        data = {}
        for key, value in items:
            if key in data:
                raise ValueError(f"{path}: duplicate field {key}")
            data[key] = value
        return data
    return json.loads(path.read_text(encoding="utf-8-sig"), object_pairs_hook=unique)


def source_files():
    source = ROOT / "Source"
    files = {}
    for directory, children, names in os.walk(source):
        children[:] = [name for name in children if not name.startswith(".")]
        for name in names:
            path = Path(directory) / name
            if path.suffix.lower() in CODE:
                files[path.relative_to(source).as_posix()] = path.read_text(encoding="utf-8-sig")
    return files


def require(condition, error):
    if not condition:
        raise ValueError(error)


def without_comments(text):
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:[^"\\]|\\.)*"',
                  lambda m: "\n" * m[0].count("\n") if m[0].startswith("/") else m[0],
                  text, flags=re.S)


def locate(code, symbol):
    # Accept out-of-line definitions and standalone inline rules, never calls or prototypes.
    pattern = (r"(?m)^[ \t]*(?:[\w:<>,*&]+[ \t]+)+" + re.escape(symbol) +
               r"\s*\([^;{}]*\)\s*(?:const\s*)?(?:override\s*)?\{")
    found = list(re.finditer(pattern, without_comments(code)))
    require(len(found) == 1, f"missing or ambiguous definition: {symbol}")
    return code.count("\n", 0, found[0].start()) + 1


def validate(goals, systems, planned, files):
    ids = set()
    for key, title in goals.items():
        require(re.fullmatch("FR-[A-Z0-9_-]+", key) and title.strip(), f"invalid goal: {key}")
        ids.add(key)
    owners, rows, includes, used_goals = {}, [], {}, set()
    for name, model in systems.items():
        require(re.fullmatch(r"[A-Za-z][A-Za-z0-9]+", name), f"invalid system name: {name}")
        require(model["system"] == name and model["name"] and model["owns"], f"invalid system: {name}")
        require(model["decisions"], f"empty system: {name}")
        includes[name] = set()
    for name, decisions in [(n, s["decisions"]) for n, s in systems.items()] + [(None, planned)]:
        for entry in decisions:
            for kind in ("fr", "dp"):
                key = entry[kind]
                require(re.fullmatch(kind.upper() + "-[A-Z0-9_-]+", key) and key not in ids, f"invalid or duplicate ID: {key}")
                ids.add(key)
            require(entry["parent"] in goals, f"missing goal for {entry['fr']}")
            used_goals.add(entry["parent"])
            require(entry["requirement"].strip() and entry["choice"].strip(), f"empty decision: {entry['fr']}")
            require(bool(name) == bool(entry.get("implementation")), f"invalid implementation: {entry['dp']}")
            refs = []
            for binding in entry.get("implementation", []):
                path, _, symbol = binding.partition("#")
                require(path in files, f"missing source: {path}")
                require(owners.setdefault(path, name) == name, f"multiple owners: {path}")
                parts = path.split("/")
                if len(parts) > 2:
                    require(path.startswith((f"{MODULE}/Private/{name}/", f"{MODULE}/Public/EW/{name}/")),
                            f"path outside system {name}: {path}")
                else:
                    require(name == "Runtime", f"only Runtime owns build files: {path}")
                line = locate(files[path], symbol) if symbol else 1
                refs.append(dict(path=path, symbol=symbol, line=line))
            rows.append(dict(entry, system=name, refs=refs))
    require(set(goals) == used_goals, f"unused goals: {set(goals) - used_goals}")
    require(owners.keys() == files.keys(), f"unmapped source: {sorted(set(files)-set(owners))}")
    implemented = {r["dp"] for r in rows if r["system"]}
    cases = set()
    for path, system in owners.items():
        if system == "Verification":
            cases.update(re.findall(r'"(EntireWorld\.(?:Run|Map)\.\w+)"', without_comments(files[path])))
    for row in rows:
        for test in row.get("tests", []):
            require(test in cases, f"unknown automation test: {test}")
        for linked in row.get("related", []):
            require(linked in implemented, f"unknown related DP: {linked}")
    local_headers = {}
    for path in owners:
        if "/Public/EW/" in path:
            local_headers.setdefault(Path(path).name, set()).add(path.split("/Public/")[1])
    for path, name in owners.items():
        code = without_comments(files[path])
        for target in re.findall(r'(?m)^\s*#\s*include\s*["<]([^">]+)[">]', code):
            require(".." not in target.split("/") and "Private/" not in target, f"private include: {path} → {target}")
            if Path(target).name in local_headers:
                require(target in local_headers[Path(target).name], f"noncanonical include in {path}: {target}")
            if target.startswith("EW/"):
                header = f"{MODULE}/Public/{target}"
                require(header in owners, f"unknown header: {target} in {path}")
                require(owners[header] != "Verification" or name == "Verification", "production references tests")
                if owners[header] != name:
                    includes[name].add(owners[header])
    for name, actual in includes.items():
        declared = systems[name]["uses"]
        require(sorted(actual) == sorted(declared), f"dependency mismatch: {name}, actual {sorted(actual)}, declared {declared}")
    return dict(goals=goals, systems=systems, rows=rows, total=len(owners))


def project_version(root):
    project = read_json(root / "EntireWorld.uproject")
    ini = (root / "Config/DefaultGame.ini").read_text(encoding="utf-8-sig")
    versions = re.findall(r"(?m)^ProjectVersion=(\d+\.\d+\.\d+)$", ini)
    require(len(versions) == 1, "expected one semantic ProjectVersion")
    require(re.fullmatch("[a-f0-9]{40}", (root / "Content.revision").read_text().strip()), "invalid asset revision")
    for p in (root / "Config").glob("Default*.ini"):
        require(not re.search(r"(?im)^\s*(?:SecurityToken|Password|ApiKey)\s*=\s*\S", p.read_text(encoding="utf-8-sig")),
                f"local credential in {p.name}")
    engine = project["EngineAssociation"]
    targets = list((root / "Source").glob("*.Target.cs"))
    require({p.name for p in targets} >= {"EntireWorld.Target.cs", "EntireWorldEditor.Target.cs"},
            "missing editor or game target")
    for target in targets:
        require("EngineIncludeOrderVersion.Unreal" + engine.replace(".", "_") in target.read_text(encoding="utf-8-sig"),
                f"engine mismatch: {target}")
    return versions[0], engine


def load():
    systems = {p.stem: read_json(p) for p in sorted((ARCH / "systems").glob("*.json"))}
    view = validate(read_json(ARCH / "goals.json"), systems, read_json(ARCH / "planned.json"), source_files())
    view["version"], view["engine"] = project_version(ROOT)
    return view


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace", help="FR, DP, system, symbol or source path")
    parser.add_argument("--html", type=Path, help="write an offline explorer")
    parser.add_argument("--tag", help="check a release tag against ProjectVersion")
    args = parser.parse_args()
    view = load()
    version = view["version"]
    if args.tag:
        require(args.tag == "v" + version, f"tag must be v{version}")
    count = sum(bool(row["system"]) for row in view["rows"])
    print(f"v{version} / UE {view['engine']} / {len(view['systems'])} systems / {view['total']} files / "
          f"{count} mapped / {len(view['rows']) - count} planned")
    if args.trace:
        needle = args.trace.casefold()
        results = [row for row in view["rows"] if needle in json.dumps(
            [row["fr"], row["dp"], row["parent"], row["system"], row["requirement"],
             row["choice"], row.get("implementation", []), row.get("tests", [])], ensure_ascii=False).casefold()]
        require(results, f"no results: {args.trace}")
        for r in results:
            print(r["fr"], r["requirement"], "→", r["dp"], r["choice"], "→", r["system"] or "계획")
            related = [row["dp"] for row in view["rows"] if row["dp"] in r.get("related", [])
                       or r["dp"] in row.get("related", [])]
            if related:
                print("  Related:", ", ".join(related))
            for ref in r["refs"]:
                print(" ", ref["path"], ref["line"], ref["symbol"])
    if args.html:
        view["commit"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
        template = (ARCH / "explorer.html").read_text(encoding="utf-8")
        data = json.dumps(view, ensure_ascii=False).replace("<", r"\u003c")
        args.html.parent.mkdir(parents=True, exist_ok=True)
        args.html.write_text(template.replace("/*MODEL*/null", data), encoding="utf-8")


if __name__ == "__main__":
    main()
