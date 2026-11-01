import contextlib
from datetime import datetime
import io
import json
from pathlib import Path
import unittest
from unittest.mock import patch

import test_project
from test_coordinates import sinex_text
from test_products import sp3_text, antenna_text
from lscmm.cli import main
from lscmm.project import prepare_project, resolve_inputs, validate_project


class InputIntegrationTests(unittest.TestCase):
    write_obs = test_project.ProjectTests.write_obs

    def setUp(self):
        test_project.ProjectTests.setUp(self)
        folder = self.project_dir / "orbit"
        folder.mkdir()
        (folder / "test.sp3").write_text(sp3_text(start=datetime(2024, 1, 1), hours=73))
        antenna = self.project_dir / "test.atx"
        antenna.write_text(antenna_text())
        snx = self.project_dir / "test.snx"
        snx.write_text(sinex_text())
        self.data["backend"].update(sp3_dir="./orbit", ant_file="./test.atx")
        self.data["coordinates"] = {"source": "auto", "sinex_files": ["./test.snx"]}
        self.data["products"] = {"offline": True}
        self.data["baselines"][0].update(pos=None, posRef=None)
        self.path.write_text(json.dumps(self.data))

    def test_prepare_resolved_local_inputs_end_to_end_no_network(self):
        with patch("urllib.request.urlopen", side_effect=AssertionError("offline network")), contextlib.redirect_stdout(io.StringIO()):
            code = main(["prepare", str(self.path), "--resolve-inputs", "--product-dir", str(self.cwd / "product")])
        self.assertEqual(code, 0)
        runs = list((self.project_dir / "out" / "runs").iterdir())
        self.assertEqual(len(runs), 1)
        run = runs[0]
        self.assertTrue((run / "products_manifest.json").is_file())
        self.assertTrue((run / "coordinates.json").is_file())
        manifest = json.loads((run / "run_manifest.json").read_text())
        self.assertEqual(manifest["state"], "prepared_only")
        text = (run / "conf" / "MATE_MAT1_G_F0_LSC_ddrRemPos.conf").read_text()
        self.assertIn("rover=sinex, reference=sinex", text)
        self.assertIn("/sets/", text.replace("\\", "/"))

    def test_products_command_can_finish_without_station_coordinates(self):
        with contextlib.redirect_stdout(io.StringIO()):
            code = main(["products", str(self.path), "--product-dir", str(self.cwd / "product")])
        self.assertEqual(code, 0)
        self.assertFalse((self.project_dir / "out" / "runs").exists())
        states = list((self.project_dir / "out" / "input_preparation").glob("*/input_state.json"))
        self.assertEqual(json.loads(states[0].read_text())["state"], "products_ready")

    def test_failed_product_validation_leaves_failure_manifest(self):
        (self.project_dir / "orbit" / "test.sp3").write_text("<html>wrong input</html>")
        validated = validate_project(self.path, cwd=self.cwd, allow_unresolved_inputs=True)
        with self.assertRaises(ValueError):
            resolve_inputs(validated)
        states = list((self.project_dir / "out" / "input_preparation").glob("*/input_state.json"))
        self.assertEqual(json.loads(states[0].read_text())["state"], "failed")
        self.assertFalse((self.project_dir / "out" / "runs").exists())

    def test_multiple_training_days_use_their_own_coordinates(self):
        self.data["data"]["map_dates"].append("2024-01-02")
        for station in ("mate", "mat1"):
            self.write_obs(station, 2)
        self.path.write_text(json.dumps(self.data))
        validated = validate_project(self.path, cwd=self.cwd, allow_unresolved_inputs=True)
        resolve_inputs(validated)
        run = prepare_project(validated)
        confs = sorted((run / "conf").glob("*_sdr.conf"))
        self.assertEqual(len(confs), 2)
        self.assertIn("4641949.5", confs[0].read_text())
        self.assertIn("4641950.5", confs[1].read_text())
        manifest = json.loads((run / "run_manifest.json").read_text())
        evaluation = [t for t in manifest["tasks"] if "ddrRemPos" in t["id"]][0]
        self.assertEqual(len(evaluation["depends_on"]), 2)
