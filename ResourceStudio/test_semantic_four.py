"""Focused source-preservation checks for four resource codecs."""
from pathlib import Path
import tempfile

import semantic_four as m
import studio_profile

BASE = studio_profile.original_runtime() if studio_profile.WORK == studio_profile.HERE else (
    Path(__file__).resolve().parent.parent / 'FullDbClone175' / 'RuntimeBase')


def main():
    for name in m.NAMES:
        result = m.verify_pair(BASE / 'Client' / name, BASE / 'Server/Resource' / name, name)
        assert result['byte_identical'] and result['roundtrip']
        raw = (BASE / 'Client' / name).read_bytes()
        doc = m.inspect(name, raw)
        assert len(doc['records']) == len({r['key'] for r in doc['records']})
        with tempfile.TemporaryDirectory() as folder:
            jp, sidecar = m.import_file(name, BASE / 'Client' / name, Path(folder))
            assert jp.is_file() and sidecar.read_bytes() == raw
        print(name, len(doc['records']), 'paired exact-byte roundtrip')

    raw = (BASE / 'Client/Constant.inc').read_bytes()
    doc = m.inspect('Constant.inc', raw)
    changed = m.export(doc, raw, [{'record': doc['records'][0]['key'], 'field': 'multiplier', 'value': '1.5'}])
    assert changed != raw and b'itemDropRate = 1.5' in changed
    try:
        m.export(doc, raw + b' ', [])
        raise AssertionError('hash guard failed')
    except ValueError:
        pass

    raw = (BASE / 'Client/etc.inc').read_bytes()
    doc = m.inspect('etc.inc', raw)
    changed = m.export(doc, raw, [{'record': doc['records'][0]['key'], 'field': 'english', 'value': '"Traveler"'}])
    assert changed != raw and '"Traveler"'.encode('utf-16le') in changed
    try:
        m.export(doc, raw, [{'record': doc['records'][0]['key'], 'field': 'english', 'value': 'bad\ntext'}])
        raise AssertionError('line-break guard failed')
    except ValueError:
        pass
    print('typed drafts and guards passed')


if __name__ == '__main__':
    main()
