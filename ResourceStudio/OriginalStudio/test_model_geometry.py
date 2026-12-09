"""Exact static native transform and OBJ import fixtures; no active game writes."""
import io,sys,tempfile,unittest,struct,json
from pathlib import Path
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import native_model_geometry as g,native_model as nm,native_model_exchange as ex,workspace as ws,promotion as pm,release_review as rr
from native_ui import sha
ROOT=ws.ROOT
NAME='obj_evexmastree.o3d'
REL='Client/Model/'+NAME
RAW=(ROOT/REL).read_bytes()
CHANGE={'scope':'all+collision','scale':[1.2,.9,1.1],'translation':[.25,.5,-.25]}
def catalog(root,rel=REL):
 c=ws.Catalog(root);p=root/rel;c.byid[rel]=c._row(rel,p.stat());return c
def fixture(root):
 paths=[REL,'Server/Resource/'+REL[7:]]
 for rel in paths:
  p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(RAW)
 return catalog(root),paths,root/'drafts'
def export_positions(raw,name,scope):
 d=nm.parse(raw,name,True,0 if scope=='collision' else scope,export_detail=True)
 objs=[d['collision']] if scope=='collision' else [o for o in d['objects'] if o['group']==scope]
 text,_,_=ex.obj_file(d,objs,'fixture.mtl',ex.TextureExport(ROOT,False),scope=='collision')
 return text.decode('ascii')
def affine_text(text,scale=(1.2,.9,1.1),translation=(.25,.5,.25)):
 out=[]
 for line in text.splitlines():
  if line.startswith('v '):
   p=np.array(list(map(float,line.split()[1:])))*scale+translation;line='v '+' '.join(format(x,'.9g') for x in p)
  out.append(line)
 return '\n'.join(out)
