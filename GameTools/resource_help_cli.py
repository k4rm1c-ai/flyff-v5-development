"""Print beginner-friendly Resource Studio help and a source-derived draft example."""

import argparse
import json
from pathlib import Path

import legacy_resources as tables
import legacy_blocks as blocks
import legacy_ui as ui
import resource_help as help_registry


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True, help='Read-only resource directory')
    parser.add_argument('--file', choices=tuple(help_registry.SCHEMAS), help='One resource file; omit for all files')
    args = parser.parse_args(argv)
    names = (args.file,) if args.file else tuple(help_registry.SCHEMAS)
    output = {}
    help_registry.check_coverage()
    for name in names:
        source = (args.source / name).read_bytes()
        if name in tables.TABLES:
            doc = tables.parse(name, source)
        elif name in blocks.FILES:
            doc = blocks.parse(name, source)
        else:
            doc = ui.parse(name, source)
        help_registry.check_document_fields(doc)
        output[name] = {**help_registry.schema_for(name), 'example': help_registry.example_for(doc)}
    print(json.dumps(output, indent=2, ensure_ascii=False))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
