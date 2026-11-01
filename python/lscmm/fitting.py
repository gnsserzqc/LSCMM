"""Fit C++-computed ECVF/variogram tables; never estimate empirical pairs here."""
from __future__ import annotations

import json
import math
from pathlib import Path
import re

from .products import atomic_json, checksum
from .project import ProjectError, mapping


def scientific_libraries():
    try:
        import numpy as np
        from scipy.optimize import least_squares
    except ImportError as exc:
        raise ProjectError("Parameter fitting requires numpy/scipy; install this package's dependencies or use the bundled Python runtime") from exc
    return np, least_squares


def read_empirical_table(path, statistics_path, *, covariance=True):
    np, _ = scientific_libraries()
    statistics = mapping(json.loads(Path(statistics_path).read_text(encoding="utf-8")), "ECVF statistics")
    if (statistics.get("schema_version") != 1 or statistics.get("producer") != "LSCMM C++" or
            statistics.get("distance_unit") != "rad" or statistics.get("covariance_unit") != "m^2"):
        raise ProjectError("Recompute ECVF with the current C++ backend; statistics/units are missing or incompatible")
    c0 = float(statistics.get("variance", 0))
    sample_count = statistics.get("sample_count", 0)
    if not math.isfinite(c0) or c0 <= 0 or type(sample_count) is not int or sample_count < 2:
        raise ProjectError("Raw training residual variance must be positive and finite")
    try:
        data = np.loadtxt(path, comments="#", ndmin=2)
    except (OSError, ValueError) as exc:
        raise ProjectError(f"Cannot read C++ empirical table: {path}") from exc
    if data.shape[1] != 3 or len(data) < 2 or not np.all(np.isfinite(data)):
        raise ProjectError("Expected finite distance/value/pair_count columns and a zero-lag row")
    if data[0, 0] != 0 or np.any(np.diff(data[:, 0]) <= 0) or np.any(data[:, 0] > math.pi):
        raise ProjectError("Empirical distance bins must start at zero and be strictly increasing radians")
    if np.any(data[:, 2] <= 0) or np.any(data[:, 2] != np.floor(data[:, 2])):
        raise ProjectError("Empirical pair counts must be positive integers")
    expected_zero = c0 if covariance else 0.0
    if not math.isclose(float(data[0, 1]), expected_zero, rel_tol=1e-8, abs_tol=1e-20) or data[0, 2] != sample_count:
        raise ProjectError("Zero-lag value/count disagrees with C++ raw residual statistics")
    if not covariance and np.any(data[:, 1] < 0):
        raise ProjectError("Empirical semivariance cannot be negative")
    return data, statistics


def correlation(model, distance, d0):
    np, _ = scientific_libraries()
    if model == "Markov":
        return np.exp(-distance / d0)
    if model == "Gauss":
        return np.exp(-(distance / d0) ** 2)
    if model == "Hirvonen":
        return 1.0 / (1.0 + (distance / d0) ** 2)
    raise ProjectError(f"Unsupported covariance model: {model}")


def fit_options(options):
    options = mapping(options or {}, "fit")
    result = dict(min_pairs_per_bin=5, min_fitting_bins=3, cutoff_correlation=0.35,
                  min_d0=1e-6, max_d0=100.0, max_normalized_rmse=0.25, plot=True)
    result.update(options)
    for key in ("min_pairs_per_bin", "min_fitting_bins"):
        if type(result[key]) is not int or result[key] < 1:
            raise ProjectError(f"fit.{key} must be a positive integer")
    for key in ("min_d0", "max_d0", "max_normalized_rmse", "cutoff_correlation"):
        result[key] = float(result[key])
        if not math.isfinite(result[key]) or result[key] <= 0:
            raise ProjectError(f"fit.{key} must be positive and finite")
    if result["min_d0"] >= result["max_d0"] or result["cutoff_correlation"] >= 1:
        raise ProjectError("Invalid fit parameter bounds/cutoff")
    if type(result["plot"]) is not bool:
        raise ProjectError("fit.plot must be boolean")
    return result


