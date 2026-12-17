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

    def test_runtime_dispatch(self):
        view = {"rows": [{"actions": ["Frontier.Dispatch"]}]}
        a.attach_contracts(view, "[Frontier]\nFR Dispatch -> SetRoute(Campaign)",
                           "Program Frontier\nFR [User MayWrite] via Dispatch(CityTarget) -> RouteDecision uses SetRoute\n"
                           "Screen CommandDeck.Route -> Dispatch")
        a.contract_sources(view, self.source)
        self.assertEqual(view["rows"][0]["routes"], ["CommandDeck.Route → Frontier.Dispatch → SetRoute(Campaign)"])
        self.assertEqual(view["rows"][0]["runtimeRefs"][0]["symbol"], "FCampaignEngine::SetRoute")
        self.source["duplicate.cpp"] = "class Replica final : public Engine_Campaign {\n};"
        with self.assertRaisesRegex(ValueError, "multiple runtime implementations"):
            a.contract_sources(view, self.source)

    def test_missing_runtime_action(self):
        with self.assertRaisesRegex(ValueError, "unmapped actions"):
            a.attach_contracts({"rows":[]}, "[Run]\nFR Pay -> Debit(Treasury)",
                               "Program Run\nFR [User MayWrite] via Pay(Portfolio) -> Receipt uses Debit")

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
        self.source[path] += '\n#include "EW/TradeUI/EWShopWidget.h"\n'
        self.reject("dependency mismatch")

    def test_noncanonical_include(self):
        path = self.row["implementation"][0].split("#")[0]
        self.source[path] += '\n#include "EWShopWidget.h"\n'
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
        self.systems["Run"]["exports"].remove("EWRunStateSubsystem.h")
        self.reject("internal header")

    def test_declared_cycle(self):
        self.source["EntireWorld/Private/Run/EWRunBattle.cpp"] += '\n#include "EW/Economy/EWPlayerState.h"\n'
        self.systems["Run"]["uses"].append("Economy")
        self.reject("dependency cycle")

    def check_module(self, failure, rewrite=lambda ini: ini):
        ini = (a.ROOT / "Config/DefaultEngine.ini").read_text(encoding="utf-8-sig")
        with self.assertRaisesRegex(ValueError, failure):
            a.validate_game_module(self.source, a.read_json(a.ROOT / "EntireWorld.uproject"), rewrite(ini))

    def test_wrong_target(self):
        self.source["EntireWorldEditor.Target.cs"] = ""
        self.check_module("wrong target module")

    def test_wrong_reflected_prefix(self):
        path = "EntireWorld/Public/EW/Forces/EWUnitBase.h"
        self.source[path] = self.source[path].replace("AEWUnitBase", "AOldUnitBase")
        self.check_module("wrong reflected type prefix")

    def test_missing_redirect_target(self):
        self.check_module("invalid redirect target", lambda ini: ini.replace(
            "/Script/EntireWorld.EWUnitBase", "/Script/EntireWorld.EWMissing"))

    def test_missing_package_redirect(self):
        self.check_module("missing legacy script package", lambda ini: ini.replace("+PackageRedirects=", ""))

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
