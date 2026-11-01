"""Backend discovery is relative to the package, not the launch directory."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from lscmm.coordinates import locate_backend
from lscmm.project import ProjectError


class BackendLocationTests(unittest.TestCase):
    def test_local_binary_precedes_path(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "project"
            module = root / "python" / "lscmm" / "coordinates.py"
            module.parent.mkdir(parents=True)
            backend = root / "bin" / "LSCMM.exe"
            backend.parent.mkdir()
            backend.touch()
            with patch("lscmm.coordinates.__file__", str(module)), patch(
                    "lscmm.coordinates.shutil.which", return_value="other/LSCMM"):
                self.assertEqual(locate_backend({"data": {"backend": {}}}), str(backend.resolve()))

    def test_workspace_build_is_found(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "project"
            module = root / "python" / "lscmm" / "coordinates.py"
            module.parent.mkdir(parents=True)
            backend = root.parent / "build-verify" / "LSCMM" / "app" / "LSCMM"
            backend.parent.mkdir(parents=True)
            backend.touch()
            with patch("lscmm.coordinates.__file__", str(module)):
                self.assertEqual(locate_backend({"data": {"backend": {}}}), str(backend.resolve()))

    def test_explicit_path_wins_and_missing_explicit_path_fails(self):
        with tempfile.TemporaryDirectory() as temporary:
            backend = Path(temporary) / "LSCMM"
            backend.touch()
            project = {"data": {"backend": {"executable": str(backend)}}}
            self.assertEqual(locate_backend(project), str(backend.resolve()))
            backend.unlink()
            with self.assertRaises(ProjectError):
                locate_backend(project)