def fit_empirical(path, statistics_path, output_dir, *, model="Markov", kind="covariance", options=None, output_stem="fit"):
    """Fit physical parameters against C++ statistics with explicit quality gates."""
    np, least_squares = scientific_libraries()
    if not re.fullmatch(r"[A-Za-z0-9_-]{1,160}", output_stem):
        raise ProjectError("Invalid fit output filename")
    if (Path(output_dir) / (output_stem + ".json")).exists():
        raise ProjectError("Fit output already exists; choose a new output directory")
    if kind not in {"covariance", "variogram"}:
        raise ProjectError("Fit kind must be covariance or variogram")
    settings = fit_options(options)
    data, statistics = read_empirical_table(path, statistics_path, covariance=kind == "covariance")
    c0 = float(statistics["variance"])
    good = (data[:, 0] > 0) & (data[:, 2] >= settings["min_pairs_per_bin"])
    if settings.get("maximum_fit_distance") is not None:
        maximum = float(settings["maximum_fit_distance"])
        if not math.isfinite(maximum) or maximum <= 0:
            raise ProjectError("fit.maximum_fit_distance must be positive radians")
        good &= data[:, 0] <= maximum
    selected = data[good]
    cutoff_reached = False
    if kind == "covariance":
        normalized = selected[:, 1] / c0
        crossing = np.flatnonzero(normalized < settings["cutoff_correlation"])
        if len(crossing):
            cutoff_reached = True
            selected = selected[:int(crossing[0])]
    minimum = max(settings["min_fitting_bins"], 5 if kind == "variogram" else 3)
    if len(selected) < minimum:
        raise ProjectError(f"Too few reliable initial bins for {kind}: {len(selected)} < {minimum}")
    x, y = selected[:, 0], selected[:, 1] / c0
    weights = np.sqrt(selected[:, 2] / np.mean(selected[:, 2]))
    low, high = settings["min_d0"], settings["max_d0"]
    initial_range = float(np.clip(0.05, low * 1.01, high * 0.99))
    if kind == "covariance":
        # Log range keeps optimization stable across very different arc scales.
        def predict(p):
            return correlation(model, x, np.exp(p[0]))
        solved = least_squares(lambda p: weights * (predict(p) - y),
                               [math.log(initial_range)], bounds=([math.log(low)], [math.log(high)]),
                               max_nfev=2000)
        d0 = float(np.exp(solved.x[0]))
        parameters = {"c0": c0, "d0": d0, "covariance_function": model}
        range_on_bound = d0 <= low * 1.001 or d0 >= high * 0.999
    else:
        upper = max(10.0, float(np.max(y)) * 3)
        def predict(p):
            return p[0] + p[1] * (1 - np.exp(-x / np.exp(p[2])))
        solved = least_squares(lambda p: weights * (predict(p) - y),
                               [max(0.0, min(float(y[0]) * 0.5, upper * 0.1)), min(1.0, upper * 0.5), math.log(initial_range)],
                               bounds=([0.0, 0.0, math.log(low)], [upper, upper, math.log(high)]),
                               max_nfev=4000)
        d0 = float(np.exp(solved.x[2]))
        parameters = {"SemiVarC0": float(solved.x[0] * c0), "SemiVarC": float(solved.x[1] * c0), "SemiVara": d0}
        range_on_bound = (d0 <= low * 1.001 or d0 >= high * 0.999 or
                          solved.x[1] <= 1e-10 or np.any(solved.x[:2] >= upper * 0.999))
    prediction = predict(solved.x)
    rmse = float(np.sqrt(np.mean((prediction - y) ** 2)))
    weighted_rmse = float(np.sqrt(np.mean((weights * (prediction - y)) ** 2)))
    if not solved.success or not np.all(np.isfinite(solved.x)) or range_on_bound:
        raise ProjectError(f"{kind} fit failed to converge inside its parameter bounds")
    if not math.isfinite(weighted_rmse) or weighted_rmse > settings["max_normalized_rmse"]:
        raise ProjectError(f"{kind} normalized RMSE {weighted_rmse:.6g} exceeds {settings['max_normalized_rmse']}")
    result = {"schema_version": 1, "state": "fitted", "kind": kind,
              "empirical_producer": "LSCMM C++", "fitter": "Python scipy.optimize.least_squares",
              "parameters": parameters, "input_file": str(Path(path).resolve()),
              "input_sha256": checksum(path), "statistics_file": str(Path(statistics_path).resolve()),
              "statistics_sha256": checksum(statistics_path), "sample_count": statistics["sample_count"],
              "raw_residual_variance": c0, "variance_dof": statistics["variance_dof"],
              "fit_bin_count": len(selected), "fit_interval_rad": [float(x[0]), float(x[-1])],
              "cutoff_reached": cutoff_reached, "normalized_rmse": rmse,
              "weighted_normalized_rmse": weighted_rmse, "settings": settings,
              "distance_unit": "rad", "covariance_unit": "m^2"}
    folder = Path(output_dir)
    folder.mkdir(parents=True, exist_ok=True)
    if settings["plot"]:
        try:
            import matplotlib
            matplotlib.use("Agg")
            from matplotlib import pyplot as plt
        except ImportError as exc:
            raise ProjectError("Plotting requires matplotlib; install dependencies or set fit.plot=false") from exc
        figure, axes = plt.subplots(figsize=(8, 5))
        try:
            axes.scatter(data[:, 0], data[:, 1] / c0, s=8, label="C++ empirical bins")
            curve_x = np.linspace(0, float(data[-1, 0]), 1000)
            if kind == "covariance":
                curve_y = correlation(model, curve_x, parameters["d0"])
                label = f"C0={c0:.10g} m²\nd0={parameters['d0']:.10g} rad"
            else:
                curve_y = (parameters["SemiVarC0"] + parameters["SemiVarC"] *
                           (1 - np.exp(-curve_x / parameters["SemiVara"]))) / c0
                label = (f"nugget={parameters['SemiVarC0']:.6g} m²\n"
                         f"partial sill={parameters['SemiVarC']:.6g} m²\na={parameters['SemiVara']:.6g} rad")
            axes.plot(curve_x, curve_y, color="red", label="Fitted model")
            axes.axvspan(float(x[0]), float(x[-1]), color="gray", alpha=0.12, label="Fit interval")
            axes.text(0.98, 0.97, label, transform=axes.transAxes, ha="right", va="top", fontsize=10)
            axes.set_xlabel("Arc length on the unit sphere / rad")
            axes.set_ylabel("Correlation" if kind == "covariance" else "Semivariance / raw variance")
            axes.grid(linestyle="--", linewidth=0.5)
            axes.legend(loc="lower right")
            figure.tight_layout()
            figure.savefig(folder / (output_stem + ".png"), dpi=180)
            result["figure"] = str((folder / (output_stem + ".png")).resolve())
        finally:
            plt.close(figure)
    result["fit_file"] = str((folder / (output_stem + ".json")).resolve())
    atomic_json(folder / (output_stem + ".json"), result)
    return result
