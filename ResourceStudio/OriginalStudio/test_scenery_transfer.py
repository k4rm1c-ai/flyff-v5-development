"""Exact native cross-tile transfer and coordinated-release fixtures."""
import sys,tempfile,unittest,struct,shutil,json,math
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import workspace as ws,native_scenery_transfer as t,native_world_scene as scene,promotion as pm,coordinated_release as cr
import test_coordinated_release as release
from native_ui import sha
ROOT=ws.ROOT
WORLD='Client/World/WdMadrigal/WdMadrigal.rgn'
SOURCE='Client/World/WdMadrigal/WdMadrigal13-06.lnd'
DEST='Client/World/WdMadrigal/WdMadrigal14-06.lnd'
DATA=t.load(ROOT,WORLD,SOURCE,DEST)
IDS=[0,1]
REQ={'world':WORLD,'source':SOURCE,'destination':DEST,'fingerprint':t.fingerprint(DATA),'ids':IDS,'x':256,'z':256,'snap':False}
def fixture(root):
    drafts=release.fixture(root)
    paths=[WORLD,WORLD[:-4]+'.wld','Server/Resource/'+WORLD[7:-4]+'.wld',*DATA['source']['paths'],*DATA['destination']['paths']]
    for rel in paths:release.put(root,rel,(ROOT/rel).read_bytes())
    return drafts
