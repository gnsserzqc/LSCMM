from datetime import date
from pathlib import Path
import subprocess
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import test_project
from lscmm.coordinates import read_spp_positions, resolve_coordinates, run_spp, sinex_coordinate
from lscmm.project import ProjectError, prepare_project


def sinex_text(stations=("MATE", "MAT1"), velocity=True, solution="0001", point="A"):
    text = "%=SNX 2.02 TST 24:001:00000 TST 24:001:00000 24:007:86399 P 00006 2 S\n+SITE/ID\n"
    text += "".join(f" {station} {point} 12345M001 P TEST\n" for station in stations)
    text += "-SITE/ID\n+SOLUTION/EPOCHS\n"
    text += "".join(f" {station} {point} {solution} P 24:001:00000 24:007:86399 24:004:00000\n" for station in stations)
    text += "-SOLUTION/EPOCHS\n+SOLUTION/ESTIMATE\n"
    for station in stations:
        types = [("STAX", 4641949.0), ("STAY", 1393045.0), ("STAZ", 4133287.0)]
        if velocity:
            types += [("VELX", 365.25), ("VELY", 0.0), ("VELZ", 0.0)]
        for index, (kind, value) in enumerate(types, 1):
            text += f" {index} {kind} {station} {point} {solution} 24:001:00000 {'m/y' if kind.startswith('VEL') else 'm'} 2 {value:.14E} 0.001\n"
    return text + "-SOLUTION/ESTIMATE\n%ENDSNX\n"


