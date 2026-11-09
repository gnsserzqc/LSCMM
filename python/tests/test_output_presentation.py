from pathlib import Path
import tempfile
import unittest

from lscmm.output_names import create_directory, temporary_file
from lscmm.residual_sky import plot_residual_sky


class OutputPresentationTests(unittest.TestCase):
    def test_temporary_files_have_readable_unique_names(self):
        with tempfile.TemporaryDirectory() as folder:
            first = temporary_file(folder, 'run_state.json', '.tmp')
            second = temporary_file(folder, 'run_state.json', '.tmp')
            self.assertEqual(first.name, '.run_state.json_001.tmp')
            self.assertEqual(second.name, '.run_state.json_002.tmp')
            self.assertTrue(first.exists())
    def test_repeated_runs_use_sequence_without_overwrite(self):
        with tempfile.TemporaryDirectory() as folder:
            first = create_directory(folder, 'MATE_MAT1_G')
            second = create_directory(folder, 'MATE_MAT1_G')
            self.assertEqual(first.name, 'MATE_MAT1_G_001')
            self.assertEqual(second.name, 'MATE_MAT1_G_002')

    def test_png_is_600_dpi(self):
        from PIL import Image
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / 'sample.res'
            source.write_text('0 30 0.01 1 60000\n90 60 -0.02 2 60000\n')
            target = plot_residual_sky(source, Path(folder) / 'sky.png')
            with Image.open(target) as image:
                self.assertEqual(image.format, 'PNG')
                self.assertAlmostEqual(image.info['dpi'][0], 600, places=1)
