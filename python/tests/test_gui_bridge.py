import contextlib
import io
import json
import os
from pathlib import Path
import tempfile
from threading import Event, Thread
import unittest
from unittest.mock import patch

from lscmm import gui_bridge
from lscmm.gui_events import emit_event


class GuiBridgeTests(unittest.TestCase):
    def events(self, output):
        return [json.loads(line[len("LSCMM_EVENT "):]) for line in output.splitlines()
                if line.startswith("LSCMM_EVENT ")]

    def test_events_are_opt_in_utf8_json_lines(self):
        output = io.StringIO()
        with patch.dict(os.environ, {"LSCMM_GUI_EVENTS": "0"}), contextlib.redirect_stdout(output):
            emit_event("ignored")
        self.assertEqual(output.getvalue(), "")
        with patch.dict(os.environ, {"LSCMM_GUI_EVENTS": "1"}), contextlib.redirect_stdout(output):
            emit_event("run_prepared", run_directory="D:/中文路径/results")
        self.assertEqual(self.events(output.getvalue())[0]["run_directory"], "D:/中文路径/results")

    def test_gui_invokes_existing_cli_and_preserves_failure_exit_code(self):
        with tempfile.TemporaryDirectory() as folder:
            output = io.StringIO()
            with patch.dict(os.environ), patch("lscmm.gui_bridge.cli_main", return_value=1) as cli, \
                 contextlib.redirect_stdout(output):
                code = gui_bridge.main(["--cancel-file", str(Path(folder) / "cancel"), "--", "run", folder, "--resume"])
            self.assertEqual(code, 1)
            cli.assert_called_once_with(["run", folder, "--resume"])
            final = self.events(output.getvalue())[-1]
            self.assertEqual((final["event"], final["state"], final["exit_code"]), ("session_finished", "failed", 1))

    def test_preexisting_cancel_request_never_launches_cli(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "cancel"
            path.write_text("cancel")
            output = io.StringIO()
            with patch.dict(os.environ), patch("lscmm.gui_bridge.cli_main") as cli, contextlib.redirect_stdout(output):
                code = gui_bridge.main(["--cancel-file", str(path), "--", "pipeline", "project.json"])
            self.assertEqual(code, 130)
            cli.assert_not_called()
            self.assertEqual(self.events(output.getvalue())[-1]["state"], "cancelled")

    def test_cancellation_interrupts_main_not_unrelated_processes(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "cancel"
            path.write_text("cancel")
            with patch("lscmm.gui_bridge._thread.interrupt_main") as interrupt:
                gui_bridge.watch_cancellation(path, Event())
            interrupt.assert_called_once_with()

    def test_parallel_backend_events_keep_complete_json_lines(self):
        output = io.StringIO()
        def send():
            for index in range(25):
                emit_event("backend_started", index=index)
        with patch.dict(os.environ, {"LSCMM_GUI_EVENTS": "1"}), contextlib.redirect_stdout(output):
            threads = [Thread(target=send) for _ in range(4)]
            for thread in threads:
                thread.start()
            for thread in threads:
                thread.join()
        self.assertEqual(len(self.events(output.getvalue())), 100)


if __name__ == "__main__":
    unittest.main()
