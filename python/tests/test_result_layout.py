import json
from pathlib import Path
import tempfile
import unittest

from lscmm.result_layout import initialize_layout, publish_results


class ResultLayoutTests(unittest.TestCase):
    def test_flat_result_publication_preserves_work_cache(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            project = root / 'input.json'
            data = {'project': {'systems': ['G']}, 'baselines': [{'name': 'MATE_MAT1'}]}
            project.write_text(json.dumps(data))
            validated = {'data': data, 'project_path': project,
                         'product_dir': root / 'product', 'output_root': root / 'output'}
            destination = initialize_layout(validated)
            run = validated['output_root'] / 'runs' / 'test'
            run.mkdir(parents=True)
            (run / 'effective_config.json').write_text(json.dumps(data))
            native = run / 'native.res'
            native.write_text('0 30 .01 1 60000\n')
            state = {'state': 'succeeded', 'tasks': {'MATE_MAT1_G_F0_LSC': {
                'outputs': [{'export': {'path': str(native)}}]}}}
            publish_results(run, state)
            self.assertTrue(native.exists())
            self.assertTrue((destination / 'results' / 'MATE_MAT1_G_F0_LSC_native.res').exists())
            for folder in (root / 'output').rglob('*'):
                if folder.is_dir():
                    self.assertLessEqual(len(folder.relative_to(root / 'output').parts), 2)
            self.assertEqual(json.loads((destination / 'work' / 'resume.json').read_text())['run_directory'], str(run))
