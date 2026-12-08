"""Fixed-scope asset compatibility proposal validation; no live install."""
from pathlib import Path
import tempfile,unittest,json,sys,shutil
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import native_asset_recovery as r,native_ui as u,workspace as ws,promotion as pm
ROOT=ws.ROOT
class RecoveryTests(unittest.TestCase):
    def test_fixed_scope(self):
        files,meta=r.prepare()
        self.assertEqual([x[0] for x in files],[*r.UI_FILES,r.SOUND])
        self.assertEqual(len(meta['changes']),12)
        self.assertEqual(len({x['before'] for x in meta['changes']}),10)
        self.assertEqual(meta['unresolved'],['SND_NPC_POPCRANKIDLE1','SND_NPC_SCOPICONIDLE1'])
        self.assertFalse(meta['native_engine_verified'])
    def test_geometry_and_other_fields(self):
        files,_=r.prepare()
        before,after=u.Layout(files[0][1]),u.Layout(files[0][2])
        self.assertEqual(len(after.apps),206)
        self.assertEqual(sum(len(a['controls']) for a in after.apps),1559)
        missing={*r.BUTTONS,*r.FALLBACK_APPS.values(),*r.FALLBACK_PICTURES.values()}
        self.assertFalse(any(x['texture'] in missing for a in after.apps for x in [a,*a['controls']]))
        for a,b in zip(before.apps,after.apps):
            self.assertEqual({k:v for k,v in a.items() if k not in ('texture','controls')},{k:v for k,v in b.items() if k not in ('texture','controls')})
            for x,y in zip(a['controls'],b['controls']):
                self.assertEqual({k:v for k,v in x.items() if k!='texture'},{k:v for k,v in y.items() if k!='texture'})
    def test_exact_sound_changes(self):
        files,_=r.prepare()
        _,old,new=files[-1]
        text,enc,bom=ws.decode_text(old)
        for sym,(a,b,h) in r.AUDIO.items():
            self.assertEqual(text.count('"'+a+'"'),1)
            text=text.replace('"'+a+'"','"'+b+'"')
        self.assertEqual(new,bom+text.encode(enc))
    def test_review_and_tamper(self):
        files,_=r.prepare()
        with tempfile.TemporaryDirectory() as td:
            d=r.draft(drafts=Path(td));folder=Path(td)/d['id']
            r.verify(ROOT,folder,d)
            self.assertNotIn(r.KIND,pm.SUPPORTED)
            target=folder/'files'/d['files'][0]['path'];target.write_bytes(target.read_bytes()+b'x')
            with self.assertRaises(ValueError):r.verify(ROOT,folder,d)
        self.assertTrue(all((ROOT/p).read_bytes()==before for p,before,_ in files))
    def test_changed_dependencies_rejected(self):
        files,meta=r.prepare()
        with tempfile.TemporaryDirectory() as td:
            base=Path(td)
            for rel in {*meta['dependencies'],*(p for p,_,_ in files)}:
                q=base/rel;q.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(ROOT/rel,q)
            r.prepare(base)
            target=base/'Client/Sound/NpcSyliacaIdle.wav';target.write_bytes(target.read_bytes()+b'x')
            with self.assertRaises(ValueError):r.prepare(base)
if __name__=='__main__':unittest.main(verbosity=2)
