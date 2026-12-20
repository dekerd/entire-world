"""Contract regressions. Never write invalid declarations into a live Unreal checkout."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class Blueprint(unittest.TestCase):
    def reject(self, source, before, after, expected):
        with tempfile.TemporaryDirectory() as tmp:
            package = Path(tmp) / "architecture"
            for folder in ("blueprint", "src"):
                shutil.copytree(ROOT / "architecture" / folder, package / folder)
            for file in ("Cargo.toml", "Cargo.lock", "build.rs"):
                shutil.copyfile(ROOT / "architecture" / file, package / file)
            path = package / "blueprint" / source
            data = path.read_text(encoding="utf8")
            self.assertEqual(data.count(before), 1)
            path.write_text(data.replace(before, after), encoding="utf8")
            env = dict(os.environ, CARGO_TARGET_DIR=str(ROOT / "Intermediate" / "BlueprintTests"))
            result = subprocess.run(["cargo", "build", "--locked", "--offline", "-j", "1"],
                                    cwd=package, env=env, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, encoding="utf8", errors="replace")
            self.assertNotEqual(result.returncode, 0, result.stdout)
            self.assertIn(expected, result.stdout)

    def test_readonly_cannot_dispatch(self):
        self.reject("frontier.rs", "Dispatch [User MayWrite]", "Dispatch [User ReadOnly]", "EFFECT")

    def test_readonly_cannot_repeat(self):
        self.reject("frontier.rs", " Repeat [User MayWrite]", " Repeat [User ReadOnly]", "EFFECT")

    def test_forecast_is_read_only(self):
        self.reject("frontier.rs", "Forecast()->WaveInfo [Read]",
                    "Forecast()->WaveInfo [Write]", "EFFECT")

    def test_resource_bar_requires_income(self):
        self.reject("frontier.rs", "attack:I32, income:I32", "attack:I32, revenue:I32", "income")

    def test_lifecycle_not_clickable(self):
        self.reject("frontier.rs", "Restart => RestartMatch", "Restart => BeginMatch", "SCREEN")

    def test_route_requires_refusal_case(self):
        self.reject("frontier.rs", "Routed; Refused;", "Routed; Refused; Unknown;", "MISSING_CASE")

    def test_army_requires_owner(self):
        self.reject("frontier.rs", "Army [owns ArmyState]", "Army", "STATE_ACCESS")

    def test_city_requires_owner(self):
        self.reject("frontier.rs", "City [owns CityState]", "City", "STATE_ACCESS")

    def test_combat_requires_owner(self):
        self.reject("frontier.rs", "Combat [owns BattleState]", "Combat", "STATE_ACCESS")

    def test_clock_requires_owner(self):
        self.reject("run.rs", "WaveClock [owns WaveState]", "WaveClock", "STATE_ACCESS")


if __name__ == "__main__":
    unittest.main()
