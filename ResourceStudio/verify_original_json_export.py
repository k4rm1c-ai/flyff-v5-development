"""Check safe Original JSON coverage without treating live logs as authored resources."""
from __future__ import annotations

import json
from pathlib import Path

from original_text_bundle import exportable
import studio_profile


def verify(catalog: Path, output: Path) -> dict:
    total = 0
    missing = []
    blocked = []
    stale_authored = []
    volatile_metadata = 0
    with (catalog / 'files.jsonl').open(encoding='utf-8') as stream:
        for line in stream:
            row = json.loads(line)
            destination = output / 'files' / row['side'] / (row['path'] + '.json')
            if not exportable(Path(row['path'])):
                if destination.exists():
                    blocked.append(f"{row['side']}/{row['path']}")
                continue
            total += 1
            if not destination.is_file():
                missing.append(f"{row['side']}/{row['path']}")
                continue
            # Operational logs are live output, not resource authoring inputs.
            # Their hash can change while Neuz and the seven servers run.
            if row['family'] == 'operational' and row['extension'] in {'.log', '.dmp'}:
                volatile_metadata += 1
                continue
            doc = json.loads(destination.read_text(encoding='utf-8'))
            if doc['source_sha256'].upper() != row['sha256'].upper():
                stale_authored.append(f"{row['side']}/{row['path']}")
    return {'safe_records': total, 'missing': missing,
            'blocked_present': blocked, 'stale_authored': stale_authored,
            'operational_metadata_not_hash_gated': volatile_metadata}


if __name__ == '__main__':
    catalog, _ = studio_profile.selected('original')
    result = verify(catalog, studio_profile.WORK / 'ResourceStudioJsonOriginal')
    print(json.dumps(result))
    raise SystemExit(1 if any(result[key] for key in ('missing', 'blocked_present', 'stale_authored')) else 0)
