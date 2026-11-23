"""Small CLI adapter; preparation, fitting and scheduling live in modules."""
import argparse
from pathlib import Path
import sys

from .project import KRIGING_DISABLED, json_text, prepare_project, validate_project, resolve_inputs


def main(argv=None):
    parser = argparse.ArgumentParser(prog="lscmm-py",
        description="Prepare inputs, build maps, fit parameters and execute C++ corrections.")
    subs = parser.add_subparsers(dest="command", required=True)
    from .analysis_command import add_analysis_parser
    add_analysis_parser(subs)
    from .solve_command import add_solve_parser
    add_solve_parser(subs)
    init = subs.add_parser("init", help="Create a project template without overwriting existing files")
    init.add_argument("project", nargs="?", default="project.yaml")
    init.add_argument("--obs", default="./obs")
    init.add_argument("--rover", required=True)
    init.add_argument("--reference", required=True)
    init.add_argument("--output", default="./output")
    for command in ("validate", "prepare", "products", "coordinates", "model", "pipeline"):
        sub = subs.add_parser(command)
        sub.add_argument("project")
        sub.add_argument("--product-dir", default=None)
        if command in {"prepare", "model", "pipeline"}:
            sub.add_argument("--resolve-inputs", action="store_true",
                             help="Download missing products and resolve SINEX/SPP coordinates")
        if command == "pipeline":
            sub.add_argument("--jobs", type=int, default=4)
            sub.add_argument("--resume", metavar="RUN_DIRECTORY")
    run = subs.add_parser("run", help="Execute a prepared run directory")
    run.add_argument("directory")
    run.add_argument("--jobs", type=int, default=4)
    run.add_argument("--resume", action="store_true")
    for command in ("fit-ecvf", "fit-variogram"):
        help_text = ("TODO: disabled while kriging is being validated" if command == "fit-variogram"
                     else "Fit an existing C++ empirical covariance table")
        sub = subs.add_parser(command, help=help_text)
        sub.add_argument("file")
        sub.add_argument("--statistics", required=command == "fit-variogram")
        sub.add_argument("--output", required=True)
        sub.add_argument("--model", choices=["Markov", "Gauss", "Hirvonen"], default="Markov")
        sub.add_argument("--no-plot", action="store_true")
        sub.add_argument("--max-normalized-rmse", type=float, default=0.25)
        sub.add_argument("--min-pairs-per-bin", type=int, default=5)
    args = parser.parse_args(argv)
    try:
        notify = lambda message: print(message, flush=True)
        if args.command == 'analyze':
            from .analysis_command import analyze
            print('Analysis: ' + str(analyze(args)))
            return 0
        if args.command == "solve":
            from .solve_command import save_project
            project = save_project(args)
            print(f"Saved command configuration: {project}", flush=True)
            return main(["pipeline", str(project), "--resolve-inputs", "--jobs", str(args.jobs)])
        if args.command == "run" or (args.command == "pipeline" and args.resume):
            if args.command == "run":
                from .scheduler import execute_run
                folder = Path(args.directory).resolve()
                state = execute_run(folder, jobs=args.jobs, resume=args.resume, notify=notify)
            else:
                if args.resolve_inputs or args.product_dir:
                    raise ValueError("Resume uses saved inputs; do not combine with --resolve-inputs/--product-dir")
                from .pipeline import resume_pipeline
                folder, state = resume_pipeline(args.project, args.resume, jobs=args.jobs, notify=notify)
            print(f"{state['state']}: {folder / 'report.html'}")
            return 0 if state["state"] == "succeeded" else 130 if state["state"] == "cancelled" else 1
        if args.command == "pipeline" and not 1 <= args.jobs <= 64:
            raise ValueError("jobs must be between 1 and 64")
        if args.command == "init":
            name = args.rover.upper() + "_" + args.reference.upper()
            template = {"schema_version": 1,
                "project": {"output_root": args.output, "systems": ["G"], "frequencies": [0]},
                "data": {"obs_dir": args.obs, "map_dates": ["2024-01-01"],
                         "evaluation_dates": ["2024-01-03"], "allow_overlap": False},
                "products": {"provider": "whu", "solution": "FIN", "offline": False, "orbit_padding_days": 1},
                "coordinates": {"source": "auto", "propagate_velocity": True},
                "baselines": [{"name": name, "rover": args.rover.upper(), "reference": args.reference.upper(),
                               "pos": None, "posRef": None}],
                "backend": {"use_clk": False},
                "parameters": [{"baseline": name, "system": "G", "frequency": 0,
                                "method": "LSC", "ranges_rad": 0.02, "auto_fit": True}]}
            with Path(args.project).open("x", encoding="utf-8") as stream:
                stream.write(json_text(template))
            print(f"Template written: {Path(args.project).resolve()}\nSet dates, then use model --resolve-inputs for C++ SDR/ECVF and Python fitting.")
            return 0
        if args.command == "fit-variogram":
            raise ValueError(KRIGING_DISABLED)
        if args.command == "fit-ecvf":
            from .fitting import fit_empirical
            result = fit_empirical(args.file, args.statistics or Path(args.file).with_suffix(".stats.json"),
                args.output, model=args.model, kind="covariance",
                options={"plot": not args.no_plot, "max_normalized_rmse": args.max_normalized_rmse,
                         "min_pairs_per_bin": args.min_pairs_per_bin})
            print("Fitted: " + str(Path(args.output).resolve() / "fit.json"))
            print(result["parameters"])
            return 0
        resolving = args.command in {"products", "coordinates"} or getattr(args, "resolve_inputs", False)
        validated = validate_project(args.project, product_dir=args.product_dir, allow_unresolved_inputs=resolving)
        print("Product directory: " + str(validated["product_dir"]))
        for warning in validated["warnings"]:
            print("Warning: " + warning)
        for skipped in validated["skipped"]:
            print("Skipped: " + skipped)
        if args.command == "prepare" and any(row.get("auto_fit", False) for row in validated["data"]["parameters"]):
            raise ValueError("Automatic parameters require the model command, not prepare")
        if (args.command in {"pipeline", "model", "prepare"} and
                validated['data']['project'].get('compact_output', False)):
            from .result_layout import initialize_layout
            print("Result directory: " + str(initialize_layout(validated)), flush=True)
        if resolving:
            folder = resolve_inputs(validated, products_only=args.command == "products",
                                    notify=lambda message: print(message, flush=True))
            print("Input preparation: " + str(folder))
            if args.command in {"products", "coordinates"}:
                return 0
        if args.command == "prepare":
            print("Prepared: " + str(prepare_project(validated)))
        elif args.command == "model":
            from .modeling import build_models
            print("Models: " + str(build_models(validated, notify=lambda message: print(message, flush=True))))
        elif args.command == "pipeline":
            from .pipeline import run_pipeline
            folder, state = run_pipeline(validated, jobs=args.jobs, notify=notify)
            print(f"{state['state']}: {folder / 'report.html'}")
            return 0 if state["state"] == "succeeded" else 130 if state["state"] == "cancelled" else 1
        else:
            print("Project validation passed (no backend execution).")
        return 0
    except (OSError, ValueError, TypeError, KeyError, EOFError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
    except KeyboardInterrupt:
        print("Cancelled by user.", file=sys.stderr)
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
