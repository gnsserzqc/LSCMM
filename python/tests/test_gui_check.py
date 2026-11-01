import contextlib
import io
import json
import os
from pathlib import Path
import unittest
from unittest.mock import patch

from execution_fixture import ExecutionFixture
from lscmm.gui_check import check_project, inspect_project


class GuiCheckTests(ExecutionFixture, unittest.TestCase):
    @staticmethod
    def capabilities(executable):
        return {"schema_version": 1, "ecvf_file_prefix": True,
                "systems": {system: [{"index": 0}] for system in "GCE"}}

    def check(self, *arguments):
        output = io.StringIO()
        with patch.dict(os.environ, {"LSCMM_GUI_EVENTS": "1"}), \
             patch("lscmm.gui_check.read_capabilities", self.capabilities), \
             patch("lscmm.coordinates.run_spp", side_effect=AssertionError("must not solve")), \
             contextlib.redirect_stdout(output):
            code = check_project([str(self.path), *arguments])
        event = json.loads(output.getvalue().split("LSCMM_EVENT ")[-1])
        return code, event

    def test_check_uses_existing_validation_without_executing_backend(self):
        code, event = self.check("--resolve-inputs")
        self.assertEqual(code, 0)
        self.assertTrue(event["ok"])
        self.assertTrue(any("training 1 days" in item["message"] for item in event["items"]))

    def test_missing_coordinates_are_pending_not_false_success(self):
        self.data["baselines"][0].update(pos=None, posRef=None)
        self.path.write_text(json.dumps(self.data))
        code, event = self.check("--resolve-inputs")
        self.assertEqual(code, 0)
        self.assertEqual(sum("SINEX first" in item["message"] for item in event["items"]), 2)
        self.assertNotEqual(self.check()[0], 0)

    def test_unsupported_signal_blocks_execution(self):
        self.data["project"]["frequencies"] = [4]
        self.data["parameters"][0]["frequency"] = 4
        self.path.write_text(json.dumps(self.data))
        code, event = self.check("--resolve-inputs")
        self.assertEqual(code, 2)
        self.assertIn("Unsupported signal", event["items"][-1]["message"])

    def test_overlap_and_missing_products_are_reported(self):
        self.data["data"]["evaluation_dates"] = self.data["data"]["map_dates"]
        self.path.write_text(json.dumps(self.data))
        self.assertIn("overlap", self.check("--resolve-inputs")[1]["items"][-1]["message"])
        self.data["data"]["evaluation_dates"] = ["2024-01-03"]
        self.data["backend"]["sp3_dir"] = "./missing-orbits"
        self.path.write_text(json.dumps(self.data))
        self.assertIn("missing or empty", self.check("--resolve-inputs")[1]["items"][-1]["message"])

    def test_yaml_inspection_preserves_document(self):
        path = self.root / "project.yaml"
        path.write_text("schema_version: 1\nproject: {}\ncustom: preserve\n")
        output = io.StringIO()
        with patch.dict(os.environ, {"LSCMM_GUI_EVENTS": "1"}), contextlib.redirect_stdout(output):
            self.assertEqual(inspect_project(path), 0)
        document = json.loads(output.getvalue().split("LSCMM_EVENT ")[-1])["document"]
        self.assertEqual(document["custom"], "preserve")


if __name__ == "__main__":
    unittest.main()
