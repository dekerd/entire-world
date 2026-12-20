"""Fault injection against the actual project design records (in memory only)."""
import copy
import re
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
        a.attach_contracts(view, "[Frontier]\nFR Dispatch -> Reserve(City)\nFR Dispatch -> SetRoute(Army)\n"
                           "FR Dispatch -> Restore(City)",
                           "Program Frontier\nFR [User MayWrite] Handler Dispatch(MarchOrder) -> RouteDecision "
                           "uses Reserve, SetRoute, Restore\nScreen Deployment.Route -> Dispatch\n"
                           "Operation [Engine City] Reserve(MarchOrder) -> Batch Write CityState\n"
                           "Operation [Engine Army] SetRoute(Batch) -> RouteDecision Write ArmyState\n"
                           "Operation [Engine City] Restore(Batch) -> OrderResult Write CityState")
        a.contract_sources(view, self.source)
        self.assertEqual(view["rows"][0]["routes"], [
            f"Deployment.Route → Frontier.Dispatch → {op}" for op in
            ("Reserve(City) · Write CityState", "SetRoute(Army) · Write ArmyState",
             "Restore(City) · Write CityState")])
        self.assertEqual([ref["symbol"] for ref in view["rows"][0]["runtimeRefs"]],
                         ["FCityEngine::Reserve", "FArmyEngine::SetRoute", "FCityEngine::Restore"])
        self.source["duplicate.cpp"] = "class Replica final : public Engine_Army {\n};"
        with self.assertRaisesRegex(ValueError, "multiple runtime implementations"):
            a.contract_sources(view, self.source)

    def test_hud_screen_inputs(self):
        rows = self.systems["Frontier"]["decisions"]
        child = next(r for r in rows if r.get("screen", {}).get("name") == "Deployment")
        self.assertEqual(child["screen"]["parent"], "CityPanel")
        child["screen"]["model"] = "FManagement"
        self.reject("screen input mismatch")
        child["screen"].update(model="FDeployment", parent="Deployment")
        self.reject("invalid parent screen")

    def test_glossary_unit_tiers(self):
        glossary = (a.ROOT / "glossary.md").read_text(encoding="utf-8")
        rows = [line.strip("|").split("|") for line in glossary.split("## 도시별 유닛")[1].split("## ")[0].splitlines()
                if line.startswith("| ")][1:]
        definitions = self.source["EntireWorld/Private/Frontier/EWFrontierCity.cpp"]
        cities = re.findall(r'TEXT\("([^"]+)"\)', definitions.split("Titles[]")[1].split(";")[0])
        units = re.findall(r'\{\s*TEXT\("([^"]+)"\)\s*,\s*\{', definitions.split("Units[][Tiers]")[1].split(";")[0])
        self.assertEqual([row[0].strip() for row in rows], cities)
        self.assertEqual([col.strip() for row in rows for col in row[1:]], units)

    def test_unit_details_boundary(self):
        rows = self.systems["Frontier"]["decisions"]
        screens = {r["screen"]["name"]: r for r in rows if "screen" in r}
        self.assertNotIn("parent", screens["UnitDetails"]["screen"])
        self.assertEqual({name for name, row in screens.items() if "Frontier.UpgradeUnit" in row["actions"]},
                         {"UnitDetails"})
        screens["UnitDetails"]["screen"]["model"] = screens["HeroCity"]["screen"]["model"]
        self.reject("screen input mismatch")

    def test_hero_city_interaction_boundary(self):
        rows = self.systems["Frontier"]["decisions"]
        screens = {r["screen"]["name"]: r for r in rows if "screen" in r}
        dialog = screens["HeroCity"]
        self.assertNotIn("parent", dialog["screen"])
        self.assertEqual({name for name, row in screens.items() if "Frontier.Transfer" in row["actions"]},
                         {"HeroCity"})
        self.assertEqual(set(dialog["actions"]), {"Frontier.Transfer", "Frontier.VisitCity"})
        siege = screens["SiegePanel"]
        self.assertNotIn("parent", siege["screen"])
        self.assertEqual(siege["actions"], ["Frontier.VisitCity"])
        self.assertEqual({name for name, row in screens.items() if "Frontier.VisitCity" in row["actions"]},
                         {"HeroCity", "SiegePanel"})
        for name in ("CityPanel", "Management", "Deployment", "EnemyCityPanel"):
            self.assertTrue(set(screens[name]["actions"]).isdisjoint(dialog["actions"]), name)
        self.assertTrue({"Frontier.Pick", "Frontier.ReadGarrison", "Frontier.MoveHero", "Frontier.VisitCity"}.isdisjoint(
            screens["HeroPanel"]["actions"]))
        dialog["screen"]["model"] = screens["HeroPanel"]["screen"]["model"]
        self.reject("screen input mismatch")

    def test_display_cannot_query_the_session(self):
        path = next(p for p in self.source if p.endswith("/HUD/EWDeployment.cpp"))
        self.source[path] = self.source[path].replace("const int Sel=", "Board->Session.View(); const int Sel=")
        self.reject("screen reads campaign directly")

    def test_hud_screen_actions(self):
        rows = [dict(system="Frontier", screen={"name": name}, actions=["Frontier.Pick"])
                for name in ("WorldMap", "EnemyCityPanel")]
        summary = "[Frontier]\nFR Pick -> SelectCity(Campaign)"
        graph = ("Program Frontier\nFR [User MayWrite] via Pick(CityTarget) -> OrderResult\n"
                 "Screen WorldMap.City -> Pick\nScreen EnemyCityPanel.Origin -> Pick")
        a.attach_contracts({"rows": rows}, summary, graph)
        self.assertEqual(rows[1]["routes"], ["EnemyCityPanel.Origin → Frontier.Pick → SelectCity(Campaign)"])
        with self.assertRaisesRegex(ValueError, "screen actions mismatch"):
            a.attach_contracts({"rows": rows}, summary, graph.replace("WorldMap.City", "ArmyPanel.City"))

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
