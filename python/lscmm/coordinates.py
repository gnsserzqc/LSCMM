"""Station coordinates from explicit XYZ, weekly SINEX and the C++ SPP mode."""
from __future__ import annotations

from datetime import date, datetime, timedelta
import gzip
import hashlib
import json
import math
from pathlib import Path
import shutil
import statistics
import subprocess
from uuid import uuid4

from .products import ProductCache, atomic_json, checksum, weekly_sinex_request
from .project import ProjectError, clean_value, coordinate, mapping, resolve_path


def sinex_epoch(value):
    if value == "00:000:00000":
        return None
    year, day_number, seconds = map(int, value.split(":"))
    year += 1900 if year >= 80 else 2000
    result = datetime(year, 1, 1) + timedelta(days=day_number - 1, seconds=seconds)
    if day_number < 1 or result.year != year or not 0 <= seconds < 86401:
        raise ProjectError("Invalid SINEX epoch")
    return result


def solution_number(text):
    return str(int(text)) if text.isdigit() else text


def sinex_coordinate(path, station, day, *, domes=None, propagate_velocity=True):
    """Read station/point/solution groups without silently selecting an ambiguity."""
    path = Path(path)
    opener = gzip.open if path.suffix.lower() == ".gz" else open
    values, sites, spans = {}, {}, {}
    block = ""
    with opener(path, "rt", encoding="ascii", errors="strict") as stream:
        if not stream.readline().startswith("%=SNX"):
            raise ProjectError(f"Invalid SINEX file: {path}")
        for line in stream:
            if line.startswith("+"):
                block = line[1:].split()[0]
                continue
            if line.startswith("-"):
                block = ""
                continue
            if not line.strip() or line.startswith(("*", "%")):
                continue
            fields = line.split()
            if block == "SITE/ID" and len(fields) >= 3:
                sites[(fields[0].upper(), fields[1])] = fields[2]
            elif block == "SOLUTION/EPOCHS" and len(fields) >= 7:
                spans[(fields[0].upper(), fields[1], solution_number(fields[2]))] = (
                    sinex_epoch(fields[4]), sinex_epoch(fields[5]))
            elif block == "SOLUTION/ESTIMATE" and len(fields) >= 10:
                kind, code, point, solution, reference, unit = fields[1:7]
                if code.upper() != station.upper() or kind not in {"STAX", "STAY", "STAZ", "VELX", "VELY", "VELZ"}:
                    continue
                if unit not in ({"m"} if kind.startswith("STA") else {"m/y", "m/yr"}):
                    raise ProjectError(f"Unsupported SINEX unit {unit}: {path}")
                value = float(fields[8].replace("D", "E").replace("d", "e"))
                if not math.isfinite(value):
                    raise ProjectError(f"Nonfinite SINEX estimate: {path}")
                key = (code.upper(), point, solution_number(solution), reference)
                group = values.setdefault(key, {})
                if kind in group:
                    raise ProjectError(f"Duplicate SINEX estimate: {path}")
                group[kind] = value
    candidates = []
    for key, group in values.items():
        if not all(k in group for k in ("STAX", "STAY", "STAZ")):
            continue
        if domes and sites.get(key[:2]) != domes:
            continue
        candidates.append((key, group))
    if len(candidates) > 1:
        start = datetime.combine(date.fromisoformat(str(day)), datetime.min.time())
        end = start + timedelta(days=1)
        candidates = [(key, group) for key, group in candidates
                      if key[:3] in spans and (spans[key[:3]][0] is None or spans[key[:3]][0] < end)
                      and (spans[key[:3]][1] is None or spans[key[:3]][1] >= start)]
    if len(candidates) != 1:
        raise ProjectError(f"SINEX station {station} is missing or ambiguous for {day}: {path}")
    key, group = candidates[0]
    reference = sinex_epoch(key[3])
    if reference is None:
        raise ProjectError(f"Undefined SINEX reference epoch: {path}")
    target = datetime.combine(date.fromisoformat(str(day)), datetime.min.time()) + timedelta(hours=12)
    xyz = [group[k] for k in ("STAX", "STAY", "STAZ")]
    velocity_available = all(k in group for k in ("VELX", "VELY", "VELZ"))
    propagated = bool(propagate_velocity and velocity_available)
    if propagated:
        elapsed_years = (target - reference).total_seconds() / (365.25 * 86400)
        xyz = [x + group[k] * elapsed_years for x, k in zip(xyz, ("VELX", "VELY", "VELZ"))]
    return {"xyz": coordinate(xyz, station), "source": "sinex", "station": station,
            "source_file": str(path.resolve()), "sha256": checksum(path),
            "domes": sites.get(key[:2]), "point": key[1], "solution": key[2],
            "reference_epoch": reference.isoformat(), "target_epoch": target.isoformat(),
            "coordinate_epoch": (target if propagated else reference).isoformat(),
            "velocity_available": velocity_available, "propagated": propagated,
            "frame": "unknown"}


