"""Project validation, product/coordinate preparation and backend task plans.

Only explicit --resolve-inputs operations access the network or execute SPP.
The SDR/ECVF/correction pipeline itself is not executed by prepare.
"""
from __future__ import annotations

import calendar
from datetime import date, datetime, timedelta, timezone
import json
import math
from pathlib import Path
import re
from .output_names import create_directory, run_label

SYSTEM_FOLDERS = {"G": "GPS", "C": "BDS", "E": "GAL"}
METHODS = {"Grid", "SMA", "LSC", "WMA", "kriging"}
SHORT_NAME = re.compile(r"^([a-z0-9]{4})(\d{3})([a-z0-9])\.(\d{2})o$", re.I)


class ProjectError(ValueError):
    """A project error that the CLI can report without a traceback."""


def clean_value(value):
    text = str(value)
    if any(c in text for c in "\r\n#[];"):
        raise ProjectError(f"Unsupported conf value: {text!r}")
    return text


def resolve_path(value, base):
    if not isinstance(value, str) or not value.strip():
        raise ProjectError("Paths must be nonempty strings")
    path = Path(clean_value(value)).expanduser()
    return (base / path).resolve() if not path.is_absolute() else path.resolve()


def json_text(value):
    return json.dumps(value, ensure_ascii=False, indent=2, default=str) + "\n"


def mapping(value, label):
    if not isinstance(value, dict):
        raise ProjectError(f"{label} must be a mapping")
    return value


def nonempty_list(value, label):
    if not isinstance(value, list) or not value:
        raise ProjectError(f"{label} must be a nonempty list")
    return value


def number(value, label, allow_zero=False):
    if isinstance(value, bool):
        raise ProjectError(f"{label} must be numeric")
    result = float(value)
    if not math.isfinite(result) or result < 0 or (result == 0 and not allow_zero):
        raise ProjectError(f"{label} must be finite and {'nonnegative' if allow_zero else 'positive'}")
    return result


def coordinate(value, label):
    if not isinstance(value, list) or len(value) != 3:
        raise ProjectError(f"{label}: provide three XYZ values or use prepare --resolve-inputs")
    if any(isinstance(x, bool) for x in value):
        raise ProjectError(f"{label}: XYZ must be numeric")
    xyz = [float(x) for x in value]
    if not all(math.isfinite(x) for x in xyz) or all(x == 0 for x in xyz):
        raise ProjectError(f"{label}: invalid XYZ")
    return xyz


def load_project(path):
    path = Path(path).resolve()
    text = path.read_text(encoding="utf-8-sig")
    try:
        data = json.loads(text)  # JSON templates are valid YAML, too.
    except json.JSONDecodeError:
        try:
            import yaml
        except ImportError as exc:
            raise ProjectError("Install PyYAML to read YAML projects, or use the generated JSON-compatible template.") from exc
        try:
            data = yaml.safe_load(text)
        except yaml.YAMLError as exc:
            raise ProjectError(f"Invalid YAML: {exc}") from exc
    if not isinstance(data, dict) or type(data.get("schema_version")) is not int or data.get("schema_version") != 1:
        raise ProjectError("Expected a mapping with schema_version: 1")
    return path, data


def observation_interval(path, day):
    """Require known intervals so cross-day data cannot leak into evaluation.

    This first stage rejects files lacking either time field, rather than
    treating an unchecked file as a verified daily observation file.
    """
    times = {}
    ended = False
    with path.open(encoding="ascii", errors="replace") as stream:
        for index, line in enumerate(stream):
            if index > 2000:
                break
            label = line[60:].strip()
            if label == "END OF HEADER":
                ended = True
                break
            if label in {"TIME OF FIRST OBS", "TIME OF LAST OBS"}:
                fields = line[:60].split()
                if len(fields) < 6:
                    raise ProjectError(f"Invalid {label}: {path}")
                year, month, date_number, hour, minute = map(int, fields[:5])
                seconds = float(fields[5])
                if not math.isfinite(seconds) or not 0 <= seconds < 61:
                    raise ProjectError(f"Invalid observation second: {path}")
                times[label] = datetime(year, month, date_number, hour, minute) + timedelta(seconds=seconds)
    if not ended or len(times) != 2:
        raise ProjectError(f"First-stage preparation requires TIME OF FIRST/LAST OBS and END OF HEADER: {path}")
    first, last = times["TIME OF FIRST OBS"], times["TIME OF LAST OBS"]
    if first.date() != day or last < first or last.date() != day:
        raise ProjectError(f"Filename/header date mismatch or cross-day interval; split before preparing: {path}")
    return first, last


