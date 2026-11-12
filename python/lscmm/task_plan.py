"""Prepare correction plans independently of validation and execution."""
from datetime import datetime, timezone
import hashlib
from pathlib import Path
from uuid import uuid4

from .configuration import configuration, baseline_for_day, backend_settings
from .project import ProjectError, SYSTEM_FOLDERS, coordinate, json_text
from .products import checksum
from .gui_events import emit_event
from .output_names import create_directory, run_label


def prepare_project(validated):
    """Write a unique prepared-only task plan, not a completed-run manifest."""
    data = validated["data"]
    if any(row.get("auto_fit", False) for row in data["parameters"]):
        raise ProjectError("Automatic parameters are not fitted yet; run the model command first")
    compact = data['project'].get('compact_output', False)
    run_dir = create_directory(validated["output_root"] / "runs", 'run' if compact else run_label(data))
    run_id = run_dir.name
    validated["product_dir"].mkdir(parents=True, exist_ok=True)
    tasks = []
    backend = data["backend"]
    for baseline in data["baselines"]:
        coordinate(baseline.get("pos"), baseline["name"] + ".pos")
        coordinate(baseline.get("posRef"), baseline["name"] + ".posRef")

    def task(identifier, text, dependencies, parameter=None):
        conf = run_dir / "conf" / (identifier + ".conf")
        conf.parent.mkdir(exist_ok=True)
        conf.write_text(text, encoding="utf-8")
        tasks.append({"id": identifier, "state": "prepared", "depends_on": dependencies,
                      "work_name": f"task_{len(tasks) + 1:03d}",
                      "configuration": str(conf),
                      "configuration_sha256": hashlib.sha256(text.encode()).hexdigest(),
                      "timeout_seconds": backend.get("timeout_seconds", 3600),
                      "argv": [backend.get("executable", "LSCMM"), "-cf", str(conf)]})
        if parameter is not None:
            tasks[-1]["parameter_key"] = "|".join([parameter["baseline"].upper(), parameter["system"],
                                                    str(parameter["frequency"]), parameter["method"]])

    for b in data["baselines"]:
        for system in data["project"]["systems"]:
            for frequency in data["project"]["frequencies"]:
                rows = [p for p in data["parameters"] if (p["baseline"], p["system"], p["frequency"]) == (b["name"], system, frequency)]
                if not rows:
                    continue  # Do not synthesize parameter-matrix rows.
                prefix = f"{b['name']}_{system}_F{frequency}"
                shared = run_dir / b["name"] / system / f"F{frequency}" / "training_sdr"
                common = backend_settings(validated, system, frequency)
                groups = validated["pairs"][b["name"]]
                train_days = sorted({p["date"] for p in groups["training"]})
                dependencies = []
                trained = validated.get("training_models", {}).get((b["name"], system, frequency))
                if trained:
                    shared_samples = Path(trained["samples_dir"])
                else:
                    shared_samples = shared / SYSTEM_FOLDERS[system]
                    for day in train_days:
                        identifier = prefix + ("_" + day if len(train_days) > 1 else "") + "_sdr"
                        pairs = [p for p in groups["training"] if p["date"] == day]
                        task(identifier, configuration(common, baseline_for_day(b, day), pairs, "sdr", shared), [])
                        dependencies.append(identifier)
                evaluation_days = sorted({p["date"] for p in groups["evaluation"]})
                for row in rows:
                    for day in evaluation_days:
                        pairs = [p for p in groups["evaluation"] if p["date"] == day]
                        for mode in ("ddrRem", "ddrRemPos"):
                            out = run_dir / b["name"] / system / f"F{frequency}" / day / row["method"] / mode
                            text = configuration(common, baseline_for_day(b, day), pairs, mode, out,
                                                 row, shared_samples)
                            identifier = prefix + ("_" + day if len(evaluation_days) > 1 else "") + "_" + row["method"] + "_" + mode
                            task(identifier, text, dependencies, row)
    manifest = {"schema_version": 1, "run_id": run_id, "state": "prepared_only",
                "product_dir": str(validated["product_dir"]), "project": str(validated["project_path"]),
                "project_sha256": checksum(validated["project_path"]),
                "coordinate_sources": {b["name"]: b["coordinate_sources"] for b in data["baselines"]},
                "pairs": validated["pairs"], "skipped": validated["skipped"],
                "warnings": validated["warnings"], "tasks": tasks}
    if validated.get("model_run_manifest"):
        manifest["model_run_manifest"] = validated["model_run_manifest"]
        from .model_provenance import collect_model_inputs
        manifest["model_inputs"] = collect_model_inputs(validated["model_run_manifest"])
    (run_dir / "run_manifest.json").write_text(json_text(manifest), encoding="utf-8")
    (run_dir / "effective_config.json").write_text(json_text(data), encoding="utf-8")
    for key, filename in (("products_manifest", "products_manifest.json"), ("coordinates_manifest", "coordinates.json")):
        if key in validated:
            (run_dir / filename).write_text(json_text(validated[key]), encoding="utf-8")
    emit_event("run_prepared", run_directory=str(run_dir))
    return run_dir

