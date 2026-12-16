"""Private asset revisions, isolated from the public source repository."""
import argparse
import os
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
LOCK = ROOT / "Content.revision"
STORE = Path(subprocess.check_output(["git", "rev-parse", "--git-common-dir"],
                                    cwd=ROOT, text=True).strip())
STORE = (ROOT / STORE / "ew-content.git").resolve()
ENV = {k: v for k, v in os.environ.items()
       if not k.startswith("GIT_") or k in ("GIT_AUTHOR_NAME", "GIT_AUTHOR_EMAIL",
                                           "GIT_COMMITTER_NAME", "GIT_COMMITTER_EMAIL")}
PATHS = ["Content", "Plugins/CyanSdk/CyanSdk.uplugin", "Plugins/CyanSdk/Source",
         "Plugins/CyanSdk/Resources", "Plugins/CyanSdk/Binaries/Win64"]


def git(*args, data=None):
    return subprocess.check_output(
        ["git", "--git-dir", str(STORE), "--work-tree", str(ROOT),
         "-c", "core.autocrlf=false", "-c", "core.compression=0", "-c", "gc.auto=0",
         *args], cwd=ROOT, env=ENV, text=True, input=data, timeout=600).strip()


def capture():
    if not (ROOT / "Content/Levels/StartMap.umap").is_file():
        raise SystemExit("Missing start map")
    if not STORE.exists():
        subprocess.run(["git", "init", "--bare", str(STORE)], check=True, env=ENV)
    if not (STORE / "HEAD").exists():
        raise SystemExit("Invalid local asset store")
    ref = "refs/heads/snapshots"
    old = git("for-each-ref", "--format=%(objectname)", ref)
    git("add", "-A", "-f", "--", *PATHS)
    tree = git("write-tree")
    if not old or tree != git("rev-parse", old + "^{tree}"):
        parent = ["-p", old] if old else []
        commit = git("commit-tree", tree, *parent, "-m", "Entire World asset snapshot")
        git("update-ref", ref, commit, old or "0" * 40)
    LOCK.write_text(tree + "\n", encoding="ascii", newline="\n")
    print(tree, "captured")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["capture", "verify", "export"])
    parser.add_argument("--to", type=Path, help="new directory for export")
    args = parser.parse_args()
    if args.action == "capture":
        return capture()
    tree = LOCK.read_text(encoding="ascii").strip()
    if not re.fullmatch("[0-9a-f]{40}", tree):
        raise SystemExit("Invalid Content.revision")
    if not STORE.is_dir():
        raise SystemExit("Local asset store unavailable. Restore private assets before verification.")
    git("cat-file", "-e", tree + "^{tree}")
    if args.action == "verify":
        changes = git("diff", "--name-only", tree, "--", *PATHS)
        new = git("ls-files", "--others", "--", *PATHS)
        if changes or new:
            raise SystemExit("Asset revisions differ\n" + changes + "\n" + new)
        print(tree, "verified")
    else:
        if not args.to or args.to.exists():
            raise SystemExit("Use --to with a new directory")
        destination = args.to.resolve()
        destination.mkdir(parents=True, exist_ok=False)
        ENV["GIT_INDEX_FILE"] = str(destination / ".restore-index")
        git("read-tree", tree)
        git("checkout-index", "--all", "--prefix=" + destination.as_posix() + "/")
        (destination / ".restore-index").unlink()


if __name__ == "__main__":
    main()
