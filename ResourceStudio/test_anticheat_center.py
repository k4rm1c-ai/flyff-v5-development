import json
import tempfile
import unittest
from datetime import datetime
from pathlib import Path

import anticheat_center as ac


def make_root(tmp):
    root = Path(tmp)
    (root / 'Server' / 'Resource').mkdir(parents=True)
    return root


def event(t, pid, name, check, score, action, detail='d'):
    return json.dumps({'time': t, 'playerId': pid, 'name': name, 'check': check, 'score': score,
                       'action': action, 'packet': 0, 'detail': detail})


class AntiCheatCenterTests(unittest.TestCase):
    def test_defaults_without_ini(self):
        with tempfile.TemporaryDirectory() as tmp:
            cfg = ac.config(make_root(tmp))
            self.assertEqual(cfg['mode'], 1)
            self.assertFalse(cfg['exists'])
            self.assertEqual(cfg['values']['KickScore'], 100)

    def test_save_round_trip_and_ini_format(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            saved = ac.save_config(root, {'mode': 2, 'values': {'TeleportDistance': 75, 'KickScore': 150}})
            self.assertEqual(saved['mode'], 2)
            self.assertEqual(saved['values']['TeleportDistance'], 75.0)
            self.assertEqual(saved['values']['KickScore'], 150)
            text = (root / 'Server' / 'Resource' / 'AntiCheat.ini').read_bytes().decode('ascii')
            self.assertIn('[AntiCheat]\r\nMode=2\r\n', text)
            self.assertIn('\r\nTeleportDistance=75\r\n', text)
            for line in text.splitlines():           # values never carry inline comments
                if '=' in line and not line.startswith(';'):
                    self.assertNotIn(';', line)

    def test_save_rejects_bad_input(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            for bad in ({'mode': 9}, {'mode': True}, {'mode': 1, 'values': {'Nope': 1}},
                        {'mode': 1, 'values': {'KickScore': -5}}, {'mode': 1, 'values': {'KickScore': 'x'}}, []):
                with self.assertRaises(ValueError):
                    ac.save_config(root, bad)
            self.assertFalse((root / 'Server' / 'Resource' / 'AntiCheat.ini').exists())

    def test_ini_parse_matches_windows_rules(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            (root / 'Server' / 'Resource' / 'AntiCheat.ini').write_text(
                '[Other]\nMode=3\n[anticheat]\nmode=2\nkickscore = 40\nMeleeRange=abc\nDecayPerSec=999\n')
            cfg = ac.config(root)
            self.assertEqual(cfg['mode'], 2)
            self.assertEqual(cfg['values']['KickScore'], 40)
            self.assertEqual(cfg['values']['MeleeRange'], 12.0)      # invalid -> default
            self.assertEqual(cfg['values']['DecayPerSec'], 100.0)    # clamped

    def test_events_and_summary(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = make_root(tmp)
            now = datetime.now().replace(microsecond=0)
            t = now.strftime('%Y-%m-%dT%H:%M:%S')
            lines = [event(t, 7, 'Speedy', 'SpeedHack', 8, 'blocked'),
                     'not json', '{"partial": true}',
                     event(t, 7, 'Speedy', 'Teleport', 33, 'blocked'),
                     event(t, 9, 'Flood', 'PacketFlood', 10, 'logged'),
                     event('2020-01-01T00:00:00', 9, 'Flood', 'PacketFlood', 105, 'kicked')]
            (root / 'Server' / 'Resource' / 'AntiCheat.jsonl').write_text('\n'.join(lines) + '\n', encoding='utf-8')
            st = ac.status(root)
            self.assertEqual(len(st['feed']), 4)
            self.assertEqual(st['feed'][0]['score'], 105)             # newest first
            self.assertEqual(st['players'][0]['name'], 'Flood')       # highest current score first
            self.assertEqual(st['players'][0]['kicks'], 1)
            speedy = next(p for p in st['players'] if p['playerId'] == 7)
            self.assertEqual(speedy['checks'], {'SpeedHack': 1, 'Teleport': 1})
            self.assertEqual(st['last24h']['events'], 3)              # 2020 event is outside 24h
            self.assertEqual(st['last24h']['actions'], {'blocked': 2, 'logged': 1})
            self.assertEqual(sum(st['last24h']['hourly']), 3)

    def test_missing_resource_folder(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):
                ac.status(Path(tmp))


if __name__ == '__main__':
    unittest.main()
