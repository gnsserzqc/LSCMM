from pathlib import Path
import tempfile
import unittest
from lscmm.result_files import record_outputs


class XyzOutputTests(unittest.TestCase):
    def test_xyz_tag_is_preserved_and_not_called_accuracy(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'position.out'
            path.write_text('# position_format ECEF_XYZ\n1 4641949.8 1393045.1 4133287.2 60310\n')
            record = record_outputs([path], 'ddrRemPos', export=True)[0]
            self.assertEqual(record['position_format'], 'ECEF_XYZ')
            self.assertNotIn('rms_m', record)
            exported = path.with_suffix('.pos').read_text()
            self.assertIn('X_m Y_m Z_m', exported)
            self.assertNotIn('state_dLat', exported)
