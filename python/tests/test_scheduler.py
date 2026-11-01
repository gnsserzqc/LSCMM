from copy import deepcopy
import json
from pathlib import Path
import unittest
from unittest.mock import patch

from execution_fixture import ExecutionFixture
from lscmm.model_provenance import verify_model_inputs
from lscmm.pipeline import resume_pipeline
from lscmm.products import checksum
from lscmm.project import ProjectError
from lscmm.run_lock import run_lock
from lscmm.scheduler import execute_run
from lscmm.task_inputs import read_configuration


class SchedulerTests(ExecutionFixture, unittest.TestCase):
    def test_dependencies_parallel_bound_resume_and_reports(self):
        state = execute_run(self.folder, jobs=2, runner=self.runner)
        self.assertEqual(state["state"], "succeeded")
        self.assertEqual(self.calls[0], "sdr")
        self.assertEqual(self.maximum_active, 2)
        self.assertEqual(len(self.calls), 3)
        self.assertTrue((self.folder / "report.html").is_file())
        self.assertTrue((self.folder / "results.json").is_file())
        resumed = execute_run(self.folder, jobs=1, resume=True, runner=self.runner)
        self.assertTrue(all(t["resumed"] for t in resumed["tasks"].values()))
        self.assertEqual(len(self.calls), 3)
        with self.assertRaisesRegex(ProjectError, "use --resume"):
            execute_run(self.folder, runner=self.runner)

    def test_changed_one_correction_configuration_reruns_only_that_task(self):
        execute_run(self.folder, runner=self.runner)
        task = self.plan["tasks"][1]
        path = Path(task["configuration"])
        path.write_text(path.read_text().replace("ranges = 0.02", "ranges = 0.03"))
        state = execute_run(self.folder, resume=True, runner=self.runner)
        self.assertEqual(state["state"], "succeeded")
        self.assertFalse(state["tasks"][task["id"]]["resumed"])
        self.assertEqual(len(self.calls), 4)

    def test_corrupted_export_reruns_corresponding_correction(self):
        state = execute_run(self.folder, runner=self.runner)
        task = self.plan["tasks"][-1]
        exported = state["tasks"][task["id"]]["outputs"][0]["export"]["path"]
        Path(exported).write_text("corrupted")
        resumed = execute_run(self.folder, resume=True, runner=self.runner)
        self.assertEqual(resumed["state"], "succeeded")
        self.assertEqual(len(self.calls), 4)

    def test_failed_prerequisite_blocks_dependents_not_independent_task(self):
        other = deepcopy(self.plan["tasks"][0])
        other["id"] = "independent_sdr"
        path = self.folder / "conf" / "independent.conf"
        path.write_text(Path(other["configuration"]).read_text().replace("[MATE_MAT1]", "[OTHER]"))
        other["configuration"] = str(path)
        self.plan["tasks"].append(other)
        (self.folder / "run_manifest.json").write_text(json.dumps(self.plan))
        def fail_original(executable, configuration, *args, **kwargs):
            _, baseline = read_configuration(configuration)
            if baseline == "MATE_MAT1":
                raise ProjectError("synthetic failure")
            return self.runner(executable, configuration, *args, **kwargs)
        state = execute_run(self.folder, jobs=2, runner=fail_original)
        self.assertEqual(state["state"], "failed")
        self.assertEqual(state["tasks"][self.plan["tasks"][1]["id"]]["state"], "blocked")
        self.assertEqual(state["tasks"]["independent_sdr"]["state"], "succeeded")
        # A failed run remains resumable; all requested corrections must succeed.
        repaired = execute_run(self.folder, resume=True, runner=self.runner)
        self.assertEqual(repaired["state"], "succeeded")
        self.assertTrue(repaired["tasks"]["independent_sdr"]["resumed"])

    def test_reject_cycles_duplicate_outputs_escape_and_invalid_jobs(self):
        for jobs in (0, 65, True):
            with self.assertRaises(ProjectError):
                execute_run(self.folder, jobs=jobs, runner=self.runner)
        self.plan["tasks"][0]["depends_on"] = [self.plan["tasks"][1]["id"]]
        (self.folder / "run_manifest.json").write_text(json.dumps(self.plan))
        with self.assertRaisesRegex(ProjectError, "cycle"):
            execute_run(self.folder, runner=self.runner)
        self.plan["tasks"][0]["depends_on"] = []
        duplicate = deepcopy(self.plan["tasks"][0])
        duplicate["id"] = "duplicate"
        self.plan["tasks"].append(duplicate)
        (self.folder / "run_manifest.json").write_text(json.dumps(self.plan))
        with self.assertRaisesRegex(ProjectError, "same output"):
            execute_run(self.folder, runner=self.runner)
        self.plan["tasks"].pop()
        task = self.plan["tasks"][0]
        path = Path(task["configuration"])
        text = path.read_text()
        text = "\n".join("outDir = " + str(self.root) if line.startswith("outDir =") else line for line in text.splitlines())
        path.write_text(text)
        (self.folder / "run_manifest.json").write_text(json.dumps(self.plan))
        with self.assertRaisesRegex(ProjectError, "within"):
            execute_run(self.folder, runner=self.runner)

    def test_run_lock_is_exclusive_and_released(self):
        path = self.folder / "execution.lock"
        with run_lock(path):
            with self.assertRaisesRegex(ProjectError, "Another process"):
                execute_run(self.folder, runner=self.runner)
        with run_lock(path):
            pass

    def test_interruption_saves_cancelled_state(self):
        with patch("lscmm.scheduler.wait", side_effect=KeyboardInterrupt):
            state = execute_run(self.folder, runner=self.runner)
        self.assertEqual(state["state"], "cancelled")
        self.assertTrue((self.folder / "run_state.json").is_file())
        self.assertFalse(any(t["state"] in {"pending", "running"} for t in state["tasks"].values()))

    def test_project_or_model_change_prevents_pipeline_resume(self):
        self.path.write_text(self.path.read_text() + "\n")
        with self.assertRaisesRegex(ProjectError, "Project changed"):
            resume_pipeline(self.path, self.folder)
        artifact = self.root / "fit.json"
        artifact.write_text("original")
        records = [{"path": str(artifact), "sha256": checksum(artifact)}]
        verify_model_inputs(records)
        artifact.write_text("modified")
        with self.assertRaisesRegex(ProjectError, "start a new pipeline"):
            verify_model_inputs(records)


if __name__ == "__main__":
    unittest.main()
