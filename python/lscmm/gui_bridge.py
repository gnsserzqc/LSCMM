"""Qt entry point: invoke the real CLI and request cooperative interruption."""
import argparse
import _thread
import os
from pathlib import Path
import threading

from .cli import main as cli_main
from .gui_events import emit_event


def watch_cancellation(path, done):
    while not done.wait(0.1):
        if Path(path).is_file():
            _thread.interrupt_main()
            return


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cancel-file", required=True)
    parser.add_argument("arguments", nargs=argparse.REMAINDER)
    args = parser.parse_args(argv)
    arguments = args.arguments[1:] if args.arguments[:1] == ["--"] else args.arguments
    if not arguments or arguments[0] not in {"model", "pipeline", "run", "check", "inspect"}:
        parser.error("Supported commands: model, pipeline, run, check, inspect")
    os.environ["LSCMM_GUI_EVENTS"] = "1"
    done = threading.Event()
    code = 2
    emit_event("session_started", command=arguments[0])
    watcher = threading.Thread(target=watch_cancellation, args=(args.cancel_file, done), daemon=True)
    try:
        if Path(args.cancel_file).exists():
            raise KeyboardInterrupt
        # Fail before expensive SDR work if the shipped scientific runtime is incomplete.
        import yaml, unlzw3, numpy, scipy, matplotlib  # noqa: F401
        watcher.start()
        if arguments[0] in {"check", "inspect"}:
            from .gui_check import check_project, inspect_project
            code = check_project(arguments[1:]) if arguments[0] == "check" else inspect_project(arguments[1])
        else:
            code = cli_main(arguments)
    except KeyboardInterrupt:
        code = 130
    except (ImportError, OSError, ValueError) as exc:
        print("Automation runtime error: " + str(exc), flush=True)
    finally:
        done.set()
        if watcher.is_alive():
            watcher.join(timeout=1)
    emit_event("session_finished", exit_code=code,
               state="succeeded" if code == 0 else "cancelled" if code == 130 else "failed")
    return code


if __name__ == "__main__":
    raise SystemExit(main())
