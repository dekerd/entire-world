"""Validate the FR → DP → system → implementation index and render an offline view."""
from pathlib import Path
import argparse
from collections import defaultdict
from graphlib import CycleError, TopologicalSorter
import json
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ARCH = ROOT / "architecture"
MODULE = "EntireWorld"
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
    return without_comments(code).count("\n", 0, found[0].start()) + 1


def impact_index(rows, imports):
    by_source = defaultdict(set)
    by_dp = {row["dp"]: row for row in rows if row["system"]}
    for key, row in by_dp.items():
        for ref in row["refs"]:
            by_source[ref["path"]].add(key)
    consumers = defaultdict(set)
    for key, row in by_dp.items():
        inputs = set()
        for ref in row["refs"]:
            for header in imports[ref["path"]]:
                inputs.update(by_source[header])
        inputs.discard(key)
        row["imports"] = sorted(inputs)
        for upstream in inputs:
            consumers[upstream].add(key)
    for key, row in by_dp.items():
        seen = {key}
        pending = [key]
        while pending:
            for next_key in consumers[pending.pop()] - seen:
                seen.add(next_key)
                pending.append(next_key)
        row["consumers"] = sorted(consumers[key])
        row["indirect"] = sorted(seen - {key} - consumers[key])
        row["review"] = sorted({other for other, model in by_dp.items()
                                if key in model.get("related", []) or other in row.get("related", [])})
        row["shared"] = sorted({other for ref in row["refs"]
                                for other in by_source[ref["path"]] if other != key})


def validate_screens(rows, files):
    """Screen hierarchy and display inputs belong to the game. CA owns action links."""
    screens = {}
    for row in rows:
        if "screen" not in row:
            continue
        screen = row["screen"]
        name, model = screen["name"], screen["model"]
        key = (row["system"], name)
        require(key not in screens, f"duplicate screen: {name}")
        screens[key] = screen
        require(row.get("actions"), f"missing screen actions: {name}")
        # Check the bound function signature, not a string elsewhere in its file.
        ref = row["refs"][0]
        code = without_comments(files[ref["path"]])
        signature = "\n".join(code.splitlines()[ref["line"]-1:]).split("{", 1)[0]
        require(re.search(r"\bconst\s+" + re.escape(model) + r"\s*&", signature),
                f"screen input mismatch: {name}/{model}")
        require(not re.search(r"\bSession\s*(?:\.|->)|\bFMatch\s*[&*]", code),
                f"screen reads campaign directly: {name}")
    for (system, name), screen in screens.items():
        parent = screen.get("parent")
        if parent:
            owner = screens.get((system, parent))
            require(owner and not owner.get("parent"), f"invalid parent screen: {name}/{parent}")


