"""Small fake-backend fixture shared by execution and scheduler tests."""
import json
from pathlib import Path
import threading
import time

import test_project
from lscmm.project import prepare_project
from lscmm.task_inputs import read_configuration


class ExecutionFixture:
    write_obs = test_project.ProjectTests.write_obs
    validate = test_project.ProjectTests.validate

    def setUp(self):
        test_project.ProjectTests.setUp(self)
        (self.project_dir / "sp3").mkdir()
        (self.project_dir / "sp3" / "orbit.sp3").write_text("test orbit")
        (self.project_dir / "igs.atx").write_text("test antenna")
        self.backend = self.project_dir / "backend.exe"
        self.backend.write_text("fake executable; injected runner only")
        self.data["backend"]["executable"] = str(self.backend)
        self.folder = prepare_project(self.validate())
        self.plan = json.loads((self.folder / "run_manifest.json").read_text())
        self.calls, self.active, self.maximum_active = [], 0, 0
        self.guard = threading.Lock()

    def runner(self, executable, configuration, work_dir, log_path, **kwargs):
        values, _ = read_configuration(configuration)
        with self.guard:
            self.calls.append(values["mode"])
            self.active += 1
            self.maximum_active = max(self.maximum_active, self.active)
        try:
            time.sleep(0.025)
            for path in kwargs["expected_outputs"]:
                path = Path(path)
                path.parent.mkdir(parents=True, exist_ok=True)
                text = {"sdr": "120 30 0.001 G12 8 60310\n",
                        "ddrRem": "120 30 0.0005 12 60312\n",
                        "ddrRemPos": "0 0.001 0.002 0.003 60312\n"}[values["mode"]]
                path.write_text(text)
            Path(log_path).write_text("fake backend: successful\n")
            return {"returncode": 0, "log": str(log_path), "argv": [str(executable), "-cf", str(configuration)]}
        finally:
            with self.guard:
                self.active -= 1
