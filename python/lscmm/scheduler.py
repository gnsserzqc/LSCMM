"""Bounded parallel scheduling of prepared tasks with dependency-aware resume."""
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait
import json
from pathlib import Path
import re
from threading import Event

from .backend_runner import run_backend
from .products import atomic_json
from .model_provenance import verify_model_inputs
from .project import ProjectError
from .run_lock import run_lock
from .run_report import write_report
from .task_execution import execute_task
from .task_inputs import describe_task
from .gui_events import emit_event


def validate_plan(folder, plan):
    tasks = plan["tasks"]
    identifiers = [task["id"] for task in tasks]
    if not tasks or len(set(identifiers)) != len(identifiers):
        raise ProjectError("Empty task plan or duplicate task identifiers")
    owned_outputs = set()
    for task in tasks:
        if not re.fullmatch(r"[A-Za-z0-9_-]{1,200}", task["id"]):
            raise ProjectError("Invalid task identifier")
        configuration = Path(task["configuration"]).resolve()
        if not configuration.is_relative_to(folder / "conf"):
            raise ProjectError("Task configuration must belong to the run/conf directory")
        _, root, outputs = describe_task(configuration)
        if not root.resolve().is_relative_to(folder) or not all(p.resolve().is_relative_to(root.resolve()) for p in outputs):
            raise ProjectError("Task outputs must stay within the prepared run directory")
        for path in outputs:
            if path.resolve() in owned_outputs:
                raise ProjectError("Multiple tasks would overwrite the same output: " + str(path))
            owned_outputs.add(path.resolve())
        if any(parent not in identifiers for parent in task["depends_on"]):
            raise ProjectError("Unknown task dependency")
    resolved = set()
    while len(resolved) < len(tasks):
        ready = {task["id"] for task in tasks if set(task["depends_on"]) <= resolved} - resolved
        if not ready:
            raise ProjectError("Task dependencies contain a cycle")
        resolved.update(ready)
    return tasks


def execute_run(run_dir, *, jobs=4, resume=False, runner=run_backend, notify=None):
    if type(jobs) is not int or not 1 <= jobs <= 64:
        raise ProjectError("jobs must be an integer between 1 and 64")
    folder = Path(run_dir).resolve()
    plan = json.loads((folder / "run_manifest.json").read_text(encoding="utf-8"))
    tasks = validate_plan(folder, plan)
    with run_lock(folder / "execution.lock"):
        verify_model_inputs(plan.get("model_inputs", []))
        return _execute_locked(folder, plan, tasks, jobs, resume, runner, notify)


def _execute_locked(folder, plan, tasks, jobs, resume, runner, notify):
    state_path = folder / "run_state.json"
    if state_path.exists() and not resume:
        raise ProjectError("This run has execution state; use --resume or prepare a new run")
    old = json.loads(state_path.read_text(encoding="utf-8")) if resume and state_path.exists() else {}
    previous = old.get("tasks", {})
    state = {"schema_version": 1, "run_id": plan["run_id"], "state": "running", "jobs": jobs,
             "tasks": {task["id"]: {"state": "pending"} for task in tasks}}
    atomic_json(state_path, state)
    emit_event("run_started", run_directory=str(folder), task_count=len(tasks))
    cancelled, futures = Event(), {}
    executor = ThreadPoolExecutor(max_workers=jobs, thread_name_prefix="lscmm")
    try:
        while any(item["state"] in {"pending", "running"} for item in state["tasks"].values()):
            changed = False
            for task in tasks:
                item = state["tasks"][task["id"]]
                if item["state"] != "pending":
                    continue
                parents = [state["tasks"][key]["state"] for key in task["depends_on"]]
                if any(value in {"failed", "blocked", "cancelled"} for value in parents):
                    item.update(state="blocked", error="A prerequisite did not succeed")
                    changed = True
                elif all(value == "succeeded" for value in parents) and len(futures) < jobs:
                    item["state"] = "running"
                    future = executor.submit(execute_task, task, folder, previous.get(task["id"]),
                        runner=runner, cancel_event=cancelled, notify=notify)
                    futures[future] = task["id"]
                    changed = True
            if changed:
                atomic_json(state_path, state)
            if not futures:
                continue
            completed, _ = wait(futures, timeout=0.2, return_when=FIRST_COMPLETED)
            for future in completed:
                identifier = futures.pop(future)
                try:
                    state["tasks"][identifier] = future.result()
                except Exception as exc:
                    state["tasks"][identifier] = {"state": "failed", "error": str(exc)}
                if notify:
                    notify(identifier + ": " + state["tasks"][identifier]["state"])
                emit_event("task_finished", task_id=identifier, state=state["tasks"][identifier]["state"])
                atomic_json(state_path, state)
    except KeyboardInterrupt:
        cancelled.set()
        state["state"] = "cancelled"
    finally:
        # Workers stop only their own subprocesses before the run lock is released.
        cancelled.set()
        executor.shutdown(wait=True, cancel_futures=True)
        for future, identifier in futures.items():
            try:
                if future.done() and not future.cancelled():
                    state["tasks"][identifier] = future.result()
            except Exception as exc:
                state["tasks"][identifier] = {"state": "cancelled", "error": str(exc)}
        for item in state["tasks"].values():
            if item["state"] in {"pending", "running"}:
                item["state"] = "cancelled"
        if state["state"] != "cancelled":
            state["state"] = "succeeded" if all(t["state"] == "succeeded" for t in state["tasks"].values()) else "failed"
        atomic_json(state_path, state)
        write_report(folder, state)
        emit_event("run_finished", run_directory=str(folder), state=state["state"])
    return state
