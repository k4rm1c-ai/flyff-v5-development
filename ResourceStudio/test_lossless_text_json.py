"""Focused byte-level tests for the generic text JSON transport."""
import json
import unittest

import lossless_text_json as codec


class LosslessTextJsonTests(unittest.TestCase):
    def test_mixed_endings_comments_and_unterminated_line(self):
        original = b'#define A 1\r\n  // note\n\rvalue\t42'
        envelope = codec.pack(original, path='client/example.inc')
        self.assertEqual(envelope['lines'][0], ['comment_or_directive', '#define A 1', '\r\n'])
        self.assertEqual(codec.unpack(json.loads(json.dumps(envelope))), original)

    def test_bom_encodings(self):
        samples = [
            b'\xff\xfe' + 'Fire\r\n\uac00'.encode('utf-16-le'),
            b'\xfe\xff' + 'Fire\n\uac00'.encode('utf-16-be'),
            b'\xef\xbb\xbf' + 'Fire\n\uac00'.encode('utf-8'),
            '\uac00\ub098\r\n'.encode('cp949'),
            b'caf\xe9\r',
            b'',
        ]
        for raw in samples:
            with self.subTest(raw=raw[:8]):
                self.assertEqual(codec.unpack(codec.pack(raw)), raw)

    def test_reject_bad_structure_and_oversize(self):
        envelope = codec.pack(b'a\nb')
        envelope['lines'][0][2] = ''
        with self.assertRaises(ValueError):
            codec.unpack(envelope)
        with self.assertRaises(ValueError):
            codec.pack(b'x' * (codec.MAX_BYTES + 1))


if __name__ == '__main__':
    unittest.main()
