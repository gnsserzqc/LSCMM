"""Validate native tables and publish explicitly labelled residual/state exports."""
import math
from pathlib import Path

from .products import checksum
from .project import ProjectError


def inspect_table(path, mode):
    count, squares = 0, 0.0
    xyz_format = False
    xyz_mean, xyz_m2 = [0.0] * 3, [0.0] * 3
    with Path(path).open(encoding="utf-8-sig") as source:
        for line_number, line in enumerate(source, 1):
            if line.strip() == '# position_format ECEF_XYZ':
                xyz_format = True
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            fields = line.split()
            try:
                required = 3 if mode == "sdr" else 5
                if (mode != "sdr" and len(fields) != required) or len(fields) < required:
                    raise ValueError("wrong column count")
                numbers = [float(value) for value in fields[:required]]
                if not all(math.isfinite(value) for value in numbers):
                    raise ValueError("nonfinite number")
                if mode in {"sdr", "ddrRem"} and not 0 <= numbers[1] <= 90:
                    raise ValueError("invalid elevation")
                if mode == "ddrRem" and (numbers[3] < 1 or not numbers[3].is_integer()):
                    raise ValueError("invalid satellite number")
                if mode == "ddrRemPos" and (numbers[0] < 0 or not numbers[0].is_integer()):
                    raise ValueError("invalid epoch index")
                squares += numbers[2] ** 2 if mode != "ddrRemPos" else sum(x * x for x in numbers[1:4])
                count += 1
                if mode == 'ddrRemPos' and xyz_format:
                    for axis, value in enumerate(numbers[1:4]):
                        delta = value - xyz_mean[axis]
                        xyz_mean[axis] += delta / count
                        xyz_m2[axis] += delta * (value - xyz_mean[axis])
            except (ValueError, OverflowError) as exc:
                raise ProjectError(f"Invalid {mode} output {path}:{line_number}: {exc}") from exc
    if not count or not math.isfinite(squares):
        raise ProjectError("Empty/invalid backend output: " + str(path))
    if mode == 'ddrRemPos' and xyz_format:
        return {'rows': count, 'position_format': 'ECEF_XYZ', 'units': 'm',
                'xyz_mean_m': xyz_mean,
                'xyz_sample_std_m': [math.sqrt(max(value, 0) / (count - 1)) if count > 1 else None
                                     for value in xyz_m2],
                'statistics_note': 'Coordinate dispersion, not error relative to ground truth'}
    return {"rows": count, "rms_m": math.sqrt(squares / count),
            "rms_kind": "state_vector_norm_not_position_accuracy" if mode == "ddrRemPos" else "residual"}


def record_outputs(paths, mode, export=False):
    records = []
    for path in paths:
        path = Path(path)
        record = {"path": str(path), "sha256": checksum(path), **inspect_table(path, mode)}
        if export and mode != "sdr":
            target = path.with_suffix(".pos" if mode == "ddrRemPos" else ".res")
            header = ("# position_format ECEF_XYZ\n# epoch_index X_m Y_m Z_m mjd\n"
                      "# Rover ECEF coordinates in metres; not a position-accuracy estimate.\n"
                      if mode == 'ddrRemPos' and record.get('position_format') == 'ECEF_XYZ' else
                      "# epoch_index state_dLat_N_m state_dLon_E_m state_dH_U_m mjd\n"
                      "# Local NEU-basis filter states; NOT absolute XYZ; original backend sign retained.\n"
                      if mode == "ddrRemPos" else "# azimuth_deg elevation_deg corrected_dd_residual_m satellite_number mjd\n")
            temporary = target.with_suffix(target.suffix + ".tmp")
            with temporary.open("w", encoding="utf-8") as output, path.open(encoding="utf-8-sig") as source:
                output.write(header)
                for line in source:
                    output.write(line)
            temporary.replace(target)
            record["export"] = {"path": str(target), "sha256": checksum(target)}
        records.append(record)
    return records


def outputs_unchanged(records, mode):
    if not records:
        return False
    try:
        for record in records:
            path = Path(record["path"])
            if checksum(path) != record["sha256"]:
                return False
            inspect_table(path, mode)
            if "export" in record:
                item = record["export"]
                if checksum(Path(item["path"])) != item["sha256"]:
                    return False
        return True
    except (OSError, ValueError, KeyError):
        return False