def scan_observations(directory, days, stations):
    if not directory.is_dir():
        raise ProjectError(f"Observation directory does not exist: {directory}")
    records = {}
    for path in sorted(directory.iterdir()):
        match = SHORT_NAME.fullmatch(path.name)
        if not path.is_file() or not match or match[1].upper() not in stations:
            continue
        short_year = int(match[4])
        year = (1900 if short_year >= 80 else 2000) + short_year
        day_number = int(match[2])
        if not 1 <= day_number <= (366 if calendar.isleap(year) else 365):
            raise ProjectError(f"Invalid day of year: {path.name}")
        day = date(year, 1, 1) + timedelta(days=day_number - 1)
        if day not in days:
            continue
        key = (match[1].upper(), day, match[3].lower())
        if key in records:
            raise ProjectError(f"Ambiguous station/date/session: {path.name}")
        # Defer header parsing until both stations exist. Unpaired input days
        # are skipped rather than making unused station files block the project.
        records[key] = {"path": path.resolve()}
    return records


def pair_observations(baselines, records, groups):
    pairs, skipped = {}, []
    for b in baselines:
        pairs[b["name"]] = {}
        for stage, days in groups.items():
            selected = []
            for day in sorted(days):
                sessions = sorted({k[2] for k in records if k[1] == day and k[0] in (b["rover"], b["reference"])})
                if not sessions:
                    skipped.append(f"{b['name']} {day}: both stations missing")
                for session in sessions:
                    rover = records.get((b["rover"], day, session))
                    reference = records.get((b["reference"], day, session))
                    reason = None
                    if not rover or not reference:
                        reason = "missing " + ("rover" if not rover else "reference")
                    else:
                        for record in (rover, reference):
                            if "first" not in record:
                                record["first"], record["last"] = observation_interval(record["path"], day)
                        if max(rover["first"], reference["first"]) > min(rover["last"], reference["last"]):
                            reason = "no common observation interval"
                    if reason:
                        skipped.append(f"{b['name']} {day}/{session}: {reason}")
                        continue
                    selected.append({"date": str(day), "session": session,
                                     "rover": rover["path"].name, "reference": reference["path"].name})
            if not selected:
                raise ProjectError(f"{b['name']}: no paired {stage} observations; " + "; ".join(skipped))
            pairs[b["name"]][stage] = selected
    return pairs, skipped