def validate(goals, systems, planned, files):
    ids = set()
    state_owner, imports, bindings = {}, defaultdict(set), set()
    for key, title in goals.items():
        require(re.fullmatch("FR-[A-Z0-9_-]+", key) and title.strip(), f"invalid goal: {key}")
        ids.add(key)
    owners, rows, includes, used_goals = {}, [], {}, set()
    for name, model in systems.items():
        require(re.fullmatch(r"[A-Za-z][A-Za-z0-9]+", name), f"invalid system name: {name}")
        require(model["system"] == name and model["name"] and model["owns"], f"invalid system: {name}")
        require(model["decisions"], f"empty system: {name}")
        require(isinstance(model["owns"], list), f"invalid ownership: {name}")
        for state in model["owns"]:
            require(isinstance(state, str) and state.strip(), f"invalid state: {name}")
            key = " ".join(state.casefold().split())
            require(key not in state_owner, f"duplicate state owner: {state_owner.get(key)}, {name}: {state}")
            state_owner[key] = name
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
            if name:
                contract = entry.get("contract", {})
                for field in ("when", "failure"):
                    require(isinstance(contract.get(field), str) and contract[field].strip(),
                            f"missing contract {field}: {entry['fr']}")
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
                if symbol:
                    marker = (path, line - 1, entry["dp"])
                    require(marker not in bindings, f"duplicate binding: {binding}")
                    bindings.add(marker)
                refs.append(dict(path=path, symbol=symbol, line=line))
            rows.append(dict(entry, system=name, refs=refs))
    validate_screens(rows, files)
    require(set(goals) == used_goals, f"unused goals: {set(goals) - used_goals}")
    require(owners.keys() == files.keys(), f"unmapped source: {sorted(set(files)-set(owners))}")
    markers = {(p, line, match[1]) for p, text in files.items()
               for line, code in enumerate(text.splitlines(), 1)
               if (match := re.fullmatch(r"\s*// EW: (DP-[A-Z0-9_-]+)\s*", code))}
    require(markers == bindings, f"definition binding mismatch: {sorted(markers ^ bindings)}")
    implemented = {r["dp"] for r in rows if r["system"]}
    cases = set()
    for path, system in owners.items():
        if system == "Verification":
            cases.update(re.findall(r'"(EntireWorld\.(?:Run|Map)\.\w+)"', without_comments(files[path])))
    for row in rows:
        for test in row.get("tests", []):
            require(test in cases, f"unknown automation test: {test}")
        if row.get("contract", {}).get("automated"):
            require(row.get("tests"), f"missing contract test: {row['fr']}")
        for linked in row.get("related", []):
            require(linked != row["dp"], f"self reference: {linked}")
            require(linked in implemented, f"unknown related DP: {linked}")
    local_headers = {}
    for path in owners:
        if "/Public/EW/" in path:
            local_headers.setdefault(Path(path).name, set()).add(path.split("/Public/")[1])
    for name, system in systems.items():
        exports = system.get("exports")
        require(isinstance(exports, list) and len(exports) == len(set(exports)), f"invalid exports: {name}")
        for header in exports:
            require(owners.get(f"{MODULE}/Public/EW/{name}/{header}") == name, f"unknown export: {name}/{header}")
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
                imports[path].add(header)
                if owners[header] != name:
                    includes[name].add(owners[header])
    for name, actual in includes.items():
        declared = systems[name]["uses"]
        require(sorted(actual) == sorted(declared), f"dependency mismatch: {name}, actual {sorted(actual)}, declared {declared}")
    for path, headers in imports.items():
        for header in headers:
            other = owners[header]
            if owners[path] != other:
                relative = header.split(f"/EW/{other}/")[1]
                require(relative in systems[other]["exports"], f"internal header: {path} → {header}")
    try:
        order = list(TopologicalSorter({k: sorted(v) for k, v in includes.items()}).static_order())
    except CycleError as exc:
        raise ValueError("dependency cycle: " + " → ".join(exc.args[1])) from exc
    impact_index(rows, imports)
    return dict(goals=goals, systems=systems, rows=rows, total=len(owners), order=order)


def validate_game_module(sources, project, engine_ini):
    runtime = [m["Name"] for m in project["Modules"] if m["Type"] == "Runtime"]
    require(MODULE in runtime, f"missing runtime module: {MODULE}")
    for target in (MODULE, MODULE + "Editor"):
        text = without_comments(sources[f"{target}.Target.cs"])
        require(f'ExtraModuleNames.Add("{MODULE}")' in text, f"wrong target module: {target}")
    rules = without_comments(sources[f"{MODULE}/{MODULE}.Build.cs"])
    require(re.search(rf"\bclass\s+{MODULE}\s*:\s*ModuleRules\b", rules), "wrong build module")
    entry = without_comments(sources[f"{MODULE}/{MODULE}.cpp"])
    require(re.search(rf'IMPLEMENT_PRIMARY_GAME_MODULE\s*\([^,]+,\s*{MODULE}\s*,\s*"{MODULE}"', entry),
            "wrong primary module")

    reflected = {}
    declaration = re.compile(
        r"\bU(CLASS|INTERFACE|STRUCT|ENUM)\([^\n]*\)\s*"
        r"(?:class|struct|enum class)\s+(?:\w+_API\s+)?(\w+)")
    for path, code in sources.items():
        if not path.endswith(".h"):
            continue
        for kind, name in declaration.findall(without_comments(code)):
            require(name[1:3] == "EW", f"wrong reflected type prefix: {name} in {path}")
            reflected[name if kind == "ENUM" else name[1:]] = "Class" if kind == "INTERFACE" else kind.title()
    require(reflected, "no reflected game types")
    legacy = "/Script/brain_in_a_vat"
    current = f"/Script/{MODULE}"
    require(f'+PackageRedirects=(OldName="{legacy}",NewName="{current}")' in engine_ini,
            "missing legacy script package redirect")
    seen = set()
    for kind, old, new in re.findall(
            r'(?m)^\+(Class|Struct|Enum)Redirects=\(OldName="([^"]+)",NewName="([^"]+)"', engine_ini):
        if not old.startswith(legacy + "."):
            continue
        require(old not in seen, f"duplicate legacy redirect: {old}")
        seen.add(old)
        require(new.startswith(current + ".") and reflected.get(new.split(".")[-1]) == kind,
                f"invalid redirect target: {old} → {new}")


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
    files = source_files()
    view = validate(read_json(ARCH / "goals.json"), systems, read_json(ARCH / "planned.json"), files)
    validate_game_module(files, read_json(ROOT / f"{MODULE}.uproject"),
                         (ROOT / "Config/DefaultEngine.ini").read_text(encoding="utf-8-sig"))
    view["version"], view["engine"] = project_version(ROOT)
    return view


