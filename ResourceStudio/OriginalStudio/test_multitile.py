"""Connected terrain regression: actual native tiles and isolated draft fixtures."""
import tempfile,unittest,struct,base64,copy
from pathlib import Path
import numpy as np
import native_multitile as m,native_world as nw,workspace as ws,promotion as pm
from native_ui import sha
ROOT=ws.ROOT
WORLD='Client/World/WdMadrigal/WdMadrigal.rgn'
EVENT='Client/World/WdEvent01/WdEvent01.rgn'
CENTER=[13,6]
CORNER=(13*128,6*128)
SEAM=(13*128,6*128+64)
def edit(x,z,h):return {'x':x,'z':z,'height':h}
def put(root,path,raw):
    p=root/path;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(raw)
def values(d,x,z):return [(float(t['heights'][i]),int(t['flags'][i])) for t,i in m.owners(d,x,z)]
class ConnectedTerrainTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.d=m.load_window(ROOT,WORLD,*CENTER)
    def test_window(self):
        self.assertEqual(self.d['bounds'],[12,5,3,3]);self.assertEqual(len(self.d['tiles']),9)
        self.assertEqual((self.d['width'],self.d['height']),(30,30))
        self.assertEqual(len(m.seam_stats(self.d)),12)
        self.assertEqual(m.window_bounds(30,30,0,0),(0,0,3,3))
        self.assertEqual(m.window_bounds(30,30,29,29),(27,27,3,3))
    def test_owner_mapping(self):
        self.assertEqual(len(m.owners(self.d,*CORNER)),4)
        self.assertEqual(len(m.owners(self.d,*SEAM)),2)
        self.assertEqual(len(m.owners(self.d,1667,771)),1)
        self.assertFalse(m.owners(self.d,12*128,6*128+64))
    def exact_patch(self,x,z):
        v=values(self.d,x,z)[0][0]+1
        files,meta=m.patch(self.d,[edit(x,z,v)])
        points=m.owners(self.d,x,z)
        self.assertEqual(len(files),2*len(points))
        self.assertEqual(meta['tiles_changed'],len(points))
        self.assertEqual(meta['vertices'],1)
        stored=[]
        for t,i in points:
            p,old,new=next(f for f in files if f[0]==t['id']);at=12+i*4
            self.assertEqual(old,t['raw']);self.assertEqual(new[:at],old[:at]);self.assertEqual(new[at+4:],old[at+4:])
            self.assertEqual(next(f for f in files if f[0]==t['server'])[2],new)
            h,flag=nw.split_height(struct.unpack_from('<f',new,at)[0]);stored.append(h)
            self.assertEqual(flag,int(t['flags'][i]))
        self.assertEqual(len(set(stored)),1)
        self.assertAlmostEqual(stored[0],v,places=3)
    def test_four_tile_corner(self):self.exact_patch(*CORNER)
    def test_different_flag_seam(self):
        self.assertEqual({f for _,f in values(self.d,*SEAM)},{0,1})
        self.exact_patch(*SEAM)
    def test_interior(self):self.exact_patch(1667,771)
    def test_guards(self):
        for edits in ([edit(12*128,832,10)],[edit(0,832,10)],[edit(*SEAM,-1)],[edit(*SEAM,1000)],[edit(*SEAM,float('nan'))],[edit(*SEAM,True)],[edit(*SEAM,100),edit(*SEAM,101)],[],[edit(1667,771,10)]*2049):
            with self.subTest(edits=edits[:2]):
                with self.assertRaises(ValueError):m.patch(self.d,edits)
    def test_existing_discontinuity_and_legacy_headers(self):
        d=m.load_window(ROOT,EVENT,1,1)
        self.assertGreater(sum(t['header']!=list(k) for k,t in d['tiles'].items()),0)
        self.assertGreater(sum(s['height_mismatches'] for s in m.seam_stats(d)),0)
        bad=None
        for z in range(1,384):
            for x in (128,256):
                v=values(d,x,z)
                if v and max(h for h,_ in v)-min(h for h,_ in v)>m.SEAM_TOLERANCE:bad=(x,z);break
            if bad:break
        if not bad:
            for x in range(1,384):
                for z in (128,256):
                    v=values(d,x,z)
                    if v and max(h for h,_ in v)-min(h for h,_ in v)>m.SEAM_TOLERANCE:bad=(x,z);break
                if bad:break
        self.assertIsNotNone(bad)
        with self.assertRaises(ValueError):m.patch(d,[edit(*bad,100)])
        t=d['tiles'][0,0];files,_=m.patch(d,[edit(1,1,float(t['heights'][130])+1)])
        self.assertEqual(files[0][1][:12],files[0][2][:12])
    def test_preview_payload(self):
        d=m.view(ROOT,WORLD,*CENTER)
        self.assertEqual(len(d['tiles']),9)
        self.assertEqual(len(d['fingerprint']['tiles']),9)
        for t in d['tiles']:
            self.assertEqual(len(base64.b64decode(t['heights'])),16641*4)
            self.assertEqual(len(base64.b64decode(t['flags'])),16641)
    def test_all_worlds(self):
        for name in ('WdMadrigal','WdEvent01','WdKebaras','DuFlMas','DuDaDk'):
            world=f'Client/World/{name}/{name}.rgn'
            d=m.load_window(ROOT,world,1,1)
            self.assertEqual(len(d['tiles']),9)
    def test_draft_replay_stale_tamper_and_scope(self):
        with tempfile.TemporaryDirectory() as td:
            r=Path(td)
            for p in (WORLD,WORLD[:-4]+'.wld','Server/Resource/'+WORLD[7:-4]+'.wld'):
                put(r,p,(ROOT/p).read_bytes())
            for t in self.d['tiles'].values():
                put(r,t['id'],t['raw']);put(r,t['server'],t['raw'])
            req={'world':WORLD,'center':CENTER,'fingerprint':m.fingerprint(self.d),'changes':[edit(*CORNER,107.25)]}
            drafts=r/'drafts'
            d=m.draft(req,r,drafts=drafts);folder=drafts/d['id']
            self.assertEqual(len(d['files']),8)
            self.assertFalse(d['runtime_modified'])
            self.assertEqual(m.verify_review(r,folder,d)['shared_vertices'],1)
            self.assertNotIn(m.KIND,pm.SUPPORTED)
            with self.assertRaises(ValueError):pm.preview({'id':d['id']},r,drafts)
            p=folder/'files'/d['files'][0]['path'];b=p.read_bytes();p.write_bytes(b[:-1]+bytes([b[-1]^1]))
            with self.assertRaises(ValueError):m.verify_review(r,folder,d)
            p.write_bytes(b)
            untouched=self.d['tiles'][14,7]
            q=r/untouched['server'];q.write_bytes(untouched['raw']+b'x')
            with self.assertRaises(ValueError):m.verify_review(r,folder,d)
            q.write_bytes(untouched['raw'])
            for t in self.d['tiles'].values():self.assertEqual((r/t['id']).read_bytes(),t['raw'])
    def test_invalid_world(self):
        for x,z in ((-1,0),(30,0),(0,30),(True,0)):
            with self.assertRaises(ValueError):m.load_window(ROOT,WORLD,x,z)
        with self.assertRaises(ValueError):m.load_window(ROOT,'Client/World/../a.rgn',0,0)

if __name__=='__main__':unittest.main(verbosity=2)
