"""Tests for the iwmod CLI and IW Mod Studio helpers (standard library only)."""
import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
IW = ROOT / "tools" / "iwmod.py"
spec = importlib.util.spec_from_file_location("iwmod", IW)
iwmod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(iwmod)


class IwmodTests(unittest.TestCase):
    def test_version_from_cmake(self):
        self.assertRegex(iwmod.version_from_cmake(), r"^\d+\.\d+\.\d+$")

    def test_engine_version_ranges(self):
        self.assertEqual(iwmod.engine_version_ok(">=1.0.0 <2.0.0", "1.11.0")[0], True)
        self.assertEqual(iwmod.engine_version_ok("<1.0.0", "1.11.0")[0], False)
        self.assertEqual(iwmod.engine_version_ok(">=1.11.0", "1.10.0")[0], False)
        self.assertEqual(iwmod.engine_version_ok("=1.10.0", "1.10.0")[0], True)
        self.assertEqual(iwmod.engine_version_ok("garbage", "1.10.0")[0], False)

    def test_save_v1_parser(self):
        text = """ITALIAN_WARS_SAVE 1
player 0
turn 1
season 0
year 1508
result 0
treasury 100 100 100 100
province 0 0 7
army 0 9 1 1
"""
        parsed = iwmod.parse_save_text(text)
        self.assertEqual(parsed["format_version"], 1)
        self.assertEqual(parsed["armies"][0]["strength"], 9)
        self.assertEqual(len(parsed["provinces"]), 1)

    def test_save_v8_parser_round_trip(self):
        text = """ITALIAN_WARS_SAVE 8
campaign italy_1508
player 0
map small_map 25 19 9 abcd
explored abcd
turn 2
season 1
year 1508
result 0
reason
treasury 120 100 100 100
province 0 0 7 1 0 0 -1 0 0
character 0 0 1462 4 1 0 1 0 -1 -1 4 Charles d'Amboise|Cautious,Bold|Spyglass|
army 0 9 1 1 4 The Royal Army|Charles d'Amboise|Cautious,Bold|Spyglass|3,2,2,2|0|0
"""
        parsed = iwmod.parse_save_text(text)
        self.assertEqual(parsed["format_version"], 8)
        self.assertEqual(parsed["campaign"], "italy_1508")
        self.assertIn("explored", parsed.get("unknown_keys", []))  # v1.36 memory line tolerated by inspect-save
        self.assertIn("map", parsed.get("unknown_keys", []))  # v1.40 map identity line tolerated by inspect-save
        army = parsed["armies"][0]
        self.assertEqual(army["companies"], [3, 2, 2, 2])
        self.assertEqual(army["general_id"], 0)
        self.assertEqual(army["siege_target"], 0)
        self.assertEqual(parsed["characters"][0]["name"], "Charles d'Amboise")
        self.assertEqual(parsed["provinces"][0]["market"], 1)
        self.assertEqual(iwmod.summarize_save(parsed)["season"], "Summer")

    def test_bad_save_rejected(self):
        with self.assertRaises(ValueError):
            iwmod.parse_save_text("not a save")
        with self.assertRaises(ValueError):
            iwmod.parse_save_text("ITALIAN_WARS_SAVE 99\nplayer 0\n")

    def test_mod_scaffold_and_validate(self):
        with tempfile.TemporaryDirectory() as tmp:
            mod = iwmod.scaffold_mod(Path(tmp), "test-mod", "Test Mod")
            (mod / "data" / "scenario.json").write_text("{}", encoding="utf-8")
            report = iwmod.validate_mod(mod)
            self.assertTrue(report["ok"], report)
            # A manifest file path validates the same mod.
            self.assertTrue(iwmod.validate_mod(mod / "mod.json")["ok"])
            manifest = json.loads((mod / "mod.json").read_text())
            manifest["engine_version"] = "<1.0.0"
            (mod / "mod.json").write_text(json.dumps(manifest), encoding="utf-8")
            report = iwmod.validate_mod(mod)
            self.assertFalse(report["ok"])
            self.assertTrue(any("engine_version" in e for e in report["errors"]))

    def test_partial_mod_manifest_minimums(self):
        with tempfile.TemporaryDirectory() as tmp:
            base_manifest = {
                "schema_version": 1, "id": "partial", "title": "Partial", "version": "0.1.0",
                "engine_version": ">=1.33.0 <2.0.0", "license": "MIT",
                "data": ["data"], "assets": [], "scripts": [],
            }
            # Patch-only and campaign-only mods pass; no content at all fails.
            patch_mod = Path(tmp) / "patchonly"
            (patch_mod / "data" / "patches").mkdir(parents=True)
            (patch_mod / "data" / "patches" / "add.json").write_text("{}", encoding="utf-8")
            (patch_mod / "mod.json").write_text(json.dumps(base_manifest), encoding="utf-8")
            report = iwmod.validate_mod(patch_mod)
            self.assertTrue(report["ok"], report)
            campaign_mod = Path(tmp) / "campaignonly"
            (campaign_mod / "data" / "campaigns").mkdir(parents=True)
            (campaign_mod / "data" / "campaigns" / "c.json").write_text("{}", encoding="utf-8")
            manifest = dict(base_manifest, id="campaignonly")
            (campaign_mod / "mod.json").write_text(json.dumps(manifest), encoding="utf-8")
            report = iwmod.validate_mod(campaign_mod)
            self.assertTrue(report["ok"], report)
            empty_mod = Path(tmp) / "empty"
            (empty_mod / "data").mkdir(parents=True)
            manifest = dict(base_manifest, id="empty")
            (empty_mod / "mod.json").write_text(json.dumps(manifest), encoding="utf-8")
            report = iwmod.validate_mod(empty_mod)
            self.assertFalse(report["ok"])
            self.assertTrue(any("needs data/scenario.json" in e for e in report["errors"]))
            missing = dict(base_manifest, id="missing")
            missing.pop("data"); missing.pop("assets")
            (empty_mod / "data" / "scenario.json").write_text("{}", encoding="utf-8")
            (empty_mod / "mod.json").write_text(json.dumps(missing), encoding="utf-8")
            report = iwmod.validate_mod(empty_mod)
            self.assertFalse(report["ok"])
            self.assertTrue(any("missing required field: data" in e for e in report["errors"]))
            self.assertTrue(any("missing required field: assets" in e for e in report["errors"]))

    def test_manifest_path_safety(self):
        with tempfile.TemporaryDirectory() as tmp:
            mod = iwmod.scaffold_mod(Path(tmp), "escape-mod", "Escape")
            manifest = json.loads((mod / "mod.json").read_text())
            manifest["data"] = ["../outside"]
            (mod / "mod.json").write_text(json.dumps(manifest), encoding="utf-8")
            report = iwmod.validate_mod(mod)
            self.assertFalse(report["ok"])
            self.assertTrue(any("escapes" in e or "does not exist" in e for e in report["errors"]))

    def test_capabilities_json(self):
        result = subprocess.run([sys.executable, str(IW), "capabilities", "--json"],
                                cwd=str(ROOT), capture_output=True, text=True, check=True)
        data = json.loads(result.stdout)
        self.assertIn("inspect-save", data["commands"])
        self.assertIn("8", [str(v) for v in data["save_versions"]])

    def test_example_mod_validates(self):
        report = iwmod.validate_mod(ROOT / "tools" / "iw_examples" / "sample-mod")
        self.assertTrue(report["ok"], report)
        addon = iwmod.validate_mod(ROOT / "tools" / "iw_examples" / "addon-example")
        self.assertTrue(addon["ok"], addon)

    def test_campaign_files_validate(self):
        for path in [ROOT / "assets" / "data" / "italy_1508.json",
                     ROOT / "assets" / "data" / "campaigns" / "italy_1512.json",
                     ROOT / "assets" / "data" / "campaigns" / "italy_1521.json"]:
            report = iwmod.validate_scenario(path)
            self.assertTrue(report["ok"], report)

    def test_dynamic_company_validator(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = ROOT / "assets" / "data" / "italy_1508.json"
            data = json.loads(base.read_text())
            # Base positional rows stay at four entries; the fifth company's
            # object row and the shorter arrays are accepted (missing = 1.0).
            data["companies"].append({
                "id": "arquebusiers", "name": "Arquebusiers", "short_name": "ARQUEBUS",
                "unit_name": "Arquebusier Company", "battle_type": "crossbows",
                "recruit_cost": 10, "default_share": 0.15, "speed": 2.4, "melee_dps": 0.6,
                "ranged_dps": 2.4, "range": 19, "reload": 3.0, "morale": 72, "charge": 0.9,
                "matchup": {"pikes": 0.5, "swords": 0.5, "crossbows": 1.0, "cavalry": 0.5}})
            good = Path(tmp) / "five_units.json"
            good.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(good)
            self.assertTrue(report["ok"], report)
            self.assertEqual(report["companies"][-1], "arquebusiers")
            data["companies"][-1]["battle_type"] = "elephants"
            data["companies"][-1]["matchup"] = {"pikes": 0.5, "no_such_unit": 1.0}
            data["companies"][0]["id"] = "arquebusiers"
            bad = Path(tmp) / "bad_units.json"
            bad.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad)
            self.assertFalse(report["ok"])
            self.assertTrue(any("battle_type must be pikes" in e for e in report["errors"]))
            self.assertTrue(any("references unknown company 'no_such_unit'" in e for e in report["errors"]))
            self.assertTrue(any("duplicates 'arquebusiers'" in e for e in report["errors"]))
            # Parser/validator parity: id charset and length, and name safety.
            data = json.loads(good.read_text())
            data["companies"][4]["id"] = "foot=1"
            data["companies"][4]["name"] = "A|B"
            data["companies"][3]["id"] = "x" * 65
            path2 = Path(tmp) / "bad_company_ids.json"
            path2.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(path2)
            self.assertFalse(report["ok"])
            self.assertTrue(any("id must be 1-64 characters of letters, digits" in e for e in report["errors"]))
            self.assertTrue(any("name must not contain pipes" in e for e in report["errors"]))
            data = json.loads(good.read_text())
            data["companies"][4].pop("id")
            path3 = Path(tmp) / "missing_company_id.json"
            path3.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(path3)
            self.assertFalse(report["ok"])
            self.assertTrue(any("companies[4].id must be a non-empty string" in e for e in report["errors"]))

    def test_custom_map_no_caps(self):
        # v1.40: a 25x19 map with nine provinces and nine powers validates; the
        # map JSON supplies the province ids/count, with no power or map cap.
        scenario_path = ROOT / "tests" / "data" / "small_test.json"
        report = iwmod.validate_scenario(scenario_path)
        self.assertTrue(report["ok"], report)
        self.assertEqual(len(report["powers"]), 9)
        self.assertEqual(len(report["provinces"]), 9)
        # A scenario whose provinces do not match its map is rejected.
        with tempfile.TemporaryDirectory() as tmp:
            data = json.loads(scenario_path.read_text(encoding="utf-8"))
            data["map"] = str((ROOT / "tests" / "data" / "small_map").resolve())
            data["provinces"] = data["provinces"][:8]
            path = Path(tmp) / "short.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            bad = iwmod.validate_scenario(path)
            self.assertFalse(bad["ok"])
            self.assertTrue(any("exactly 9 provinces" in e for e in bad["errors"]), bad)

    def test_power_count_range(self):
        with tempfile.TemporaryDirectory() as tmp:
            data = json.loads((ROOT / "assets" / "data" / "italy_1508.json").read_text())
            data["powers"] = data["powers"][:1]
            path = Path(tmp) / "one_power.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(path)
            self.assertFalse(report["ok"])
            self.assertTrue(any("at least 2 powers" in e for e in report["errors"]))
            data = json.loads((ROOT / "assets" / "data" / "campaigns" / "italy_1521.json").read_text())
            report = iwmod.validate_scenario(ROOT / "assets" / "data" / "campaigns" / "italy_1521.json")
            self.assertTrue(report["ok"], report)
            self.assertEqual(len(report["powers"]), 5)

    def test_power_field_and_character_fallback_validation(self):
        with tempfile.TemporaryDirectory() as tmp:
            data = json.loads((ROOT / "assets" / "data" / "campaigns" / "italy_1521.json").read_text())
            data["powers"][4]["army_name"] = "The | Army"
            data["powers"][4]["taglines"][0] = "x" * 81
            path = Path(tmp) / "bad_power.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(path)
            self.assertFalse(report["ok"])
            self.assertTrue(any("army_name must be at most 64" in e for e in report["errors"]))
            self.assertTrue(any("taglines entries must be at most 80" in e for e in report["errors"]))
            data = json.loads((ROOT / "assets" / "data" / "campaigns" / "italy_1521.json").read_text())
            data.pop("characters")
            path2 = Path(tmp) / "no_cast.json"
            path2.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(path2)
            self.assertFalse(report["ok"])
            self.assertTrue(any("characters is required when powers are not the four base powers" in e
                                for e in report["errors"]))
            # A base-order four-power scenario without characters still uses the built-in cast.
            base = json.loads((ROOT / "assets" / "data" / "italy_1508.json").read_text())
            base.pop("characters")
            path3 = Path(tmp) / "base_no_cast.json"
            path3.write_text(json.dumps(base), encoding="utf-8")
            report = iwmod.validate_scenario(path3)
            self.assertTrue(report["ok"], report)

    def test_invalid_campaign_fields(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = ROOT / "assets" / "data" / "italy_1508.json"
            data = json.loads(base.read_text())
            data["id"] = "bad id"
            data["title"] = "x" * 81
            data["characters"][0]["birth_year"] = 1600
            path = Path(tmp) / "bad_campaign.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(path)
            self.assertFalse(report["ok"])
            self.assertTrue(any("id must be 1-64 characters" in e for e in report["errors"]))
            self.assertTrue(any("title must be at most 80 characters" in e for e in report["errors"]))
            self.assertTrue(any("birth_year must not be after the campaign year" in e for e in report["errors"]))

    def test_scenario_validator(self):
        base = ROOT / "assets" / "data" / "italy_1508.json"
        report = iwmod.validate_scenario(base)
        self.assertTrue(report["ok"], report)
        self.assertEqual(report["powers"], ["france", "venice", "papal_states", "spain"])
        self.assertEqual(len(report["provinces"]), 12)
        self.assertEqual(report["building_types"], ["market", "walls", "barracks"])
        self.assertEqual(report["characters"], 45)
        self.assertEqual(report["companies"], ["pikes", "swords", "crossbows", "cavalry"])
        with tempfile.TemporaryDirectory() as tmp:
            bad = Path(tmp) / "bad.json"
            data = json.loads(base.read_text())
            data["powers"][0]["capital_province"] = 99
            bad.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad)
            self.assertFalse(report["ok"])
            self.assertTrue(any("capital_province" in e for e in report["errors"]))
            bad2 = Path(tmp) / "bad_province.json"
            data = json.loads(base.read_text())
            data["provinces"][0]["buildings"]["market"] = 4
            data["provinces"][1]["owner"] = "nowhere"
            bad2.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad2)
            self.assertFalse(report["ok"])
            self.assertTrue(any("buildings.market" in e for e in report["errors"]))
            self.assertTrue(any("owner" in e for e in report["errors"]))
            bad3 = Path(tmp) / "bad_building.json"
            data = json.loads(base.read_text())
            data["building_types"][0]["costs"] = [1, 2]
            data["building_types"][1]["turns"] = [0, 1, 2]
            bad3.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad3)
            self.assertFalse(report["ok"])
            self.assertTrue(any("costs" in e for e in report["errors"]))
            self.assertTrue(any("turns" in e for e in report["errors"]))
            bad4 = Path(tmp) / "bad_character.json"
            data = json.loads(base.read_text())
            data["characters"][0]["faction"] = "nowhere"
            data["characters"][1]["father"] = 999
            bad4.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad4)
            self.assertFalse(report["ok"])
            self.assertTrue(any("faction" in e for e in report["errors"]))
            self.assertTrue(any("father" in e for e in report["errors"]))
            bad5 = Path(tmp) / "bad_company.json"
            data = json.loads(base.read_text())
            data["companies"][0]["matchup"] = [1, 2, 3, 4, 5]
            data["companies"][1]["default_share"] = 2
            bad5.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad5)
            self.assertFalse(report["ok"])
            self.assertTrue(any("matchup" in e for e in report["errors"]))
            self.assertTrue(any("default_share" in e for e in report["errors"]))
            bad6 = Path(tmp) / "bad_river.json"
            data = json.loads(base.read_text())
            data["provinces"][0]["river"] = None
            data["provinces"][1]["river"] = "x" * 33
            bad6.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad6)
            self.assertFalse(report["ok"])
            self.assertTrue(any("provinces[0].river" in e for e in report["errors"]))
            self.assertTrue(any("provinces[1].river" in e for e in report["errors"]))
            bad7 = Path(tmp) / "bad_character_content.json"
            data = json.loads(base.read_text())
            data["traits"].append({"name": "Lucky", "command": 99, "morale": 0})
            data["traits"].append({"name": "Lucky"})
            data["ancillaries"][0]["command"] = "high"
            data["trait_rules"].append({"command": 5, "traits": ["Missing"]})
            data["name_pools"]["male"] = []
            data["characters"][0]["traits"] = ["NoSuchTrait"]
            bad7.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad7)
            self.assertFalse(report["ok"])
            self.assertTrue(any("traits[5].command" in e for e in report["errors"]))
            self.assertTrue(any("duplicates 'Lucky'" in e for e in report["errors"]))
            self.assertTrue(any("ancillaries[0].command" in e for e in report["errors"]))
            self.assertTrue(any("unknown name 'Missing'" in e for e in report["errors"]))
            self.assertTrue(any("name_pools.male" in e for e in report["errors"]))
            self.assertTrue(any("characters[0].traits references unknown name 'NoSuchTrait'" in e for e in report["errors"]))
            # With the definition sections absent the C++ loader uses built-ins,
            # so rules/characters may still reference the built-in names.
            partial = Path(tmp) / "partial_character_content.json"
            data = json.loads(base.read_text())
            del data["traits"]
            del data["ancillaries"]
            partial.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(partial)
            self.assertTrue(report["ok"], report)
            # Duplicate references and save-delimiter names are rejected.
            bad8 = Path(tmp) / "bad_character_refs.json"
            data = json.loads(base.read_text())
            data["characters"][0]["traits"] = ["Bold", "Bold"]
            data["traits"].append({"name": "Bad,Name"})
            bad8.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad8)
            self.assertFalse(report["ok"])
            self.assertTrue(any("duplicates reference 'Bold'" in e for e in report["errors"]))
            self.assertTrue(any("must not contain commas" in e for e in report["errors"]))
            # A fourth building with its own four-level costs and extra starting
            # level is valid; unknown/over-level building keys are rejected.
            dynamic = Path(tmp) / "dynamic_building.json"
            data = json.loads(base.read_text())
            data["building_types"].append({
                "id": "cathedral", "name": "Cathedral", "description": "test",
                "costs": [60, 120, 160, 200], "turns": [2, 2, 3, 3],
                "income_per_level": 2, "defence_per_level": 1})
            data["provinces"][0]["buildings"]["cathedral"] = 1
            dynamic.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(dynamic)
            self.assertTrue(report["ok"], report)
            bad9 = Path(tmp) / "bad_dynamic_building.json"
            data["provinces"][0]["buildings"]["cathedral"] = 5
            data["provinces"][0]["buildings"]["no_such_building"] = 1
            data["building_types"][0]["id"] = "walls"
            bad9.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(bad9)
            self.assertFalse(report["ok"])
            self.assertTrue(any("buildings.cathedral must be 0-4" in e for e in report["errors"]))
            self.assertTrue(any("buildings.no_such_building is not a building id" in e for e in report["errors"]))
            self.assertTrue(any("duplicates 'walls'" in e for e in report["errors"]))
            comma = Path(tmp) / "bad_comma_id.json"
            data = json.loads(base.read_text())
            data["building_types"][0]["id"] = "foo,bar"
            comma.write_text(json.dumps(data), encoding="utf-8")
            report = iwmod.validate_scenario(comma)
            self.assertFalse(report["ok"])
            self.assertTrue(any("commas, pipes or control characters" in e for e in report["errors"]))


if __name__ == "__main__":
    unittest.main()
