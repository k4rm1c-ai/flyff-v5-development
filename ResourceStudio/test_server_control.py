import json
import subprocess
import sys
import time
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import server_control as sc


class FakeRunner:
    def __init__(self, rows):
        self.rows = rows
        self.commands = []

    def __call__(self, args, timeout):
        self.commands.append(args)
        if 'Get-CimInstance Win32_Process' in args[-1]:
            return subprocess.CompletedProcess(args, 0, json.dumps(self.rows), '')
        return subprocess.CompletedProcess(args, 0, 'Preflight passed.\n', '')


class ServerControlTests(unittest.TestCase):
    def setUp(self):
        sc._pending.clear()

    def test_detached_child_does_not_hold_launcher_output_open(self):
        # Child deliberately inherits standard handles and outlives parent.
        # The old capture-pipe runner waits for EOF from this child.
        with tempfile.TemporaryDirectory() as td:
            marker = Path(td) / 'release'
            done = Path(td) / 'done'
            child = ("import pathlib,time,sys; p=pathlib.Path(sys.argv[1]); "
                     "d=pathlib.Path(sys.argv[2]); deadline=time.monotonic()+10; "
                     "exec('while not p.exists() and time.monotonic()<deadline:\\n time.sleep(.05)'); "
                     "d.touch()")
            parent = ("import subprocess,sys; subprocess.Popen([sys.executable,'-B','-c',sys.argv[1],sys.argv[2],sys.argv[3]]); "
                      "print('launcher completed',flush=True)")
            try:
                result=sc._run([sys.executable,'-B','-c',parent,child,str(marker),str(done)],4)
                self.assertEqual(result.returncode,0)
                self.assertIn('launcher completed',result.stdout)
                self.assertFalse(done.exists())
            finally:
                marker.touch()
                deadline=time.monotonic()+12
                while not done.exists() and time.monotonic()<deadline:time.sleep(.05)
                self.assertTrue(done.exists(), 'Detached fixture did not exit')

    def test_launcher_timeout_is_action_error(self):
        with self.assertRaisesRegex(ValueError,'inspect process and save state'):
            sc._run([sys.executable,'-B','-c','import time;time.sleep(5)'],.1)

    def test_refuses_noncanonical_root(self):
        with tempfile.TemporaryDirectory() as other:
            with self.assertRaisesRegex(ValueError, 'canonical Original'):
                sc.status(Path(other), FakeRunner([]))

    def test_start_preview_and_one_time_execution(self):
        runner = FakeRunner([])
        result = sc.preview('start', runner=runner)
        self.assertEqual(result['action'], 'start')
        self.assertTrue(any('-PreflightOnly' in c and '-NoClient' in c for c in runner.commands))
        outcome = sc.execute('start', result['token'], runner=runner)
        self.assertTrue(outcome['ok'])
        self.assertTrue(any(c[-1] == '-NoClient' and '-PreflightOnly' not in c for c in runner.commands))
        with self.assertRaisesRegex(ValueError, 'expired or already used'):
            sc.execute('start', result['token'], runner=runner)

    def test_stop_requires_closed_client_before_script(self):
        rows = [{'Name': 'Neuz.exe', 'ProcessId': 22,
                 'ExecutablePath': str(sc.ROOT / sc.BINARIES['Neuz'])}]
        runner = FakeRunner(rows)
        with self.assertRaisesRegex(ValueError, 'Log out normally'):
            sc.preview('stop', runner=runner)
        self.assertFalse(any('-File' in c for c in runner.commands))

    def test_refuses_foreign_same_named_process(self):
        runner = FakeRunner([{'Name': 'WorldServer.exe', 'ProcessId': 44,
                              'ExecutablePath': r'C:\Copied\WorldServer.exe'}])
        with self.assertRaisesRegex(ValueError, 'outside Original'):
            sc.preview('start', runner=runner)

    def test_rechecks_state_before_stop(self):
        rows = [{'Name': 'WorldServer.exe', 'ProcessId': 55,
                 'ExecutablePath': str(sc.ROOT / sc.BINARIES['WorldServer'])}]
        runner = FakeRunner(rows)
        token = sc.preview('stop', runner=runner)['token']
        runner.rows.append({'Name': 'Neuz.exe', 'ProcessId': 66,
                            'ExecutablePath': str(sc.ROOT / sc.BINARIES['Neuz'])})
        with self.assertRaisesRegex(ValueError, 'Log out normally'):
            sc.execute('stop', token, runner=runner)
        self.assertEqual(sum('-File' in c and '-PreflightOnly' not in c for c in runner.commands), 0)


if __name__ == '__main__':
    unittest.main()
