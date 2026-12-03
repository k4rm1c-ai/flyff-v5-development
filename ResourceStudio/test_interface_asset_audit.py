"""Active-theme resolution distinguishes duplicate art from missing art."""
from __future__ import annotations

import json
import unittest

import studio_profile


class InterfaceAssetAuditTests(unittest.TestCase):
    def test_original_active_theme_resolution(self):
        path = studio_profile.WORK / 'ResourceStudioGroupedOriginal' / 'interface.json'
        group = json.loads(path.read_text(encoding='utf-8'))
        refs = {source['side']: source['asset_references'] for source in group['sources']
                if source['native_path'] == 'resdata.inc'}
        client = refs['client']
        self.assertEqual(sum(row['audit_class'] == 'active_theme_found' for row in client), 143)
        missing = {row['token'] for row in client if row['audit_class'] == 'missing_client_asset'}
        self.assertEqual(missing, {'WndCharacter.bmp', 'WndQuickList.bmp', 'subBook.tga',
                                   'subLetter.tga', 'subScroll.tga', 'wndButtCancel.BMP',
                                   'wndButtClose.BMP', 'wndButtOk.BMP'})
        self.assertTrue(all(row['audit_class'] == 'server_ui_reference' for row in refs['server']))


if __name__ == '__main__':
    unittest.main()
