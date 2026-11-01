import contextlib
from copy import deepcopy
from datetime import date, timedelta
import io
import json
from pathlib import Path
import tempfile
import unittest

from lscmm.cli import main
from lscmm.project import ProjectError, prepare_project, validate_project


class ProjectTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.project_dir = self.root / "project"
        self.project_dir.mkdir()
        self.obs = self.project_dir / "obs"
        self.obs.mkdir()
        self.cwd = self.root / "launch"
        self.cwd.mkdir()
        self.path = self.project_dir / "project.json"
        self.data = {"schema_version": 1,
            "project": {"output_root": "./out", "systems": ["G"], "frequencies": [0]},
            "data": {"obs_dir": "./obs", "map_dates": ["2024-01-01"],
                     "evaluation_dates": ["2024-01-03"]},
            "baselines": [{"name": "MATE_MAT1", "rover": "MATE", "reference": "MAT1",
                           "pos": [4641949.8, 1393045.1, 4133287.3],
                           "posRef": [4641951.7, 1393053.4, 4133280.1]}],
            "backend": {"sp3_dir": "./sp3", "ant_file": "./igs.atx"},
            "parameters": [{"baseline": "MATE_MAT1", "system": "G", "frequency": 0,
                            "method": "LSC", "ranges_rad": 0.02, "c0": 0.00002, "d0": 0.05}]}
        for day in (1, 3):
            for station in ("mate", "mat1"):
                self.write_obs(station, day)

    def write_obs(self, station, day, *, last_day=None, session="0"):
        path = self.obs / f"{station}{day:03}{session}.24o"
        first = date(2024, 1, 1) + timedelta(days=day - 1)
        last = date(2024, 1, 1) + timedelta(days=(last_day or day) - 1)
        def header(value, label):
            return f"{value:<60}{label}\n"
        path.write_text(header("     2.11           OBSERVATION DATA", "RINEX VERSION / TYPE") +
            header(f"{first.year} {first.month} {first.day} 0 0 0.0 GPS", "TIME OF FIRST OBS") +
            header(f"{last.year} {last.month} {last.day} 23 59 30.0 GPS", "TIME OF LAST OBS") +
            header("", "END OF HEADER"), encoding="ascii")
        return path

    def validate(self, **kwargs):
        self.path.write_text(json.dumps(self.data), encoding="utf-8")
        return validate_project(self.path, cwd=self.cwd, **kwargs)

    def test_path_precedence_and_no_side_effects(self):
        result = self.validate()
        self.assertEqual(result["product_dir"], self.cwd / "product")
        self.assertEqual(result["obs_dir"], self.obs)
        self.assertFalse(result["product_dir"].exists())
        self.data["products"] = {"cache_dir": "custom"}
        self.assertEqual(self.validate()["product_dir"], self.cwd / "custom")
        self.assertEqual(self.validate(product_dir="chosen")["product_dir"], self.cwd / "chosen")
        self.assertEqual(self.validate(product_dir=str(self.root / "absolute"))["product_dir"], self.root / "absolute")

    def test_overlap_is_rejected(self):
        self.data["data"]["evaluation_dates"] = ["2024-01-01"]
        with self.assertRaisesRegex(ProjectError, "overlap"):
            self.validate()

    def test_invalid_cache_directory_cannot_become_working_directory(self):
        self.data["products"] = {"cache_dir": ""}
        with self.assertRaisesRegex(ProjectError, "nonempty strings"):
            self.validate()

    def test_overlap_requires_actual_boolean_and_is_labeled(self):
        self.data["data"]["allow_overlap"] = "false"
        with self.assertRaisesRegex(ProjectError, "boolean"):
            self.validate()
        self.data["data"].update(allow_overlap=True, evaluation_dates=["2024-01-01"])
        self.assertTrue(any("IN-SAMPLE" in w for w in self.validate()["warnings"]))

    def test_cross_day_file_is_not_silently_accepted(self):
        self.write_obs("mate", 1, last_day=3)
        with self.assertRaisesRegex(ProjectError, "cross-day"):
            self.validate()

    def test_unknown_file_interval_is_rejected(self):
        (self.obs / "mate0010.24o").write_text("".ljust(60) + "END OF HEADER\n")
        with self.assertRaisesRegex(ProjectError, "FIRST/LAST"):
            self.validate()

    def test_single_station_date_is_skipped(self):
        self.data["data"]["map_dates"].append("2024-01-02")
        self.write_obs("mate", 2).write_text("unused single-station file")
        result = self.validate()
        self.assertEqual(len(result["pairs"]["MATE_MAT1"]["training"]), 1)
        self.assertTrue(any("missing reference" in item for item in result["skipped"]))

    def test_empty_group_fails(self):
        (self.obs / "mat10010.24o").unlink()
        with self.assertRaisesRegex(ProjectError, "no paired training"):
            self.validate()

    def test_both_coordinates_required(self):
        self.data["baselines"][0]["posRef"] = None
        with self.assertRaisesRegex(ProjectError, "posRef"):
            self.validate()

    def test_only_gce_are_accepted(self):
        self.data["project"]["systems"] = ["R"]
        with self.assertRaisesRegex(ProjectError, "G, C, E"):
            self.validate()

    def test_parameter_keys_must_be_unique(self):
        self.data["parameters"].append(deepcopy(self.data["parameters"][0]))
        with self.assertRaisesRegex(ProjectError, "Duplicate parameter"):
            self.validate()

    def test_unknown_method_and_bad_fit_values_are_rejected(self):
        self.data["parameters"][0]["method"] = "UF"
        with self.assertRaisesRegex(ProjectError, "Invalid parameter"):
            self.validate()
        self.data["parameters"][0]["method"] = "LSC"
        self.data["parameters"][0]["d0"] = -1
        with self.assertRaisesRegex(ProjectError, "d0"):
            self.validate()

    def test_training_is_shared_and_final_parameters_match(self):
        row = deepcopy(self.data["parameters"][0])
        row["method"] = "WMA"
        self.data["parameters"].append(row)
        run = prepare_project(self.validate())
        manifest = json.loads((run / "run_manifest.json").read_text(encoding="utf-8"))
        self.assertEqual(manifest["state"], "prepared_only")
        self.assertEqual(len(manifest["tasks"]), 5)  # One SDR, not one per method.
        self.assertEqual(manifest["coordinate_sources"]["MATE_MAT1"]["reference"], "explicit")
        configs = [Path(t["configuration"]).read_text() for t in manifest["tasks"]]
        self.assertIn("mate0010.24o", configs[0])
        self.assertNotIn("mate0030.24o", configs[0])
        for text in configs[1:]:
            self.assertIn("mate0030.24o", text)
            self.assertNotIn("mate0010.24o", text)
            self.assertNotIn("minCorrelation", text)
            self.assertNotIn("maxLocalPoints", text)
        def normalize(text):
            return "\n".join(x for x in text.splitlines() if not x.startswith(("mode =", "outDir =")))
        self.assertEqual(normalize(configs[1]), normalize(configs[2]))
        self.assertEqual(normalize(configs[3]), normalize(configs[4]))
        self.assertTrue((self.cwd / "product").is_dir())

    def test_multiple_prepare_calls_do_not_overwrite(self):
        result = self.validate()
        self.assertNotEqual(prepare_project(result), prepare_project(result))

    def test_conf_injection_is_rejected(self):
        self.data["backend"]["ant_file"] = "igs.atx\nmode = spp"
        with self.assertRaisesRegex(ProjectError, "Unsupported conf"):
            self.validate()

    def test_init_does_not_overwrite(self):
        target = self.root / "new-project.yaml"
        args = ["init", str(target), "--rover", "MATE", "--reference", "MAT1"]
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(main(args), 0)
            first = target.read_bytes()
            self.assertEqual(main(args), 2)
        self.assertEqual(target.read_bytes(), first)

    def test_sma_does_not_write_covariance_parameters(self):
        self.data["parameters"][0] = {"baseline": "MATE_MAT1", "system": "G",
            "frequency": 0, "method": "SMA", "ranges_rad": 0.025}
        run = prepare_project(self.validate())
        text = (run / "conf" / "MATE_MAT1_G_F0_SMA_ddrRem.conf").read_text()
        self.assertIn("ranges = 0.025", text)
        for key in ("d0s =", "CVFunc =", "C0_GPS ="):
            self.assertNotIn(key, text)

    def test_systems_without_parameter_rows_are_not_scheduled(self):
        self.data["project"]["systems"] = ["G", "C", "E"]
        run = prepare_project(self.validate())
        manifest = json.loads((run / "run_manifest.json").read_text())
        self.assertEqual(len(manifest["tasks"]), 3)
        self.assertTrue(all("_G_F0" in t["id"] for t in manifest["tasks"]))

    def test_multiple_baselines_keep_their_coordinates_and_rows(self):
        second = deepcopy(self.data["baselines"][0])
        second.update(name="KERG_KRGG", rover="KERG", reference="KRGG", pos=[1e6, 2e6, 3e6])
        self.data["baselines"].append(second)
        row = deepcopy(self.data["parameters"][0])
        row.update(baseline="KERG_KRGG", c0=0.00003)
        self.data["parameters"].append(row)
        for day in (1, 3):
            for station in ("kerg", "krgg"):
                self.write_obs(station, day)
        run = prepare_project(self.validate())
        text = (run / "conf" / "KERG_KRGG_G_F0_LSC_ddrRemPos.conf").read_text()
        self.assertIn("C0_GPS = 3e-05", text)
        self.assertIn("pos = 1000000.0 2000000.0 3000000.0", text)
        self.assertNotIn("mate0030.24o", text)


if __name__ == "__main__":
    unittest.main()
