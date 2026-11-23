"""Translate explicit command options into the existing reproducible pipeline."""
import argparse
from datetime import date
from itertools import product
import math
from pathlib import Path
from uuid import uuid4

from .project import json_text


def csv_values(value):
    values = [item.strip() for item in value.split(",")]
    if not all(values) or len(set(values)) != len(values):
        raise argparse.ArgumentTypeError("Use a comma-separated list without empty or duplicate entries")
    return values


def add_solve_parser(subparsers):
    parser = subparsers.add_parser("solve", help="Build maps and solve directly from command options")
    for name in ("obs", "rover", "reference"):
        parser.add_argument("--" + name, required=True)
    for name in ("map-dates", "evaluation-dates"):
        parser.add_argument("--" + name, type=csv_values, required=True, metavar="YYYY-MM-DD,...")
    parser.add_argument("--systems", type=csv_values, default=["G"])
    parser.add_argument("--frequency", type=int, default=0, help="Backend signal index")
    parser.add_argument("--methods", type=csv_values, default=["LSC"],
                        help="Comma-separated methods: Grid, SMA, LSC, WMA")
    parser.add_argument("--output", default="./output")
    parser.add_argument("--product-dir", default="./product")
    parser.add_argument("--backend", help="Path to the C++ LSCMM executable")
    parser.add_argument("--provider", choices=["whu", "code", "igs"], default="whu")
    parser.add_argument("--solution", choices=["FIN", "RAP"], default="FIN")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--ranges", type=float, default=0.02, help="Map search radius in radians")
    parser.add_argument("--elevation-cutoff", type=float, default=7)
    parser.add_argument("--covariance-function", choices=["Markov", "Gauss", "Hirvonen"], default="Markov")
    for role in ("rover", "reference"):
        parser.add_argument(f"--{role}-xyz", nargs=3, type=float, metavar=("X", "Y", "Z"))
    for name in ("sp3-dir", "clk-dir", "ant-file", "nav-dir"):
        parser.add_argument("--" + name)
    parser.add_argument("--offline", action="store_true")
    parser.add_argument("--use-clk", action="store_true")
    parser.add_argument("--include-bds-geo", action="store_true", help="Include GEO in training and ECVF")


def make_project(args):
    """Resolve paths before moving the configuration beneath the output root."""
    from .project import KRIGING_DISABLED, METHODS
    if not 1 <= args.jobs <= 64 or args.frequency < 0:
        raise ValueError("jobs must be in [1, 64]; frequency must be nonnegative")
    if any(system not in {"G", "C", "E"} for system in args.systems):
        raise ValueError("Systems must be G, C or E")
    if any(method.lower() == "kriging" for method in args.methods):
        raise ValueError(KRIGING_DISABLED)
    if any(method not in METHODS for method in args.methods):
        raise ValueError("Methods must be Grid, SMA, LSC, or WMA")
    training = [date.fromisoformat(value).isoformat() for value in args.map_dates]
    evaluation = [date.fromisoformat(value).isoformat() for value in args.evaluation_dates]
    if set(training) & set(evaluation):
        raise ValueError("Training and evaluation dates must not overlap")
    if not math.isfinite(args.ranges) or not 0 < args.ranges <= math.pi:
        raise ValueError("ranges must be in (0, pi] radians")
    if not math.isfinite(args.elevation_cutoff) or not 0 <= args.elevation_cutoff < 90:
        raise ValueError("elevation-cutoff must be in [0, 90)")
    import re
    rover, reference = args.rover.upper(), args.reference.upper()
    if any(not re.fullmatch(r"[A-Z0-9]{4}", station) for station in (rover, reference)) or rover == reference:
        raise ValueError("Use two different four-character station names")
    for xyz in (args.rover_xyz, args.reference_xyz):
        if xyz is not None and (not all(math.isfinite(x) for x in xyz) or not any(xyz)):
            raise ValueError("Station XYZ must contain finite, nonzero coordinates")
    absolute = lambda value: str(Path(value).expanduser().resolve())
    backend = {"use_clk": args.use_clk, "elevation_cutoff": args.elevation_cutoff}
    for option, key in (("backend", "executable"), ("sp3_dir", "sp3_dir"),
                        ("clk_dir", "clk_dir"), ("ant_file", "ant_file"), ("nav_dir", "nav_dir")):
        if getattr(args, option):
            backend[key] = absolute(getattr(args, option))
    name = f"{rover}_{reference}"
    return {"schema_version": 1,
            "project": {"output_root": absolute(args.output), "systems": args.systems, "compact_output": True,
                        "frequencies": [args.frequency]},
            "data": {"obs_dir": absolute(args.obs), "map_dates": training,
                     "evaluation_dates": evaluation, "allow_overlap": False},
            "products": {"provider": args.provider, "solution": args.solution,
                         "cache_dir": absolute(args.product_dir), "offline": args.offline,
                         "orbit_padding_days": 1},
            "coordinates": {"source": "auto", "propagate_velocity": True},
            "backend": backend, "modeling": {"exclude_bds_geo": not args.include_bds_geo},
            "baselines": [{"name": name, "rover": rover, "reference": reference,
                           "pos": args.rover_xyz, "posRef": args.reference_xyz}],
            "parameters": [{"baseline": name, "system": system, "frequency": args.frequency,
                            "method": method, "ranges_rad": args.ranges,
                            "covariance_function": args.covariance_function,
                            "auto_fit": method in {"LSC", "WMA"}}
                           for system, method in product(args.systems, args.methods)]}


def save_project(args):
    document = make_project(args)
    from .output_names import create_directory, run_label
    folder = create_directory(Path(document["project"]["output_root"]), run_label(document))
    document['project']['result_directory'] = str(folder)
    destination = folder / "project.json"
    destination.write_text(json_text(document), encoding="utf-8")
    return destination
