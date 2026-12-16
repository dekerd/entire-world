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


if __name__ == "__main__":
    unittest.main()
