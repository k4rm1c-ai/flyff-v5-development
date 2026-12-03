"""Read-only file-by-file comparison for the original FlyFF v5 promotion review."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

DEFAULT_ORIGINAL = Path(r'C:\Users\jenca\FlyffOriginalV5')
DEFAULT_REPAIR = Path(r'C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair')
DEFAULT_GIT = Path(__file__).resolve().parents[1]


def files(root: Path) -> dict[str, Path]:
    return {p.relative_to(root).as_posix(): p for p in root.rglob('*') if p.is_file()}


def sha(path: Path) -> str:
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def compare(source: Path, target: Path, label: str, target_label: str) -> list[dict]:
    s, t = files(source), files(target) if target.exists() else {}
    rows = []
    for relative in sorted(s.keys() | t.keys(), key=str.casefold):
        a, b = s.get(relative), t.get(relative)
        if a and b and a.stat().st_size == b.stat().st_size:
            ah, bh = sha(a), sha(b)
            state = 'identical' if ah == bh else 'different'
        else:
            ah, bh = sha(a) if a else None, sha(b) if b else None
            state = 'add' if a and not b else 'target_only' if b and not a else 'different'
        rows.append({'relative_path': relative, 'source': str(a) if a else None,
                     'target': str(b) if b else str(target / relative),
                     'source_sha256': ah, 'target_sha256': bh,
                     'source_bytes': a.stat().st_size if a else None,
                     'target_bytes': b.stat().st_size if b else None,
                     'state': state, 'source_set': label, 'target_set': target_label})
    return rows


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument('--original', type=Path, default=DEFAULT_ORIGINAL)
    ap.add_argument('--repair', type=Path, default=DEFAULT_REPAIR)
    ap.add_argument('--git-root', type=Path, default=DEFAULT_GIT)
    ap.add_argument('--output', type=Path, default=DEFAULT_GIT / 'ProjectDocs/original-promotion-audit.json')
    args = ap.parse_args()
    sets = [('source_candidate_vs_repair', args.git_root / 'GameSource', args.repair / 'Source'),
            ('source_candidate_vs_original', args.git_root / 'GameSource', args.original / 'Source'),
            ('client_runtime_vs_original', args.repair / 'Run/Client', args.original / 'Client'),
            ('server_runtime_vs_original', args.repair / 'Run/Server', args.original / 'Server')]
    comparisons = {}
    for label, source, target in sets:
        comparisons[label] = {'source_root': str(source), 'target_root': str(target),
                              'rows': compare(source, target, str(source), str(target))}
    summary = {name: {state: sum(x['state'] == state for x in data['rows'])
                      for state in ('identical', 'different', 'add', 'target_only')}
               for name, data in comparisons.items()}
    result = {'schema': 'flyff-original-promotion-audit-v1', 'mode': 'read_only_no_promotion',
              'summary': summary, 'comparisons': comparisons}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, separators=(',', ':')), encoding='utf-8')
    print(json.dumps(summary, indent=2))


if __name__ == '__main__':
    main()
