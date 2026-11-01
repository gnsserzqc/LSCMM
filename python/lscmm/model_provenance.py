"""Keep correction resumes tied to the training artifacts that produced parameters."""
import json
from pathlib import Path

from .backend_runner import run_backend
from .products import checksum
from .project import ProjectError
from .task_inputs import read_configuration, snapshot


def tracked_backend(executable, configuration, work_dir, log_path, **kwargs):
    values, _ = read_configuration(configuration)
    before = snapshot(configuration, executable) if values["mode"] == "sdr" else None
    result = run_backend(executable, configuration, work_dir, log_path, **kwargs)
    if before:
        if snapshot(configuration, executable)["signature"] != before["signature"]:
            raise ProjectError("Training inputs changed during SDR computation; start a new model run")
        result["inputs"] = before
    return result


def collect_model_inputs(summary_path):
    summary = json.loads(Path(summary_path).read_text(encoding="utf-8"))
    records, tasks = {}, []
    for group in summary["groups"]:
        manifest = Path(group["manifest"])
        model = json.loads(manifest.read_text(encoding="utf-8"))
        if model["state"] != "ready":
            raise ProjectError("Cannot execute corrections with an unfinished training map")
        sources = list(model["training_inputs"])
        sources.append({"path": model["backend"], "sha256": model["backend_sha256"]})
        for task in model["tasks"]:
            sources.extend(task.get("inputs", {}).get("files", []))
            if task.get("inputs"):
                tasks.append({"configuration": task["argv"][2], "executable": task["argv"][0],
                              "signature": task["inputs"]["signature"]})
        # Fits, raw/derived SDR, empirical tables and manifests remain immutable.
        sources.extend({"path": str(p), "sha256": checksum(p)}
                       for p in manifest.parent.rglob("*") if p.is_file())
        for record in sources:
            key = record["path"]
            if key in records and records[key]["sha256"] != record["sha256"]:
                raise ProjectError("Training inputs changed across model groups: " + key)
            records[key] = record
    pinned = {"files": list(records.values()), "tasks": tasks}
    verify_model_inputs(pinned)
    return pinned


def verify_model_inputs(records):
    if isinstance(records, dict):
        for task in records["tasks"]:
            if snapshot(task["configuration"], task["executable"])["signature"] != task["signature"]:
                raise ProjectError("Training inputs/directory membership changed; start a new pipeline")
        records = records["files"]
    for record in records:
        if not Path(record["path"]).is_file() or checksum(Path(record["path"])) != record["sha256"]:
            raise ProjectError("Training artifact/input changed; start a new pipeline: " + record["path"])
