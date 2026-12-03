"""Server references may identify Client-only visual and audio assets."""
import collections
import unittest

from build_catalog import resolve_reference


class RoleAwareReferenceTests(unittest.TestCase):
    def setUp(self):
        self.assets = {
            'server': collections.defaultdict(list, {'shared.dds': ['Texture/shared.dds']}),
            'client': collections.defaultdict(list, {
                'shared.dds': ['Texture/shared.dds'],
                'only.wav': ['Sound/only.wav'],
                'duplicate.bmp': ['ThemeA/duplicate.bmp', 'ThemeB/duplicate.bmp'],
            }),
        }

    def test_server_local_takes_precedence(self):
        self.assertEqual(resolve_reference('server', 'shared.dds', self.assets),
                         ('server', ['Texture/shared.dds']))

    def test_server_client_only_unique(self):
        self.assertEqual(resolve_reference('server', 'Sound\\only.wav', self.assets),
                         ('client', ['Sound/only.wav']))

    def test_ambiguity_and_missing_are_preserved(self):
        side, matches = resolve_reference('server', 'duplicate.bmp', self.assets)
        self.assertEqual((side, len(matches)), ('client', 2))
        self.assertEqual(resolve_reference('server', 'absent.dds', self.assets), ('server', []))

    def test_client_does_not_fall_back_to_server(self):
        self.assertEqual(resolve_reference('client', 'shared.dds', self.assets),
                         ('client', ['Texture/shared.dds']))
        self.assertEqual(resolve_reference('client', 'server-only.dds', self.assets), ('client', []))


if __name__ == '__main__':
    unittest.main()
