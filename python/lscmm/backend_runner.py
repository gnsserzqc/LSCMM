"""Run the C++ backend without a shell and validate its declared products."""
from pathlib import Path
import json
import os
import subprocess
import time

from .project import ProjectError
from .gui_events import emit_event


def read_capabilities(executable):
    flags = subprocess.CREATE_NO_WINDOW if hasattr(subprocess, "CREATE_NO_WINDOW") else 0
    try:
        result = subprocess.run([str(executable), "--capabilities"], capture_output=True,
                                timeout=30, check=False, creationflags=flags)
        parsed = json.loads(result.stdout.decode("utf-8-sig"))
    except (ValueError, subprocess.TimeoutExpired) as exc:
        raise ProjectError("Backend lacks machine-readable capabilities; rebuild the current C++ project") from exc
    if result.returncode or parsed.get("schema_version") != 1 or parsed.get("ecvf_format_version") != 1:
        raise ProjectError("Incompatible C++ backend capabilities")
    return parsed


def run_backend(executable, configuration, work_dir, log_path, *, timeout=3600,
                expected_outputs=(), notify=None, cancel_event=None):
    timeout = float(timeout)
    if not 0 < timeout <= 864000:
        raise ProjectError("backend.timeout_seconds must be in (0, 864000]")
    work_dir, log_path = Path(work_dir), Path(log_path)
    work_dir.mkdir(parents=True, exist_ok=True)
    log_path.parent.mkdir(parents=True, exist_ok=True)
    command = [str(executable), "-cf", str(Path(configuration).resolve())]
    environment = dict(os.environ)
    for name in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
        environment[name] = "1"
    if notify:
        notify("C++: " + Path(configuration).name)
    flags = subprocess.CREATE_NO_WINDOW if hasattr(subprocess, "CREATE_NO_WINDOW") else 0
    with log_path.open("wb") as log:
        process = subprocess.Popen(command, cwd=work_dir, stdout=log, stderr=subprocess.STDOUT,
                                   env=environment, creationflags=flags)
        emit_event("backend_started", configuration=str(configuration), log_path=str(log_path.resolve()))
        deadline = time.monotonic() + timeout
        try:
            while process.poll() is None:
                if cancel_event is not None and cancel_event.is_set():
                    raise ProjectError(f"C++ backend cancelled; log: {log_path}")
                if time.monotonic() >= deadline:
                    raise ProjectError(f"C++ backend timed out; log: {log_path}")
                try:
                    process.wait(timeout=0.1)
                except subprocess.TimeoutExpired:
                    pass
        finally:
            # Never terminate unrelated LSCMM processes owned by the user.
            if process.poll() is None:
                process.terminate()
                try:
                    process.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    process.kill()
                    process.wait()
            emit_event("backend_finished", log_path=str(log_path.resolve()))
    if process.returncode:
        raise ProjectError(f"C++ backend failed ({process.returncode}); log: {log_path}")
    missing = [str(p) for p in expected_outputs if not Path(p).is_file() or Path(p).stat().st_size == 0]
    if missing:
        raise ProjectError("C++ reported success but outputs are missing/empty: " + ", ".join(missing))
    return {"argv": command, "returncode": process.returncode, "log": str(log_path)}
