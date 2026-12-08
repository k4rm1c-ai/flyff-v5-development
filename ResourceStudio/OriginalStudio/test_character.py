"""Read-only native composition tests using actual local model files."""
import unittest,base64
import numpy as np
import native_character as nc
import native_rig_preview as nr
import workspace as ws
from native_ui import sha

ROOT=ws.ROOT

def catalog():
    c=ws.Catalog(ROOT)
    for p in (ROOT/'Client/Model').iterdir():
        if p.is_file():
            rel=p.relative_to(ROOT).as_posix();c.byid[rel]=c._row(rel,p.stat())
    return c

def request(c,sex='male',equipment=False,transition=False):
    d=nc.choices(c,sex)
    parts=dict(d['defaults'])
    if equipment:
        parts.update(Sword=nr.resolve_id(c,'Client/Model/Item_weaSwoWooden.o3d'),Shield=nr.resolve_id(c,'Client/Model/Item_ArmShiBuckle.o3d'))
    return {'sex':sex,'parts':parts,'clip':nr.resolve_id(c,'Client/Model/Mvr_'+sex+'_AtkWalk-01.ani') if transition else d['default_clip'],'previous':d['default_clip'] if transition else None,'previous_frame':10 if transition else 0}

def floats(s):return np.frombuffer(base64.b64decode(s),dtype='<f4')

class CompositionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):cls.c=catalog()
    def test_catalog(self):
        for sex in ('male','female'):
            d=nc.choices(self.c,sex)
            self.assertEqual(d['bones'],30)
            self.assertEqual(set(d['defaults']),{'Head','Hair','Upper','Hand','Foot'})
            self.assertTrue(all(d['parts'][slot] for slot in (*nc.BODY,*nc.ATTACH)))
            self.assertTrue(d['default_clip'] in d['clips'])
            self.assertEqual(len(d['attachments']),4)
    def test_male_and_female_geometry(self):
        for sex in ('male','female'):
            q=request(self.c,sex)
            d=nc.bake(self.c,q)
            self.assertEqual(len(d['objects']),5)
            self.assertGreater(d['vertices'],800)
            self.assertEqual(d['transition_samples'],0)
            for o in d['objects']:
                a=floats(o['positions']).reshape(len(d['timeline']),o['vertex_count'],3)
                self.assertTrue(np.isfinite(a).all())
            self.assertTrue(all(sha((ROOT/k).read_bytes())==h for k,h in d['sources'].items()))
    def test_rigid_attachments(self):
        for sex in ('male','female'):
            q=request(self.c,sex,True,True);d=nc.bake(self.c,q)
            _,_,rg=nc.char_rig(self.c,sex);_,_,tracks=nc.read_clip(self.c,sex,rg,q['clip'])
            i=next(i for i,t in enumerate(d['timeline']) if t['blend']==1)
            world=nr.pose(rg,tracks,d['timeline'][i]['frame'])
            for slot,attachment in [('Sword','Right hand'),('Shield','Shield')]:
                o=next(x for x in d['objects'] if x['slot']==slot)
                _,mesh=nc.mesh(self.c,sex,rg,slot,q['parts'][slot]);m=mesh[0]
                local=np.array(m['obj']['local_matrix']).reshape(4,4);a=m['attach']
                expected=(m['h']@local@a['local']@world[a['bone']])[:,:3]
                actual=floats(o['positions']).reshape(len(d['timeline']),o['vertex_count'],3)[i]
                self.assertEqual(o['attachment'],attachment)
                self.assertTrue(np.allclose(actual,expected,atol=2e-5))
    def test_transition_endpoints(self):
        for sex in ('male','female'):
            q=request(self.c,sex,True,True);d=nc.bake(self.c,q)
            self.assertEqual(d['transition_samples'],21)
            self.assertEqual([t['blend'] for t in d['timeline'][:21]],[i/20 for i in range(21)])
            _,_,rg=nc.char_rig(self.c,sex)
            _,_,old=nc.read_clip(self.c,sex,rg,q['previous'])
            _,_,new=nc.read_clip(self.c,sex,rg,q['clip'])
            joints=floats(d['joint_positions']).reshape(len(d['timeline']),30,3)
            for i,tracks,frame in ((0,old,q['previous_frame']),(20,new,d['timeline'][20]['frame'])):
                expected=np.array([w[3,:3] for w in nr.pose(rg,tracks,frame)])
                self.assertTrue(np.allclose(joints[i],expected,atol=.0002))
            self.assertGreater(np.max(np.abs(joints[10]-joints[0])),.001)
    def test_quaternion_math(self):
        a=np.array([0.,0.,0.,1.]);b=np.array([0.,0.,1.,0.]);mid=nc.slerp(a,b,.5)
        self.assertTrue(np.allclose(nc.nr.rotation(mid,[0,0,0])[0,:3],[0,1,0],atol=1e-6))
        self.assertTrue(np.allclose(nc.slerp(a,-a,.5),a))
        for q in (a,b,mid):
            m=nr.rotation(q,[1,2,3]);out=nc.matrix_quaternion(m)
            self.assertAlmostEqual(abs(np.dot(out,q)),1,places=6)
        m=np.eye(4);m[0,0]=2
        with self.assertRaises(ValueError):nc.matrix_quaternion(m)
    def test_fashion_and_cloak(self):
        q=request(self.c);q['parts']['Upper']=nr.resolve_id(self.c,'Client/Model/Part_mCloCasual01Upper.o3d')
        q['parts']['Cloak']=nr.resolve_id(self.c,'Client/Model/Part_MaleCloakGaia.o3d')
        d=nc.bake(self.c,q)
        self.assertEqual(len(d['objects']),6)
        self.assertTrue(any(o['slot']=='Cloak' for o in d['objects']))
    def test_invalid_compositions(self):
        q=request(self.c,equipment=True,transition=True)
        wrong=nc.choices(self.c,'female')
        variants=[{**q,'sex':'unknown'},{**q,'clip':wrong['default_clip']},{**q,'previous_frame':10000},
                  {**q,'parts':{**q['parts'],'Upper':wrong['defaults']['Upper']}},
                  {**q,'parts':{**q['parts'],'Foot':q['parts']['Head']}},
                  {**q,'parts':{**q['parts'],'Left sword':q['parts']['Sword']}},
                  {**q,'parts':{'Sword':q['parts']['Sword']}},
                  {**q,'parts':{**q['parts'],'Unknown':q['parts']['Sword']}}]
        for v in variants:
            with self.subTest(v=v):
                with self.assertRaises(ValueError):nc.bake(self.c,v)
    def test_unsupported_head_fails_closed(self):
        q=request(self.c);q['parts']['Head']=nr.resolve_id(self.c,'Client/Model/Part_maleHead.o3d')
        with self.assertRaises(ValueError):nc.bake(self.c,q)

if __name__=='__main__':unittest.main(verbosity=2)
