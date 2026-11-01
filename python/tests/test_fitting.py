import json
from pathlib import Path
import tempfile
import unittest

import numpy as np

from lscmm.fitting import correlation, fit_empirical
from lscmm.project import ProjectError


def empirical_files(folder, *, sample_count=1000, c0=2e-5, covariance_model="Markov", d0=0.05):
    folder = Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    x = np.arange(201) * 0.005
    counts = np.full(len(x), 100)
    counts[0] = sample_count
    covariance = np.column_stack([x, c0 * correlation(covariance_model, x, d0), counts])
    gamma = c0 * (0.1 + 0.8 * (1 - np.exp(-x / 0.07)))
    gamma[0] = 0
    variogram = np.column_stack([x, gamma, counts])
    ecvf_path, gamma_path = folder / "TEST_G_ecvf.out", folder / "variogram" / "TEST_G_variogram.out"
    gamma_path.parent.mkdir(exist_ok=True)
    np.savetxt(ecvf_path, covariance)
    np.savetxt(gamma_path, variogram)
    stats = {"schema_version": 1, "producer": "LSCMM C++", "variance": c0, "sample_count": sample_count,
             "variance_dof": 1, "distance_unit": "rad", "covariance_unit": "m^2"}
    stats_path = ecvf_path.with_suffix(".stats.json")
    stats_path.write_text(json.dumps(stats))
    return ecvf_path, gamma_path, stats_path


class FittingTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.ecvf, self.gamma, self.stats = empirical_files(self.root)

    def fit(self, **kwargs):
        return fit_empirical(self.ecvf, self.stats, self.root / "fit", options={"plot": False, **kwargs})

    def test_markov_fits_normalized_curve_but_c0_keeps_physical_units(self):
        result = self.fit()
        self.assertAlmostEqual(result["parameters"]["c0"], 2e-5)
        self.assertAlmostEqual(result["parameters"]["d0"], 0.05, places=7)
        self.assertEqual(result["empirical_producer"], "LSCMM C++")
        self.assertTrue((self.root / "fit" / "fit.json").exists())

    def test_other_covariance_functions_use_their_actual_models(self):
        for model in ("Gauss", "Hirvonen"):
            ecvf, _, stats = empirical_files(self.root / model, covariance_model=model)
            result = fit_empirical(ecvf, stats, self.root / model / "fit", model=model, options={"plot": False})
            self.assertAlmostEqual(result["parameters"]["d0"], 0.05, places=7)

    def test_variogram_maps_nugget_partial_sill_and_range(self):
        result = fit_empirical(self.gamma, self.stats, self.root / "fit", kind="variogram", options={"plot": False})
        for key, expected in (("SemiVarC0", 2e-6), ("SemiVarC", 1.6e-5), ("SemiVara", 0.07)):
            self.assertAlmostEqual(result["parameters"][key], expected, delta=max(expected * 1e-5, 1e-12))

    def test_zero_variance_is_rejected(self):
        stats = json.loads(self.stats.read_text())
        stats["variance"] = 0
        self.stats.write_text(json.dumps(stats))
        with self.assertRaisesRegex(ProjectError, "variance"):
            self.fit()

    def test_nonzero_first_distance_is_not_used_as_c0(self):
        data = np.loadtxt(self.ecvf)
        np.savetxt(self.ecvf, data[1:])
        with self.assertRaisesRegex(ProjectError, "zero"):
            self.fit()

    def test_zero_lag_and_stats_must_agree(self):
        data = np.loadtxt(self.ecvf)
        data[0, 1] *= 1.1
        np.savetxt(self.ecvf, data)
        with self.assertRaisesRegex(ProjectError, "disagrees"):
            self.fit()

    def test_nan_and_duplicate_distance_bins_are_rejected(self):
        data = np.loadtxt(self.ecvf)
        data[4, 1] = np.nan
        np.savetxt(self.ecvf, data)
        with self.assertRaisesRegex(ProjectError, "finite"):
            self.fit()
        data[4, 1] = 1e-5
        data[4, 0] = data[3, 0]
        np.savetxt(self.ecvf, data)
        with self.assertRaisesRegex(ProjectError, "increasing"):
            self.fit()

    def test_too_few_pairs_and_initial_bins_fail(self):
        with self.assertRaisesRegex(ProjectError, "Too few"):
            self.fit(min_pairs_per_bin=101)
        data = np.loadtxt(self.ecvf)
        data[1:, 1] = -1e-6
        np.savetxt(self.ecvf, data)
        with self.assertRaisesRegex(ProjectError, "Too few"):
            self.fit()

    def test_invalid_bounds_or_model_are_rejected(self):
        with self.assertRaisesRegex(ProjectError, "bounds"):
            self.fit(min_d0=1, max_d0=0.5)
        with self.assertRaisesRegex(ProjectError, "Unsupported"):
            fit_empirical(self.ecvf, self.stats, self.root / "fit", model="Unknown", options={"plot": False})

    def test_saved_fit_cannot_be_silently_overwritten(self):
        self.fit()
        with self.assertRaisesRegex(ProjectError, "already exists"):
            self.fit()

    def test_poor_fit_is_not_reported_as_success(self):
        data = np.loadtxt(self.ecvf)
        data[1:, 1] = (0.6 + 0.3 * np.sin(np.arange(1, len(data)) * 2.5)) * 2e-5
        np.savetxt(self.ecvf, data)
        with self.assertRaisesRegex(ProjectError, "RMSE"):
            self.fit(cutoff_correlation=0.01, max_normalized_rmse=0.01)
        self.assertFalse((self.root / "fit" / "fit.json").exists())

    def test_plot_is_generated(self):
        result = fit_empirical(self.ecvf, self.stats, self.root / "fit", options={"plot": True})
        self.assertGreater(Path(result["figure"]).stat().st_size, 1000)
