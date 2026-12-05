#!/usr/bin/env python3
"""Compare a Direct3D 9 run with a DirectX 12 run of the Neuz client.

Both runs write Render2D.log when started with -perflog (or PerfLog=1 in
neuz.ini). Usage:

    python compare_perflog.py dx9\\Render2D.log dx12\\Render2D.log [--skip 1] [--threshold 10]

Prints a Markdown table (FPS, average / median / 99th percentile / worst frame
time, and the DirectX 12 cost breakdown) and flags every metric where the
DirectX 12 run is worse than the Direct3D 9 run by more than --threshold percent.
Exit status: 0 = no regression, 1 = regression flagged, 2 = unusable input.

Each log line is "<date> <time> [summary] key=value ...". When a log holds a
"summary" line (written when the client exits normally) its exact whole-session
percentiles are used; otherwise the 10-second window lines are combined
(frame-weighted, which approximates the median and 99th percentile).
"""
from __future__ import annotations

import argparse
import sys
from dataclasses import dataclass, field
from pathlib import Path

COST_KEYS = ('world_copy_ms', 'panels_per_frame', 'panel_ms', 'resolve_ms', 'gpu_ms')


@dataclass
class Run:
    path: str
    mode: str = '?'
    res: str = '?'
    readback: str = ''
    windows: int = 0
    frames: int = 0
    seconds: float = 0.0
    fps: float = 0.0
    avg_ms: float = 0.0
    p50_ms: float = 0.0
    p99_ms: float = 0.0
    max_ms: float = 0.0
    exact: bool = False                      # from a summary line
    costs: dict = field(default_factory=dict)


def parse_line(line: str) -> tuple[bool, dict] | None:
    parts = line.split()
    if len(parts) < 3 or '=' not in line:
        return None
    is_summary = len(parts) > 2 and parts[2] == 'summary'
    values = {}
    for token in parts[2:]:
        if '=' in token:
            key, _, value = token.partition('=')
            values[key] = value
    if 'frames' not in values or 'avg_ms' not in values:
        return None                          # e.g. "Render2DBridge: not routed ..." notes
    return is_summary, values


def _f(values: dict, key: str, default: float = 0.0) -> float:
    try:
        return float(values.get(key, default))
    except ValueError:
        return default


def load(path: str, skip: int = 0) -> Run:
    """Loads the LAST session in the file (the log is appended to on every run)."""
    run = Run(path=path)
    windows, summary = [], None
    last_windows, last_summary = [], None
    for raw in Path(path).read_text(encoding='utf-8', errors='replace').splitlines():
        parsed = parse_line(raw)
        if not parsed:
            continue
        is_summary, values = parsed
        if is_summary:
            last_windows, last_summary = windows, values
            windows = []
        else:
            windows.append(values)
    if windows:                              # a last session without a summary (crash, still running)
        last_windows, last_summary = windows, None
    windows, summary = last_windows[skip:], last_summary
    if not windows and not summary:
        raise ValueError(f'{path}: no perf lines (was the client started with -perflog?)')
    source = windows or [summary]
    first = summary or source[0]
    run.mode = first.get('mode') or {'d3d12': 'dx12', 'd3d9': 'dx9'}.get(first.get('renderer', ''), first.get('renderer', '?'))
    run.res = first.get('res', '?')
    run.readback = first.get('readback', '')
    run.windows = len(windows)

    total_frames = sum(int(_f(w, 'frames')) for w in source)
    total_secs = sum(_f(w, 'frames') / _f(w, 'fps') for w in source if _f(w, 'fps') > 0)
    weight = lambda key: (sum(_f(w, key) * _f(w, 'frames') for w in source) / total_frames) if total_frames else 0.0
    run.frames = total_frames
    run.seconds = total_secs
    run.fps = total_frames / total_secs if total_secs else 0.0
    run.avg_ms = weight('avg_ms')
    run.p50_ms = weight('p50_ms')
    run.p99_ms = weight('p99_ms')
    run.max_ms = max(_f(w, 'max_ms') for w in source)
    present = {k for w in source for k in w}
    run.costs = {k: weight(k) for k in COST_KEYS if k in present}

    if summary and skip == 0:              # exact whole-session figures
        run.exact = True
        run.frames = int(_f(summary, 'frames'))
        run.seconds = _f(summary, 'seconds')
        run.fps = _f(summary, 'fps')
        run.avg_ms = _f(summary, 'avg_ms')
        run.p50_ms = _f(summary, 'p50_ms')
        run.p99_ms = _f(summary, 'p99_ms')
        run.max_ms = _f(summary, 'max_ms')
        run.costs.update({k: _f(summary, k) for k in COST_KEYS if k in summary})
    return run