def cpp_endpoints(files):
    """Index concrete implementations of the generated engine and port interfaces."""
    roles = {}
    methods = defaultdict(list)
    declaration = re.compile(
        r"\b(?:class|struct)\s+(\w+)\s+final\s*:\s*public\s+(?:core_architecture_\w+::)?(Engine|Adapter)_(\w+)"
        r"(?:\s*,\s*public\s+[\w:<>]+)*\s*\{")
    method = re.compile(
        r"(?m)^[ \t]*(?:[\w:<>,*&]+[ \t]+)+(?:(\w+)::)?(\w+)"
        r"\s*\([^;{}]*\)\s*(?:const\s*)?(override\s*)?\{")
    for path, source in files.items():
        if not path.endswith((".cpp", ".h")):
            continue
        code = without_comments(source)
        if not (declaration.search(code) or "::" in code):
            continue
        scopes = []
        for cls in declaration.finditer(code):
            name, role, key = cls.groups()
            require(key not in roles, f"multiple runtime implementations: {key}")
            roles[key] = (name, role)
            end = re.search(r"(?m)^};", code[cls.end():])
            require(end, f"unclosed runtime class: {path}/{name}")
            scopes.append((cls.end(), cls.end()+end.start(), name))
        for member in method.finditer(code):
            owner, symbol, override = member.groups()
            if not owner and override:
                owner = next((name for lo, hi, name in scopes if lo <= member.start() < hi), None)
            if owner:
                methods[owner, symbol].append(dict(path=path, symbol=f"{owner}::{symbol}",
                                                  line=code.count("\n", 0, member.start())+1))
    return roles, methods


def contract_sources(view, files):
    roles, methods = cpp_endpoints(files)
    for row in view["rows"]:
        refs = {}
        for route in row["routes"]:
            for op, role in re.findall(r"(\w+)\((\w+)(?:, (?:Read|Write))?\)", route.split(" → ")[-1]):
                # Port implementations are named after the call, engines after the owner.
                name = role if role in roles else op
                require(name in roles, f"missing runtime implementation: {route}")
                owner, kind = roles[name]
                matches = methods[owner, "run" if kind == "Adapter" else op]
                require(len(matches) == 1, f"missing or ambiguous operation: {owner}.{op}")
                ref = matches[0]
                refs[ref["symbol"]] = ref
        row["runtimeRefs"] = list(refs.values())


def attach_contracts(view, summary, structure):
    """Join generated paths to design decisions. Multiple decisions can share an action."""
    calls = defaultdict(list)
    screens = defaultdict(list)
    triggers = {}
    access = {}
    program = None
    for line in summary.splitlines():
        if line.startswith("["):
            program = line.strip("[]")
        elif line.startswith("FR "):
            action, path = line[3:].split(" -> ", 1)
            calls[f"{program}.{action}"].append(path)

    for raw in structure.splitlines():
        line = raw.strip()
        if line.startswith("Program "):
            program = line.split()[1]
        elif op := re.fullmatch(r"Operation \[Engine (\w+)\] (\w+)\(.*\) -> \w+ (Read|Write) (\w+)", line):
            access[program, f"{op[2]}({op[1]})"] = f"{op[3]} {op[4]}"
        elif line.startswith("Screen "):
            component, action = line[7:].split(" -> ")
            screens[f"{program}.{action}"].append(component)
        elif match := re.match(r"FR \[([^]]+)\] (?:via |using |Handler )?(\w+)\(", line):
            triggers[f"{program}.{match[2]}"] = match[1]

    declared = {key for row in view["rows"] for key in row.get("actions", [])}
    require(calls and set(calls) == set(triggers), "generated action metadata mismatch")
    require(declared == set(calls),
            f"unmapped actions: {sorted(set(calls)-declared)}, unknown: {sorted(declared-set(calls))}")
    # A shared action such as Pick has independent entry points on different screens.
    mapped = defaultdict(set)
    for row in view["rows"]:
        if "screen" in row:
            mapped[row["system"], row["screen"]["name"]].update(row["actions"])
    for program in {owner for owner, _ in mapped}:
        actual = defaultdict(set)
        for key, components in screens.items():
            if key.startswith(program + "."):
                for component in components:
                    actual[component.split(".")[0]].add(key)
        expected = {name: actions for (system, name), actions in mapped.items() if system == program}
        for name in sorted(set(expected) | set(actual)):
            require(expected.get(name) == actual.get(name), f"screen actions mismatch: {program}.{name}")
    view["actionCount"] = len(declared)
    for row in view["rows"]:
        paths = []
        for key in row.get("actions", []):
            for start in screens[key] or [triggers[key]]:
                if "screen" in row and start.split(".")[0] != row["screen"]["name"]:
                    continue
                for path in calls[key]:
                    effect = access.get((key.split(".")[0], path))
                    suffix = f" · {effect}" if effect else ""
                    paths.append(f"{start} → {key} → {path}{suffix}")
        row["routes"] = paths


