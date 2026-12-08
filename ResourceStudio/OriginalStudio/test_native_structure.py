"""Structural editing tests against Original's own native binary formats."""
import json,struct,tempfile,unittest
from pathlib import Path
import native_world_scene as world,native_motion_fx as fx,workspace as ws,promotion as pm,native_change_review as review
from native_ui import sha
ROOT=ws.ROOT
LAND='Client/World/WdMadrigal/WdMadrigal13-06.lnd'
EFFECT='Client/SFX/cure.sfx'
def fixture(root,rel,raw):
    paths=[rel,'Server/Resource/'+rel[7:]]
    for name in paths:
        p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
    c=ws.Catalog(root);p=root/rel;c.byid[rel]=c._row(rel,p.stat())
    return c,paths
class NativeStructure(unittest.TestCase):
    def test_all_effect_versions_exact_reversal(self):
        samples={}
        for p in sorted((ROOT/'Client/SFX').glob('*.sfx')):
            raw=p.read_bytes();d=fx.sfx(raw)
            if d['part_count'] and d['part_count']<255:samples.setdefault(d['format'],raw)
            if len(samples)==4:break
        self.assertEqual(set(samples),{'legacy','SFX0.1','SFX0.2','SFX0.3'})
        for name,raw in samples.items():
            d=fx.sfx(raw);out,meta=fx.sfx_patch(raw,[{'part':0,'operation':'duplicate_part'}])
            after=fx.sfx(out);self.assertEqual(after['part_count'],d['part_count']+1)
            p,q=after['parts'][0],after['parts'][-1]
            self.assertEqual(out[p['part_offset']:p['part_end']],out[q['part_offset']:q['part_end']])
            back,_=fx.sfx_patch(out,[{'part':d['part_count'],'operation':'delete_part'}])
            self.assertEqual(back,raw,name)
    def test_key_clone_and_remove(self):
        raw=(ROOT/EFFECT).read_bytes();d=fx.sfx(raw)
        p=next(p for p in d['parts'] if p['keys'] and len(p['keys'])<255)
        new_frame=max(k['frame'] for k in p['keys'])+1
        out,_=fx.sfx_patch(raw,[{'operation':'duplicate_key','part':p['index'],'key':0,'frame':new_frame}])
        after=fx.sfx(out);k=next(k for k in after['parts'][p['index']]['keys'] if k['frame']==new_frame)
        self.assertEqual(out[k['offset']+2:k['offset']+54],raw[p['keys'][0]['offset']+2:p['keys'][0]['offset']+54])
        back,_=fx.sfx_patch(out,[{'operation':'delete_key','part':p['index'],'key':k['index']}])
        self.assertEqual(back,raw)
    def test_effect_rejects_conflicts(self):
        raw=(ROOT/EFFECT).read_bytes();d=fx.sfx(raw);p=next(p for p in d['parts'] if p['keys'])
        for ops in ([{'operation':'delete_part','part':i} for i in range(d['part_count'])],
                    [{'operation':'duplicate_key','part':p['index'],'key':0,'frame':p['keys'][0]['frame']}],
                    [{'operation':'delete_part','part':p['index']},{'operation':'duplicate_part','part':p['index']}],
                    [{'operation':'duplicate_part','part':999}]):
            with self.assertRaises(ValueError):fx.sfx_patch(raw,ops)
    def test_scenery_exact_reversal(self):
        raw=(ROOT/LAND).read_bytes();t,rows,counts=world.parse(raw)
        r=next(r for r in rows if r['editable'] and struct.unpack_from('<II',raw,r['offset']+56)==(0,0))
        x=r['x']+4 if r['x']<508 else r['x']-4
        out,meta=world.patch(raw,[{'id':r['id'],'operation':'duplicate','fields':{'x':x}}])
        t2,after,c2=world.parse(out)
        self.assertEqual(c2,[counts[0]+1,counts[1]])
        self.assertEqual({k:v for k,v in t2.items() if k!='unparsed_bytes'},{k:v for k,v in t.items() if k!='unparsed_bytes'})
        self.assertEqual(after[counts[0]]['object_id'],r['object_id'])
        self.assertEqual(after[counts[0]]['x'],x)
        back,_=world.patch(out,[{'id':counts[0],'operation':'delete'}]);self.assertEqual(back,raw)
    def test_scenery_rejects_nonstatic_and_out_of_tile(self):
        raw=(ROOT/LAND).read_bytes();t,rows,c=world.parse(raw)
        for ops in ([{'id':c[0],'operation':'delete'}],[{'id':0,'operation':'duplicate','fields':{'x':512}}],[{'id':0,'operation':'delete'},{'id':0,'operation':'delete'}]):
            with self.assertRaises(ValueError):world.patch(raw,ops)
    def test_paired_draft_review_apply_undo(self):
        for rel,writer,ops in ((EFFECT,fx.draft,[{'part':0,'operation':'duplicate_part'}]),(LAND,world.draft,None)):
            raw=(ROOT/rel).read_bytes()
            if ops is None:
                _,rs,_=world.parse(raw);r=next(r for r in rs if r['editable'] and struct.unpack_from('<II',raw,r['offset']+56)==(0,0))
                ops=[{'id':r['id'],'operation':'duplicate','fields':{'x':r['x']+4 if r['x']<508 else r['x']-4}}]
            with tempfile.TemporaryDirectory() as td:
                root=Path(td);cat,paths=fixture(root,rel,raw);drafts=root/'drafts'
                d=writer(cat,{'id':rel,'sha256':sha(raw),'changes':ops},drafts=drafts)
                preview=pm.preview({'id':d['id']},root,drafts)
                self.assertEqual(preview['change_count'],1)
                self.assertIn('duplicated',preview['changes'][0]['field'])
                a=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':preview['review_sha256']},root,drafts,lambda:True)
                self.assertEqual(a['state'],'applied')
                self.assertTrue(all((root/p).read_bytes()!=raw for p in paths))
                z=pm.undo_transaction({'id':a['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
                self.assertEqual(z['state'],'undone');self.assertTrue(all((root/p).read_bytes()==raw for p in paths))
    def test_complete_native_particle_fields_all_versions(self):
        samples={}
        for f in sorted((ROOT/'Client/SFX').glob('*.sfx')):
            raw=f.read_bytes();d=fx.sfx(raw)
            p=next((p for p in d['parts'] if 'particle' in p),None)
            if p:samples.setdefault(d['format'],(raw,p))
            if len(samples)==4:break
        self.assertEqual(set(samples),{'legacy','SFX0.1','SFX0.2','SFX0.3'})
        for version,(raw,p) in samples.items():
            self.assertEqual(len(p['particle']),{'legacy':20,'SFX0.1':20,'SFX0.2':42,'SFX0.3':43}[version])
            val=0.125 if p['particle']['acceleration_x']!=0.125 else 0.25
            ops=[{'part':p['index'],'particle':{'acceleration_x':val}},{'part':p['index'],'properties':{'alpha_type':3-p['alpha_type']}}]
            out,_=fx.sfx_patch(raw,ops);at=p['particle_spans']['acceleration_x'][0];bt=p['property_spans']['alpha_type'][0]
            restored=bytearray(out)
            for i in (at,bt):restored[i:i+4]=raw[i:i+4]
            self.assertEqual(bytes(restored),raw)
            q=fx.sfx(out)['parts'][p['index']]
            self.assertEqual(q['particle']['acceleration_x'],val)
            self.assertEqual(q['properties']['alpha_type'],3-p['alpha_type'])
    def test_new_part_and_effect_preview_replay(self):
        raw=(ROOT/EFFECT).read_bytes();d=fx.sfx(raw);p=next(p for p in d['parts'] if 'particle' in p)
        changes=[{'part':p['index'],'particle':{'acceleration_x':0.625 if p['particle']['acceleration_x']!=0.625 else 0.875}},{'part':p['index'],'properties':{'alpha_type':3-p['alpha_type']}},{'operation':'create_part','part':p['index'],'duration':45}]
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat,paths=fixture(root,EFFECT,raw);drafts=root/'drafts'
            request={'id':EFFECT,'sha256':sha(raw),'changes':changes}
            prev=fx.effect_preview(cat,request)
            self.assertEqual(prev['part_count'],d['part_count']+1)
            new=prev['parts'][-1]
            self.assertEqual([k['frame'] for k in new['keys']],[0,45]);self.assertEqual([k['alpha'] for k in new['keys']],[255,0])
            self.assertEqual(new['texture'],p['texture'])
            self.assertEqual(new['particle']['acceleration_x'],changes[0]['particle']['acceleration_x'])
            with self.assertRaises(ValueError):fx.effect_preview(cat,{**request,'sha256':'0'*64})
            m=fx.draft(cat,request,drafts=drafts)
            q=pm.preview({'id':m['id']},root,drafts)
            self.assertEqual(q['change_count'],3)
            tx=pm.apply_transaction({'id':m['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            self.assertEqual(sha((root/EFFECT).read_bytes()),prev['preview_sha256'])
            pm.undo_transaction({'id':tx['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/r).read_bytes()==raw for r in paths))
    def test_registered_static_placement_exact_record(self):
        raw=(ROOT/LAND).read_bytes();t,rows,counts=world.parse(raw)
        c=world.scenery_catalog(ROOT);self.assertGreater(len(c['rows']),600)
        a=world.scenery_asset(ROOT,c['rows'][0]['object_id'])
        y=world.terrain_height(raw,256,256)
        self.assertAlmostEqual(y,t['heights'][64*129+64],places=4)
        op={'operation':'place','object_id':a['object_id'],'catalog_sha256':a['catalog_sha256'],'model_sha256':a['model_sha256'],'fields':{'x':256,'y':y,'z':256,'angle':0,'scale':[1,1,1]}}
        out,meta=world.patch(raw,[op],ROOT);_,after,n=world.parse(out)
        self.assertEqual(n,[counts[0]+1,counts[1]])
        q=after[counts[0]]
        self.assertEqual(q['object_id'],a['object_id']);self.assertEqual(q['axis'],[0,0,0]);self.assertEqual(q['motion'],0xffffffff)
        self.assertEqual(q['x'],256);self.assertEqual(q['z'],256)
        self.assertEqual(world.patch(out,[{'operation':'delete','id':counts[0]}],ROOT)[0],raw)
        for bad in ({**op,'model_sha256':'0'*64},{**op,'catalog_sha256':'0'*64},{**op,'object_id':-1},{**op,'fields':{**op['fields'],'x':512}}):
            with self.assertRaises(ValueError):world.patch(raw,[bad],ROOT)
    def test_catalog_placement_apply_undo_and_recovery(self):
        import sys,shutil
        sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
        import release_review as rr
        raw=(ROOT/LAND).read_bytes()
        c=world.scenery_catalog(ROOT);a=world.scenery_asset(ROOT,c['rows'][0]['object_id'])
        op={'operation':'place','object_id':a['object_id'],'catalog_sha256':a['catalog_sha256'],'model_sha256':a['model_sha256'],'fields':{'x':128,'y':world.terrain_height(raw,128,128),'z':128,'angle':45,'scale':[1,1,1]}}
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);cat,paths=fixture(root,LAND,raw);drafts=root/'drafts'
            for rel in world.placement_dependencies(ROOT,[op]):
                p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(ROOT/rel,p)
            d=world.draft(cat,{'id':LAND,'sha256':sha(raw),'changes':[op]},drafts=drafts)
            q=pm.preview({'id':d['id']},root,drafts);self.assertEqual(q['changes'][0]['field'],'New static placement')
            tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            self.assertEqual(tx['state'],'applied')
            pm.undo_transaction({'id':tx['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/p).read_bytes()==raw for p in paths))
            tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
            tx['state']='prepared';pm.record(pm.state_dir(root)/tx['id'],tx);(root/paths[0]).write_bytes(raw)
            p=rr.recovery_preview({'id':tx['id']},root)
            rr.recover({'id':tx['id'],'review_sha256':p['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True)
            self.assertTrue(all((root/p).read_bytes()==raw for p in paths))
if __name__=='__main__':unittest.main(verbosity=2)
