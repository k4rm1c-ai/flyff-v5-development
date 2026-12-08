"""Active-theme resolution distinguishes duplicate art from missing art."""
from __future__ import annotations

import json
import unittest
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent / "OriginalStudio"))
import native_ui

import studio_profile


class InterfaceAssetAuditTests(unittest.TestCase):
    def test_original_active_theme_resolution(self):
        path = studio_profile.WORK / 'ResourceStudioGroupedOriginal' / 'interface.json'
        group = json.loads(path.read_text(encoding='utf-8'))
        refs = {source['side']: source['asset_references'] for source in group['sources']
                if source['native_path'] == 'resdata.inc'}
        client = refs['client']
        # Compare with the actual current Client definitions, not a historical count.
        root = studio_profile.original_runtime()
        layout = native_ui.from_file(root)
        names = {a['texture'] for a in layout.apps if a['texture']}
        names.update(c['texture'] for a in layout.apps for c in a['controls'] if c['texture'])
        self.assertEqual({row['token'] for row in client}, names)
        active = {p.name.casefold() for p in (root / 'Client/Theme/Default').iterdir() if p.is_file()}
        self.assertEqual({row['token'] for row in client if row['audit_class'] == 'active_theme_found'},
                         {name for name in names if name.casefold() in active})
        missing = {row['token'] for row in client if row['audit_class'] == 'missing_client_asset'}
        self.assertEqual(missing, {name for name in names if name.casefold() not in active})
        self.assertEqual(missing, {'WndCharacter.bmp', 'WndQuickList.bmp', 'subBook.tga',
                                   'subLetter.tga', 'subScroll.tga', 'wndButtCancel.BMP',
                                   'wndButtClose.BMP', 'wndButtOk.BMP'})
        self.assertTrue(all(row['audit_class'] == 'server_ui_reference' for row in refs['server']))


if __name__ == '__main__':
    unittest.main()
