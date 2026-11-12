"""Execute one task in a fresh attempt directory; publish only verified tables."""
from pathlib import Path
import re
import shutil
from .output_names import create_directory

from .backend_runner import run_backend
from .products import atomic_json
from .project import ProjectError
from .result_files import outputs_unchanged, record_outputs
from .task_inputs import describe_task, executable_path, snapshot


def execute_task(task, run_dir, previous=None, *, runner=run_backend, cancel_event=None, notify=None):
    configuration = Path(task["configuration"])
    executable = executable_path(task["argv"][0])
    values, root, outputs = describe_task(configuration)
    before = snapshot(configuration, executable)
    if (previous and previous.get("state") == "succeeded" and
            previous.get("inputs", {}).get("signature") == before["signature"] and
            [item.get("path") for item in previous.get("outputs", [])] == list(map(str, outputs)) and
            outputs_unchanged(previous.get("outputs"), values["mode"])):
        return dict(previous, resumed=True)
    if cancel_event is not None and cancel_event.is_set():
        raise ProjectError("Task cancelled before starting")
    # Human-readable task IDs remain in manifests; short sequential workspace
    # names leave room for native method/parameter paths on Windows.
    if task.get('work_name'):
        attempt = create_directory(Path(run_dir) / 'attempts', task['work_name'])
    else:
        attempt = create_directory(Path(run_dir) / "attempts" / task["id"], "attempt")
    attempt_configuration = attempt / "task.conf"
    text = configuration.read_text(encoding="utf-8-sig")
    # Only outDir changes; absolute input paths and all scientific values remain intact.
    text, replacements = re.subn(r"(?im)^outDir\s*=.*$",
        lambda _: "outDir = " + str(attempt / "output"), text)
    if replacements != 1:
        raise ProjectError("Expected exactly one generated outDir setting")
    attempt_configuration.write_text(text, encoding="utf-8")
    staged = [attempt / "output" / path.relative_to(root) for path in outputs]
    result = runner(executable, attempt_configuration, attempt, attempt / "backend.log",
                    timeout=task.get("timeout_seconds", 3600), expected_outputs=staged,
                    cancel_event=cancel_event, notify=notify)
    record_outputs(staged, values["mode"])
    if snapshot(configuration, executable)["signature"] != before["signature"]:
        raise ProjectError("Task inputs changed during execution; attempt retained: " + str(attempt))
    for source, target in zip(staged, outputs):
        target.parent.mkdir(parents=True, exist_ok=True)
        # Keep the previous native result for inspection when rerunning a task.
        if target.exists():
            backup = attempt / "previous" / target.relative_to(root)
            backup.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(target, backup)
        temporary = target.with_suffix(".publishing")
        shutil.copy2(source, temporary)
        temporary.replace(target)
    record = {"state": "succeeded", "resumed": False, "inputs": before,
              "attempt": str(attempt), "execution": result,
              "outputs": record_outputs(outputs, values["mode"], export=True)}
    atomic_json(attempt / "result.json", record)
    return record
