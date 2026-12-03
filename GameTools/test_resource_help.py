"""Keep Studio help aligned with every currently parsed semantic field."""

import unittest
from pathlib import Path

import legacy_resources as tables
import legacy_blocks as blocks
import legacy_ui as ui
import resource_help as help_registry


RUNTIME_ROOT = Path(__file__).resolve().parents[1] / 'FullDbClone175' / 'RuntimeBase'


class ResourceHelpTests(unittest.TestCase):
    def test_supported_formats_and_source_fields_are_explained(self):
        self.assertEqual(help_registry.check_coverage(), 11)
        if not RUNTIME_ROOT.exists():
            self.skipTest('Copied resource sample is not available')
        for side in ('Client', 'Server/Resource'):
            root = RUNTIME_ROOT / side
            for name in help_registry.SCHEMAS:
                with self.subTest(side=side, resource=name):
                    source = (root / name).read_bytes()
                    if name in tables.TABLES:
                        doc = tables.parse(name, source)
                    elif name in blocks.FILES:
                        doc = blocks.parse(name, source)
                    else:
                        doc = ui.parse(name, source)
                    self.assertGreater(help_registry.check_document_fields(doc), 0)
                    example = help_registry.example_for(doc)
                    if example.get('editable'):
                        self.assertIn('draft_value', example)
                    else:
                        self.assertIn('draft', example)


if __name__ == '__main__':
    unittest.main()
