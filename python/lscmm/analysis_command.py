"""Compare tagged XYZ positions and matched corrected/uncorrected residuals."""
import argparse
import csv
from datetime import datetime, timedelta, date
from html import escape
import json
from pathlib import Path
import re


def add_analysis_parser(subs):
    parser = subs.add_parser('analyze', help='Compare systems/methods: position statistics and residual VRR')
    parser.add_argument('--input', required=True)
    parser.add_argument('--output', default='./comparison')
    reference = parser.add_mutually_exclusive_group()
    reference.add_argument('--reference-xyz', type=float, nargs=3, metavar=('X', 'Y', 'Z'))
    reference.add_argument('--sinex', help='Uncompressed SINEX weekly solution')
    parser.add_argument('--station', help='SINEX rover station override for a single baseline')
    parser.add_argument('--uncorrected', help='Directory of uncorrected .res files for VRR')


def read_groups(root, suffix):
    import numpy as np
    groups = {}
    files = sorted(Path(root).rglob('*' + suffix))
    published = [p for p in files if p.parent.name == 'results']
    for path in published or files:
        match = re.match(r'(.+)_([GCE])_F(\d+)_(?:\d{4}-\d\d-\d\d_)?(Grid|SMA|LSC|WMA|kriging|UF|ddr)(?:_|\.)', path.name)
        if not match:
            raise ValueError('Cannot identify baseline/system/frequency/method: ' + str(path))
        if suffix == '.pos' and '# position_format ECEF_XYZ' not in path.read_text(encoding='utf-8-sig'):
            raise ValueError('Legacy NEU .pos cannot be analyzed as XYZ: ' + str(path))
        key = tuple(match.groups())
        data = np.loadtxt(path, comments='#', ndmin=2)
        if data.shape[1] != 5 or not np.isfinite(data).all():
            raise ValueError('Expected finite five-column table: ' + str(path))
        table = groups.setdefault(key, {})
        for row in data:
            identity = (round(float(row[4]), 8),) if suffix == '.pos' else (round(float(row[4]), 8), int(row[3]))
            if identity in table:
                raise ValueError('Duplicate epoch/sample across runs; select a single run: ' + str(path))
            table[identity] = row[1:4] if suffix == '.pos' else float(row[2])
    return groups


def neu_rotation(xyz):
    import numpy as np
    x, y, z = xyz
    radius = float(np.linalg.norm(xyz))
    if not np.isfinite(radius) or radius < 1:
        raise ValueError('Reference XYZ must be a finite nonzero Earth-centred coordinate')
    longitude = np.arctan2(y, x)
    latitude = np.arctan2(z, np.hypot(x, y) * (1 - 0.00669437999014))
    for _ in range(12):
        n = 6378137 / np.sqrt(1 - 0.00669437999014 * np.sin(latitude)**2)
        latitude = np.arctan2(z + 0.00669437999014 * n * np.sin(latitude), np.hypot(x, y))
    sl, cl, so, co = np.sin(latitude), np.cos(latitude), np.sin(longitude), np.cos(longitude)
    return np.array([[-sl*co, -sl*so, cl], [-so, co, 0], [cl*co, cl*so, sl]])


def position_statistics(groups, args):
    import numpy as np
    rows, references = [], {}
    baselines = sorted({key[0] for key in groups})
    if (args.reference_xyz or args.station) and len(baselines) > 1:
        raise ValueError('Manual XYZ/station override requires a single baseline')
    for baseline in baselines:
        keys = sorted(key for key in groups if key[0] == baseline)
        common = sorted(set.intersection(*(set(groups[key]) for key in keys)))
        if len(common) < 2:
            raise ValueError('Need at least two common position epochs: ' + baseline)
        pooled = np.array([groups[key][epoch] for key in keys for epoch in common])
        source = 'shared_mean_stability'
        fixed = pooled.mean(axis=0)
        if args.reference_xyz:
            fixed, source = np.array(args.reference_xyz), 'manual_reference'
        if args.sinex:
            source = 'sinex_reference'
        rotation = neu_rotation(fixed)
        reference_by_day = {}
        for epoch in common:
            day = (datetime(1858, 11, 17) + timedelta(days=epoch[0])).date().isoformat()
            if day not in reference_by_day:
                if args.sinex:
                    from .coordinates import sinex_coordinate
                    record = sinex_coordinate(args.sinex, args.station or baseline.split('_')[0], day)
                    reference_by_day[day] = record
                else:
                    reference_by_day[day] = {'xyz': fixed.tolist(), 'source': source}
        refs = np.array([reference_by_day[(datetime(1858,11,17) + timedelta(days=e[0])).date().isoformat()]['xyz'] for e in common])
        if args.sinex:
            rotation = neu_rotation(refs.mean(axis=0))
        references[baseline] = reference_by_day
        for key in keys:
            errors = (np.array([groups[key][e] for e in common]) - refs) @ rotation.T
            rmse = np.sqrt(np.mean(errors**2, axis=0))
            std = errors.std(axis=0, ddof=1)
            rows.append(dict(zip(('baseline','system','frequency','method'), key), samples=len(common),
                reference=source, N_rmse_m=rmse[0], E_rmse_m=rmse[1], U_rmse_m=rmse[2],
                three_dimensional_rmse_m=float(np.sqrt(np.mean(np.sum(errors**2,axis=1)))),
                N_std_m=std[0], E_std_m=std[1], U_std_m=std[2]))
    return rows, references


