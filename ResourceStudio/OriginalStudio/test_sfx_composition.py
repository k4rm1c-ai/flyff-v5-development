"""Native SFX composition exact-byte and paired recovery tests."""
import sys,unittest,tempfile,json,struct,shutil
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import workspace as w,native_motion_fx as f,native_sfx_composition as c,promotion as pm,release_review as rr
from native_ui import sha
ROOT=w.ROOT
REL='Client/SFX/cure.sfx'
RAW=(ROOT/REL).read_bytes()
DONOR='Client/SFX/hit.sfx'
OPS=[{'operation':'retarget','part':0,'asset':'hit1.dds','frames':1},
     {'operation':'create_billboard','asset':'increase_mark.dds','frames':1,'duration':30},
     {'operation':'merge','source':DONOR,'source_sha256':sha((ROOT/DONOR).read_bytes()),'parts':[0]}]
def fixture(root,ops=OPS):
    _,m=c.compose(ROOT,REL,RAW,ops)
    paths=[REL,'Server/Resource/'+REL[7:]]
    for rel in paths:
        p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(RAW)
    for rel in m['dependencies']:
        p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(ROOT/rel,p)
    return w.Catalog(root),paths,root/'drafts'
def request(cat,ops=OPS):
    p=c.preview(cat,{'id':REL,'sha256':sha(RAW),'changes':ops})
    return {'id':REL,'sha256':sha(RAW),'changes':p['changes']},p
FRESH={'operation':'create_native_part','kind':'Particle','asset':'hit1.dds','frames':1,
       'texture_loop':1,'start':1,'duration':30,'label':'','bill_type':1,'alpha_type':2,'scale':[1,1,1]}
EMITTER=dict(zip(f.PARTICLE_SHORTS,[2,8,2,10,20]))
EMITTER.update(dict(zip(f.PARTICLE_BASE_FLOATS,[.2,.1,.04,.08,.02,.1,0,-.001,0,.15,.15,.15,0,0,0])))
NEW_PARTS=[{**FRESH,'particle':EMITTER},
           {**FRESH,'kind':'Mesh','asset':'obj_aaaa.o3d','start':0,'bill_type':4,'alpha_type':1,'scale':[.5,.5,.5]},
           {**FRESH,'kind':'Custom mesh','asset':'cure2.dds','start':0,'bill_type':4,'scale':[1,2,.5],'points':20}]
