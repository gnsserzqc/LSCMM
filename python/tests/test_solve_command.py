"""Command-only projects use the same pipeline as file-based projects."""
import argparse
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from lscmm.cli import main
from lscmm.solve_command import add_solve_parser, make_project, save_project


class SolveCommandTests(unittest.TestCase):
    def arguments(self, *extra):
        parser = argparse.ArgumentParser()
        add_solve_parser(parser.add_subparsers(dest="command"))
        return parser.parse_args(["solve", "--obs", "obs", "--rover", "mate",
                                  "--reference", "mat1", "--map-dates", "2024-01-03",
                                  "--evaluation-dates", "2024-01-04", *extra])

    def test_task_product_and_method_specific_fitting(self):
        document = make_project(self.arguments("--systems", "G,C,E", "--methods", "LSC,SMA,Grid,WMA"))
        self.assertEqual(len(document["parameters"]), 12)
        for row in document["parameters"]:
            self.assertEqual(row["auto_fit"], row["method"] in {"LSC", "WMA"})
        self.assertTrue(document["modeling"]["exclude_bds_geo"])
        self.assertEqual(document["baselines"][0]["name"], "MATE_MAT1")

    def test_kriging_is_disabled(self):
        with self.assertRaisesRegex(ValueError, "Kriging is disabled"):
            make_project(self.arguments("--methods", "LSC,kriging"))
        self.assertEqual(main(["fit-variogram", "unused.out", "--statistics",
                               "unused.json", "--output", "unused"]), 2)

    def test_paths_coordinates_and_local_products(self):
        document = make_project(self.arguments("--backend", "bin/LSCMM.exe", "--sp3-dir", "sp3",
                                               "--rover-xyz", "1", "2", "3", "--include-bds-geo"))
        self.assertTrue(Path(document["backend"]["executable"]).is_absolute())
        self.assertTrue(Path(document["data"]["obs_dir"]).is_absolute())
        self.assertEqual(document["baselines"][0]["pos"], [1, 2, 3])
        self.assertIsNone(document["baselines"][0]["posRef"])
        self.assertFalse(document["modeling"]["exclude_bds_geo"])

    def test_invalid_options(self):
        for options in (("--systems", "R"), ("--methods", "wrong"), ("--jobs", "0"),
                        ("--frequency", "-1"), ("--ranges", "nan"), ("--ranges", "4"),
                        ("--evaluation-dates", "2024-01-03"), ("--rover", "MAT1"),
                        ("--rover-xyz", "0", "0", "0"), ("--elevation-cutoff", "90")):
            with self.subTest(options=options), self.assertRaises(ValueError):
                make_project(self.arguments(*options))

    def test_snapshot_is_unique_and_preserves_paths(self):
        with tempfile.TemporaryDirectory() as folder:
            args = self.arguments("--output", folder)
            first, second = save_project(args), save_project(args)
            self.assertNotEqual(first, second)
            document = json.loads(first.read_text(encoding="utf-8"))
            self.assertEqual(document["project"]["output_root"], str(Path(folder).resolve()))
            self.assertEqual(document["data"]["obs_dir"], str(Path("obs").resolve()))

    def test_dispatch_uses_existing_pipeline(self):
        with tempfile.TemporaryDirectory() as folder:
            args = self.arguments("--output", folder)
            with patch("lscmm.cli.main", return_value=0) as pipeline:
                result = main(["solve", "--obs", args.obs, "--rover", args.rover,
                               "--reference", args.reference, "--map-dates", "2024-01-03",
                               "--evaluation-dates", "2024-01-04", "--output", folder])
            self.assertEqual(result, 0)
            command = pipeline.call_args.args[0]
            self.assertEqual(command[0], "pipeline")
            self.assertIn("--resolve-inputs", command)
            self.assertTrue(Path(command[1]).is_file())


if __name__ == "__main__":
    unittest.main()
