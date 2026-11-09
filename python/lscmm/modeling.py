"""Training-only C++ SDR/ECVF tasks and Python parameter fitting."""
from __future__ import annotations

from copy import deepcopy
from datetime import datetime, timezone
import json
import math
from pathlib import Path
from .output_names import create_directory, run_label

from .backend_runner import read_capabilities
from .coordinates import locate_backend
from .fitting import fit_empirical, fit_options
from .model_samples import filter_training_samples
from .model_provenance import tracked_backend
from .gui_events import emit_event
from .products import atomic_json, checksum
from .project import (ProjectError, SYSTEM_FOLDERS, backend_settings, baseline_for_day,
                      configuration, mapping, number, prepare_project)


def manual_parameters(row):
    if row["method"] in {"LSC", "WMA"}:
        return {key: number(row.get(key), key) for key in ("c0", "d0")}
    if row["method"] == "kriging":
        return {key: number(row.get(key), key, key == "SemiVarC0")
                for key in ("SemiVarC0", "SemiVarC", "SemiVara")}
    return {}


def build_models(validated, *, runner=None, capability_reader=None, notify=None):
    """Build immutable training artifacts, then prepare (not run) corrections.

    Independent groups may finish after another group fails. In that case all
    state is retained, but no overall-success/correction plan is reported.
    """
    runner, capability_reader = runner or tracked_backend, capability_reader or read_capabilities
    data = validated["data"]
    backend = locate_backend(validated)
    capabilities = capability_reader(backend)
    if not capabilities.get("ecvf_file_prefix", False):
        raise ProjectError("The backend lacks the required ECVF interface; rebuild it or set backend.executable to a compatible LSCMM executable")
    modeling = mapping(data.get("modeling", {}), "modeling")
    settings = mapping(data.get("fit", {}), "fit")
    fit_options(settings)  # Fail before starting expensive C++ tasks.
    exclude_geo = modeling.get("exclude_bds_geo", True)
    fallback = settings.get("allow_manual_fallback", False)
    if type(exclude_geo) is not bool or type(fallback) is not bool:
        raise ProjectError("GEO exclusion and manual fallback settings must be boolean")
    bin_width = number(modeling.get("ecvf_bin_width_rad", 0.005), "ecvf_bin_width_rad")
    maximum_distance = number(modeling.get("ecvf_max_distance_rad", 1.0), "ecvf_max_distance_rad")
    dof = settings.get("variance_ddof", 1)
    if type(dof) is not int or dof not in (0, 1) or maximum_distance > math.pi or bin_width > maximum_distance:
        raise ProjectError("Invalid C++ ECVF variance/distance settings")
    run_folder = create_directory(validated["output_root"] / "model_runs", run_label(data))
    summary_path = run_folder / "model_run.json"
    summary = {"schema_version": 1, "state": "running", "groups": [], "project": str(validated["project_path"])}
    atomic_json(summary_path, summary)
    emit_event("model_started", model_summary=str(summary_path))
    trained, updates, errors = {}, {}, []
    backend_hash = checksum(backend)
    for baseline in data["baselines"]:
        for system in data["project"]["systems"]:
            for frequency in data["project"]["frequencies"]:
                rows = [r for r in data["parameters"] if (r["baseline"], r["system"], r["frequency"]) ==
                        (baseline["name"], system, frequency)]
                if not rows:
                    continue
                folder = create_directory(validated["output_root"] / "maps" / baseline["name"] / system / f"F{frequency}", run_folder.name)
                map_id = folder.name
                state = {"schema_version": 1, "state": "running", "map_id": map_id,
                         "baseline": baseline["name"], "system": system, "frequency": frequency,
                         "backend": str(backend), "backend_sha256": backend_hash, "tasks": [], "parameters": []}
                manifest_path = folder / "map_manifest.json"
                entry = {"baseline": baseline["name"], "system": system, "frequency": frequency,
                         "manifest": str(manifest_path), "state": "running"}
                summary["groups"].append(entry)
                atomic_json(summary_path, summary)
                atomic_json(manifest_path, state)
                try:
                    matches = [f for f in capabilities["systems"].get(system, []) if f["index"] == frequency]
                    if len(matches) != 1:
                        raise ProjectError(f"Unsupported backend system/frequency: {system}/{frequency}")
                    state["signal"] = matches[0]
                    common = backend_settings(validated, system, frequency)
                    pairs = validated["pairs"][baseline["name"]]["training"]
                    state["training_dates"] = sorted({p["date"] for p in pairs})
                    state["training_inputs"] = [{"path": str(validated["obs_dir"] / name),
                                                  "sha256": checksum(validated["obs_dir"] / name)}
                                                 for name in sorted({p[role] for p in pairs for role in ("rover", "reference")})]
                    state["coordinates_by_date"] = {day: {key: baseline_for_day(baseline, day)[key]
                        for key in ("pos", "posRef", "coordinate_sources")} for day in state["training_dates"]}
                    state["processing"] = {"common": common, "modeling": modeling, "fit": settings}
                    raw_paths = []
                    raw_output = folder / "raw_sdr"
                    for day in state["training_dates"]:
                        selected = [p for p in pairs if p["date"] == day]
                        expected = [raw_output / SYSTEM_FOLDERS[system] /
                                    f"{baseline['name'].upper()}_{p['rover']}_{p['reference']}.out" for p in selected]
                        conf = folder / "conf" / (day + "_sdr.conf")
                        conf.parent.mkdir(exist_ok=True)
                        conf.write_text(configuration(common, baseline_for_day(baseline, day), selected, "sdr", raw_output), encoding="utf-8")
                        state["tasks"].append(runner(backend, conf, folder, folder / "logs" / (day + "_sdr.log"),
                            timeout=data["backend"].get("timeout_seconds", 3600), expected_outputs=expected, notify=notify))
                        raw_paths.extend(expected)
                    samples = folder / "samples"
                    state["samples"] = filter_training_samples(raw_paths, samples, system, exclude_bds_geo=exclude_geo)
                    automatic = [r for r in rows if r.get("auto_fit", False)]
                    if automatic:
                        empirical_output = folder / "ecvf"
                        prefix = baseline["name"].upper() + "_" + system + f"_F{frequency}"
                        empirical = empirical_output / (prefix + "_ecvf.out")
                        statistics = empirical.with_suffix(".stats.json")
                        variogram = empirical_output / "variogram" / (prefix + "_variogram.out")
                        conf = folder / "conf" / "ecvf.conf"
                        ecvf_common = dict(common, ecvfBinWidth=bin_width, ecvfMaxDistance=maximum_distance,
                                           ecvfVarianceDof=dof, ecvfExcludeBdsGeo=str(exclude_geo).lower(),
                                           ecvfFilePrefix=prefix)
                        conf.write_text(configuration(ecvf_common, baseline_for_day(baseline, pairs[0]["date"]),
                                                      pairs, "ecvf", empirical_output, sdr_dir=samples), encoding="utf-8")
                        state["tasks"].append(runner(backend, conf, folder, folder / "logs" / "ecvf.log",
                            timeout=data["backend"].get("ecvf_timeout_seconds", 7200),
                            expected_outputs=[empirical, statistics, variogram], notify=notify))
                        stats = json.loads(statistics.read_text(encoding="utf-8"))
                        if stats.get("sample_count") != state["samples"]["sample_count"]:
                            raise ProjectError("C++ ECVF sample count differs from the filtered training map")
                        state["empirical_outputs"] = [{"path": str(p), "sha256": checksum(p)}
                                                      for p in (empirical, statistics, variogram)]
                    fits, fit_failures = {}, {}
                    group_errors = []
                    for row in rows:
                        updated = deepcopy(row)
                        if row.get("auto_fit", False):
                            kind = "variogram" if row["method"] == "kriging" else "covariance"
                            covariance_model = row.get("covariance_function", "Markov")
                            identity = (kind, covariance_model if kind == "covariance" else "exponential")
                            try:
                                if identity in fit_failures:
                                    raise ProjectError(fit_failures[identity])
                                if identity not in fits:
                                    consumers = sorted(r["method"] for r in automatic if
                                        ("variogram" if r["method"] == "kriging" else "covariance",
                                         "exponential" if r["method"] == "kriging" else r.get("covariance_function", "Markov")) == identity)
                                    label = baseline["name"] + "_" + system + f"_F{frequency}_" + "_".join(consumers) + "_" + identity[1]
                                    fit_dir = folder / "fits" / ("_".join(consumers) + "_" + identity[1])
                                    fits[identity] = fit_empirical(variogram if kind == "variogram" else empirical,
                                        statistics, fit_dir, model=covariance_model, kind=kind, options=settings,
                                        output_stem=label + "_fit")
                                fitted = fits[identity]
                                updated.update(fitted["parameters"], auto_fit=False, parameter_source="fitted",
                                               fit_file=fitted["fit_file"])
                            except (OSError, ValueError) as exc:
                                fit_failures[identity] = str(exc)
                                try:
                                    if not fallback:
                                        raise ProjectError(str(exc))
                                    updated.update(manual_parameters(row), auto_fit=False,
                                                   parameter_source="manual_fallback", fit_error=str(exc))
                                except (ValueError, TypeError):
                                    updated.update(parameter_source="failed", fit_error=str(exc))
                                    group_errors.append(f"{row['method']}: {exc}")
                        else:
                            updated["parameter_source"] = "manual"
                        updated.update(map_id=map_id, sdr_dir=str(samples))
                        state["parameters"].append(updated)
                        if updated["parameter_source"] != "failed":
                            updates[(row["baseline"], system, frequency, row["method"])] = updated
                    if group_errors:
                        raise ProjectError("; ".join(group_errors))
                    state.update(state="ready", samples_dir=str(samples))
                    trained[(baseline["name"], system, frequency)] = state
                    entry["state"] = "ready"
                except (OSError, ValueError, TypeError, KeyError) as exc:
                    state.update(state="failed", error=str(exc))
                    entry.update(state="failed", error=str(exc))
                    errors.append(f"{baseline['name']}/{system}/F{frequency}: {exc}")
                except KeyboardInterrupt:
                    state.update(state="cancelled", error="Interrupted by user")
                    entry["state"] = "cancelled"
                    summary["state"] = "cancelled"
                    atomic_json(manifest_path, state)
                    atomic_json(summary_path, summary)
                    raise
                atomic_json(manifest_path, state)
                atomic_json(summary_path, summary)
    if errors:
        summary.update(state="failed", errors=errors)
        atomic_json(summary_path, summary)
        raise ProjectError(f"Training/model fitting failed; see {summary_path}: " + "; ".join(errors))
    data["parameters"] = [updates[(r["baseline"], r["system"], r["frequency"], r["method"])] for r in data["parameters"]]
    validated["training_models"] = trained
    validated["model_run_manifest"] = str(summary_path)
    try:
        correction_run = prepare_project(validated)
    except (OSError, ValueError, TypeError, KeyError) as exc:
        summary.update(state="failed", error="Models built, but correction configuration preparation failed: " + str(exc))
        atomic_json(summary_path, summary)
        raise ProjectError(f"Correction preparation failed; see {summary_path}: {exc}") from exc
    summary.update(state="models_ready", correction_run=str(correction_run))
    atomic_json(summary_path, summary)
    return summary_path