def generate_contracts(view):
    subprocess.run(["cargo", "--config", "net.git-fetch-with-cli=true", "run", "--locked",
                    "--manifest-path", str(ARCH / "Cargo.toml"), "--", "generate"], cwd=ROOT, check=True)
    generated = ROOT / "Intermediate" / "Blueprint"
    attach_contracts(view, (generated / "summary.txt").read_text(encoding="utf8"),
                     (generated / "architecture.txt").read_text(encoding="utf8"))
    contract_sources(view, source_files())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--trace", help="FR, DP, system, symbol or source path")
    parser.add_argument("--impact", help="show decisions affected by a requirement, symbol or source")
    parser.add_argument("--html", type=Path, help="write an offline explorer")
    parser.add_argument("--tag", help="check a release tag against ProjectVersion")
    parser.add_argument("--contracts", action="store_true", help="generate and join Core Architecture runtime contracts")
    args = parser.parse_args()
    view = load()
    if args.contracts:
        generate_contracts(view)
        print(f'{view["actionCount"]} Core Architecture actions linked')
    version = view["version"]
    if args.tag:
        require(args.tag == "v" + version, f"tag must be v{version}")
    count = sum(bool(row["system"]) for row in view["rows"])
    print(f"v{version} / UE {view['engine']} / {len(view['systems'])} systems / {view['total']} files / "
          f"{count} mapped / {len(view['rows']) - count} planned")
    if args.trace or args.impact:
        needle = (args.impact or args.trace).casefold()
        results = [row for row in view["rows"] if needle in json.dumps(
            [row["fr"], row["dp"], row["parent"], row["system"], row["requirement"],
             row["choice"], row.get("screen"), row.get("actions", []), row.get("routes", []), row.get("runtimeRefs", []), row.get("implementation", []), row.get("tests", [])], ensure_ascii=False).casefold()]
        exact = [r for r in results if needle in (r["fr"].casefold(), r["dp"].casefold())]
        results = exact or results
        require(results, f"no results: {needle}")
        for r in results:
            print(r["fr"], r["requirement"], "→", r["dp"], r["choice"], "→", r["system"] or "계획")
            for path in r.get("routes") or r.get("actions", []):
                print(" ", path)
            related = [row["dp"] for row in view["rows"] if row["dp"] in r.get("related", [])
                       or r["dp"] in row.get("related", [])]
            if related:
                print("  Related:", ", ".join(related))
            if r["system"]:
                contract = r["contract"]
                print("  When:", contract["when"], "/ Failure:", contract["failure"])
                if args.impact:
                    for field in ("imports", "consumers", "indirect", "shared"):
                        print(" ", field, ", ".join(r[field]) or "-")
                    affected = {r["dp"], *r["review"], *r["shared"], *r["consumers"], *r["indirect"]}
                    tests = {t for row in view["rows"] if row["dp"] in affected for t in row.get("tests", [])}
                    print("  Tests:", ", ".join(sorted(tests)) or "-")
                    continue
            for ref in r.get("runtimeRefs", []) + r["refs"]:
                print(" ", ref["path"], ref["line"], ref["symbol"])
    if args.html:
        view["commit"] = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
        if args.contracts:
            view["sourceRoot"] = (ROOT / "Source").as_uri() + "/"
        template = (ARCH / "explorer.html").read_text(encoding="utf-8")
        data = json.dumps(view, ensure_ascii=False).replace("<", r"\u003c")
        args.html.parent.mkdir(parents=True, exist_ok=True)
        args.html.write_text(template.replace("/*MODEL*/null", data), encoding="utf-8")


if __name__ == "__main__":
    main()
