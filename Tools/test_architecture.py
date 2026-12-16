"""Fault injection against the actual project design records (in memory only)."""
import copy
import unittest
import architecture as a


class Design(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.files = a.source_files()
        cls.view = a.load()

    def setUp(self):
        self.systems = copy.deepcopy(self.view["systems"])
        self.source = self.files.copy()
        self.row = self.systems["Production"]["decisions"][0]

    def reject(self, message):
        with self.assertRaisesRegex(ValueError, message):
            a.validate(self.view["goals"], self.systems, a.read_json(a.ARCH / "planned.json"), self.source)

    def test_unmapped_file(self):
        self.source["unassigned.cpp"] = ""
        self.reject("unmapped source")

    def test_multiple_owners(self):
        self.systems["World"]["decisions"][0]["implementation"].append(self.row["implementation"][0])
        self.reject("multiple owners")

    def test_broken_id(self):
        self.row["parent"] = "FR-NONE"
        self.reject("missing goal")

    def test_duplicate_decision(self):
        self.row["dp"] = self.systems["World"]["decisions"][0]["dp"]
        self.reject("duplicate ID")

    def test_missing_test(self):
        self.row["tests"] = ["EntireWorld.Run.Unknown"]
        self.reject("unknown automation test")

    def test_empty_binding(self):
        self.row["implementation"] = []
        self.reject("invalid implementation")

    def test_missing_definition(self):
        path, symbol = self.row["implementation"][0].split("#")
        self.source[path] = self.source[path].replace(symbol, "Missing") + "\n// float " + symbol + "() {}\n"
        self.reject("missing or ambiguous definition")

    def test_undeclared_dependency(self):
        path = self.row["implementation"][0].split("#")[0]
        self.source[path] += '\n#include "EW/TradeUI/BVShopWidget.h"\n'
        self.reject("dependency mismatch")

    def test_noncanonical_include(self):
        path = self.row["implementation"][0].split("#")[0]
        self.source[path] += '\n#include "BVShopWidget.h"\n'
        self.reject("noncanonical include")


    def test_duplicate_state(self):
        self.systems["Hud"]["owns"].append(self.systems["Run"]["owns"][0])
        self.reject("duplicate state owner")

    def test_missing_failure_contract(self):
        self.row["contract"].pop("failure")
        self.reject("missing contract failure")

    def test_removed_regression(self):
        self.row.pop("tests")
        self.reject("missing contract test")

    def test_wrong_existing_function(self):
        row = next(r for r in self.systems["Run"]["decisions"] if r["fr"] == "FR-LOSSES")
        row["implementation"][0] = row["implementation"][0].replace(
            "ApplyLastBattleResultToRunState", "ClearLastBattleResult")
        self.reject("definition binding mismatch")

    def test_export_boundary(self):
        self.systems["Run"]["exports"].remove("BVRunStateSubsystem.h")
        self.reject("internal header")

    def test_declared_cycle(self):
        self.source["brain_in_a_vat/Private/Run/BVRunBattle.cpp"] += '\n#include "EW/Economy/BVPlayerState.h"\n'
        self.systems["Run"]["uses"].append("Economy")
        self.reject("dependency cycle")

    def test_impact(self):
        rows = {r["dp"]: r for r in self.view["rows"]}
        self.assertIn("DP-BUILD", rows["DP-PLACEMENT"]["imports"])
        self.assertIn("DP-PLACEMENT", rows["DP-BUILD"]["consumers"])
        self.assertIn("DP-BUILD", rows["DP-PAY"]["review"])
        self.assertIn("DP-PAY", rows["DP-BUILD"]["review"])
        self.assertIn("DP-RECRUIT", rows["DP-POPULATION"]["shared"])
        self.assertNotIn("DP-PAY", rows["DP-PAY"]["indirect"])


if __name__ == "__main__":
    unittest.main()
