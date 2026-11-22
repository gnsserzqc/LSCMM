"""Readable output directories with atomic collision protection."""
from datetime import datetime, timedelta, timezone
from pathlib import Path
import re


def create_directory(parent, label):
    parent = Path(parent)
    parent.mkdir(parents=True, exist_ok=True)
    label = re.sub(r'[^A-Za-z0-9_-]', '_', label)[:120]
    for index in range(1, 100000):
        folder = parent / f'{label}_{index:03d}'
        try:
            folder.mkdir()
            return folder
        except FileExistsError:
            continue
    raise ValueError('Too many output directories for ' + label)


def run_label(data):
    baselines = '-'.join(b['name'] for b in data['baselines'])
    systems = ''.join(data['project']['systems'])
    beijing_time = timezone(timedelta(hours=8))
    stamp = datetime.now(beijing_time).strftime('%Y-%m-%d_%H-%M-%S')
    return f'{baselines}_{systems}_{stamp}'


def temporary_file(parent, label, suffix):
    """Reserve a readable temporary filename atomically for concurrent writers."""
    parent = Path(parent)
    for index in range(1, 100000):
        path = parent / f'.{label}_{index:03d}{suffix}'
        try:
            with path.open('xb'):
                pass
            return path
        except FileExistsError:
            continue
    raise ValueError('Too many temporary files for ' + label)
