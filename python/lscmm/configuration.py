"""Write one-baseline backend configurations and select date-specific settings."""

from .project import ProjectError, SYSTEM_FOLDERS, clean_value, coordinate


def configuration(common, baseline, pairs, mode, out_dir, parameters=None, sdr_dir=None):
    values = dict(common, mode=mode, outDir=str(out_dir))
    if parameters is not None:
        values.update(method=parameters["method"], ranges=parameters["ranges_rad"])
        if parameters["method"] in {"LSC", "WMA"}:
            values.update(CVFunc=parameters.get("covariance_function", "Markov"), d0s=parameters["d0"])
        elif parameters["method"] == "kriging":
            values.update({k: parameters[k] for k in ("SemiVarC0", "SemiVarC", "SemiVara")})
    lines = ["# Prepared by lscmm-py; no solve has been executed."]
    lines += [f"{key} = {clean_value(value)}" for key, value in values.items()]
    lines += ["", f"[{baseline['name']}]",
              "roverFile = " + " ".join(p["rover"] for p in pairs),
              "referFile = " + " ".join(p["reference"] for p in pairs)]
    if parameters is not None and parameters["method"] in {"LSC", "WMA"}:
        lines.append(f"C0_{SYSTEM_FOLDERS[common['sys']]} = {parameters['c0']}")
    sources = baseline["coordinate_sources"]
    lines += [f"# Coordinate source: rover={sources['rover']}, reference={sources['reference']}",
              "pos = " + " ".join(map(str, baseline["pos"])),
              "posRef = " + " ".join(map(str, baseline["posRef"]))]
    if sdr_dir is not None:
        lines.append(f"sdrDir = {clean_value(sdr_dir)}")
    return "\n".join(lines) + "\n"


def baseline_for_day(baseline, day):
    selected = dict(baseline)
    if "coordinate_records" in baseline:
        records = baseline["coordinate_records"][day]
        if any(records[role]["source"] not in {"explicit", "sinex", "spp"} for role in ("rover", "reference")):
            raise ProjectError("Invalid coordinate source in date records")
        selected.update(pos=coordinate(records["rover"]["xyz"], "rover " + day),
                        posRef=coordinate(records["reference"]["xyz"], "reference " + day),
                        coordinate_sources={role: records[role]["source"] for role in ("rover", "reference")})
    return selected


def backend_settings(validated, system, frequency):
    backend = validated["data"]["backend"]
    values = {"sp3Dir": backend["sp3_dir"], "antFile": backend["ant_file"],
              "useClk": str(backend.get("use_clk", False)).lower(), "obsDir": str(validated["obs_dir"]),
              "sys": system, "sysFreq": frequency, "elCut": backend["elevation_cutoff"]}
    for source, target in (("clk_dir", "clkDir"), ("nav_dir", "navDir")):
        if backend.get(source):
            values[target] = backend[source]
    return values

