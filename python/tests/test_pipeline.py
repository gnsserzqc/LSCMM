import contextlib
import io
import json
from pathlib import Path
import unittest
from unittest.mock import patch

import test_modeling
from lscmm.cli import main
from lscmm.pipeline import run_pipeline, resume_pipeline
from lscmm.project import ProjectError
from lscmm.scheduler import execute_run
from lscmm.task_inputs import read_configuration


class PipelineTests(unittest.TestCase):
    write_obs = test_modeling.ModelingTests.write_obs
    validate = test_modeling.ModelingTests.validate

    def setUp(self):
        test_modeling.ModelingTests.setUp(self)
        (self.project_dir / "sp3" / "orbit.sp3").write_text("synthetic product for injected backend")

    def runner(self, executable, configuration, work_dir, log_path, **kwargs):
        values, _ = read_configuration(configuration)
        if values["mode"] in {"sdr", "ecvf"}:
            return test_modeling.ModelingTests.runner(self, executable, configuration, work_dir, log_path, **kwargs)
        for path in kwargs["expected_outputs"]:
            path = Path(path)
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text("0 0.01 0.02 0.03 60312\n" if values["mode"] == "ddrRemPos" else "10 30 0.001 12 60312\n")
        Path(log_path).write_text("mock correction\n")
        return {"returncode": 0, "log": str(log_path), "argv": [str(executable), "-cf", str(configuration)]}

    def run_pipeline(self):
        validated = self.validate()
        with patch("lscmm.pipeline.tracked_backend", self.runner), \
             patch("lscmm.modeling.read_capabilities", test_modeling.ModelingTests.capabilities), \
             patch("lscmm.pipeline.execute_run", side_effect=lambda folder, **kw: execute_run(folder, runner=self.runner, **kw)):
            return run_pipeline(validated, jobs=2)

    def test_model_fit_correction_and_resume_share_pinned_artifacts(self):
        folder, state = self.run_pipeline()
        self.assertEqual(state["state"], "succeeded")
        self.assertEqual(len(state["tasks"]), 2)
        plan = json.loads((folder / "run_manifest.json").read_text())
        self.assertTrue(plan["model_inputs"]["files"])
        with patch("lscmm.pipeline.execute_run", side_effect=lambda folder, **kw: execute_run(folder, runner=self.runner, **kw)):
            _, resumed = resume_pipeline(self.path, folder)
        self.assertTrue(all(task["resumed"] for task in resumed["tasks"].values()))
        sample = next(record for record in plan["model_inputs"]["files"] if "samples" in Path(record["path"]).parts)
        Path(sample["path"]).write_text("altered model")
        with self.assertRaisesRegex(ProjectError, "Training artifact/input changed"):
            execute_run(folder, resume=True, runner=self.runner)

    def test_cli_returns_nonzero_when_correction_run_failed(self):
        self.validate()
        with patch("lscmm.pipeline.run_pipeline", return_value=(self.root, {"state": "failed"})), \
             contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(main(["pipeline", str(self.path)]), 1)

    def test_cli_run_does_not_download_or_refit(self):
        folder, _ = self.run_pipeline()
        with patch("lscmm.project.resolve_inputs", side_effect=AssertionError("must not download")), \
             patch("lscmm.modeling.build_models", side_effect=AssertionError("must not refit")), \
             patch("lscmm.scheduler.execute_run", side_effect=lambda directory, **kw: execute_run(directory, runner=self.runner, **kw)), \
             contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(main(["run", str(folder), "--resume"]), 0)


if __name__ == "__main__":
    unittest.main()
