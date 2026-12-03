"""Explicit, copied-workspace profile for the standalone Resource Studio tree."""
from __future__ import annotations

import json
import os
from pathlib import Path

HERE = Path(__file__).resolve().parent


def repair_root() -> Path:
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
WORK = REPAIR / 'RefactoringWorkspace001'
LOCAL_CATALOG = HERE / 'catalog'
CATALOG = (LOCAL_CATALOG if (LOCAL_CATALOG / 'summary.json').is_file()
           else WORK / 'ResourceStudioCurrent231' / 'catalog')


def copied_runtime() -> Path:
    summary = CATALOG / 'summary.json'
    if not summary.is_file():
        raise RuntimeError(f'Copied resource catalog is missing: {summary}; generate it in the isolated repair workspace')
    runtime = Path(json.loads(summary.read_text(encoding='utf-8'))['runtime']).resolve()
    if not runtime.is_relative_to(WORK) or runtime.name != 'RuntimeBase':
        raise RuntimeError(f'Catalog runtime is outside the selected copied workspace: {runtime}')
    if not (runtime / 'Client').is_dir() or not (runtime / 'Server' / 'Resource').is_dir():
        raise RuntimeError(f'Copied runtime folders are missing: {runtime}')
    return runtime
