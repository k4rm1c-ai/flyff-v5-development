import unittest

import linked_text_codec as codec


class LinkedTextCodecTests(unittest.TestCase):
    def test_current_client_and_server_roundtrip(self):
        for side in ("Client", "Server"):
            with self.subTest(side=side):
                inspected = codec.inspect(side)
                source = codec.source_path(side, codec.TEXT_NAME).read_bytes()
                self.assertEqual(codec.render_text_draft(source, inspected["text"]["sha256"], []), source)
                self.assertGreater(len(inspected["text"]["entries"]), 1000)
                self.assertFalse(inspected["linkage"]["duplicate_text_ids"])

    def test_edit_changes_only_the_selected_utf16_value(self):
        source = codec.source_path("Client", codec.TEXT_NAME).read_bytes()
        inspected = codec.parse_text(source)
        item = next(e for e in inspected["entries"] if e["id"] == "TID_APP_NAVIGATOR")
        field = item["languages"]["ENG"]
        change = {"id": item["id"], "language": "ENG", "old_value": field["value"], "new_value": "Navigator Test"}
        draft = codec.render_text_draft(source, inspected["sha256"], [change])
        self.assertEqual(draft[:field["start"]], source[:field["start"]])
        self.assertEqual(draft[field["start"]:field["start"]+len("Navigator Test".encode("utf-16le"))], "Navigator Test".encode("utf-16le"))
        self.assertEqual(draft[field["start"]+len("Navigator Test".encode("utf-16le")):], source[field["end"]:])
        self.assertEqual(codec.parse_text(draft)["entries"][1]["languages"]["ENG"]["value"], "Navigator Test")

    def test_stale_source_and_multiline_rejected(self):
        source = codec.source_path("Client", codec.TEXT_NAME).read_bytes()
        with self.assertRaisesRegex(ValueError, "source changed"):
            codec.render_text_draft(source, "0" * 64, [])
        with self.assertRaisesRegex(ValueError, "single line"):
            codec.render_text_draft(source, codec.digest(source), [{"id": "TID_APP_NAVIGATOR", "language": "ENG", "old_value": "Navigator", "new_value": "Line\nBreak"}])


if __name__ == "__main__":
    unittest.main()
