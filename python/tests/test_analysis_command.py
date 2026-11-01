import argparse
from pathlib import Path
import tempfile
import unittest
from lscmm.analysis_command import position_statistics, residual_statistics, read_groups, analyze


class AnalysisTests(unittest.TestCase):
    def test_command_writes_csv_report_and_600dpi_png(self):
        from PIL import Image
        with tempfile.TemporaryDirectory() as root:
            source=Path(root)/'input';source.mkdir()
            (source/'MATE_MAT1_G_F0_LSC_ddrRemPos.pos').write_text(
                '# position_format ECEF_XYZ\n1 6378137 0 0 60000\n2 6378138 0 0 60001\n')
            output=Path(root)/'comparison'
            report=analyze(argparse.Namespace(input=str(source),output=str(output),
                reference_xyz=None,sinex=None,station=None,uncorrected=None))
            self.assertTrue(report.is_file())
            self.assertTrue((output/'positions.csv').exists())
            with Image.open(output/'MATE_MAT1_position_bar.png') as image:
                self.assertAlmostEqual(image.info['dpi'][0],600,places=1)

    def test_shared_mean_does_not_remove_method_bias(self):
        groups={('MATE_MAT1','G','0','LSC'):{(60000.,):[6378137.,0,0],(60001.,):[6378137.,0,0]},
                ('MATE_MAT1','G','0','WMA'):{(60000.,):[6378139.,0,0],(60001.,):[6378139.,0,0]}}
        rows,_=position_statistics(groups,argparse.Namespace(reference_xyz=None,sinex=None,station=None))
        self.assertAlmostEqual(rows[0]['U_rmse_m'],1)
        self.assertAlmostEqual(rows[1]['U_rmse_m'],1)

    def test_vrr_matches_epochs_and_satellites(self):
        key=('MATE_MAT1','G','0','LSC');base=('MATE_MAT1','G','0','UF')
        rows=residual_statistics({key:{(1.,1):1.,(2.,1):-1.,(3.,1):100}},
                                 {base:{(1.,1):2.,(2.,1):-2.}})
        self.assertAlmostEqual(rows[0]['VRR_percent'],75)
        self.assertEqual(rows[0]['samples'],2)

    def test_legacy_position_is_rejected(self):
        with tempfile.TemporaryDirectory() as root:
            path=Path(root)/'MATE_MAT1_G_F0_LSC_ddrRemPos.pos'
            path.write_text('1 0 0 0 60000\n')
            with self.assertRaisesRegex(ValueError,'Legacy'):read_groups(root,'.pos')
