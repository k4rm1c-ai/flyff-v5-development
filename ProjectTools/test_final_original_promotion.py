"""Small restore contract test; never touches the real Original or Git checkout."""
from pathlib import Path
from tempfile import TemporaryDirectory

import final_original_promotion as promotion


def test_complete_original_layout_roundtrip():
    with TemporaryDirectory() as temporary:
        base = Path(temporary)
        original, repo, restored = (base / name for name in ('original', 'repo', 'restored'))
        for part in promotion.PARTS:
            folder = original / part
            folder.mkdir(parents=True)
            (folder / 'marker.txt').write_text(part, encoding='utf-8')
        for name in promotion.ROOT_FILES:
            (original / name).write_text(name, encoding='utf-8')
        doc = promotion.enumerate_tree(original, True)
        assert len(doc['files']) == len(promotion.PARTS) + len(promotion.ROOT_FILES)
        assert {'FinalRuntime/Root/Start Game.bat', 'FinalRuntime/scripts/marker.txt',
                'ResourceStudio/marker.txt', 'GameTools/marker.txt'} <= {
                    row['target'] for row in doc['files']}
        promotion.copy_manifest(doc, original, repo, 'sync', True, False)
        assert not promotion.verify(doc, repo, 'repo')['failed']
        promotion.copy_manifest(doc, repo, restored, 'restore', True, False)
        assert not promotion.verify(doc, restored, 'restored')['failed']


def test_secret_audit_returns_paths_only():
    with TemporaryDirectory() as temporary:
        base = Path(temporary)
        for part in promotion.PARTS:
            (base / part).mkdir()
        for name in promotion.ROOT_FILES:
            (base / name).write_text(name, encoding='utf-8')
        sample = base / 'Tools' / 'sample.txt'
        sample.write_text('password=sample_value_123\n', encoding='utf-8')
        document = promotion.enumerate_tree(base, False)
        report = promotion.secret_audit(document, base)
        assert report['files_with_possible_secrets'] == 1
        assert report['paths'][0]['path'] == 'Tools/sample.txt'
        assert 'sample_value_123' not in str(report)


if __name__ == '__main__':
    test_complete_original_layout_roundtrip()
    test_secret_audit_returns_paths_only()
    print('PASS: complete Original folder and root-file restore contract')
