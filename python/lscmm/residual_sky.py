"""Render corrected DD residuals only; position states are not sky observations."""
from pathlib import Path


def plot_residual_sky(source, destination, limit=None):
    import numpy as np
    from matplotlib.figure import Figure
    from matplotlib.backends.backend_agg import FigureCanvasAgg
    data = np.loadtxt(source, comments='#', ndmin=2)
    if data.shape[1] < 3 or not np.isfinite(data[:, :3]).all():
        raise ValueError('Invalid residual sky table')
    figure = Figure(figsize=(7, 6))
    FigureCanvasAgg(figure)
    axes = figure.add_subplot(111, projection='polar')
    axes.set_theta_zero_location('N')
    axes.set_theta_direction(-1)
    axes.set_ylim(0, 90)
    axes.set_yticks([0, 30, 60, 90], ['90°', '60°', '30°', '0°'])
    # Symmetric scale preserves the sign and magnitude of residuals in metres.
    limit = max(float(np.max(np.abs(data[:, 2]))) if limit is None else float(limit), 1e-12)
    points = axes.scatter(np.deg2rad(data[:, 0]), 90 - data[:, 1], c=data[:, 2],
                          s=3, cmap='jet', vmin=-limit, vmax=limit, rasterized=True)
    axes.set_title(Path(source).stem, fontsize=9, pad=22)
    figure.colorbar(points, ax=axes, pad=0.12, label='Corrected DD residual (m)')
    destination = Path(destination)
    destination.parent.mkdir(parents=True, exist_ok=True)
    figure.savefig(destination, dpi=600, format='png', bbox_inches='tight')
    figure.clear()
    return destination
