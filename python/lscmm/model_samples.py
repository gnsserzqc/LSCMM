"""Build filtered, provenance-tracked SDR views without changing raw data."""
import math
from pathlib import Path
import re

from .project import ProjectError
from .products import checksum


def filter_training_samples(paths, destination, system, *, exclude_bds_geo=True):
    """Create a derived map view; keep every raw C++ SDR file unchanged."""
    folder = Path(destination)
    folder.mkdir(parents=True, exist_ok=True)
    records, total = [], 0
    for path in paths:
        path = Path(path)
        retained, removed_geo, invalid, raw = 0, 0, 0, 0
        target = folder / path.name
        with path.open(encoding="utf-8-sig") as source, target.open("x", encoding="utf-8") as output:
            for line in source:
                if not line.strip() or line.lstrip().startswith("#"):
                    continue
                raw += 1
                fields = line.split()
                try:
                    azimuth, elevation, residual = map(float, fields[:3])
                except (ValueError, TypeError):
                    invalid += 1
                    continue
                if not all(math.isfinite(x) for x in (azimuth, elevation, residual)) or not 0 <= elevation <= 90:
                    invalid += 1
                    continue
                if len(fields) >= 4:
                    token = fields[3].upper()
                    if token.isdigit():
                        token = system + token
                    if token.startswith("B"):
                        token = "C" + token[1:]
                    match = re.fullmatch(r"([GCE])(\d{1,3})", token)
                    if not match or match[1] != system or int(match[2]) < 1:
                        raise ProjectError(f"Wrong/unknown satellite in training SDR: {path.name}")
                    prn = int(match[2])
                    if exclude_bds_geo and system == "C" and (prn <= 5 or prn >= 59):
                        removed_geo += 1
                        continue
                    fields[3] = system + f"{prn:02}"
                elif system == "C" and exclude_bds_geo:
                    raise ProjectError("BDS GEO exclusion requires the SDR satellite column")
                fields[:3] = [f"{azimuth % 360:.17g}", f"{elevation:.17g}", f"{residual:.17g}"]
                output.write(" ".join(fields) + "\n")
                retained += 1
        records.append({"raw_file": str(path.resolve()), "raw_sha256": checksum(path),
                        "derived_file": str(target.resolve()), "derived_sha256": checksum(target),
                        "raw_count": raw, "retained_count": retained,
                        "excluded_geo_count": removed_geo, "invalid_count": invalid})
        total += retained
    if total == 0:
        raise ProjectError("No valid training SDR samples remain after filtering")
    return {"sample_count": total, "exclude_bds_geo": exclude_bds_geo,
            "geo_rule": "C01-C05 and C59+ (matching existing C++ filter)", "files": records}