class GeometryTests(unittest.TestCase):
 def test_all_lods_collision_exact_positions_and_mapping(self):
  before=nm.parse(RAW,NAME,edit_detail=True);out,m=g.patch(RAW,NAME,CHANGE);after=nm.parse(out,NAME,edit_detail=True)
  self.assertEqual(len(out),len(RAW));self.assertEqual(m['updated_records'],10);self.assertTrue(m['collision_edited'])
  self.assertEqual(before['group_counts'],after['group_counts'])
  for scope in (0,1,2,'collision'):
   p,f,_=ex.inspect_obj(export_positions(RAW,NAME,scope).encode());q,j,_=ex.inspect_obj(export_positions(out,NAME,scope).encode())
   np.testing.assert_array_equal(f,j);np.testing.assert_allclose(q,p*CHANGE['scale']+[.25,.5,.25],rtol=1e-6,atol=1e-5)
  a=before['objects']+[before['collision']];b=after['objects']+[after['collision']]
  restored=bytearray(out);at=before['bounds_offset'];restored[at:at+24]=RAW[at:at+24]
  for old,new in zip(a,b):
   orig,vi,ids=g.positions(RAW,old);_,vj,ids2=g.positions(out,new)
   np.testing.assert_array_equal(ids,ids2);np.testing.assert_array_equal(vi[:,6:],vj[:,6:])
   self.assertEqual(old['materials'],new['materials']);self.assertEqual(old['blocks'],new['blocks'])
   o=old['edit_offsets'];n=old['original_vertex_count'];v=old['vertex_count']
   for start,size in ((o['bounds'],24),(o['original'],n*12),(o['indexed'],v*32)):restored[start:start+size]=RAW[start:start+size]
  self.assertEqual(bytes(restored),RAW)
 def test_collision_only_and_selected_lod_preserve_others(self):
  d=nm.parse(RAW,NAME,edit_detail=True)
  for scope in ('collision',1):
   out,m=g.patch(RAW,NAME,{**CHANGE,'scope':scope})
   for i,o in enumerate(d['objects']+[d['collision']]):
    if (i==len(d['objects']) and scope=='collision') or (o.get('group')==scope):continue
    at=o['edit_offsets']['bounds'];end=o['edit_offsets']['mapping']+o['vertex_count']*2
    self.assertEqual(out[at:end],RAW[at:end])
   self.assertEqual(m['collision_edited'],scope=='collision')
 def test_positive_uniform_transform_preserves_normals(self):
  out,_=g.patch(RAW,NAME,{'scope':'all+collision','scale':[2,2,2],'translation':[1,2,3]})
  d=nm.parse(RAW,NAME,edit_detail=True);a=nm.parse(out,NAME,edit_detail=True)
  for o,n in zip(d['objects']+[d['collision']],a['objects']+[a['collision']]):
   _,v,_=g.positions(RAW,o);_,w,_=g.positions(out,n);self.assertEqual(v[:,3:].tobytes(),w[:,3:].tobytes())
 def test_obj_import_both_scopes_and_guards(self):
  c=catalog(ROOT)
  for scope in (0,'collision'):
   source=export_positions(RAW,NAME,scope);obj=affine_text(source)
   req={'id':REL,'sha256':sha(RAW),'scope':scope,'obj':obj}
   m=g.import_preview(c,req);self.assertEqual(m['changes'],{**CHANGE,'scope':scope})
   self.assertLess(m['maximum_fit_error'],1e-5)
   # Deforming a single vertex, reversing face order, or using negative
   # scale cannot masquerade as a supported affine import.
   lines=obj.splitlines();i=next(i for i,l in enumerate(lines) if l.startswith('v '));p=lines[i].split();p[1]=str(float(p[1])+1);lines[i]=' '.join(p)
   with self.assertRaises(ValueError):g.import_preview(c,{**req,'obj':'\n'.join(lines)})
   lines=obj.splitlines();i=next(i for i,l in enumerate(lines) if l.startswith('f '));p=lines[i].split();lines[i]=' '.join([p[0],p[2],p[1],p[3]])
   with self.assertRaises(ValueError):g.import_preview(c,{**req,'obj':'\n'.join(lines)})
   with self.assertRaises(ValueError):g.import_preview(c,{**req,'obj':affine_text(source,(-1,1,1),(0,0,0))})
 def test_unsupported_transform_and_animated_model_guards(self):
  for change in ({**CHANGE,'scale':[0,1,1]},{**CHANGE,'scale':[True,1,1]},{**CHANGE,'scale':[11,1,1]},{**CHANGE,'translation':[0,float('nan'),0]},{**CHANGE,'scope':3},{**CHANGE,'scope':True},{'scope':'all','scale':[1,1,1],'translation':[0,0,0]}):
   with self.assertRaises(ValueError):g.patch(RAW,NAME,change)
  name='Item_RidRidAnipiyoco01.o3d';raw=(ROOT/'Client/Model'/name).read_bytes()
  with self.assertRaises(ValueError):g.patch(raw,name,{**CHANGE,'scope':'all'})
  # A mismatched original vertex map must not be silently repaired.
  d=nm.parse(RAW,NAME,edit_detail=True);o=d['objects'][0];a=o['edit_offsets'];bad=bytearray(RAW);v=struct.unpack_from('<f',bad,a['indexed'])[0];struct.pack_into('<f',bad,a['indexed'],v+.125)
  with self.assertRaisesRegex(ValueError,'vertex mapping'):g.patch(bad,NAME,CHANGE)
 def test_draft_review_apply_undo_and_recovery(self):
  with tempfile.TemporaryDirectory() as td:
   root=Path(td);c,paths,drafts=fixture(root)
   req={'id':REL,'sha256':sha(RAW),'changes':CHANGE};p=g.preview(c,req)
   d=g.draft(c,req,drafts=drafts);self.assertEqual(d['kind'],g.KIND);self.assertFalse(d['runtime_modified'])
   q=pm.preview({'id':d['id']},root,drafts);self.assertGreaterEqual(q['change_count'],10)
   self.assertTrue(all(x['field']=='Static geometry transform' for x in q['changes']))
   tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
   self.assertEqual(tx['state'],'applied');self.assertTrue(all(sha((root/r).read_bytes())==p['preview_sha256'] for r in paths))
   pm.undo_transaction({'id':tx['id'],'confirm':'UNDO RESOURCE'},root,lambda:True)
   self.assertTrue(all((root/r).read_bytes()==RAW for r in paths))
   tx=pm.apply_transaction({'id':d['id'],'confirm':'APPLY RESOURCE','review_sha256':q['review_sha256']},root,drafts,lambda:True)
   tx['state']='prepared';pm.record(pm.state_dir(root)/tx['id'],tx);(root/paths[0]).write_bytes(RAW)
   q2=rr.recovery_preview({'id':tx['id']},root)
   rr.recover({'id':tx['id'],'review_sha256':q2['review_sha256'],'confirm':'RECOVER RESOURCE'},root,lambda:True)
   self.assertTrue(all((root/r).read_bytes()==RAW for r in paths))
 def test_stale_source_and_forged_draft(self):
  with tempfile.TemporaryDirectory() as td:
   root=Path(td);c,paths,drafts=fixture(root);req={'id':REL,'sha256':sha(RAW),'changes':CHANGE}
   with self.assertRaises(ValueError):g.preview(c,{**req,'sha256':'0'*64})
   d=g.draft(c,req,drafts=drafts);folder=drafts/d['id']
   for r in d['files']:
    p=folder/'files'/r['path'];raw=bytearray(p.read_bytes());raw[0]^=1;p.write_bytes(raw);r['after']=sha(raw)
   (folder/'manifest.json').write_text(json.dumps(d),encoding='utf-8')
   with self.assertRaises(ValueError):pm.preview({'id':d['id']},root,drafts)
   self.assertTrue(all((root/r).read_bytes()==RAW for r in paths))
if __name__=='__main__':unittest.main(verbosity=2)
