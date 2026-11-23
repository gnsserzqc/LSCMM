from pathlib import Path
from threading import Event
import unittest
from unittest.mock import patch

from execution_fixture import ExecutionFixture
from lscmm.backend_runner import run_backend
from lscmm.products import checksum
from lscmm.project import ProjectError
from lscmm.task_plan import prepare_project
from lscmm.result_files import inspect_table, outputs_unchanged, record_outputs
from lscmm.task_execution import execute_task
from lscmm.task_inputs import describe_task, snapshot


class ExecutionTests(ExecutionFixture, unittest.TestCase):
    def test_compact_plan_does_not_repeat_long_run_label(self):
        self.data["project"]["compact_output"] = True
        folder = prepare_project(self.validate())
        self.assertTrue(folder.name.startswith("run_"))
        self.assertLess(len(folder.name), 12)

    def test_attempt_uses_short_sequential_workspace_name(self):
        task = self.plan["tasks"][0]
        self.assertEqual(task["work_name"], "task_001")
        result = execute_task(task, self.folder, runner=self.runner)
        attempt = Path(result["attempt"])
        self.assertEqual(attempt.parent, self.folder / "attempts")
        self.assertTrue(attempt.name.startswith("task_001_"))
        self.assertNotIn(task["id"], attempt.parts)

    def test_native_layout_preserves_parameter_literals(self):
        task = self.plan["tasks"][1]
        path = Path(task["configuration"])
        text = path.read_text().replace("d0s = 0.05", "d0s = 0.05000")
        path.write_text(text)
        values, root, outputs = describe_task(path)
        self.assertEqual(outputs[0].relative_to(root).parts[:4], ("GPS", "LSC_Markov", "0.05000", "0.02"))
        for method, expected in (("SMA", ("GPS", "SMA", "0.02")),
                                 ("Grid", ("GPS", "Grid"))):
            path.write_text(text.replace("method = LSC", "method = " + method))
            _, root, outputs = describe_task(path)
            self.assertEqual(outputs[0].relative_to(root).parts[:-1], expected)
        path.write_text(text.replace("method = LSC", "method = kriging"))
        with self.assertRaisesRegex(ValueError, "Kriging is disabled"):
            describe_task(path)

    def test_input_fingerprint_tracks_contents_and_directory_members(self):
        task = self.plan["tasks"][0]
        original = snapshot(task["configuration"], self.backend)["signature"]
        (self.project_dir / "sp3" / "extra.sp3").write_text("more input")
        self.assertNotEqual(original, snapshot(task["configuration"], self.backend)["signature"])
        self.backend.write_text("new backend")
        self.assertNotEqual(original, snapshot(task["configuration"], self.backend)["signature"])

    def test_resume_skips_only_unchanged_successful_outputs(self):
        task = self.plan["tasks"][0]
        first = execute_task(task, self.folder, runner=self.runner)
        second = execute_task(task, self.folder, first, runner=self.runner)
        self.assertTrue(second["resumed"])
        self.assertEqual(len(self.calls), 1)
        Path(first["outputs"][0]["path"]).write_text("120 30 0.9 G12 8 60310\n")
        third = execute_task(task, self.folder, first, runner=self.runner)
        self.assertFalse(third["resumed"])
        self.assertEqual(len(self.calls), 2)
        self.assertTrue((Path(third["attempt"]) / "previous").is_dir())

    def test_zero_exit_without_new_output_does_not_accept_stale_file(self):
        task = self.plan["tasks"][0]
        first = execute_task(task, self.folder, runner=self.runner)
        old = Path(first["outputs"][0]["path"])
        digest = checksum(old)
        def no_output(*args, **kwargs):
            return {"returncode": 0}
        with self.assertRaises(OSError):
            execute_task(task, self.folder, runner=no_output)
        self.assertEqual(checksum(old), digest)

    def test_changed_inputs_during_execution_are_not_published(self):
        def mutating_runner(*args, **kwargs):
            result = self.runner(*args, **kwargs)
            self.backend.write_text("changed while running")
            return result
        with self.assertRaisesRegex(ProjectError, "changed during"):
            execute_task(self.plan["tasks"][0], self.folder, runner=mutating_runner)
        _, _, outputs = describe_task(self.plan["tasks"][0]["configuration"])
        self.assertFalse(outputs[0].exists())

    def test_output_validation_and_state_labels(self):
        path = self.root / "states.out"
        for text in ("", "# only comment\n", "0 nan 0 0 60312\n", "0 0 0 0\n"):
            path.write_text(text)
            with self.assertRaises(ProjectError):
                inspect_table(path, "ddrRemPos")
        path.write_text("0 0.1 0.2 0.3 60312\n")
        records = record_outputs([path], "ddrRemPos", export=True)
        exported = path.with_suffix(".pos")
        self.assertIn("NOT absolute XYZ", exported.read_text())
        self.assertIn("state_dLat_N_m", exported.read_text())
        self.assertTrue(outputs_unchanged(records, "ddrRemPos"))
        exported.write_text("changed export")
        self.assertFalse(outputs_unchanged(records, "ddrRemPos"))

    def test_cancelled_task_does_not_launch_runner(self):
        event = Event()
        event.set()
        with self.assertRaisesRegex(ProjectError, "cancelled"):
            execute_task(self.plan["tasks"][0], self.folder, runner=self.runner, cancel_event=event)
        self.assertEqual(self.calls, [])

    def test_backend_cancellation_terminates_only_owned_process(self):
        event = Event()
        event.set()
        class OwnedProcess:
            returncode = None
            terminated = False
            def poll(self):
                return self.returncode
            def terminate(self):
                self.terminated = True
                self.returncode = -1
            def wait(self, timeout=None):
                return self.returncode
        process = OwnedProcess()
        with patch("lscmm.backend_runner.subprocess.Popen", return_value=process):
            with self.assertRaisesRegex(ProjectError, "cancelled"):
                run_backend(self.backend, self.plan["tasks"][0]["configuration"], self.root,
                            self.root / "cancel.log", cancel_event=event)
        self.assertTrue(process.terminated)

    def test_backend_success_still_requires_outputs_and_timeout_stops_child(self):
        class Process:
            returncode = 0
            terminated = False
            def poll(self):
                return self.returncode
            def terminate(self):
                self.terminated, self.returncode = True, -1
            def wait(self, timeout=None):
                return self.returncode
        process = Process()
        arguments = (self.backend, self.plan["tasks"][0]["configuration"], self.root, self.root / "backend.log")
        with patch("lscmm.backend_runner.subprocess.Popen", return_value=process):
            with self.assertRaisesRegex(ProjectError, "missing/empty"):
                run_backend(*arguments, expected_outputs=[self.root / "missing.out"])
        process.returncode = None
        with patch("lscmm.backend_runner.subprocess.Popen", return_value=process), \
             patch("lscmm.backend_runner.time.monotonic", side_effect=[0, 2]):
            with self.assertRaisesRegex(ProjectError, "timed out"):
                run_backend(*arguments, timeout=1)
        self.assertTrue(process.terminated)


if __name__ == "__main__":
    unittest.main()
