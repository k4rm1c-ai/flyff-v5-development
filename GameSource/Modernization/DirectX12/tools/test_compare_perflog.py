"""Tests for compare_perflog.py: python -m pytest tools/test_compare_perflog.py"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import compare_perflog as cp  # noqa: E402

DX9 = """2026-12-05 20:00:10 renderer=d3d9 mode=dx9 res=1024x768 frames=1200 fps=120.0 avg_ms=8.33 p50_ms=8.10 p99_ms=12.00 max_ms=20.00
2026-12-05 20:00:20 renderer=d3d9 mode=dx9 res=1024x768 frames=1200 fps=120.0 avg_ms=8.33 p50_ms=8.20 p99_ms=13.00 max_ms=18.00
2026-12-05 20:00:25 summary renderer=d3d9 mode=dx9 res=1024x768 seconds=20.0 frames=2400 fps=120.0 avg_ms=8.33 p50_ms=8.15 p99_ms=12.50 max_ms=20.00
"""

DX12_GOOD = """2026-12-05 20:10:10 renderer=d3d12 mode=dx12 res=1024x768 frames=1250 fps=125.0 avg_ms=8.00 p50_ms=7.90 p99_ms=12.10 max_ms=19.00 world_copy_ms=2.10 panels_per_frame=1.00 panel_ms=0.20 resolve_ms=2.30 readback=deferred routed=10 unsupported=0 draws=40 gpu_ms=1.20 mirrored=50
Render2DBridge: not routed to DirectX 12: texture format 50 (16x16, pool 1, usage 0x0)
2026-12-05 20:10:20 renderer=d3d12 mode=dx12 res=1024x768 frames=1250 fps=125.0 avg_ms=8.00 p50_ms=7.95 p99_ms=12.30 max_ms=17.00 world_copy_ms=2.20 panels_per_frame=1.00 panel_ms=0.20 resolve_ms=2.40 readback=deferred routed=10 unsupported=1 draws=40 gpu_ms=1.30 mirrored=50
2026-12-05 20:10:25 summary renderer=d3d12 mode=dx12 res=1024x768 seconds=20.0 frames=2500 fps=125.0 avg_ms=8.00 p50_ms=7.92 p99_ms=12.20 max_ms=19.00 world_copy_ms=2.15 panels_per_frame=1.00 panel_ms=0.20 resolve_ms=2.35 readback=deferred routed=20 unsupported=1
"""

DX12_SLOW_NO_SUMMARY = """2026-12-05 20:10:10 renderer=d3d12 mode=dx12 res=1024x768 frames=900 fps=90.0 avg_ms=11.11 p50_ms=10.50 p99_ms=20.00 max_ms=40.00 world_copy_ms=6.00 panels_per_frame=2.00 panel_ms=0.60 resolve_ms=0.00 readback=immediate routed=10 unsupported=0 draws=40 gpu_ms=1.20 mirrored=50
2026-12-05 20:10:20 renderer=d3d12 mode=dx12 res=1024x768 frames=1100 fps=110.0 avg_ms=9.09 p50_ms=9.00 p99_ms=16.00 max_ms=30.00 world_copy_ms=5.00 panels_per_frame=2.00 panel_ms=0.50 resolve_ms=0.00 readback=immediate routed=10 unsupported=0 draws=40 gpu_ms=1.20 mirrored=50
"""


def write(tmp_path, name, text):
    p = tmp_path / name
    p.write_text(text, encoding='utf-8')
    return str(p)


def test_summary_used_and_no_regression(tmp_path, capsys):
    a, b = write(tmp_path, 'a.log', DX9), write(tmp_path, 'b.log', DX12_GOOD)
    run = cp.load(b)
    assert run.exact and run.mode == 'dx12' and run.frames == 2500 and run.p50_ms == 7.92
    assert run.readback == 'deferred' and run.costs['resolve_ms'] == 2.35
    assert cp.main([a, b]) == 0
    out = capsys.readouterr().out
    assert '| FPS | 120.00 | 125.00 | +4.2% |' in out
    assert 'End-of-frame readback (ms)' in out and 'Regressions over 10%: none' in out


def test_windows_combined_without_summary(tmp_path):
    run = cp.load(write(tmp_path, 'b.log', DX12_SLOW_NO_SUMMARY))
    assert not run.exact and run.windows == 2 and run.frames == 2000
    assert abs(run.seconds - 20.0) < 1e-9 and abs(run.fps - 100.0) < 1e-9
    assert abs(run.avg_ms - (11.11 * 900 + 9.09 * 1100) / 2000) < 1e-9
    assert run.max_ms == 40.0
    assert abs(run.costs['world_copy_ms'] - (6.0 * 900 + 5.0 * 1100) / 2000) < 1e-9


def test_regressions_flagged(tmp_path, capsys):
    a, b = write(tmp_path, 'a.log', DX9), write(tmp_path, 'b.log', DX12_SLOW_NO_SUMMARY)
    assert cp.main([a, b]) == 1
    out = capsys.readouterr().out
    assert '**regression**' in out
    assert 'FPS: 120.00 -> 100.00' in out and '99th percentile frame (ms)' in out
    assert 'percentiles approximate' in out


def test_skip_drops_warmup_and_ignores_summary(tmp_path):
    run = cp.load(write(tmp_path, 'b.log', DX12_GOOD), skip=1)
    assert not run.exact and run.windows == 1 and run.frames == 1250 and run.p99_ms == 12.30


def test_last_session_only(tmp_path):
    run = cp.load(write(tmp_path, 'b.log', DX12_SLOW_NO_SUMMARY + DX12_GOOD))
    assert run.exact and run.frames == 2500
    run = cp.load(write(tmp_path, 'c.log', DX12_GOOD + DX12_SLOW_NO_SUMMARY))   # last session crashed: windows
    assert not run.exact and run.frames == 2000


def test_mode_and_resolution_warnings(tmp_path, capsys):
    a = write(tmp_path, 'a.log', DX12_GOOD)
    b = write(tmp_path, 'b.log', DX9.replace('1024x768', '1280x720'))
    cp.main([a, b])
    out = capsys.readouterr().out
    assert 'expected dx9' in out and 'expected dx12' in out and 'resolutions differ' in out


def test_threshold_and_unusable_input(tmp_path):
    a, b = write(tmp_path, 'a.log', DX9), write(tmp_path, 'b.log', DX12_SLOW_NO_SUMMARY)
    assert cp.main([a, b, '--threshold', '150']) == 0
    empty = write(tmp_path, 'e.log', 'Render2DBridge: not routed to DirectX 12: x\n')
    assert cp.main([a, empty]) == 2
    assert cp.main([a, str(tmp_path / 'missing.log')]) == 2


def test_old_format_lines_without_mode(tmp_path):
    old = "2026-12-04 10:00:00 renderer=d3d12 frames=600 fps=60.0 avg_ms=16.67 p99_ms=20.00 max_ms=25.00 world_copy_ms=3.00 panels_per_frame=0.00 panel_ms=0.00 routed=0 unsupported=0 draws=10 gpu_ms=1.00 mirrored=5\n"
    run = cp.load(write(tmp_path, 'o.log', old))
    assert run.mode == 'dx12' and run.res == '?' and run.p50_ms == 0.0 and run.fps == 60.0
