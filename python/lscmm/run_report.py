"""Write a small, offline-readable task report without claiming position accuracy."""
from html import escape
from pathlib import Path

from .products import atomic_json


def write_report(folder, state):
    report = {"schema_version": 1, "state": state["state"], "tasks": state["tasks"],
              "position_semantics": "New ECEF_XYZ-tagged .pos files contain rover XYZ in metres. Untagged legacy files remain local NEU states. Coordinates alone are not accuracy estimates."}
    atomic_json(folder / "results.json", report)
    rows = []
    # One symmetric range for every residual sky plot in this run.
    limit = 1e-12
    for task in state['tasks'].values():
        for item in task.get('outputs', []):
            path = Path(item.get('export', item)['path'])
            if path.suffix == '.res' and task['state'] == 'succeeded':
                with path.open(encoding='utf-8-sig') as stream:
                    for line in stream:
                        if line.strip() and not line.lstrip().startswith('#'):
                            limit = max(limit, abs(float(line.split()[2])))
    for identifier, task in state["tasks"].items():
        links = []
        for output in task.get("outputs", []):
            path = Path(output.get("export", output)["path"])
            links.append(f'<a href="{escape(path.as_uri(), quote=True)}">{escape(path.name)}</a>')
            if path.suffix == '.res' and task['state'] == 'succeeded':
                try:
                    from .residual_sky import plot_residual_sky
                    target = folder / 'plots' / (identifier + '_' + path.stem + '_residual_sky.png')
                    plot_residual_sky(path, target, limit=limit)
                    links.append(f'<a href="{escape(target.as_uri(), quote=True)}">Residual sky (600 dpi)</a>')
                except (OSError, ValueError, ImportError) as error:
                    links.append('Sky plot failed: ' + escape(str(error)))
        log = task.get("execution", {}).get("log")
        if log:
            links.append(f'<a href="{escape(Path(log).as_uri(), quote=True)}">log</a>')
        status = task["state"] + (" (resumed)" if task.get("resumed") else "")
        rows.append(f"<tr><td>{escape(identifier)}</td><td>{escape(status)}</td>"
                    f"<td>{' | '.join(links)}</td><td>{escape(task.get('error', ''))}</td></tr>")
    page = ('<!doctype html><meta charset="utf-8"><title>LSCMM results</title>'
            '<style>body{font:16px sans-serif;margin:2em}td,th{padding:.5em;border:1px solid #ccc}'
            'table{border-collapse:collapse}</style><h1>LSCMM results</h1>'
            f'<p>Status: {escape(state["state"])}</p><p>{escape(report["position_semantics"])}</p>'
            '<table><tr><th>Task</th><th>Status</th><th>Outputs</th><th>Error</th></tr>'
            + "".join(rows) + '</table>')
    (folder / "report.html").write_text(page, encoding="utf-8")
    atomic_json(folder / 'sky_scale.json', {'colormap': 'jet', 'vmin_m': -limit, 'vmax_m': limit, 'dpi': 600})
    from .result_layout import publish_results
    destination = publish_results(folder, state)
    if destination:
        import shutil
        shutil.copy2(folder / 'sky_scale.json', destination / 'plots' / 'sky_scale.json')
        print('Results: ' + str(destination / 'report.html'), flush=True)