class CompositionTests(unittest.TestCase):
    def test_exact_retarget_fresh_part_and_merge(self):
        out,m=c.compose(ROOT,REL,RAW,OPS);a=f.sfx(RAW);b=f.sfx(out)
        self.assertEqual((m['parts_before'],m['parts_after']), (8,10))
        self.assertEqual(b['parts'][0]['texture'],'hit1.dds')
        self.assertEqual(b['parts'][0]['name'],'hit1.dds')
        self.assertEqual(out[b['parts'][0]['key_count_offset']:b['parts'][0]['part_end']],RAW[a['parts'][0]['key_count_offset']:a['parts'][0]['part_end']])
        for x,y in zip(a['parts'][1:],b['parts'][1:8]):self.assertEqual(c.payload(RAW,x),c.payload(out,y))
        p=b['parts'][8];self.assertEqual(p['kind'],'Billboard');self.assertEqual(p['texture'],'increase_mark.dds');self.assertEqual([k['frame'] for k in p['keys']],[0,30]);self.assertEqual([k['alpha'] for k in p['keys']],[255,0])
        donor,doc=c.effect(ROOT,DONOR);self.assertEqual(c.payload(out,b['parts'][9]),c.payload(donor,doc['parts'][0]))
        self.assertEqual(len(m['dependencies']),3)
    def test_version_specific_merge(self):
        for a,b in [('cure.sfx','hit.sfx'),('sfx_effevefireshower01.sfx','sfx_effevemagicbomb01.sfx'),('obj_bu01.sfx','obj_clouds01.sfx'),('sfx_effchrrocket02.sfx','sfx_level03.sfx')]:
            rel='Client/SFX/'+a;dr='Client/SFX/'+b;raw,doc=c.effect(ROOT,rel);source,ds=c.effect(ROOT,dr)
            ops=[{'operation':'create_billboard','asset':'hit1.dds','frames':1,'duration':45},{'operation':'merge','source':dr,'source_sha256':sha(source),'parts':[0]}]
            out,meta=c.compose(ROOT,rel,raw,ops);after=f.sfx(out)
            self.assertEqual(after['format'],doc['format'])
            self.assertEqual(after['part_count'],doc['part_count']+2)
            self.assertEqual(c.payload(out,after['parts'][-1]),c.payload(source,ds['parts'][0]))
            self.assertEqual(c.payload(out,after['parts'][0]),c.payload(raw,doc['parts'][0]))
            if doc['format'] in ('SFX0.2','SFX0.3'):self.assertEqual(after['parts'][-2]['name'],'Studio Billboard')
    def test_modern_particle_retarget_preserves_name_and_emitter(self):
        rel='Client/SFX/obj_clouds01.sfx';raw,d=c.effect(ROOT,rel);p=next(p for p in d['parts'] if p['kind']=='Particle')
        out,_=c.compose(ROOT,rel,raw,[{'operation':'retarget','part':p['index'],'asset':'hit1.dds','frames':1}]);q=f.sfx(out)['parts'][p['index']]
        self.assertEqual(q['name'],p['name']);self.assertEqual(q['particle'],p['particle']);self.assertEqual(q['texture'],'hit1.dds')
        self.assertEqual(raw[p['key_count_offset']:p['part_end']],out[q['key_count_offset']:q['part_end']])
    def test_sequence_and_mesh_dependencies(self):
        # Native sequence resolver uses the final two digits, not a guessed suffix.
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);p=root/'Client/SFX/Texture';p.mkdir(parents=True)
            raw=(ROOT/'Client/SFX/Texture/hit1.dds').read_bytes()
            for n in ('qa01.dds','qa02.dds'):(p/n).write_bytes(raw)
            dep={};c.assets(root,'Billboard','qa01.dds',2,dep);self.assertEqual(set(dep),{'Client/SFX/Texture/qa01.dds','Client/SFX/Texture/qa02.dds'})
            with self.assertRaises((ValueError,OSError)):c.assets(root,'Particle','qa01.dds',3,{})
        dep={};c.assets(ROOT,'Mesh','obj_evexmastree.o3d',1,dep)
        self.assertIn('Client/Model/obj_evexmastree.o3d',dep);self.assertTrue(any(p.startswith('Client/Model/Texture/') for p in dep))
    def test_invalid_requests(self):
        modern='Client/SFX/obj_bu01.sfx';modernraw=(ROOT/modern).read_bytes()
        for ops in ([{**OPS[0],'asset':'../hit1.dds'}],[{**OPS[0],'asset':'not_a_real_texture.dds'}],[{**OPS[0],'frames':2}],[{**OPS[0],'asset':'obj_evexmastree.o3d'}],[OPS[0],OPS[0]],[{**OPS[2],'source_sha256':'0'*64}],[{**OPS[2],'parts':[0,0]}],[{**OPS[2],'source':modern,'source_sha256':sha(modernraw)}],[{**OPS[2],'source':REL,'source_sha256':sha(RAW)}],[{**OPS[1],'duration':0}]):
            with self.subTest(ops=ops),self.assertRaises((ValueError,OSError)):c.compose(ROOT,REL,RAW,ops)
    def test_paired_apply_undo_and_recovery(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat,paths,drafts=fixture(root);req,p=request(cat);d=c.draft(cat,req,drafts=drafts)
            self.assertEqual(d['kind'],c.KIND);q=pm.preview({'id':d['id']},root,drafts)
            self.assertEqual(q['change_count'],3)
            tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            self.assertEqual(tx['state'],'applied');self.assertTrue(all(sha((root/p_).read_bytes())==p['preview_sha256'] for p_ in paths))
            pm.undo_transaction({'id':tx['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/p_).read_bytes()==RAW for p_ in paths))
            tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            tx['state']='prepared';pm.record(pm.state_dir(root)/tx['id'],tx);(root/paths[0]).write_bytes(RAW)
            z=rr.recovery_preview({'id':tx['id']},root);rr.recover({'id':tx['id'],'review_sha256':z['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/p_).read_bytes()==RAW for p_ in paths))
    def test_changed_dependencies_and_tamper_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat,paths,drafts=fixture(root);req,p=request(cat);d=c.draft(cat,req,drafts=drafts)
            target=root/DONOR;old=target.read_bytes();target.write_bytes(old+b'x')
            with self.assertRaises(ValueError):pm.preview({'id':d['id']},root,drafts)
            target.write_bytes(old);tex=root/'Client/SFX/Texture/hit1.dds';old=tex.read_bytes();tex.write_bytes(old+b'x')
            with self.assertRaises(ValueError):c.draft(cat,req,drafts=drafts)
            tex.write_bytes(old)
            folder=drafts/d['id']
            for r in d['files']:
                p_=folder/'files'/r['path'];raw=bytearray(p_.read_bytes());raw[-1]^=1;p_.write_bytes(raw);r['after']=sha(raw)
            (folder/'manifest.json').write_text(json.dumps(d),encoding='utf-8')
            with self.assertRaises(ValueError):pm.preview({'id':d['id']},root,drafts)
            self.assertTrue(all((root/p_).read_bytes()==RAW for p_ in paths))
    def test_independent_new_parts_all_four_versions(self):
        for name,ver in [('cure.sfx','legacy'),('sfx_effevefireshower01.sfx','SFX0.1'),('obj_bu01.sfx','SFX0.2'),('sfx_effchrrocket02.sfx','SFX0.3')]:
            rel='Client/SFX/'+name;raw,d=c.effect(ROOT,rel)
            out,m=c.compose(ROOT,rel,raw,NEW_PARTS);q=f.sfx(out)
            self.assertEqual(q['format'],ver);self.assertEqual(q['part_count'],d['part_count']+3)
            self.assertEqual(m['new_particle_peak_bound'],48)
            self.assertEqual(m['appended_parts'],3)
            for x,y in zip(d['parts'],q['parts']):self.assertEqual(c.payload(raw,x),c.payload(out,y))
            p,mesh,custom=q['parts'][-3:]
            self.assertEqual([x['kind'] for x in (p,mesh,custom)],['Particle','Mesh','Custom mesh'])
            self.assertEqual([k['frame'] for k in p['keys']],[1,31])
            self.assertEqual([k['alpha'] for k in p['keys']],[255,0])
            for k,v in EMITTER.items():self.assertAlmostEqual(p['particle'][k],v,places=6)
            self.assertEqual(len(p['particle']),{'legacy':20,'SFX0.1':20,'SFX0.2':42,'SFX0.3':43}[ver])
            self.assertTrue(all(v==0 for k,v in p['particle'].items() if k not in EMITTER))
            self.assertEqual(mesh['texture'],'obj_aaaa.o3d');self.assertEqual(mesh['keys'][0]['scale'],[.5,.5,.5])
            self.assertEqual(custom['points'],20);self.assertEqual(custom['keys'][0]['position_rotation'],[0,0,1])
            self.assertEqual(custom['keys'][0]['scale'],[1,2,.5])
            self.assertEqual([k['frame'] for k in custom['keys']],[0,30])
            self.assertEqual(p['name'],'Studio Particle' if ver in ('SFX0.2','SFX0.3') else 'hit1.dds')
            self.assertIn('Client/Model/obj_aaaa.o3d',m['dependencies'])
            self.assertEqual((ROOT/rel).read_bytes(),raw)
    def test_new_emitter_parameter_guards(self):
        bad=[{**EMITTER,'create_count':0},{**EMITTER,'create_count':257},{**EMITTER,'create_count':256,'create_interval':1},
             {**EMITTER,'appear_frames':11},{**EMITTER,'keep_frames':20},{**EMITTER,'disappear_frames':31},
             {**EMITTER,'velocity_y_low':1},{**EMITTER,'scale_x':0},{**EMITTER,'scale_speed_x':-1},
             {**EMITTER,'acceleration_x':float('nan')},{k:v for k,v in EMITTER.items() if k!='scale_z'}]
        for p in bad:
            with self.subTest(p=p),self.assertRaises(ValueError):c.compose(ROOT,REL,RAW,[{**FRESH,'particle':p}])
        for q in ({'start':0},{'start':65530},{'duration':0},{'scale':[.5,1,1]},{'frames':2},{'label':'Modern label'},{'alpha_type':3},{'bill_type':0}):
            with self.subTest(q=q),self.assertRaises(ValueError):c.compose(ROOT,REL,RAW,[{**NEW_PARTS[0],**q}])
        large={**NEW_PARTS[0],'duration':100,'particle':{**EMITTER,'create_count':100,'create_interval':1}}
        with self.assertRaisesRegex(ValueError,'combined'):c.compose(ROOT,REL,RAW,[large,large,large])
    def test_custom_mesh_points_and_static_model_guards(self):
        for q in ({'points':0},{'points':7},{'points':65},{'scale':[1,0,1]},{'asset':'obj_aaaa.o3d'}):
            with self.subTest(q=q),self.assertRaises(ValueError):c.compose(ROOT,REL,RAW,[{**NEW_PARTS[2],**q}])
        for q in ({'asset':'hit1.dds'},{'frames':2},{'texture_loop':2},{'asset':'Item_RidRidAnipiyoco01.o3d'}):
            with self.subTest(q=q),self.assertRaises((ValueError,OSError)):c.compose(ROOT,REL,RAW,[{**NEW_PARTS[1],**q}])
    def test_modern_fresh_sequence_and_name(self):
        rel='Client/SFX/obj_bu01.sfx';raw=(ROOT/rel).read_bytes()
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);tex=root/'Client/SFX/Texture';tex.mkdir(parents=True)
            for n in ('qa01.dds','qa02.dds'):(tex/n).write_bytes((ROOT/'Client/SFX/Texture/hit1.dds').read_bytes())
            q={**NEW_PARTS[0],'asset':'qa01.dds','frames':2,'texture_loop':8,'label':'QA visible emitter'}
            out,m=c.compose(root,rel,raw,[q]);p=f.sfx(out)['parts'][-1]
            self.assertEqual(p['name'],'QA visible emitter');self.assertEqual(p['texture'],'qa01.dds')
            self.assertEqual((p['texture_frames'],p['texture_loop']),(2,8));self.assertEqual(len(m['dependencies']),2)
            (tex/'qa02.dds').unlink()
            with self.assertRaises((ValueError,OSError)):c.compose(root,rel,raw,[q])
    def test_fresh_part_replay_and_interrupted_recovery(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat,paths,drafts=fixture(root,NEW_PARTS);req,p=request(cat,NEW_PARTS)
            d=c.draft(cat,req,drafts=drafts);q=pm.preview({'id':d['id']},root,drafts)
            self.assertEqual(q['change_count'],3);self.assertEqual(q['changes'][0]['after']['maximum_alive_particles'],48)
            tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            self.assertTrue(all(sha((root/p_).read_bytes())==p['preview_sha256'] for p_ in paths))
            pm.undo_transaction({'id':tx['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/p_).read_bytes()==RAW for p_ in paths))
            tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            tx['state']='prepared';pm.record(pm.state_dir(root)/tx['id'],tx);(root/paths[0]).write_bytes(RAW)
            z=rr.recovery_preview({'id':tx['id']},root);rr.recover({'id':tx['id'],'review_sha256':z['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/p_).read_bytes()==RAW for p_ in paths))
    def test_fresh_part_playback_snapshot(self):
        import native_sfx_playback as play
        out,m=c.compose(ROOT,REL,RAW,NEW_PARTS)
        r=play.prepare(w.Catalog(ROOT),{'id':REL,'sha256':sha(RAW),'mode':'composition','changes':NEW_PARTS})
        self.assertEqual(r['preview_sha256'],sha(out));self.assertEqual(r['parts'][-3]['particle']['create_count'],8)
        self.assertEqual(r['parts'][-2]['mesh'],'obj_aaaa.o3d')
        self.assertEqual(r['meshes']['obj_aaaa.o3d']['triangles'],88);self.assertEqual(r['parts'][-1]['points'],20)
        self.assertEqual(r['parts'][-1]['textures'],['cure2.dds']);self.assertFalse(r['runtime_modified'])
if __name__=='__main__':unittest.main(verbosity=2)
