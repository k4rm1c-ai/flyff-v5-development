"""Test the fixed regression runner with isolated dummy scripts and subprocess results."""
from pathlib import Path
import tempfile,unittest,subprocess
import qa_runner as q,promotion as pm

class RunnerTests(unittest.TestCase):
    def setUp(self):
        self.t=tempfile.TemporaryDirectory();self.root=Path(self.t.name)
        for name in q.FULL:
            p=self.root/q.BASE/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text('# fixture\n',encoding='utf-8')
    def tearDown(self):self.t.cleanup()
    def test_count(self):
        self.assertEqual(q.count_checks('17/17 checks passed'),17)
        self.assertEqual(q.count_checks('Ran 12 tests in 1.0s\nOK'),12)
        self.assertIsNone(q.count_checks('2/3 tests passed'))
        self.assertIsNone(q.count_checks('unknown'))
    def test_fixed_quick_run(self):
        def runner(args,**kw):
            self.assertEqual(args[1],'-B')
            self.assertIn(Path(args[2]).name,q.GROUPS['quick'])
            self.assertEqual(kw['cwd'],self.root/q.BASE)
            return subprocess.CompletedProcess(args,0,'5/5 checks passed','')
        d=q.run({'suite':'quick'},self.root,runner,lambda:True)
        self.assertEqual(d['passed_suites'],len(q.GROUPS['quick']))
        self.assertEqual(d['checks_passed'],5*len(q.GROUPS['quick']))
        self.assertEqual(q.status(self.root)['latest'],d)
        self.assertFalse(d['native_gameplay_verified'])
    def test_failure_and_timeout(self):
        def runner(args,**kw):
            if Path(args[2]).name==q.GROUPS['quick'][0]:raise subprocess.TimeoutExpired(args,150)
            return subprocess.CompletedProcess(args,1,'2/2 checks passed','fixture failure')
        d=q.run({'suite':'quick'},self.root,runner,lambda:True)
        self.assertEqual(d['passed_suites'],0)
        self.assertEqual(d['checks_passed'],0)
        self.assertTrue(any(r['reason']=='Suite timed out' for r in d['results']))
    def test_guards(self):
        for data in ({'suite':'../../outside'},{'suite':'quick','args':['x']},{'suite':[]},{}):
            with self.assertRaises(ValueError):q.run(data,self.root,lambda *a,**k:self.fail(),lambda:True)
        with self.assertRaises(ValueError):q.run({'suite':'quick'},self.root,lambda *a,**k:self.fail(),lambda:False)
        with pm.operation(self.root):
            with self.assertRaises(ValueError):q.run({'suite':'quick'},self.root,lambda *a,**k:self.fail(),lambda:True)
        self.assertIsNone(q.status(self.root)['latest'])
if __name__=='__main__':unittest.main(verbosity=2)
