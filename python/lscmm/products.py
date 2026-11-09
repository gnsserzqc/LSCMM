"""Typed product downloads, integrity checks and isolated backend input sets.

Archive URLs are replaceable recipes. No authentication page or partial download
is accepted as a GNSS product, and offline mode never falls back to the network.
"""
from __future__ import annotations

from contextlib import contextmanager
from datetime import date, datetime, timedelta
import gzip
import hashlib
import json
import os
from pathlib import Path
import shutil
import statistics
import time
import urllib.parse
import urllib.request
from .output_names import temporary_file

from .project import ProjectError, json_text, mapping
from .download_transport import open_with_retry, error_detail

MAX_BYTES = 512 * 1024 * 1024
ARCHIVES = ("https://igs.bkg.bund.de/root_ftp/IGS/products",
            "https://cddis.nasa.gov/archive/gnss/products")
WHU_HOSTS = {"igs.gnsswhu.cn", "www.igs.gnsswhu.cn"}


def whu_urls(path):
    """WHU's documented public archive also exposes FTP/HTTP, without secrets."""
    return [f"ftp://igs.gnsswhu.cn/{path}"]


def checksum(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def atomic_json(path, value):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = temporary_file(path.parent, path.name, '.tmp')
    try:
        temporary.write_text(json_text(value), encoding="utf-8")
        os.replace(temporary, path)
    finally:
        temporary.unlink(missing_ok=True)


def date_fields(day):
    day = date.fromisoformat(str(day))
    week = (day - date(1980, 1, 6)).days // 7
    return {"year": f"{day.year:04}", "doy": f"{day.timetuple().tm_yday:03}",
            "gps_week": str(week), "date": day.isoformat()}


def weekly_sinex_request(day):
    day = date.fromisoformat(str(day))
    week = (day - date(1980, 1, 6)).days // 7
    sunday = date(1980, 1, 6) + timedelta(weeks=week)
    if week >= 2238:
        name = f"IGS0OPSSNX_{sunday.year}{sunday.timetuple().tm_yday:03}0000_07D_07D_SOL.SNX.gz"
    else:
        name = f"igs{sunday.year % 100:02}P{week:04}.snx.Z"
    return {"kind": "sinex", "name": name, "date": str(sunday),
            "urls": whu_urls(f"pub/gps/products/{week}/{name}")}


def epoch(fields):
    if len(fields) < 6:
        raise ProjectError("Incomplete product epoch")
    year, month, day, hour, minute = map(int, fields[:5])
    second = float(fields[5])
    if not 0 <= second < 61:
        raise ProjectError("Invalid product epoch")
    return datetime(year, month, day, hour, minute) + timedelta(seconds=second)


def inspect_product(path, kind):
    """Reject wrong types/HTML and extract observed coverage, not filename claims."""
    path = Path(path)
    if not path.is_file() or not 0 < path.stat().st_size <= MAX_BYTES:
        raise ProjectError(f"Missing, empty or oversized {kind}: {path}")
    with path.open(encoding="ascii", errors="replace") as stream:
        first = stream.readline()
        if "<html" in first.lower() or "<!doctype" in first.lower():
            raise ProjectError(f"Authentication/error HTML received instead of {kind}")
        if kind == "sp3" and not first.startswith("#"):
            raise ProjectError(f"Invalid SP3 header: {path}")
        if kind in {"clk", "nav"} and "RINEX VERSION / TYPE" not in first:
            raise ProjectError(f"Invalid RINEX {kind} header: {path}")
        if kind == "atx" and "ANTEX VERSION / SYST" not in first:
            raise ProjectError(f"Invalid ANTEX header: {path}")
        if kind == "sinex" and not first.startswith("%=SNX"):
            raise ProjectError(f"Invalid SINEX header: {path}")
        if kind not in {"sp3", "clk", "nav", "atx", "sinex"}:
            raise ProjectError(f"Unsupported product kind: {kind}")
        if kind == "nav" and "NAV" not in first[:60].upper():
            raise ProjectError(f"Not a navigation RINEX file: {path}")
        times, systems, markers = [], set(), set()
        system_times, current_epoch = {}, None
        for line in stream:
            if kind == "sp3":
                if line.startswith("*"):
                    current_epoch = epoch(line[1:].split())
                    times.append(current_epoch)
                elif line.startswith("P") and len(line) >= 4 and line[1] in "GCE":
                    fields = line[4:].split()
                    if len(fields) < 3:
                        raise ProjectError("Incomplete SP3 position record")
                    xyz = [float(value) for value in fields[:3]]
                    if current_epoch is not None and all(abs(v) < 999999 for v in xyz) and any(v != 0 for v in xyz):
                        systems.add(line[1])
                        system_times.setdefault(line[1], set()).add(current_epoch)
            elif kind == "clk" and line.startswith("AS "):
                fields = line.split()
                times.append(epoch(fields[2:8]))
            elif kind == "atx" and "START OF ANTENNA" in line:
                markers.add("antenna")
            elif kind == "nav" and line.strip() and "END OF HEADER" in line:
                markers.add("header_end")
            elif kind == "sinex":
                if line.startswith("+SOLUTION/ESTIMATE"):
                    markers.add("estimate")
                elif line.startswith(("%ENDSNX", "%ENDSINX")):
                    markers.add("end")
        result = {"kind": kind}
        if kind in {"sp3", "clk"}:
            times = sorted(set(times))
            if len(times) < 2 or (kind == "sp3" and not systems):
                raise ProjectError(f"Insufficient {kind} epoch/data records: {path}")
            result.update(start=times[0].isoformat(), end=times[-1].isoformat(),
                          interval_seconds=statistics.median((b - a).total_seconds() for a, b in zip(times, times[1:])),
                          max_gap_seconds=max((b - a).total_seconds() for a, b in zip(times, times[1:])),
                          systems=sorted(systems))
            if kind == "sp3":
                result["coverage_by_system"] = {}
                for system, observed in system_times.items():
                    observed = sorted(observed)
                    if len(observed) >= 2:
                        result["coverage_by_system"][system] = {
                            "start": observed[0].isoformat(), "end": observed[-1].isoformat(),
                            "interval_seconds": statistics.median((b-a).total_seconds() for a, b in zip(observed, observed[1:])),
                            "max_gap_seconds": max((b-a).total_seconds() for a, b in zip(observed, observed[1:]))}
        elif (kind == "atx" and "antenna" not in markers or
              kind == "nav" and "header_end" not in markers or
              kind == "sinex" and markers != {"estimate", "end"}):
            raise ProjectError(f"Incomplete {kind}: {path}")
        return result


def copy_limited(source, destination):
    total = 0
    while True:
        block = source.read(1024 * 1024)
        if not block:
            break
        total += len(block)
        if total > MAX_BYTES:
            raise ProjectError("Product exceeds the size limit")
        destination.write(block)


def safe_url(url):
    parsed = urllib.parse.urlsplit(url)
    if parsed.username or parsed.password:
        raise ProjectError("Do not put credentials in product URLs")
    public_whu = (parsed.scheme == "ftp" and parsed.hostname in
                  (WHU_HOSTS | {"ftp.aiub.unibe.ch", "igs.ign.fr"}))
    local_test = parsed.scheme == "http" and parsed.hostname in {"127.0.0.1", "localhost", "::1"}
    if parsed.scheme != "https" and not (public_whu or local_test):
        raise ProjectError("Non-HTTPS transport is restricted to the public WHU archive and local tests")
    return url


def public_url(url):
    parsed = urllib.parse.urlsplit(url)
    return urllib.parse.urlunsplit((parsed.scheme, parsed.netloc.rsplit("@", 1)[-1], parsed.path, "", ""))


class ProductCache:
    def __init__(self, root, *, offline=False, timeout=30, notify=None):
        if type(offline) is not bool:
            raise ProjectError("products.offline must be boolean")
        self.root = Path(root).resolve()
        self.offline, self.timeout = offline, float(timeout)
        if not 0 < self.timeout <= 300:
            raise ProjectError("Product timeout must be in (0, 300]")
        self.notify = notify or (lambda message: None)

    @contextmanager
    def lock(self, key):
        path = self.root / ".locks" / (key + ".lock")
        path.parent.mkdir(parents=True, exist_ok=True)
        started = time.monotonic()
        while True:
            try:
                descriptor = os.open(path, os.O_CREAT | os.O_EXCL | os.O_WRONLY)
                os.close(descriptor)
                break
            except FileExistsError:
                if time.monotonic() - started >= min(self.timeout, 30):
                    raise ProjectError(f"Product cache is locked: {path}")
                time.sleep(0.1)
        try:
            yield
        finally:
            path.unlink(missing_ok=True)

    def obtain(self, request):
        kind, name = request["kind"], str(request["name"])
        if kind not in {"sp3", "clk", "nav", "atx", "sinex"}:
            raise ProjectError("Invalid product kind")
        if name in {"", ".", ".."} or Path(name).name != name or any(c in name for c in "/\\\r\n:"):
            raise ProjectError("Invalid product filename")
        day = date.fromisoformat(str(request["date"]))
        fields = date_fields(day)
        folder = (self.root / "coordinates" / fields["gps_week"] if kind == "sinex"
                  else self.root / fields["year"] / fields["doy"] / kind)
        decoded_name = name[:-3] if name.lower().endswith(".gz") else name[:-2] if name.endswith(".Z") else name
        target = folder / decoded_name
        key = hashlib.sha256(str(target).encode()).hexdigest()
        metadata_path = self.root / ".metadata" / (key + ".json")
        with self.lock(key):
            if target.exists():
                try:
                    info = inspect_product(target, kind)
                    digest = checksum(target)
                    previous = json.loads(metadata_path.read_text()) if metadata_path.exists() else {}
                    if previous and previous.get("sha256") != digest:
                        raise ProjectError("Cached product checksum changed")
                    if request.get("sha256") and request["sha256"].lower() != digest:
                        raise ProjectError("Cached product does not match the requested checksum")
                    return dict(previous, kind=kind, path=str(target), sha256=digest,
                                metadata=info, cached=True)
                except (OSError, ValueError, TypeError) as exc:
                    if self.offline:
                        raise ProjectError(f"Invalid offline cache {target.name}: {exc}") from exc
            if self.offline:
                raise ProjectError(f"Offline cache missing: {kind}/{name}")
            urls = request.get("urls", [])
            if not isinstance(urls, list) or not urls or not all(isinstance(url, str) for url in urls):
                raise ProjectError(f"No product URLs configured: {name}")
            errors = []
            folder.mkdir(parents=True, exist_ok=True)
            for url in urls:
                download = temporary_file(folder, name, '.download')
                unpacked = temporary_file(folder, name, '.unpacked')
                try:
                    safe_url(url)
                    self.notify(f"Downloading {kind}: {name} from {public_url(url)}")
                    req = urllib.request.Request(url, headers={"User-Agent": "LSCMM/0.2"})
                    with open_with_retry(req, timeout=self.timeout, notify=self.notify) as response:
                        safe_url(response.geturl())
                        with download.open("wb") as stream:
                            copy_limited(response, stream)
                    with download.open("rb") as downloaded_stream:
                        beginning = downloaded_stream.read(512).lower()
                    if b"<html" in beginning or b"<!doctype html" in beginning:
                        raise ProjectError("Source returned HTML/authentication page instead of a product")
                    if (name.lower().endswith(".gz") or
                            urllib.parse.urlsplit(url).path.lower().endswith(".gz")):
                        with gzip.open(download, "rb") as source, unpacked.open("wb") as output:
                            copy_limited(source, output)
                    elif name.endswith(".Z"):
                        try:
                            from unlzw3 import unlzw
                        except ImportError as exc:
                            raise ProjectError("Legacy .Z products require the unlzw3 package") from exc
                        if download.stat().st_size > 32 * 1024 * 1024:
                            raise ProjectError("Legacy .Z archive exceeds the decoding limit")
                        contents = unlzw(download.read_bytes())
                        if len(contents) > MAX_BYTES:
                            raise ProjectError("Decoded product exceeds the size limit")
                        unpacked.write_bytes(contents)
                    else:
                        os.replace(download, unpacked)
                    info = inspect_product(unpacked, kind)
                    digest = checksum(unpacked)
                    if request.get("sha256") and request["sha256"].lower() != digest:
                        raise ProjectError("Downloaded product checksum mismatch")
                    os.replace(unpacked, target)
                    record = {"kind": kind, "path": str(target), "sha256": digest,
                              "source": public_url(url), "metadata": info, "cached": False}
                    atomic_json(metadata_path, record)
                    return record
                except (OSError, ValueError, EOFError) as exc:
                    detail = str(exc) if isinstance(exc, ProjectError) else error_detail(exc)
                    self.notify(f"Source failed: {public_url(url)}: {detail}")
                    errors.append(f"{public_url(url)}: {detail}")
                finally:
                    download.unlink(missing_ok=True)
                    unpacked.unlink(missing_ok=True)
            raise ProjectError(f"All sources failed for {name}: " + "; ".join(errors))


def default_requests(day, *, use_clock=False, navigation=False, systems=("G",), provider="whu", solution="FIN"):
    f = date_fields(day)
    stamp = f["year"] + f["doy"] + "0000"
    if provider not in {"whu", "igs", "code"} or solution not in {"FIN", "RAP"}:
        raise ProjectError("products.provider must be whu/igs/code; solution must be FIN/RAP")
    multi_gnss = any(system in {"C", "E"} for system in systems)
    if provider == "whu":
        prefix, interval = "WUM0MGX" + solution, "05M"
        bases = whu_urls(f"pub/gps/products/mgex/{f['gps_week']}")
        bases += whu_urls(f"pub/gps/products/{f['gps_week']}")
        bases += whu_urls(f"pub/whu/MGEX/{f['gps_week']}")
        # Same WHU product identity; never silently substitute another solution.
    elif provider == "code":
        if solution != "FIN":
            raise ProjectError("The code provider recipe currently supports FIN only")
        prefix, interval = ("COD0MGXFIN", "05M") if multi_gnss else ("COD0OPSFIN", "05M")
        path = "CODE_MGEX/CODE" if multi_gnss else "CODE"
        bases = [f"ftp://ftp.aiub.unibe.ch/{path}/{f['year']}"]
    else:
        if multi_gnss:
            raise ProjectError("Use whu/code for G/C/E; the igs recipe is for GPS")
        prefix, interval = "IGS0OPS" + solution, "15M"
        bases = [f"{url}/{f['gps_week']}" for url in ARCHIVES]
    orbit = f"{prefix}_{stamp}_01D_{interval}_ORB.SP3.gz"
    result = [{"kind": "sp3", "date": str(day), "name": orbit,
               "urls": [f"{url}/{orbit}" for url in bases]}]
    if use_clock:
        clock = f"{prefix}_{stamp}_01D_30S_CLK.CLK.gz"
        result.append({"kind": "clk", "date": str(day), "name": clock,
                       "urls": [f"{url}/{clock}" for url in bases]})
    if navigation:
        name = f"BRDC00IGS_R_{stamp}_01D_MN.rnx.gz"
        result.append({"kind": "nav", "date": str(day), "name": name,
                       "urls": whu_urls(f"pub/gps/data/daily/{f['year']}/{f['doy']}/{f['year'][-2:]}p/{name}")})
    return result


def assert_coverage(records, kind, intervals, systems):
    files = [r for r in records if r["kind"] == kind]
    if not files:
        raise ProjectError(f"No {kind} products available")
    for system in systems if kind == "sp3" else [None]:
        spans = []
        for record in files:
            info = (record["metadata"].get("coverage_by_system", {}).get(system)
                    if system is not None else record["metadata"])
            if not info or info["max_gap_seconds"] > 9000:
                continue
            spans.append((datetime.fromisoformat(info["start"]), datetime.fromisoformat(info["end"]),
                          float(info["interval_seconds"])))
        spans.sort()
        merged = []
        for start, end, step in spans:
            if merged and start <= merged[-1][1] + timedelta(seconds=max(step, merged[-1][2]) * 1.5):
                merged[-1] = (merged[-1][0], max(end, merged[-1][1]), max(step, merged[-1][2]))
            else:
                merged.append((start, end, step))
        if any(not any(a <= start and b >= end for a, b, _ in merged) for start, end in intervals):
            raise ProjectError(f"{kind} coverage does not span the observation intervals for {system or 'clocks'}")


def stage_products(root, records):
    """Do not expose metadata/locks or compressed files to C++ getFiles()."""
    signature = hashlib.sha256(json.dumps(sorted((r["kind"], r["sha256"]) for r in records)).encode()).hexdigest()[:24]
    folder = Path(root) / "sets" / signature
    paths = {}
    for record in records:
        if record["kind"] == "sinex":
            continue
        kind = record["kind"]
        directory = folder / kind
        directory.mkdir(parents=True, exist_ok=True)
        source = Path(record["path"])
        target = directory / (record["sha256"][:12] + "_" + source.name)
        if not target.exists():
            temporary = temporary_file(target.parent, target.name, '.tmp')
            try:
                # Independent snapshots remain stable if a manually supplied
                # source file is later edited in place.
                shutil.copyfile(source, temporary)
                if checksum(temporary) != record["sha256"]:
                    raise ProjectError("Source product changed during staging")
                os.replace(temporary, target)
            finally:
                temporary.unlink(missing_ok=True)
        elif checksum(target) != record["sha256"]:
            raise ProjectError(f"Staged product was modified: {target}")
        paths[{"sp3": "sp3_dir", "clk": "clk_dir", "nav": "nav_dir", "atx": "ant_file"}[kind]] = str(target if kind == "atx" else directory)
    atomic_json(folder / "products_manifest.json", {"schema_version": 1, "records": records, "backend_paths": paths})
    return paths


def antenna_request(day, custom_url=None):
    """IGS official ANTEX sources and archive fallback, as used by PRIDE PPP-AR."""
    if custom_url:
        return {"kind": "atx", "name": Path(urllib.parse.urlsplit(custom_url).path).name,
                "date": str(day), "urls": [custom_url]}
    base = "https://files.igs.org/pub/station/general"
    # Cache one uncompressed filename regardless of the successful source.
    return {"kind": "atx", "name": "igs20.atx", "date": str(day),
            "urls": [f"{base}/igs20.atx", f"{base}/pcv_archive/igs20.atx",
                     f"{base}/pcv_archive/igs20.atx.gz"]}


def acquire_products(validated, notify=None):
    data = validated["data"]
    options = mapping(data.get("products", {}), "products")
    backend = data["backend"]
    cache = ProductCache(validated["product_dir"], offline=options.get("offline", False),
                         timeout=options.get("timeout_seconds", 30), notify=notify)
    records, supplied = [], set()
    for kind, key in (("sp3", "sp3_dir"), ("clk", "clk_dir"), ("nav", "nav_dir"), ("atx", "ant_file")):
        if kind == "clk" and not backend.get("use_clk", False):
            continue
        if not backend.get(key):
            continue
        path = Path(backend[key])
        candidates = sorted(p for p in path.iterdir() if p.is_file() and not p.name.startswith(".")) if path.is_dir() else [path]
        if not candidates:
            raise ProjectError(f"Explicit {key} contains no products: {path}")
        for file in candidates:
            records.append({"kind": kind, "path": str(file.resolve()), "sha256": checksum(file),
                            "source": "local", "metadata": inspect_product(file, kind), "cached": True})
        supplied.add(kind)
    days = sorted({date.fromisoformat(pair["date"]) for groups in validated["pairs"].values() for pairs in groups.values() for pair in pairs})
    padding = options.get("orbit_padding_days", 1)
    if type(padding) is not int or not 0 <= padding <= 3:
        raise ProjectError("orbit_padding_days must be between 0 and 3")
    requests = options.get("requests")
    if requests is None:
        navigation = options.get("include_navigation", False)
        if type(navigation) is not bool:
            raise ProjectError("include_navigation must be boolean")
        padded = sorted({day + timedelta(days=offset) for day in days for offset in range(-padding, padding + 1)})
        requests = [r for day in padded for r in default_requests(day, use_clock=backend.get("use_clk", False),
                    navigation=navigation and day in days, systems=data["project"]["systems"],
                    provider=options.get("provider", "whu"), solution=options.get("solution", "FIN"))]
        requests.append(antenna_request(days[0], options.get("antenna_url")))
    if not isinstance(requests, list):
        raise ProjectError("products.requests must be a list")
    # Fall back as one orbit/clock batch, not independently by day or file kind.
    automatic = options.get("requests") is None
    orbit_requests = [r for r in requests if r['kind'] in {'sp3', 'clk'} and r['kind'] not in supplied]
    if automatic and options.get('provider', 'whu') == 'whu' and orbit_requests:
        try:
            orbit_records = [cache.obtain(r) for r in orbit_requests]
        except ProjectError:
            if supplied & {'sp3', 'clk'}:
                raise ProjectError('WHU download failed; cannot switch to CODE with explicitly supplied orbit/clock inputs')
            if options.get('solution', 'FIN') != 'FIN':
                raise ProjectError('WHU RAP failed; CODE fallback supports FIN only, no silent solution change')
            if notify:
                notify('WHU orbit/clock batch failed; switching the complete batch to CODE FTP FIN products')
            code_requests = [r for day in padded for r in default_requests(day,
                             use_clock=backend.get('use_clk', False), systems=data['project']['systems'],
                             provider='code', solution='FIN')]
            orbit_records = [cache.obtain(r) for r in code_requests]
        records.extend(orbit_records)
        requests = [r for r in requests if r['kind'] not in {'sp3', 'clk'}]
    for request in requests:
        if request["kind"] not in supplied:
            records.append(cache.obtain(request))
    # Intervals are read from validated RINEX pairs, not guessed from DOY alone.
    from .project import observation_interval
    intervals = []
    for groups in validated["pairs"].values():
        for pairs in groups.values():
            for pair in pairs:
                day = date.fromisoformat(pair["date"])
                for role in ("rover", "reference"):
                    intervals.append(observation_interval(validated["obs_dir"] / pair[role], day))
    assert_coverage(records, "sp3", intervals, data["project"]["systems"])
    if backend.get("use_clk", False):
        assert_coverage(records, "clk", intervals, [])
    if not any(r["kind"] == "atx" for r in records):
        raise ProjectError("No ANTEX product was provided")
    paths = stage_products(validated["product_dir"], records)
    backend.update(paths)
    validated["products_manifest"] = {"schema_version": 1, "records": records, "backend_paths": paths}
    return validated["products_manifest"]
