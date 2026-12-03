"""Explicit resource roots for final, staging, and copied QA Studio profiles."""
from __future__ import annotations

import json
import os
from pathlib import Path

HERE = Path(__file__).resolve().parent


def repair_root() -> Path:
    # Installed beside the final game tree: Original is the only implicit profile.
    if HERE.parent.name == 'FlyffOriginalV5' and (HERE.parent / 'Client').is_dir():
        return HERE.parent
    configured = os.environ.get('FLYFF_REPAIR_ROOT', '').strip()
    if configured:
        root = Path(configured).expanduser().resolve()
    elif HERE.name == 'ResourceStudioCurrent231' and HERE.parent.name == 'RefactoringWorkspace001':
        # The original isolated authoring workspace keeps its existing default.
        root = HERE.parents[1]
    else:
        raise RuntimeError('Set FLYFF_REPAIR_ROOT to the existing repair workspace before starting Resource Studio')
    if not (root / 'RefactoringWorkspace001').is_dir():
        raise RuntimeError(f'FLYFF_REPAIR_ROOT is not a repair workspace: {root}')
    return root


REPAIR = repair_root()
WORK = HERE if REPAIR == HERE.parent else REPAIR / 'RefactoringWorkspace001'
LOCAL_CATALOG = HERE / 'catalog'
CATALOG = (LOCAL_CATALOG if (LOCAL_CATALOG / 'summary.json').is_file()
           else WORK / 'ResourceStudioCurrent231' / 'catalog')


def copied_runtime() -> Path:
    if WORK == HERE:
        raise RuntimeError('Copied QA profile is unavailable in the installed Original Studio')
    summary = CATALOG / 'summary.json'
    if not summary.is_file():
        raise RuntimeError(f'Copied resource catalog is missing: {summary}; generate it in the isolated repair workspace')
    runtime = Path(json.loads(summary.read_text(encoding='utf-8'))['runtime']).resolve()
    if not runtime.is_relative_to(WORK) or runtime.name != 'RuntimeBase':
        raise RuntimeError(f'Catalog runtime is outside the selected copied workspace: {runtime}')
    if not (runtime / 'Client').is_dir() or not (runtime / 'Server' / 'Resource').is_dir():
        raise RuntimeError(f'Copied runtime folders are missing: {runtime}')
    return runtime


def local_runtime() -> Path:
    if WORK == HERE:
        raise RuntimeError('Local staging profile is unavailable in the installed Original Studio')
    runtime = (REPAIR / 'Run').resolve()
    if not runtime.is_relative_to(REPAIR) or runtime.name != 'Run' or not (runtime / 'Client').is_dir() or not (runtime / 'Server' / 'Resource').is_dir():
        raise RuntimeError(f'Local staging resource folders are missing: {runtime}')
    return runtime


def original_runtime() -> Path:
    configured = os.environ.get('FLYFF_ORIGINAL_ROOT', '').strip()
    runtime = Path(configured).expanduser().resolve() if configured else (HERE.parent if WORK == HERE else Path.home() / 'FlyffOriginalV5').resolve()
    if not (runtime / 'Client').is_dir() or not (runtime / 'Server' / 'Resource').is_dir():
        raise RuntimeError(f'Original final resource folders are missing: {runtime}')
    return runtime


def selected(profile: str) -> tuple[Path, Path]:
    """Return the catalog and exact runtime for an explicit Studio profile."""
    if profile == 'copied':
        return CATALOG, copied_runtime()
    if profile == 'original':
        catalog = HERE / 'catalog_original'
        summary = catalog / 'summary.json'
        if not summary.is_file():
            raise RuntimeError(f'Original final catalog is missing: {summary}')
        runtime = original_runtime()
        catalog_runtime = Path(json.loads(summary.read_text(encoding='utf-8'))['runtime']).resolve()
        if catalog_runtime != runtime:
            raise RuntimeError(f'Original final catalog targets a different runtime: {catalog_runtime}')
        return catalog, runtime
    if profile == 'local':
        catalog = HERE / 'catalog_local'
        summary = catalog / 'summary.json'
        if not summary.is_file():
            raise RuntimeError(f'Local staging catalog is missing: {summary}')
        runtime = local_runtime()
        catalog_runtime = Path(json.loads(summary.read_text(encoding='utf-8'))['runtime']).resolve()
        if catalog_runtime != runtime:
            raise RuntimeError(f'Local staging catalog targets a different runtime: {catalog_runtime}')
        return catalog, runtime
    raise ValueError(f'Unknown Studio profile: {profile}')
