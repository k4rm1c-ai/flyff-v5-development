"""Coordinated release tests; all installation/rollback writes are temporary."""
from pathlib import Path
import sys,tempfile,json,unittest,shutil
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import coordinated_release as c,release_review as rr,promotion as pm,workspace as ws
import native_multitile as mt
import native_asset_recovery as ar
import test_resource_deployment as native
import test_multitile as terrain

def put(root,rel,data):
    p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data);return p
def write_json(root,rel,doc):
    return put(root,rel,json.dumps(doc).encode())
def fixture(root,different=True):
    for rel in c.CONTROL:put(root,rel,b'fixture evidence')
    binaries=[];activation=[]
    for name,_,run,installed in rr.pc.PROGRAMS:
        old=('old '+name).encode();new=('new '+name).encode() if different else old
        put(root,run,new);put(root,installed,old)
        binaries.append({'name':name,'runPath':run,'path':installed,'sha256':c.digest(new),'bytes':len(new)})
        activation.append({'path':installed,'sha256':c.digest(old)})
    configs=[]
    for p in rr.VOICE:
        b=p.encode();put(root,p,b);configs.append({'path':p,'sha256':c.digest(b)})
    manifest={**c.PROFILES,'kind':'inventory88-final-original-build','builtUtc':'new','sourceFingerprint':'A'*64,'binaries':binaries,'voiceConfigs':configs}
    old={**c.PROFILES,'builtUtc':'old','binaries':activation,'voiceConfigs':configs}
    write_json(root,rr.pc.MANIFEST,manifest);write_json(root,rr.ACTIVATION,old)
    for n in ('PendingSaves','PendingSavesV2'):(root/'Server/Resource'/n).mkdir()
    drafts=root/'drafts';drafts.mkdir()
    return drafts
def audit(root):return {'profile_audit_passed':True,'source_matches_build':False,'current_source_fingerprint':'B'*64,'recorded_source_fingerprint':'A'*64}

class CoordinatedReleaseTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.root=Path(self.temp.name);self.drafts=fixture(self.root)
    def tearDown(self):self.temp.cleanup()
    def plan(self,ids=None):return c.plan({'drafts':ids or []},self.root,self.drafts)
    def req(self,ids=None):
        p=self.plan(ids)
        return {'drafts':ids or [],'plan_sha256':p['plan_sha256'],'confirm':'REHEARSE RELEASE'}
    def rehearse(self,req):return c.rehearse(req,self.root,self.drafts,lambda:True,audit)
    def test_fixed_package(self):
        p=self.plan();self.assertEqual(p['program_count'],10);self.assertEqual(p['package_file_count'],14)
        self.assertTrue(all(r['changes'] for r in p['programs']))
        self.assertFalse(p['install_ready'])
        self.assertEqual(len(p['identity']['controls']),len(c.CONTROL))
    def test_install_and_rollback(self):
        p,package=c.prepare(self.root,[],self.drafts)
        result=self.rehearse(self.req())
        self.assertEqual(result['staged'],14);self.assertEqual(result['installed_verified'],14);self.assertEqual(result['rollback_verified'],14)
        self.assertEqual(result['activation_verified'],13)
        self.assertTrue(result['temporary_stage_removed'])
        self.assertFalse(result['source_audit']['source_matches_build'])
        self.assertFalse(result['install_ready'])
        self.assertTrue(all((self.root/rel).read_bytes()==old for rel,old,new in package))
    def test_native_draft_package(self):
        _,m,_=native.fixture(self.root,'terrain')
        _,n,_=native.fixture(self.root,'model')
        p=self.plan([m['id'],n['id']])
        self.assertEqual(len(p['resources']),2)
        self.assertEqual(p['resource_file_count'],len(m['files'])+len(n['files']))
        q=self.rehearse(self.req([m['id'],n['id']]))
        self.assertEqual(q['rollback_verified'],p['package_file_count'])
    def test_overlapping_drafts(self):
        _,m,_=native.fixture(self.root,'terrain');_,n,_=native.fixture(self.root,'terrain')
        with self.assertRaisesRegex(ValueError,'Overlapping'):self.plan([m['id'],n['id']])
    def test_multitile_bundle(self):
        d=mt.load_window(ws.ROOT,terrain.WORLD,*terrain.CENTER)
        for p in (terrain.WORLD,terrain.WORLD[:-4]+'.wld','Server/Resource/'+terrain.WORLD[7:-4]+'.wld'):
            put(self.root,p,(ws.ROOT/p).read_bytes())
        for t in d['tiles'].values():
            put(self.root,t['id'],t['raw']);put(self.root,t['server'],t['raw'])
        req={'world':terrain.WORLD,'center':terrain.CENTER,'fingerprint':mt.fingerprint(d),'changes':[terrain.edit(*terrain.CORNER,107.25)]}
        m=mt.draft(req,self.root,drafts=self.drafts)
        p=self.plan([m['id']]);self.assertEqual(p['resource_file_count'],8)
        self.assertEqual(self.rehearse(self.req([m['id']]))['rollback_verified'],22)
    def test_asset_compatibility_bundle(self):
        files,meta=ar.prepare(ws.ROOT)
        for rel in {*meta['dependencies'],*(p for p,_,_ in files)}:
            put(self.root,rel,(ws.ROOT/rel).read_bytes())
        d=ar.draft(self.root,drafts=self.drafts);uid=d['id']
        self.assertEqual(c.available(self.drafts)[0]['kind'],ar.KIND)
        p=self.plan([uid]);self.assertEqual(p['resource_file_count'],3)
        self.assertIn(uid,p['identity']['draft_manifests'])
        self.assertEqual(self.rehearse(self.req([uid]))['rollback_verified'],17)
        self.assertTrue(all((self.root/rel).read_bytes()==old for rel,old,_ in files))
        manifest=self.drafts/uid/'manifest.json'
        old=manifest.read_bytes()
        manifest.write_bytes(old+b'\n')
        self.assertNotEqual(self.plan([uid])['plan_sha256'],p['plan_sha256'])
        manifest.write_bytes(old)
        target=self.drafts/uid/'files'/files[0][0]
        target.write_bytes(target.read_bytes()+b'x')
        with self.assertRaises(ValueError):self.plan([uid])
    def test_manifest_path_guard(self):
        p=self.root/rr.pc.MANIFEST;d=json.loads(p.read_bytes())
        d['binaries'][0]['runPath']='Client/Neuz.exe';p.write_text(json.dumps(d))
        with self.assertRaises(ValueError):self.plan()
    def test_run_mismatch(self):
        put(self.root,rr.pc.PROGRAMS[0][2],b'unknown')
        with self.assertRaisesRegex(ValueError,'Run output'):self.plan()
    def test_activation_mismatch(self):
        put(self.root,rr.pc.PROGRAMS[0][3],b'unknown')
        with self.assertRaisesRegex(ValueError,'rollback baseline'):self.plan()
    def test_stale_control(self):
        q=self.req();put(self.root,rr.pc.SCRIPT,b'changed after planning')
        with self.assertRaisesRegex(ValueError,'plan changed'):self.rehearse(q)
    def test_offline_and_confirmation(self):
        q=self.req()
        with self.assertRaises(ValueError):self.rehearse({**q,'confirm':'INSTALL'})
        with self.assertRaises(ValueError):c.rehearse(q,self.root,self.drafts,lambda:False,audit)
        put(self.root,'Server/Resource/PendingSaves/test',b'x')
        with self.assertRaises(ValueError):self.rehearse(q)
    def test_shadow_failure_rolls_back(self):
        p,package=c.prepare(self.root,[],self.drafts)
        with tempfile.TemporaryDirectory() as td:
            base=Path(td);calls=[]
            def fail(folder,rel,raw):
                calls.append(rel)
                if len(calls)==3:raise OSError('simulated copy error')
                c.shadow_write(folder,rel,raw)
            with self.assertRaises(OSError):c.rehearsal_bytes(package,base,fail)
            self.assertEqual(len(calls),3)
            self.assertTrue(all((base/'installation'/rel).read_bytes()==old for rel,old,_ in package))
    def test_unsupported_draft(self):
        uid='a'*16
        write_json(self.drafts,uid+'/manifest.json',{'id':uid,'kind':'Generic text','files':[]})
        with self.assertRaises(ValueError):self.plan([uid])
        self.assertEqual(c.available(self.drafts),[])
    def test_request_guard(self):
        for ids in (['../outside'],['a'*16]*2,['a'*16]*6,{},'a'*16):
            with self.assertRaises(ValueError):c.plan({'drafts':ids},self.root,self.drafts)
    def test_audit_changed_package(self):
        q=self.req()
        def changed(root):
            put(root,rr.pc.SCRIPT,b'changed during audit')
            return audit(root)
        with self.assertRaisesRegex(ValueError,'changed during source audit'):
            c.rehearse(q,self.root,self.drafts,lambda:True,changed)

if __name__=='__main__':unittest.main(verbosity=2)
