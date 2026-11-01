"""Opt-in, versioned JSON-line notifications for the Qt process adapter."""
import json
import os
import sys
from threading import Lock

_output_lock = Lock()


def emit_event(kind, **values):
    if os.environ.get("LSCMM_GUI_EVENTS") == "1":
        line = "LSCMM_EVENT " + json.dumps({"schema_version": 1, "event": kind, **values},
                                          ensure_ascii=False, allow_nan=False)
        with _output_lock:
            sys.stdout.write(line + "\n")
            sys.stdout.flush()
