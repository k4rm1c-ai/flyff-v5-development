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


if __name__ == '__main__':
    test_complete_original_layout_roundtrip()
    print('PASS: complete Original folder and root-file restore contract')
