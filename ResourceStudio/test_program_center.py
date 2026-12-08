import json
import subprocess
import time
import unittest
from unittest.mock import patch
from pathlib import Path

import program_center as pc


class ProgramCenterTests(unittest.TestCase):
    def setUp(self):
        with pc._lock:
            pc._pending.clear()
            pc._job.clear()
            pc._job['state'] = 'idle'

    def test_rejects_noncanonical_root(self):
        with self.assertRaisesRegex(ValueError, 'canonical Original'):
            pc.snapshot(Path('C:/Other'))

    def test_inventory_has_canonical_programs_and_file_parity(self):
        data = pc.snapshot()
        self.assertEqual(len(data['programs']), 10)
        self.assertEqual(len({p['name'] for p in data['programs']}), 10)
        self.assertEqual(data['profile'], 'Original')
        self.assertTrue(all(p['project'].startswith('Source/Program/') for p in data['programs']))
        self.assertTrue(all(p['build']['path'].startswith('Run/') for p in data['programs']))

    def test_build_worker_node_reuse_disabled(self):
        with patch.object(pc.subprocess, 'run', return_value=subprocess.CompletedProcess([], 0, '', '')) as run:
            pc._run(['fixed-build-command'], 30)
            self.assertEqual(run.call_args.kwargs['env']['MSBUILDDISABLENODEREUSE'], '1')
            self.assertEqual(run.call_args.kwargs['timeout'], 30)

    def test_build_is_single_use_and_uses_original_build_only(self):
        calls = []

        def runner(args, timeout):
            calls.append((args, timeout))
            return subprocess.CompletedProcess(args, 0, 'Build passed', '')

        token = pc.preview()['token']
        pc.execute(token, runner=runner)
        with self.assertRaisesRegex(ValueError, 'already used'):
            pc.execute(token, runner=runner)
        for _ in range(100):
            with pc._lock:
                if pc._job['state'] != 'running':
                    break
            time.sleep(.01)
        self.assertEqual(pc._job['state'], 'passed')
        self.assertEqual(len(calls), 1)
        self.assertEqual(calls[0][0][-1], '-BuildOnly')
        self.assertIn(str(pc.ROOT / pc.SCRIPT), calls[0][0])


if __name__ == '__main__':
    unittest.main()
