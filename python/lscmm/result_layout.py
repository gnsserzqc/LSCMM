"""Shallow published results; immutable execution inputs stay in the work cache."""
import json
from pathlib import Path
import shutil

from .output_names import create_directory, run_label


def initialize_layout(validated):
    data = validated['data']
    reserved = data['project'].get('result_directory')
    destination = Path(reserved).resolve() if reserved else create_directory(validated['output_root'], run_label(data))
    if destination.parent != Path(validated['output_root']).resolve():
        raise ValueError('Result directory must be directly beneath output_root')
    destination.mkdir(parents=True, exist_ok=True)
    work = validated['product_dir'] / 'work' / destination.name
    work.mkdir(parents=True, exist_ok=True)
    data['project']['result_directory'] = str(destination)
    validated['output_root'] = work
    if Path(validated['project_path']).resolve() != (destination / 'project.json').resolve():
        shutil.copy2(validated['project_path'], destination / 'project.json')
    return destination


def publish_results(folder, state):
    configuration = folder / 'effective_config.json'
    if not configuration.exists():
        return None
    data = json.loads(configuration.read_text(encoding='utf-8'))
    value = data['project'].get('result_directory')
    if not value:
        return None  # Old runs retain their original layout.
    destination = Path(value)
    for category in ('results', 'plots', 'models', 'logs', 'work'):
        (destination / category).mkdir(parents=True, exist_ok=True)
    # Never overwrite the original input snapshot: resume pins its checksum.
    shutil.copy2(configuration, destination / 'parameters.json')
    for identifier, task in state['tasks'].items():
        for item in task.get('outputs', []):
            export = item.get('export')
            if export:
                source = Path(export['path'])
                shutil.copy2(source, destination / 'results' / f'{identifier}_{source.name}')
        log = task.get('execution', {}).get('log')
        if log and Path(log).is_file():
            shutil.copy2(log, destination / 'logs' / f'{identifier}.log')
    for source in (folder / 'plots').glob('*.png'):
        shutil.copy2(source, destination / 'plots' / source.name)
    # Publish model files flat; preserve task identity in names, not directories.
    work = folder.parent.parent
    for source in (work / 'maps').rglob('*'):
        if source.is_file() and source.suffix in {'.png', '.json', '.out'}:
            category = 'plots' if source.suffix == '.png' else 'models'
            parts = source.relative_to(work / 'maps').parts
            name = '_'.join(parts[:3]) + '_' + source.parent.name + '_' + source.name
            shutil.copy2(source, destination / category / name)
    (destination / 'work' / 'resume.json').write_text(json.dumps(
        {'run_directory': str(folder), 'note': 'Execution cache is required for resume.'}, indent=2), encoding='utf-8')
    for name in ('results.json', 'coordinates.json', 'products_manifest.json'):
        if (folder / name).exists():
            shutil.copy2(folder / name, destination / 'work' / name)
    links = []
    for category in ('results', 'plots', 'models', 'logs'):
        for path in sorted((destination / category).iterdir()):
            from html import escape
            from urllib.parse import quote
            links.append(f'<li><a href="{quote(category + "/" + path.name)}">{escape(category + "/" + path.name)}</a></li>')
    (destination / 'report.html').write_text('<meta charset="utf-8"><h1>LSCMM results</h1>'
        + '<p>Status: ' + state['state'] + '</p><ul>' + ''.join(links) + '</ul>', encoding='utf-8')
    return destination