def locate_backend(validated):
    configured = validated["data"]["backend"].get("executable")
    if configured:
        path = Path(configured)
        if not path.is_file():
            raise ProjectError(f"Backend executable does not exist: {path}")
        return str(path.resolve())
    # Resolve against the package location, never the process working directory.
    root = Path(__file__).resolve().parents[2]
    folders = [root / "bin", root / "LSCMM" / "app", root,
               root / "build" / "LSCMM" / "app", root / "build" / "bin"]
    if (root / "python" / "lscmm").is_dir():
        folders.extend([root.parent / "build-verify" / "LSCMM" / "app",
                        root.parent / "build-verify" / "bin"])
    candidates = [folder / name for folder in folders for name in ("LSCMM.exe", "LSCMM")]
    for path in candidates:
        if path.is_file():
            return str(path.resolve())
    found = shutil.which("LSCMM")
    if found:
        return found
    raise ProjectError("LSCMM backend not found. Set --backend/backend.executable, place it in "
                       "<project>/bin, or add it to PATH. Checked: " + "; ".join(map(str, candidates)))


def read_spp_positions(paths):
    positions = []
    epochs = set()
    for path in paths:
        with Path(path).open(encoding="utf-8", errors="replace") as stream:
            for line in stream:
                fields = line.split()
                if len(fields) != 4:
                    continue
                try:
                    mjd, x, y, z = map(float, fields)
                except ValueError:
                    continue
                norm = math.sqrt(x*x + y*y + z*z)
                # This is a physical invalid-output check, not an accuracy gate.
                if not all(math.isfinite(v) for v in (mjd, x, y, z)) or not 1e6 < norm < 1e8:
                    continue
                if mjd not in epochs:
                    epochs.add(mjd)
                    positions.append([x, y, z])
    if not positions:
        raise ProjectError("C++ SPP returned no usable XYZ epochs")
    xyz = [statistics.median(p[i] for p in positions) for i in range(3)]
    scatter = [statistics.stdev(p[i] for p in positions) if len(positions) > 1 else None for i in range(3)]
    return {"xyz": xyz, "epoch_count": len(positions), "coordinate_scatter_m": scatter,
            "estimator": "componentwise_median", "residual_rms_m": None}


def run_spp(validated, station, day, files, work_root, notify=None):
    options = mapping(validated["data"].get("coordinates", {}), "coordinates")
    backend = validated["data"]["backend"]
    system = options.get("spp_system", validated["data"]["project"]["systems"][0])
    frequency = options.get("spp_frequency", 0)
    if system not in validated["data"]["project"]["systems"] or type(frequency) is not int or frequency < 0:
        raise ProjectError("Invalid coordinates.spp_system/spp_frequency")
    executable = locate_backend(validated)
    folder = Path(work_root) / (station + "_" + str(day) + "_" + uuid4().hex[:8])
    folder.mkdir(parents=True)
    output = folder / "output"
    output.mkdir()
    values = {"mode": "spp", "sp3Dir": backend["sp3_dir"], "antFile": backend["ant_file"],
              "useClk": str(backend.get("use_clk", False)).lower(), "obsDir": str(validated["obs_dir"]),
              "outDir": str(output), "sys": system, "sysFreq": frequency,
              "elCut": backend.get("elevation_cutoff", 7)}
    for source, dest in (("clk_dir", "clkDir"), ("nav_dir", "navDir")):
        if backend.get(source):
            values[dest] = backend[source]
    # These zero placeholders satisfy the existing SPP conf reader only; they
    # are never accepted as resolved coordinates or passed to correction tasks.
    text = "\n".join(f"{key} = {clean_value(value)}" for key, value in values.items())
    text += (f"\n\n[{station}]\nroverFile = {' '.join(files)}\nreferFile = {' '.join(files)}\n"
             "pos = 0 0 0\nposRef = 0 0 0\n")
    conf = folder / "spp.conf"
    conf.write_text(text, encoding="utf-8")
    command = [executable, "-cf", str(conf)]
    timeout = float(options.get("spp_timeout_seconds", 600))
    if not 0 < timeout <= 86400:
        raise ProjectError("Invalid SPP timeout")
    if notify:
        notify(f"C++ SPP fallback: {station} {day}")
    creation_flags = subprocess.CREATE_NO_WINDOW if hasattr(subprocess, "CREATE_NO_WINDOW") else 0
    try:
        with (folder / "backend.log").open("wb") as log:
            result = subprocess.run(command, cwd=folder, stdout=log, stderr=subprocess.STDOUT,
                                    timeout=timeout, check=False, creationflags=creation_flags)
    except subprocess.TimeoutExpired as exc:
        raise ProjectError(f"SPP timed out; see {folder / 'backend.log'}") from exc
    if result.returncode != 0:
        raise ProjectError(f"C++ SPP failed ({result.returncode}); see {folder / 'backend.log'}")
    paths = [output / {"G": "GPS", "C": "BDS", "E": "GAL"}[system] / ("spp_" + Path(f).stem + ".out") for f in files]
    if not all(path.is_file() for path in paths):
        raise ProjectError(f"SPP output files missing; see {folder / 'backend.log'}")
    record = read_spp_positions(paths)
    record.update(source="spp", station=station, observation_files=files, date=str(day),
                  system=system, frequency=frequency, command=command, log=str(folder / "backend.log"),
                  coordinate_epoch=str(day), frame="unknown", navigation_loaded=bool(backend.get("nav_dir")))
    return record


