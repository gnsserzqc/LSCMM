from copy import deepcopy
import json
import os
from pathlib import Path
import unittest
from unittest.mock import patch

import numpy as np

import test_project
from test_fitting import empirical_files
from lscmm.backend_runner import run_backend, read_capabilities
from lscmm.modeling import build_models, filter_training_samples
from lscmm.project import ProjectError, prepare_project


class ModelingTests(unittest.TestCase):
    write_obs = test_project.ProjectTests.write_obs
    validate = test_project.ProjectTests.validate

    def setUp(self):
        test_project.ProjectTests.setUp(self)
        (self.project_dir / "sp3").mkdir()
        (self.project_dir / "igs.atx").write_text("unused by mocked SDR or C++ ECVF")
        self.backend = self.root / "backend.exe"
        self.backend.write_text("mocked")
        self.data["backend"]["executable"] = str(self.backend)
        self.data["parameters"][0]["auto_fit"] = True
        self.data["fit"] = {"plot": False}
        self.calls = []
        self.bad_covariance = False

    @staticmethod
    def capabilities(executable):
        return {"schema_version": 1, "ecvf_format_version": 1, "ecvf_file_prefix": True,
                "systems": {s: [{"index": 0, "code": "C1", "carrier": "L1", "wavelength_m": 0.19}]
                            for s in ("G", "C", "E")}}

    def runner(self, executable, configuration, work_dir, log_path, **kwargs):
        values = dict(line.split(" = ", 1) for line in Path(configuration).read_text().splitlines() if " = " in line)
        self.calls.append(values)
        paths = [Path(p) for p in kwargs["expected_outputs"]]
        Path(log_path).parent.mkdir(parents=True, exist_ok=True)
        Path(log_path).write_text("mock backend\n")
        if values["mode"] == "sdr":
            for path in paths:
                path.parent.mkdir(parents=True, exist_ok=True)
                rows = []
                for i in range(400):
                    prn = 1 if values["sys"] == "C" and i % 10 == 0 else 12
                    rows.append(f"{i * 0.25} 30 {0.01 + 0.003 * np.sin(i * 0.08):.17g} {values['sys']}{prn:02} 12 60310\n")
                path.write_text("".join(rows))
        else:
            self.assertEqual(values["mode"], "ecvf")
            samples = [float(line.split()[2]) for path in Path(values["sdrDir"]).glob("*.out") for line in path.read_text().splitlines()]
            ecvf, variogram, stats = empirical_files(Path(values["outDir"]), sample_count=len(samples), c0=float(np.var(samples, ddof=1)))
            ecvf.rename(paths[0])
            stats.rename(paths[1])
            variogram.rename(paths[2])
            if self.bad_covariance and values["sys"] == "G":
                statistics = json.loads(paths[1].read_text())
                statistics["variance"] = 0
                paths[1].write_text(json.dumps(statistics))
        return {"argv": [str(executable), "-cf", str(configuration)], "returncode": 0, "log": str(log_path)}

    def build(self, validated=None, runner=None):
        return build_models(validated or self.validate(), runner=runner or self.runner,
                            capability_reader=self.capabilities)

    def test_pending_automatic_parameters_are_not_written_as_zeros(self):
        self.data["parameters"][0].pop("c0")
        self.data["parameters"][0].pop("d0")
        validated = self.validate()
        with self.assertRaisesRegex(ProjectError, "not fitted"):
            prepare_project(validated)
        self.assertFalse((self.project_dir / "out" / "runs").exists())

    def test_lsc_wma_share_cpp_ecvf_and_fit_and_use_training_only(self):
        row = deepcopy(self.data["parameters"][0])
        row["method"] = "WMA"
        self.data["parameters"].append(row)
        validated = self.validate()
        source_bytes = self.path.read_bytes()
        import lscmm.modeling
        with patch("lscmm.modeling.fit_empirical", wraps=lscmm.modeling.fit_empirical) as fitter:
            manifest = self.build(validated)
            self.assertEqual(fitter.call_count, 1)
        self.assertEqual([c["mode"] for c in self.calls], ["sdr", "ecvf"])
        self.assertTrue(all("mate0030.24o" not in c["roverFile"] for c in self.calls))
        summary = json.loads(manifest.read_text())
        self.assertEqual(summary["state"], "models_ready")
        run = Path(summary["correction_run"])
        effective = json.loads((run / "effective_config.json").read_text())
        self.assertTrue(all(r["parameter_source"] == "fitted" for r in effective["parameters"]))
        self.assertTrue(all(abs(r["d0"] - 0.05) < 1e-7 for r in effective["parameters"]))
        plan = json.loads((run / "run_manifest.json").read_text())
        self.assertEqual(len(plan["tasks"]), 4)
        self.assertTrue(all(not t["depends_on"] for t in plan["tasks"]))
        texts = [Path(t["configuration"]).read_text() for t in plan["tasks"]]
        self.assertTrue(all("/samples" in t.replace("\\", "/") for t in texts))
        self.assertEqual(self.path.read_bytes(), source_bytes)

    def test_kriging_parameters_are_fitted_from_cpp_variogram(self):
        self.data["parameters"][0]["method"] = "kriging"
        summary = json.loads(self.build().read_text())
        effective = json.loads((Path(summary["correction_run"]) / "effective_config.json").read_text())
        row = effective["parameters"][0]
        self.assertGreater(row["SemiVarC"], 0)
        self.assertAlmostEqual(row["SemiVara"], 0.07, places=5)
        self.assertEqual(row["parameter_source"], "fitted")

    def test_bad_fit_stops_without_correction_plan(self):
        self.bad_covariance = True
        with self.assertRaisesRegex(ProjectError, "fitting failed"):
            self.build()
        self.assertFalse((self.project_dir / "out" / "runs").exists())
        summary = json.loads(next((self.project_dir / "out" / "model_runs").glob("*/model_run.json")).read_text())
        self.assertEqual(summary["state"], "failed")

    def test_manual_fallback_requires_explicit_permission_and_values(self):
        self.bad_covariance = True
        self.data["fit"]["allow_manual_fallback"] = True
        summary = json.loads(self.build().read_text())
        effective = json.loads((Path(summary["correction_run"]) / "effective_config.json").read_text())
        self.assertEqual(effective["parameters"][0]["parameter_source"], "manual_fallback")
        self.assertEqual(effective["parameters"][0]["d0"], 0.05)

    def test_independent_system_still_builds_after_one_fit_fails(self):
        self.bad_covariance = True
        self.data["project"]["systems"].append("E")
        row = deepcopy(self.data["parameters"][0])
        row["system"] = "E"
        self.data["parameters"].append(row)
        with self.assertRaises(ProjectError):
            self.build()
        summary = json.loads(next((self.project_dir / "out" / "model_runs").glob("*/model_run.json")).read_text())
        self.assertEqual([g["state"] for g in summary["groups"]], ["failed", "ready"])

    def test_grid_and_sma_do_not_run_ecvf_or_fit(self):
        row = self.data["parameters"][0]
        row.update(method="SMA", auto_fit=False)
        self.build()
        self.assertEqual([c["mode"] for c in self.calls], ["sdr"])

    def test_correction_preparation_error_is_not_left_running(self):
        with patch("lscmm.modeling.prepare_project", side_effect=OSError("simulated output failure")):
            with self.assertRaisesRegex(ProjectError, "Correction preparation failed"):
                self.build()
        summary = json.loads(next((self.project_dir / "out" / "model_runs").glob("*/model_run.json")).read_text())
        self.assertEqual(summary["state"], "failed")
        self.assertEqual(summary["groups"][0]["state"], "ready")

    def test_bds_geo_filter_keeps_raw_data_and_removes_geo(self):
        path = self.root / "raw.out"
        text = "10 20 0.1 C01\n11 21 0.2 C12\n12 22 0.3 C59\n"
        path.write_text(text)
        result = filter_training_samples([path], self.root / "samples", "C")
        self.assertEqual(result["sample_count"], 1)
        self.assertEqual(result["files"][0]["excluded_geo_count"], 2)
        self.assertEqual(path.read_text(), text)
        path.write_text("10 20 0.1\n")
        with self.assertRaisesRegex(ProjectError, "satellite column"):
            filter_training_samples([path], self.root / "unknown", "C")

    def test_wrong_signal_index_does_not_execute_backend(self):
        self.data["project"]["frequencies"] = [99]
        self.data["parameters"][0]["frequency"] = 99
        with self.assertRaisesRegex(ProjectError, "Unsupported backend"):
            self.build()
        self.assertFalse(self.calls)

    def test_real_cpp_ecvf_with_synthetic_training_sdr(self):
        directory = Path(__file__).resolve().parents[3] / "build-verify" / "bin"
        candidates = [Path(os.environ["LSCMM_TEST_BACKEND"])] if os.environ.get("LSCMM_TEST_BACKEND") else [directory / "LSCMM.exe", directory / "LSCMM"]
        backend = next((p for p in candidates if p.exists()), None)
        if backend is None:
            self.skipTest("Build the C++ backend for protocol integration")
        self.data["backend"]["executable"] = str(backend)
        validated = self.validate()
        def mixed_runner(executable, configuration, work, log, **kwargs):
            if "mode = ecvf" in Path(configuration).read_text():
                return run_backend(executable, configuration, work, log, **kwargs)
            return self.runner(executable, configuration, work, log, **kwargs)
        manifest = build_models(validated, runner=mixed_runner, capability_reader=read_capabilities)
        summary = json.loads(manifest.read_text())
        state = json.loads(Path(summary["groups"][0]["manifest"]).read_text())
        empirical = state["empirical_outputs"]
        stats = json.loads(Path(empirical[1]["path"]).read_text())
        raw = np.loadtxt(state["samples"]["files"][0]["derived_file"], usecols=2)
        self.assertAlmostEqual(stats["variance"], float(np.var(raw, ddof=1)), places=14)
        self.assertEqual(stats["producer"], "LSCMM C++")
        self.assertEqual(state["signal"]["carrier"], "L1")
