"""Read-only GUI checks built on the same validator and backend capability API."""
import argparse
from pathlib import Path

from .backend_runner import read_capabilities
from .coordinates import locate_backend
from .gui_events import emit_event
from .project import load_project, validate_project


def inspect_project(path):
    source, document = load_project(path)
    emit_event("project_document", path=str(source), document=document)
    return 0


def check_project(arguments):
    parser = argparse.ArgumentParser(prog="lscmm-gui-check")
    parser.add_argument("project")
    parser.add_argument("--resolve-inputs", action="store_true")
    args = parser.parse_args(arguments)
    items = []

    def item(level, message):
        items.append({"level": level, "message": message})

    try:
        # This never downloads products, executes SPP, or starts an SDR solve.
        validated = validate_project(args.project, allow_unresolved_inputs=args.resolve_inputs)
        backend = locate_backend(validated)
        capabilities = read_capabilities(backend)
        if not capabilities.get("ecvf_file_prefix"):
            raise ValueError("Backend is stale: rebuild the current LSCMM project.")
        data = validated["data"]
        for row in data["parameters"]:
            supported = capabilities["systems"].get(row["system"], [])
            if not any(signal["index"] == row["frequency"] for signal in supported):
                raise ValueError(f"Unsupported signal: {row['system']} / index {row['frequency']}")
        item("ok", "Backend and selected G/C/E signals are supported.")
        for name, pairs in validated["pairs"].items():
            counts = {stage: len({pair['date'] for pair in records}) for stage, records in pairs.items()}
            item("ok", f"{name}: training {counts['training']} days; evaluation {counts['evaluation']} days.")
        for message in validated["skipped"]:
            item("warning", "Skipped: " + message)
        for baseline in data["baselines"]:
            for role, key in (("rover", "pos"), ("reference", "posRef")):
                value = baseline[key]
                item("ok" if value is not None else "pending",
                     f"{baseline['name']} / {role}: " +
                     (f"explicit XYZ {value}" if value is not None else "SINEX first; SPP fallback during input preparation."))
        for key in ("sp3_dir", "clk_dir", "nav_dir", "ant_file"):
            value = data["backend"].get(key)
            if not value:
                continue
            path = Path(value)
            valid = path.is_file() if key == "ant_file" else path.is_dir() and any(p.is_file() for p in path.iterdir())
            if not valid:
                raise ValueError(f"Local {key} is missing or empty: {path}")
        if args.resolve_inputs:
            mode = "offline cache/local products only" if data["products"].get("offline") else "cache/local products, then download missing products"
            item("pending", "Products: " + mode + "; content and coverage are verified during preparation.")
        else:
            item("warning", "Automatic input preparation disabled. Local product coverage is not certified by this check.")
        if data.get("fit", {}).get("allow_manual_fallback"):
            item("warning", "Manual fallback after fit failure is explicitly enabled in this project.")
        item("ok", f"{len(data['parameters'])} explicit parameter tasks; no missing combinations were synthesized.")
        emit_event("input_check", ok=True, items=items)
        return 0
    except (OSError, ValueError, TypeError, KeyError) as error:
        item("error", str(error))
        emit_event("input_check", ok=False, items=items)
        return 2