def validate_project(path, *, product_dir=None, cwd=None, allow_unresolved_inputs=False):
    project_path, data = load_project(path)
    base = project_path.parent
    settings = mapping(data.get("project"), "project")
    inputs = mapping(data.get("data"), "data")
    groups = {stage: {date.fromisoformat(str(x)) for x in nonempty_list(inputs.get(key), key)}
              for stage, key in (("training", "map_dates"), ("evaluation", "evaluation_dates"))}
    allow_overlap = inputs.get("allow_overlap", False)
    if type(allow_overlap) is not bool:
        raise ProjectError("data.allow_overlap must be boolean")
    overlap = groups["training"] & groups["evaluation"]
    if overlap and not allow_overlap:
        raise ProjectError("Training/evaluation dates overlap: " + ", ".join(map(str, sorted(overlap))))
    systems = nonempty_list(settings.get("systems"), "project.systems")
    if any(x not in SYSTEM_FOLDERS for x in systems) or len(set(systems)) != len(systems):
        raise ProjectError("Systems must be unique entries from G, C, E")
    frequencies = nonempty_list(settings.get("frequencies"), "project.frequencies")
    if any(type(x) is not int or x < 0 for x in frequencies) or len(set(frequencies)) != len(frequencies):
        raise ProjectError("Frequencies must be unique nonnegative backend indices")
    products = mapping(data.get("products", {}), "products")
    product_value = product_dir if product_dir is not None else products.get("cache_dir", "product")
    product_directory = resolve_path(product_value, Path(cwd or Path.cwd()).resolve())
    obs_directory = resolve_path(inputs.get("obs_dir", "obs"), base)
    output_directory = resolve_path(settings.get("output_root", "output"), base)
    warnings = ["Validation does not execute SDR/ECVF, fitting or corrections; the selected command controls subsequent stages.",
                "Frequency indices are passed to C++; actual signal mapping remains owned by the backend."]
    if overlap:
        warnings.append("IN-SAMPLE TEST: dates overlap by explicit request.")
    baselines = nonempty_list(data.get("baselines"), "baselines")
    names, stations = set(), set()
    for b in baselines:
        mapping(b, "baseline")
        name = str(b.get("name", ""))
        if not re.fullmatch(r"[A-Za-z0-9_-]{1,64}", name) or name.upper() in names:
            raise ProjectError(f"Invalid or duplicate baseline name: {name}")
        names.add(name.upper())
        for role in ("rover", "reference"):
            station = str(b.get(role, "")).upper()
            if not re.fullmatch(r"[A-Z0-9]{4}", station):
                raise ProjectError(f"{name}.{role} must be a four-character station name")
            b[role] = station
            stations.add(station)
        if b["rover"] == b["reference"]:
            raise ProjectError(f"{name}: rover and reference must differ")
        for key in ("pos", "posRef"):
            b[key] = None if allow_unresolved_inputs and b.get(key) is None else coordinate(b.get(key), f"{name}.{key}")
        b["coordinate_sources"] = {role: "explicit" if b[key] is not None else "unresolved"
                                   for role, key in (("rover", "pos"), ("reference", "posRef"))}
    records = scan_observations(obs_directory, groups["training"] | groups["evaluation"], stations)
    pairs, skipped = pair_observations(baselines, records, groups)
    keys = set()
    for row in nonempty_list(data.get("parameters"), "parameters"):
        mapping(row, "parameter row")
        key = tuple(row.get(k) for k in ("baseline", "system", "frequency", "method"))
        if (key[0] not in {b["name"] for b in baselines} or key[1] not in systems or
                type(key[2]) is not int or key[2] not in frequencies or key[3] not in METHODS):
            raise ProjectError(f"Invalid parameter row: {key}")
        if key in keys:
            raise ProjectError(f"Duplicate parameter row: {key}")
        keys.add(key)
        row["ranges_rad"] = number(row.get("ranges_rad", 0.02), "ranges_rad")
        automatic = row.get("auto_fit", False)
        if type(automatic) is not bool:
            raise ProjectError("parameters.auto_fit must be boolean")
        if automatic and row["method"] not in {"LSC", "WMA", "kriging"}:
            raise ProjectError("Only LSC/WMA/kriging have automatic fit parameters")
        if row["method"] in {"LSC", "WMA"}:
            if not automatic:
                row["c0"] = number(row.get("c0"), "c0")
                row["d0"] = number(row.get("d0"), "d0")
            if row.get("covariance_function", "Markov") not in {"Gauss", "Markov", "Hirvonen"}:
                raise ProjectError("Unsupported covariance function")
        elif row["method"] == "kriging" and not automatic:
            for key_name in ("SemiVarC0", "SemiVarC", "SemiVara"):
                row[key_name] = number(row.get(key_name), key_name, key_name == "SemiVarC0")
    backend = mapping(data.get("backend", {}), "backend")
    for key_name in ("sp3_dir", "ant_file"):
        if not backend.get(key_name) and not allow_unresolved_inputs:
            raise ProjectError(f"backend.{key_name} is required or use prepare --resolve-inputs")
    if type(backend.get("use_clk", False)) is not bool:
        raise ProjectError("backend.use_clk must be boolean")
    for key_name in ("sp3_dir", "ant_file", "clk_dir", "nav_dir", "executable"):
        if backend.get(key_name):
            backend[key_name] = str(resolve_path(backend[key_name], base))
    if backend.get("use_clk", False) and not backend.get("clk_dir") and not allow_unresolved_inputs:
        raise ProjectError("backend.clk_dir is required when use_clk is true")
    elevation = float(backend.get("elevation_cutoff", 7))
    if not math.isfinite(elevation) or not 0 <= elevation < 90:
        raise ProjectError("backend.elevation_cutoff must be in [0, 90)")
    backend["elevation_cutoff"] = elevation
    data["backend"] = backend
    # A saved effective configuration must not change path meaning when moved
    # into the run directory or subsequently inspected by another process.
    settings["output_root"] = str(output_directory)
    inputs["obs_dir"] = str(obs_directory)
    products["cache_dir"] = str(product_directory)
    data["products"] = products
    return {"project_path": project_path, "data": data, "product_dir": product_directory,
            "obs_dir": obs_directory, "output_root": output_directory,
            "pairs": pairs, "skipped": skipped, "warnings": warnings}


def configuration(*args, **kwargs):
    from .configuration import configuration as write_configuration
    return write_configuration(*args, **kwargs)


def baseline_for_day(*args, **kwargs):
    from .configuration import baseline_for_day as select_baseline
    return select_baseline(*args, **kwargs)


def backend_settings(*args, **kwargs):
    from .configuration import backend_settings as select_settings
    return select_settings(*args, **kwargs)


def prepare_project(validated):
    from .task_plan import prepare_project as write_plan
    return write_plan(validated)


def resolve_inputs(validated, *, products_only=False, notify=None):
    """Resolve external inputs explicitly, keeping failure provenance on disk."""
    from .products import acquire_products, atomic_json
    from .coordinates import resolve_coordinates
    folder = create_directory(validated["output_root"] / "input_preparation", run_label(validated['data']))
    try:
        acquire_products(validated, notify=notify)
        atomic_json(folder / "products_manifest.json", validated["products_manifest"])
        if not products_only:
            resolve_coordinates(validated, folder, notify=notify)
        atomic_json(folder / "input_state.json", {"state": "products_ready" if products_only else "inputs_ready"})
    except (OSError, ValueError, TypeError, KeyError, EOFError) as exc:
        atomic_json(folder / "input_state.json", {"state": "failed", "error": str(exc)})
        raise
    validated["input_preparation_dir"] = folder
    return folder