class CoordinateTests(unittest.TestCase):
    write_obs = test_project.ProjectTests.write_obs
    validate = test_project.ProjectTests.validate

    def setUp(self):
        test_project.ProjectTests.setUp(self)
        self.path.write_text(__import__("json").dumps(self.data))

    def unresolved(self):
        from lscmm.project import validate_project
        self.data["baselines"][0].update(pos=None, posRef=None)
        self.data["products"] = {"offline": True}
        self.path.write_text(__import__("json").dumps(self.data))
        return validate_project(self.path, cwd=self.cwd, allow_unresolved_inputs=True)

    def test_sinex_velocity_is_propagated_and_recorded(self):
        path = self.root / "test.snx"
        path.write_text(sinex_text())
        result = sinex_coordinate(path, "MATE", "2024-01-03")
        self.assertAlmostEqual(result["xyz"][0], 4641951.5)
        self.assertTrue(result["propagated"])
        self.assertEqual(result["source"], "sinex")
        self.assertEqual(result["domes"], "12345M001")

    def test_missing_velocity_is_not_fabricated(self):
        path = self.root / "test.snx"
        path.write_text(sinex_text(velocity=False))
        result = sinex_coordinate(path, "MATE", "2024-01-03")
        self.assertEqual(result["xyz"][0], 4641949.0)
        self.assertFalse(result["propagated"])
        self.assertNotEqual(result["coordinate_epoch"], result["target_epoch"])

    def test_ambiguous_point_requires_disambiguation(self):
        path = self.root / "test.snx"
        first, second = sinex_text(stations=("MATE",)), sinex_text(stations=("MATE",), point="B")
        text = first.replace("%ENDSNX", "") + second.replace("%=SNX", "* %=SNX", 1)
        path.write_text(text)
        with self.assertRaisesRegex(ProjectError, "ambiguous"):
            sinex_coordinate(path, "MATE", "2024-01-03")

    def test_missing_station_or_domes_fails(self):
        path = self.root / "test.snx"
        path.write_text(sinex_text())
        for station, domes in (("NONE", None), ("MATE", "99999M001")):
            with self.assertRaisesRegex(ProjectError, "missing or ambiguous"):
                sinex_coordinate(path, station, "2024-01-03", domes=domes)

    def test_explicit_coordinates_do_not_call_spp(self):
        validated = self.validate()
        with patch("lscmm.coordinates.run_spp", side_effect=AssertionError("SPP should not run")):
            result = resolve_coordinates(validated, self.root / "work")
        self.assertEqual(result["baselines"]["MATE_MAT1"]["2024-01-03"]["reference"]["source"], "explicit")

    def test_local_sinex_and_per_day_config_coordinates(self):
        validated = self.unresolved()
        snx = self.project_dir / "weekly.snx"
        snx.write_text(sinex_text())
        validated["data"]["coordinates"] = {"sinex_files": ["weekly.snx"]}
        result = resolve_coordinates(validated, self.root / "work")
        self.assertTrue((self.root / "work" / "coordinates.json").exists())
        days = result["baselines"]["MATE_MAT1"]
        self.assertNotEqual(days["2024-01-01"]["rover"]["xyz"], days["2024-01-03"]["rover"]["xyz"])
        run = prepare_project(validated)
        training = (run / "conf" / "MATE_MAT1_G_F0_sdr.conf").read_text()
        evaluation = (run / "conf" / "MATE_MAT1_G_F0_LSC_ddrRem.conf").read_text()
        self.assertIn("4641949.5", training)
        self.assertIn("4641951.5", evaluation)
        self.assertIn("rover=sinex, reference=sinex", evaluation)

    def test_offline_sinex_miss_falls_back_separately_for_both_stations(self):
        validated = self.unresolved()
        called = []
        def fake_spp(validated, station, day, files, work, notify):
            called.append((station, day, files))
            return {"source": "spp", "xyz": [4641949, 1393045, 4133287], "station": station}
        with patch("urllib.request.urlopen", side_effect=AssertionError("offline network")):
            result = resolve_coordinates(validated, self.root / "work", spp_runner=fake_spp)
        self.assertEqual(len(called), 4)
        self.assertEqual({x[0] for x in called}, {"MATE", "MAT1"})
        self.assertTrue(result["baselines"]["MATE_MAT1"]["2024-01-03"]["reference"]["attempts"])

    def test_sinex_only_does_not_silently_use_spp(self):
        validated = self.unresolved()
        validated["data"]["coordinates"] = {"source": "sinex"}
        with self.assertRaisesRegex(ProjectError, "No coordinates"):
            resolve_coordinates(validated, self.root / "work", spp_runner=lambda *a: self.fail("SPP must not run"))

    def test_spp_output_discards_zero_nan_and_duplicate_epochs(self):
        path = self.root / "spp.out"
        path.write_text("60310 0 0 0\n60310 nan 2 3\n60310 4641949 1393045 4133287\n"
                        "60310 4641949 1393045 4133287\n60310.5 4641951 1393045 4133287\n")
        result = read_spp_positions([path])
        self.assertEqual(result["epoch_count"], 2)
        self.assertEqual(result["xyz"][0], 4641950)
        self.assertIsNone(result["residual_rms_m"])

    def test_empty_spp_output_fails(self):
        path = self.root / "spp.out"
        path.write_text("60310 0 0 0\n")
        with self.assertRaisesRegex(ProjectError, "no usable"):
            read_spp_positions([path])

    def test_spp_wrapper_uses_existing_cpp_protocol(self):
        validated = self.validate()
        backend = self.root / "backend.exe"
        backend.write_text("not executed")
        validated["data"]["backend"]["executable"] = str(backend)
        def execute(command, **kwargs):
            self.assertEqual(command[1], "-cf")
            self.assertIn("mode = spp", Path(command[2]).read_text())
            output = Path(kwargs["cwd"]) / "output" / "GPS"
            output.mkdir()
            (output / "spp_mate0010.out").write_text("60310 4641949 1393045 4133287\n")
            return SimpleNamespace(returncode=0)
        with patch("subprocess.run", side_effect=execute):
            record = run_spp(validated, "MATE", "2024-01-01", ["mate0010.24o"], self.root / "work")
        self.assertEqual(record["source"], "spp")
        self.assertEqual(record["epoch_count"], 1)

    def test_spp_nonzero_exit_and_timeout_fail(self):
        validated = self.validate()
        backend = self.root / "backend.exe"
        backend.write_text("not executed")
        validated["data"]["backend"]["executable"] = str(backend)
        with patch("subprocess.run", return_value=SimpleNamespace(returncode=4)):
            with self.assertRaisesRegex(ProjectError, "SPP failed"):
                run_spp(validated, "MATE", "2024-01-01", ["mate0010.24o"], self.root / "work")
        with patch("subprocess.run", side_effect=subprocess.TimeoutExpired("LSCMM", 1)):
            with self.assertRaisesRegex(ProjectError, "timed out"):
                run_spp(validated, "MATE", "2024-01-01", ["mate0010.24o"], self.root / "work")
