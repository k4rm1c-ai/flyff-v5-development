"""Read-only native playback fixtures and deterministic JS sampling tests."""
import io,sys,unittest,tempfile,subprocess
from pathlib import Path
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import native_sfx_playback as p,native_sfx_composition as c,native_motion_fx as f,workspace as w
from native_ui import sha
ROOT=w.ROOT
REL='Client/SFX/cure.sfx'
RAW=(ROOT/REL).read_bytes()
def req(rel=REL,mode='original',changes=None):
    return {'id':rel,'sha256':sha((ROOT/rel).read_bytes()),'mode':mode,'changes':[] if changes is None else changes}
class PlaybackTests(unittest.TestCase):
    def test_original_texture_preview(self):
        d=p.prepare(w.Catalog(ROOT),req())
        self.assertEqual(d['preview_sha256'],sha(RAW));self.assertEqual(d['max_frame'],195)
        self.assertEqual(len(d['parts']),8);self.assertEqual(len(d['textures']),3)
        self.assertFalse(d['native_engine_verified']);self.assertFalse(d['runtime_modified'])
        self.assertEqual(d['parts'][6]['kind'],'Particle')
        for name,digest in d['textures'].items():
            pin,b=p.texture(ROOT,name,digest);self.assertEqual(pin,digest)
            with Image.open(io.BytesIO(b)) as im:
                self.assertEqual(im.mode,'RGBA');self.assertLessEqual(max(im.size),256)
    def test_queued_edits_and_composition_exact_snapshot(self):
        edits=[{'part':0,'key':0,'fields':{'alpha':123}},{'operation':'duplicate_part','part':1}]
        expected,_=f.sfx_patch(RAW,edits);d=p.prepare(w.Catalog(ROOT),req(mode='edits',changes=edits))
        self.assertEqual(d['preview_sha256'],sha(expected));self.assertEqual(d['parts'][0]['keys'][0]['alpha'],123)
        self.assertEqual(len(d['parts']),9)
        ops=[{'operation':'create_billboard','asset':'hit1.dds','frames':1,'duration':250}]
        out,_=c.compose(ROOT,REL,RAW,ops);q=p.prepare(w.Catalog(ROOT),req(mode='composition',changes=ops))
        self.assertEqual(q['preview_sha256'],sha(out));self.assertEqual(q['max_frame'],250)
        self.assertEqual(q['parts'][-1]['textures'],['hit1.dds']);self.assertIn('hit1.dds',q['textures'])
        self.assertEqual((ROOT/REL).read_bytes(),RAW)
    def test_all_four_formats_and_wireframe_limits(self):
        for name,fmt in [('cure.sfx','legacy'),('sfx_genlodelight01.sfx','SFX0.1'),('obj_clouds01.sfx','SFX0.2'),('sfx_effchrrocket02.sfx','SFX0.3')]:
            rel='Client/SFX/'+name;d=p.prepare(w.Catalog(ROOT),req(rel))
            self.assertEqual(d['format'],fmt)
            self.assertLessEqual(len(d['textures']),p.MAX_TEXTURES)
            self.assertLessEqual(len(d['meshes']),p.MAX_MESHES)
            if name=='sfx_genlodelight01.sfx':
                self.assertEqual(d['meshes']['obj_macoprloll01-1.o3d']['triangles'],204)
                self.assertTrue(any(a['asset_status']!='ready' for a in d['parts'] if a['kind']=='Mesh'))
    def test_numbered_sequence_and_asset_guards(self):
        a={'texture_frames':3,'texture':'sample02.dds','texture_loop':9}
        self.assertEqual(p.texture_names(a),['sample02.dds','sample03.dds','sample04.dds'])
        for bad in ({**a,'texture':'../sample02.dds'},{**a,'texture':'sample99.dds'},{**a,'texture_loop':0},{**a,'texture_frames':65}):
            with self.assertRaises(ValueError):p.texture_names(bad)
        with self.assertRaises(ValueError):p.texture(ROOT,'cure1.dds','0'*64)
        with self.assertRaises(ValueError):p.texture(ROOT,'../cure1.dds')
    def test_snapshot_rejects_stale_or_invalid_inputs(self):
        for bad in ({**req(),'sha256':'0'*64},{**req(),'mode':'other'},{**req(),'changes':[{}]},{**req(),'id':'../outside.sfx'},{**req(),'extra':1}):
            with self.assertRaises(ValueError):p.prepare(w.Catalog(ROOT),bad)
    def test_deterministic_frame_and_particle_math(self):
        script=Path(__file__).with_name('test_sfx_playback_math.cjs')
        proc=subprocess.run(['node',str(script)],capture_output=True,text=True,timeout=30)
        self.assertEqual(proc.returncode,0,proc.stdout+proc.stderr)
        self.assertIn('600-particle budget verified',proc.stdout)
if __name__=='__main__':unittest.main(verbosity=2)