# metric, label, higher_is_better
METRICS = [
    ('fps', 'FPS', True),
    ('avg_ms', 'Average frame (ms)', False),
    ('p50_ms', 'Median frame (ms)', False),
    ('p99_ms', '99th percentile frame (ms)', False),
    ('max_ms', 'Worst frame (ms)', False),
]


def change(base: float, new: float, higher_is_better: bool) -> float | None:
    """Percent change where positive = worse."""
    if base == 0:
        return None
    pct = (new - base) / base * 100.0
    return -pct if higher_is_better else pct


def compare(dx9: Run, dx12: Run, threshold: float) -> tuple[str, list[str]]:
    regressions = []
    rows = ['| Metric | Direct3D 9 | DirectX 12 | Change | |', '|---|---|---|---|---|']
    for key, label, better_high in METRICS:
        a, b = getattr(dx9, key), getattr(dx12, key)
        worse = change(a, b, better_high)
        if worse is None:
            text, flag = 'n/a', ''
        else:
            signed = (b - a) / a * 100.0
            text = f'{signed:+.1f}%'
            flag = ''
            if worse > threshold:
                flag = '**regression**'
                regressions.append(f'{label}: {a:.2f} -> {b:.2f} ({signed:+.1f}%)')
            elif worse < -threshold:
                flag = 'better'
        rows.append(f'| {label} | {a:.2f} | {b:.2f} | {text} | {flag} |')
    cost_labels = {
        'world_copy_ms': 'World copy per frame (ms)',
        'panels_per_frame': '3D previews per frame',
        'panel_ms': 'Per preview (ms)',
        'resolve_ms': 'End-of-frame readback (ms)',
        'gpu_ms': 'DirectX 12 GPU (ms)',
    }
    for key in COST_KEYS:
        if key in dx12.costs:
            rows.append(f'| {cost_labels[key]} | - | {dx12.costs[key]:.2f} | | DirectX 12 cost |')
    header = [
        f'Direct3D 9: `{dx9.path}`, mode={dx9.mode}, {dx9.res}, {dx9.frames} frames over {dx9.seconds:.0f} s'
        + (' (session summary)' if dx9.exact else f' ({dx9.windows} windows, percentiles approximate)'),
        f'DirectX 12: `{dx12.path}`, mode={dx12.mode}, {dx12.res}, {dx12.frames} frames over {dx12.seconds:.0f} s'
        + (f', readback={dx12.readback}' if dx12.readback else '')
        + (' (session summary)' if dx12.exact else f' ({dx12.windows} windows, percentiles approximate)'),
        '',
    ]
    warnings = []
    if dx9.mode != 'dx9':
        warnings.append(f'warning: first log is mode={dx9.mode}, expected dx9')
    if dx12.mode != 'dx12':
        warnings.append(f'warning: second log is mode={dx12.mode}, expected dx12')
    if dx9.res != dx12.res and '?' not in (dx9.res, dx12.res):
        warnings.append(f'warning: resolutions differ ({dx9.res} vs {dx12.res}); the comparison is not like for like')
    footer = [''] + warnings
    footer.append(f'Regressions over {threshold:g}%: ' + ('; '.join(regressions) if regressions else 'none'))
    return '\n'.join(header + rows + footer), regressions


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('dx9_log')
    ap.add_argument('dx12_log')
    ap.add_argument('--skip', type=int, default=0,
                    help='10-second windows to drop at the start of each session (loading, warm-up). '
                         'With 0 (default) the exact session summary is used when present.')
    ap.add_argument('--threshold', type=float, default=10.0, help='percent worse that counts as a regression; default 10')
    args = ap.parse_args(argv)
    try:
        dx9 = load(args.dx9_log, args.skip)
        dx12 = load(args.dx12_log, args.skip)
    except (OSError, ValueError) as exc:
        print(f'error: {exc}', file=sys.stderr)
        return 2
    report, regressions = compare(dx9, dx12, args.threshold)
    print(report)
    return 1 if regressions else 0


if __name__ == '__main__':
    sys.exit(main())
