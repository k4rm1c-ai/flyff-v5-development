"""Isolated exact byte-splice tests; no game resources written."""
import unittest,struct
import numpy as np
import native_model as nm
import native_model_create as c
import native_model_replace as r

NAME='obj_studio_replace_fixture'
FILE=NAME+'.o3d'
HEADER='v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvt 0 0\nvt 1 0\nvt 0 1\n'
FACES=['f 1/1 2/2 3/3','f 1/1 3/2 4/3','f 1/1 4/2 2/3','f 2/1 4/2 3/3']
HIGH=HEADER+'\n'.join(FACES)
LOW=HEADER+FACES[0]
COLL=c.parse_obj('v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3',True)
RAW=c.encode(NAME,[c.parse_obj(HIGH),c.parse_obj(LOW),c.parse_obj(LOW)],COLL,'fixture.dds')
def parse(raw):
    return nm.parse(raw,FILE,edit_detail=True)
class ReplacementTests(unittest.TestCase):
    def test_topology_increase_exact_and_unedited_suffix(self):
        before=parse(RAW)
        out,m=r.patch(RAW,FILE,1,0,HIGH)
        after=parse(out)
        self.assertGreater(len(out),len(RAW))
        self.assertEqual([x['face_count'] for x in after['objects']],[4,4,1])
        c.verify_geometry(out,after['objects'][1],c.parse_obj(HIGH))
        a=before['objects'][2]['edit_offsets']['bounds']
        b=after['objects'][2]['edit_offsets']['bounds']
        self.assertEqual(RAW[a:],out[b:])
        self.assertEqual(RAW[:before['objects'][1]['edit_offsets']['bounds']],out[:before['objects'][1]['edit_offsets']['bounds']])
        self.assertTrue(m['collision_preserved'])
        self.assertFalse(m['native_engine_verified'])
    def test_topology_decrease_and_conservative_bounds(self):
        out,m=r.patch(RAW,FILE,0,0,LOW.replace('v 1 0 0','v 3 0 0'))
        after=parse(out)
        self.assertLess(len(out),len(RAW))
        self.assertEqual(m['before_triangles'],4)
        self.assertEqual(m['after_triangles'],1)
        self.assertEqual(after['bounds'],[0,0,-1,3,1,0])
        self.assertEqual(after['objects'][0]['materials'][0]['texture'],'fixture.dds')
    def test_preserve_reserved_and_material_bytes(self):
        raw=bytearray(RAW);o=parse(raw)['objects'][0];a=o['edit_offsets']['bounds'];m=o['materials'][0]
        raw[a+36:a+64]=bytes(range(28))
        struct.pack_into('<f',raw,m['offset'],.375)
        out,_=r.patch(bytes(raw),FILE,0,0,LOW)
        q=parse(out)['objects'][0];n=q['materials'][0]
        self.assertEqual(out[a+36:a+64],raw[a+36:a+64])
        self.assertEqual(out[n['offset']:n['name_offset']+4+n['name_length']],raw[m['offset']:m['name_offset']+4+m['name_length']])
    def test_reject_invalid_geometry_and_targets(self):
        for group,index,obj in [(True,0,HIGH),(0,False,HIGH),(3,0,HIGH),(0,1,HIGH),(0,0,'v 0 0 0'),(0,0,HEADER+'f 1 2 3'),(0,0,HEADER+'f 1/1 1/2 3/3')]:
            with self.subTest(group=group,index=index,obj=obj),self.assertRaises(ValueError):
                r.patch(RAW,FILE,group,index,obj)
    def test_reject_special_block_and_transform(self):
        o=parse(RAW)['objects'][0];m=o['materials'][0]
        raw=bytearray(RAW);block=m['name_offset']+4+m['name_length']+4
        struct.pack_into('<i',raw,block+12,1)
        with self.assertRaisesRegex(ValueError,'Special material'):
            r.patch(bytes(raw),FILE,0,0,LOW)
        raw=bytearray(RAW);struct.pack_into('<f',raw,o['edit_offsets']['bounds']-16,2)
        with self.assertRaisesRegex(ValueError,'identity root'):
            r.patch(bytes(raw),FILE,0,0,LOW)
    def test_reject_no_change(self):
        with self.assertRaisesRegex(ValueError,'No replacement'):
            r.patch(RAW,FILE,0,0,HIGH)
if __name__=='__main__':
    unittest.main(verbosity=2)