def resolve_coordinates(validated, work_root, notify=None, spp_runner=None):
    data = validated["data"]
    options = mapping(data.get("coordinates", {}), "coordinates")
    source = options.get("source", "auto")
    if source not in {"auto", "explicit", "sinex", "spp"}:
        raise ProjectError("coordinates.source must be auto, explicit, sinex or spp")
    propagate = options.get("propagate_velocity", True)
    if type(propagate) is not bool:
        raise ProjectError("propagate_velocity must be boolean")
    products = data.get("products", {})
    cache = ProductCache(validated["product_dir"], offline=products.get("offline", False),
                         timeout=products.get("timeout_seconds", 30), notify=notify)
    files = options.get("sinex_files", [])
    if not isinstance(files, list):
        raise ProjectError("coordinates.sinex_files must be a list")
    if "sinex_urls" in options and (not isinstance(options["sinex_urls"], list)
                                    or not all(isinstance(url, str) for url in options["sinex_urls"])):
        raise ProjectError("coordinates.sinex_urls must be a list of URL templates")
    local = [resolve_path(value, validated["project_path"].parent) for value in files]
    downloaded, shared = {}, {}
    result = {"schema_version": 1, "baselines": {}}
    for b in data["baselines"]:
        records = {}
        all_pairs = validated["pairs"][b["name"]]
        days = sorted({p["date"] for group in all_pairs.values() for p in group})
        for day in days:
            roles = {}
            for role, key in (("rover", "pos"), ("reference", "posRef")):
                station = b[role]
                if b.get(key) is not None:
                    roles[role] = {"xyz": coordinate(b[key], station), "source": "explicit",
                                   "station": station, "date": day, "frame": b.get("coordinate_frame", "unknown")}
                    continue
                if source == "explicit":
                    raise ProjectError(f"Explicit coordinate missing: {b['name']}.{key}")
                domes = b.get(role + "_domes")
                identity = (station, day, domes)
                if identity in shared:
                    roles[role] = shared[identity]
                    continue
                attempts, record = [], None
                request = weekly_sinex_request(day)
                week = str((date.fromisoformat(day) - date(1980, 1, 6)).days // 7)
                cached = sorted((validated["product_dir"] / "coordinates" / week).glob("*.snx"))
                cached += sorted((validated["product_dir"] / "coordinates" / week).glob("*.SNX"))
                if source in {"auto", "sinex"}:
                    for path in local + cached:
                        try:
                            if path in cached:
                                identity_hash = hashlib.sha256(str(path).encode()).hexdigest()
                                metadata = cache.root / ".metadata" / (identity_hash + ".json")
                                if metadata.exists() and json.loads(metadata.read_text())["sha256"] != checksum(path):
                                    raise ProjectError("Cached SINEX checksum changed")
                            record = sinex_coordinate(path, station, day, domes=domes, propagate_velocity=propagate)
                            break
                        except (OSError, ValueError, EOFError) as exc:
                            attempts.append(f"{path.name}: {exc}")
                    if record is None:
                        if week not in downloaded:
                            try:
                                # Custom URL templates can point at an authorized
                                # mirror without changing the coordinate resolver.
                                if options.get("sinex_urls"):
                                    from .products import date_fields
                                    fields = date_fields(request["date"])
                                    fields["filename"] = request["name"]
                                    request["urls"] = [u.format(**fields) for u in options["sinex_urls"]]
                                downloaded[week] = cache.obtain(request)
                            except (OSError, ValueError, EOFError) as exc:
                                downloaded[week] = str(exc)
                        item = downloaded[week]
                        if isinstance(item, dict):
                            try:
                                record = sinex_coordinate(item["path"], station, day, domes=domes, propagate_velocity=propagate)
                            except (OSError, ValueError) as exc:
                                attempts.append(str(exc))
                        else:
                            attempts.append(item)
                if record is None and source in {"auto", "spp"}:
                    observation_files = sorted({p[role] for group in all_pairs.values() for p in group if p["date"] == day})
                    record = (spp_runner or run_spp)(validated, station, day, observation_files, work_root, notify)
                if record is None:
                    raise ProjectError(f"No coordinates for {station} {day}: " + "; ".join(attempts))
                record["attempts"] = attempts
                shared[identity] = record
                roles[role] = record
            records[day] = roles
        b["coordinate_records"] = records
        # Compatibility fields refer to the first date only. Preparation below
        # explicitly selects the records for each task's observation date.
        first = records[days[0]]
        b["pos"], b["posRef"] = first["rover"]["xyz"], first["reference"]["xyz"]
        b["coordinate_sources"] = {r: first[r]["source"] for r in ("rover", "reference")}
        result["baselines"][b["name"]] = records
    atomic_json(Path(work_root) / "coordinates.json", result)
    validated["coordinates_manifest"] = result
    return result