class TransferTests(unittest.TestCase):
    def test_exact_four_file_transfer(self):
        files,m=t.replay(ROOT,REQ)
        self.assertEqual(len(files),4)
        self.assertEqual(files[0][2],files[1][2]);self.assertEqual(files[2][2],files[3][2])
        a,b=DATA['source'],DATA['destination']
        sa,da=t.records(a),t.records(b)
        source_after=files[0][2];dest_after=files[2][2]
        _,srows,sn=scene.parse(source_after);_,drows,dn=scene.parse(dest_after)
        self.assertEqual(sn,[a['counts'][0]-2,a['counts'][1]])
        self.assertEqual(dn,[b['counts'][0]+2,b['counts'][1]])
        self.assertEqual(source_after[:a['prefix']],a['raw'][:a['prefix']])
        self.assertEqual(dest_after[:b['prefix']],b['raw'][:b['prefix']])
        self.assertEqual(source_after[a['prefix']+4+sn[0]*64:],a['raw'][a['prefix']+4+a['counts'][0]*64:])
        self.assertEqual(dest_after[b['prefix']+4+dn[0]*64:],b['raw'][b['prefix']+4+b['counts'][0]*64:])
        self.assertEqual([source_after[r['offset']:r['offset']+64] for r in srows[:sn[0]]],sa[2:])
        self.assertEqual([dest_after[r['offset']:r['offset']+64] for r in drows[:b['counts'][0]]],da)
        for i,r in enumerate(drows[b['counts'][0]:dn[0]]):
            moved=dest_after[r['offset']:r['offset']+64]
            self.assertEqual(moved[:20],sa[i][:20]);self.assertEqual(moved[24:28],sa[i][24:28]);self.assertEqual(moved[32:],sa[i][32:])
        self.assertAlmostEqual(m['moves'][1]['after_local'][0]-m['moves'][0]['after_local'][0],a['rows'][1]['x']-a['rows'][0]['x'],places=4)
        self.assertAlmostEqual(m['moves'][1]['after_local'][2]-m['moves'][0]['after_local'][2],a['rows'][1]['z']-a['rows'][0]['z'],places=4)
        self.assertEqual(m['source_before']+m['destination_before'],m['source_after']+m['destination_after'])
    def test_terrain_snap_only_changes_position(self):
        files,m=t.replay(ROOT,{**REQ,'snap':True});b=DATA['destination']
        for x in m['moves']:
            nx,ny,nz=x['after_local']
            self.assertAlmostEqual(ny,scene.terrain_height(b['raw'],nx,nz),places=4)
        raw=files[2][2]
        _,rows,counts=scene.parse(raw)
        for i,r in enumerate(rows[b['counts'][0]:counts[0]]):
            old=t.records(DATA['source'])[i];new=raw[r['offset']:r['offset']+64]
            self.assertEqual(old[:20],new[:20]);self.assertEqual(old[32:],new[32:])
    def test_invalid_or_out_of_bounds_requests(self):
        n=DATA['source']['counts'][0]
        for q in ({**REQ,'ids':[0,0]},{**REQ,'ids':[True]},{**REQ,'ids':[n]},{**REQ,'x':512},{**REQ,'x':511.99999},{**REQ,'x':511.99},{**REQ,'z':float('nan')},{**REQ,'snap':1},{**REQ,'destination':SOURCE},{**REQ,'destination':'Client/World/WdOther/WdOther14-06.lnd'},{**REQ,'fingerprint':{**REQ['fingerprint'],'destination_sha256':'0'*64}}):
            with self.assertRaises(ValueError):t.replay(ROOT,q)
    def test_stale_pair_and_header_guards(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);fixture(root)
            p=root/DATA['destination']['paths'][1];raw=p.read_bytes();p.write_bytes(raw+b'x')
            with self.assertRaises(ValueError):t.replay(root,REQ)
            p.write_bytes(raw)
            # Paired files changed consistently still invalidate the pinned destination.
            raw2=bytearray(raw);struct.pack_into('<f',raw2,12,101.)
            for rel in DATA['destination']['paths']:(root/rel).write_bytes(raw2)
            with self.assertRaisesRegex(ValueError,'changed'):t.replay(root,REQ)
            struct.pack_into('<I',raw2,4,13)
            for rel in DATA['destination']['paths']:(root/rel).write_bytes(raw2)
            with self.assertRaisesRegex(ValueError,'header'):t.inspect(root,WORLD,SOURCE,DEST)
    def test_review_bundle_rehearsal_and_rollback(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root)
            d=t.draft(REQ,root,drafts=drafts);uid=d['id'];self.assertEqual(d['kind'],t.KIND);self.assertEqual(len(d['files']),4)
            self.assertNotIn(t.KIND,pm.SUPPORTED)
            with self.assertRaises(ValueError):pm.preview({'id':uid},root,drafts)
            self.assertIn(uid,[x['id'] for x in cr.available(drafts)])
            p=cr.plan({'drafts':[uid]},root,drafts);self.assertEqual(p['resource_file_count'],4);self.assertEqual(p['package_file_count'],18)
            q=cr.rehearse({'drafts':[uid],'plan_sha256':p['plan_sha256'],'confirm':'REHEARSE RELEASE'},root,drafts,lambda:True,release.audit)
            self.assertEqual(q['installed_verified'],18);self.assertEqual(q['rollback_verified'],18);self.assertFalse(q['install_ready'])
            self.assertTrue(all((root/p).read_bytes()==a for p,a,_ in t.replay(root,REQ)[0]))
    def test_tampered_draft_and_overlapping_target_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root=Path(td);drafts=fixture(root)
            a=t.draft(REQ,root,drafts=drafts);b=t.draft({**REQ,'x':250},root,drafts=drafts)
            with self.assertRaisesRegex(ValueError,'Overlapping'):cr.plan({'drafts':[a['id'],b['id']]},root,drafts)
            folder=drafts/a['id'];target=folder/'files'/SOURCE;raw=target.read_bytes();forged=bytearray(raw);forged[12]^=1;target.write_bytes(forged)
            m=json.loads((folder/'manifest.json').read_bytes());m['files'][0]['after']=sha(forged);(folder/'manifest.json').write_text(json.dumps(m),encoding='utf-8')
            with self.assertRaises(ValueError):cr.plan({'drafts':[a['id']]},root,drafts)
            self.assertEqual((root/SOURCE).read_bytes(),DATA['source']['raw'])
    def test_local_group_transform_preserves_other_records(self):
        a=DATA['source'];raw=a['raw'];rows=a['rows'];ops=[]
        for r in rows[:2]:
            ops.append({'id':r['id'],'fields':{'x':r['x']+4,'y':r['y']+1,'z':r['z']+2,'angle':r['angle']+15,'scale':[v*1.25 for v in r['scale']]}})
        out,m=scene.patch(raw,ops,ROOT);_,after,counts=scene.parse(out)
        self.assertEqual(m['records_edited'],2);self.assertEqual(counts,a['counts'])
        for r,n in zip(rows[:2],after[:2]):
            for k,d in (('x',4),('y',1),('z',2),('angle',15)):self.assertAlmostEqual(n[k],r[k]+d,places=4)
            self.assertEqual(n['scale'],[v*1.25 for v in r['scale']])
        self.assertEqual(out[:rows[0]['offset']],raw[:rows[0]['offset']])
        self.assertEqual(out[rows[2]['offset']:],raw[rows[2]['offset']:])
        restored=bytearray(out)
        for r in rows[:2]:
            at=r['offset'];restored[at+4:at+44]=raw[at+4:at+44]
        self.assertEqual(bytes(restored),raw)
        with self.assertRaises(ValueError):scene.patch(raw,[ops[0],{'id':1,'fields':{'x':512}}],ROOT)
if __name__=='__main__':unittest.main(verbosity=2)
