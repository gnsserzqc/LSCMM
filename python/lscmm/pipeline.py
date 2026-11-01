"""Compose existing input/model preparation with the correction task scheduler."""
import json
from pathlib import Path

from .coordinates import locate_backend
from .modeling import build_models
from .model_provenance import tracked_backend
from .products import checksum
from .project import ProjectError
from .scheduler import execute_run


def run_pipeline(validated, *, jobs=4, notify=None):
    # Resolve the same executable once, including when it is not on PATH.
    validated["data"]["backend"]["executable"] = locate_backend(validated)
    summary_path = build_models(validated, runner=tracked_backend, notify=notify)
    summary = json.loads(Path(summary_path).read_text(encoding="utf-8"))
    folder = Path(summary["correction_run"])
    return folder, execute_run(folder, jobs=jobs, notify=notify)


def resume_pipeline(project_path, run_dir, *, jobs=4, notify=None):
    """Resume the saved model/parameter plan, never silently refit a changed project."""
    folder = Path(run_dir).resolve()
    plan = json.loads((folder / "run_manifest.json").read_text(encoding="utf-8"))
    if plan.get("project_sha256") != checksum(Path(project_path).resolve()):
        raise ProjectError("Project changed since preparation; start a new pipeline instead of resuming old parameters")
    return folder, execute_run(folder, jobs=jobs, resume=True, notify=notify)