def residual_statistics(groups, baseline_groups):
    import numpy as np
    rows = []
    for identity in sorted({key[:3] for key in groups}):
        keys = sorted(key for key in groups if key[:3] == identity)
        candidates = [value for key, value in baseline_groups.items() if key[:3] == identity]
        if len(candidates) > 1:
            raise ValueError('Ambiguous uncorrected baseline: ' + str(identity))
        baseline = candidates[0] if candidates else None
        tables = [groups[key] for key in keys] + ([baseline] if baseline else [])
        common = sorted(set.intersection(*(set(table) for table in tables)))
        if len(common) < 2:
            raise ValueError('Need two common residual samples: ' + str(identity))
        variance = np.var([baseline[e] for e in common], ddof=1) if baseline else None
        for key in keys:
            values = np.array([groups[key][e] for e in common])
            rows.append(dict(zip(('baseline','system','frequency','method'),key), samples=len(common),
                mean_m=float(values.mean()), rms_m=float(np.sqrt(np.mean(values**2))),
                std_m=float(values.std(ddof=1)),
                VRR_percent=float(100*(1-values.var(ddof=1)/variance)) if variance is not None and variance > 0 else None))
    return rows


def write_csv(path, rows):
    if rows:
        with path.open('w',newline='',encoding='utf-8-sig') as stream:
            writer=csv.DictWriter(stream,fieldnames=list(rows[0]));writer.writeheader();writer.writerows(rows)


def bar_chart(rows, metrics, destination, title, ylabel):
    import numpy as np
    from matplotlib.figure import Figure
    from matplotlib.backends.backend_agg import FigureCanvasAgg
    fig=Figure(figsize=(max(8,len(rows)*0.7),5));FigureCanvasAgg(fig)
    axes=fig.add_subplot(111); x=np.arange(len(rows));width=0.8/len(metrics)
    for index,metric in enumerate(metrics):
        values=[float('nan') if row.get(metric) is None else row[metric] for row in rows]
        axes.bar(x-0.4+width/2+index*width,values,width,label=metric)
    axes.set_xticks(x,[f"{r['system']}/F{r['frequency']}\n{r['method']}" for r in rows])
    axes.set_title(title);axes.set_ylabel(ylabel);axes.legend();axes.grid(axis='y',alpha=.3)
    fig.tight_layout();fig.savefig(destination,dpi=600);fig.clear()


def analyze(args):
    root=Path(args.input).resolve()
    if not root.is_dir():raise ValueError('Input directory does not exist')
    output=Path(args.output).resolve()
    if output==root or root in output.parents:raise ValueError('Analysis output must be outside input directory')
    pos=read_groups(root,'.pos');res=read_groups(root,'.res')
    if not pos and not res:raise ValueError('No recognized .pos/.res files found')
    positions,references=position_statistics(pos,args)
    if args.uncorrected and not Path(args.uncorrected).is_dir():
        raise ValueError('Uncorrected input directory does not exist')
    baseline=read_groups(Path(args.uncorrected),'.res') if args.uncorrected else {}
    if any(key[3] not in {'UF','ddr'} for key in baseline):
        raise ValueError('Uncorrected directory must contain only UF/ddr-labeled residuals')
    residuals=residual_statistics(res,baseline)
    output.mkdir(parents=True,exist_ok=True)
    write_csv(output/'positions.csv',positions);write_csv(output/'residuals.csv',residuals)
    for baseline in sorted({r['baseline'] for r in positions+residuals}):
        p=[r for r in positions if r['baseline']==baseline];r=[r for r in residuals if r['baseline']==baseline]
        if p:bar_chart(p,['N_rmse_m','E_rmse_m','U_rmse_m','three_dimensional_rmse_m'],output/(baseline+'_position_bar.png'),baseline+' | '+p[0]['reference'],'Deviation (m)')
        if r:
            bar_chart(r,['rms_m','std_m'],output/(baseline+'_residual_bar.png'),baseline+' | matched residuals','Residual (m)')
            if any(row['VRR_percent'] is not None for row in r):bar_chart(r,['VRR_percent'],output/(baseline+'_vrr_bar.png'),baseline+' | variance reduction','VRR (%)')
    (output/'references.json').write_text(json.dumps(references,indent=2),encoding='utf-8')
    note='Shared-mean reference measures stability, NOT truth-based accuracy. VRR requires supplied uncorrected matched residuals. No baseline or zero baseline variance: VRR omitted. Position epochs are common across all compared systems/methods per baseline; residual samples are common per system/frequency.'
    links=''.join(f'<li><a href="{escape(p.name,quote=True)}">{escape(p.name)}</a></li>' for p in sorted(output.iterdir()) if p.suffix in {'.csv','.png','.json'})
    (output/'report.html').write_text('<meta charset="utf-8"><h1>LSCMM comparison</h1><p>'+note+'</p><ul>'+links+'</ul>',encoding='utf-8')
    return output/'report.html'
