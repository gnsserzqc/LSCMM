"""Describe generated tasks and fingerprint the inputs actually read by C++."""
import hashlib
import json
from pathlib import Path
import shutil

from .products import checksum
from .project import KRIGING_DISABLED, ProjectError, SYSTEM_FOLDERS


def read_configuration(path):
    values, baseline = {}, None
    for line in Path(path).read_text(encoding="utf-8-sig").splitlines():
        line = line.split("#", 1)[0].strip()
        if line.startswith("[") and line.endswith("]"):
            if baseline is not None:
                raise ProjectError("Execution requires a single-baseline generated configuration")
            baseline = line[1:-1]
        elif "=" in line:
            key, value = line.split("=", 1)
            key = key.strip().lower()
            if key in values:
                raise ProjectError("Duplicate configuration key: " + key)
            values[key] = value.strip()
    if not baseline:
        raise ProjectError("Configuration has no baseline")
    return values, baseline


def describe_task(configuration):
    values, baseline = read_configuration(configuration)
    mode = values["mode"]
    if mode not in {"sdr", "ddrRem", "ddrRemPos"}:
        raise ProjectError("Execution supports prepared SDR and correction tasks only")
    root = Path(values["outdir"])
    if not root.is_absolute():
        raise ProjectError("Generated task output directory must be absolute")
    folder = root / SYSTEM_FOLDERS[values["sys"]]
    if mode != "sdr":
        method = values["method"]
        if method.lower() == "kriging":
            raise ProjectError(KRIGING_DISABLED)
        folder /= method + ("_" + values["cvfunc"] if method in {"LSC", "WMA"} else "")
        keys = ["d0s", "ranges"] if method in {"LSC", "WMA"} else ["ranges"] if method == "SMA" else []
        for key in keys:
            if len(values[key].split()) != 1:
                raise ProjectError("Execution requires one parameter value per matrix row")
            folder /= values[key]
    rover, reference = values["roverfile"].split(), values["referfile"].split()
    if not rover or len(rover) != len(reference):
        raise ProjectError("Unpaired observation files in generated configuration")
    outputs = [folder / f"{baseline.upper()}_{r}_{s}.out" for r, s in zip(rover, reference)]
    return values, root, outputs


def executable_path(name):
    found = shutil.which(str(name))
    path = Path(found or name).resolve()
    if not path.is_file():
        raise ProjectError("Backend executable not found: " + str(name))
    return path


def snapshot(configuration, executable):
    """Hash content, not just mtimes, so resume cannot accept stale results."""
    values, _, _ = describe_task(configuration)
    paths = {executable_path(executable), Path(configuration).resolve()}
    observation_root = Path(values["obsdir"])
    paths.update(observation_root / name for key in ("roverfile", "referfile") for name in values[key].split())
    paths.add(Path(values["antfile"]))
    directories = [values["sp3dir"]]
    if values.get("useclk", "false").lower() == "true":
        directories.append(values["clkdir"])
    if values.get("navdir"):
        directories.append(values["navdir"])
    if values["mode"] != "sdr":
        directories.append(values["sdrdir"])
    for name in directories:
        folder = Path(name)
        if not folder.is_absolute() or not folder.is_dir():
            raise ProjectError("Missing/nonabsolute task input directory: " + str(folder))
        files = sorted(p for p in folder.rglob("*") if p.is_file())
        if not files:
            raise ProjectError("Empty task input directory: " + str(folder))
        paths.update(files)
    records = []
    for path in sorted(paths, key=str):
        if not path.is_absolute() or not path.is_file():
            raise ProjectError("Missing/nonabsolute task input: " + str(path))
        records.append({"path": str(path.resolve()), "sha256": checksum(path)})
    signature = hashlib.sha256(json.dumps(records, sort_keys=True).encode()).hexdigest()
    return {"signature": signature, "files": records}
