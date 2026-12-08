"""Bounded native O3D geometry exchange (OBJ/MTL + PNG textures).

Original's loader and NORMALVERTEX/SKINVERTEX define the binary offsets.
Export uses model-space bind geometry and explicit coordinate conversion.
OBJ import is inspection only: no native topology or collision writer.
"""
from __future__ import annotations
import base64,io,json,math,re,zipfile
from pathlib import Path
import numpy as np
from PIL import Image
import native_model as nm,promotion as pm,workspace as ws
from native_ui import sha

MAX_VERTICES=300000
MAX_TRIANGLES=500000
MAX_ARCHIVE=64*1024*1024
MAX_OBJ=4*1024*1024
REFLECT=np.diag([1.,1.,-1.])

def need(ok,msg):
    if not ok:raise ValueError(msg)

def decode(s,dtype,width):
    return np.frombuffer(base64.b64decode(s,validate=True),dtype=dtype).reshape(-1,width)

def fmt(n):
    return format(float(n),'.9g')

def matrices(doc,objects):
    result=[]
    for o in objects:
        m=np.asarray(o['local_matrix'],dtype=np.float64).reshape(4,4)
        if o['kind']=='skin':m=np.eye(4)
        elif o['parent']>=0:
            i=o['parent']
            if o['parent_type']==0 and i<len(result):m=m@result[i]
            elif o['parent_type']==2 and i<len(doc['base_bones']):m=m@np.asarray(doc['base_bones'][i]).reshape(4,4)
            else:raise ValueError('Unresolved parent bone; export the model after rig review')
        need(np.isfinite(m).all() and np.allclose(m[:,3],[0,0,0,1],atol=1e-5),'Unsupported non-affine native transform')
        result.append(m)
    return result

class TextureExport:
    def __init__(self,root,include):
        self.root=root;self.include=include;self.cache={};self.files={};self.dependencies={};self.missing=[]
    def get(self,name):
        if not name or not self.include:return None
        key=name.casefold()
        if key in self.cache:return self.cache[key]
        try:
            need(isinstance(name,str) and re.fullmatch(r'[A-Za-z0-9_(). -]{1,59}\.(?:dds|tga|bmp|png|jpg|jpeg)',name,re.I),'Unsupported texture reference')
            rel='Client/Model/Texture/'+name;p=pm.safe(self.root,rel)
            need(0<p.stat().st_size<=16*1024*1024,'Texture size limit')
            raw=p.read_bytes()
            with Image.open(io.BytesIO(raw)) as im:
                need(0<im.width*im.height<=8_000_000,'Texture pixel limit')
                out=io.BytesIO();im.convert('RGBA').save(out,format='PNG')
            data=out.getvalue();target='textures/'+sha(raw)[:16]+'.png'
            need(sum(map(len,self.files.values()))+len(data)<=MAX_ARCHIVE,'Texture export budget exceeded')
            self.files[target]=data;self.dependencies[rel]=sha(raw);self.cache[key]=target
            return target
        except (ValueError,OSError,Image.DecompressionBombError):
            self.missing.append(name);self.cache[key]=None;return None

def geometry(o,m,collision=False):
    v=decode(o['vertices'],'<f4',5).astype(np.float64)
    normals=decode(o['normals'],'<f4',3).astype(np.float64)
    idx=decode(o['indices'],'<u2',1).reshape(-1)
    need(len(v)==len(normals)==o['vertex_count'] and len(idx)==o['index_count'] and len(idx)%3==0,'Invalid export geometry counts')
    linear=m[:3,:3]@REFLECT;det=np.linalg.det(linear)
    need(math.isfinite(det) and abs(det)>1e-10,'Singular native mesh transform')
    pos=v[:,:3]@linear+m[3,:3]@REFLECT
    uv=v[:,3:].copy();uv[:,1]=1-uv[:,1]
    norms=normals@np.linalg.inv(linear).T
    length=np.linalg.norm(norms,axis=1)
    good=length>1e-10
    norms[good]/=length[good,None]
    need(np.isfinite(pos).all() and np.isfinite(uv).all() and np.isfinite(norms).all(),'Nonfinite export geometry')
    faces=idx.reshape(-1,3).astype(np.int64)
    # Reflection converts native left-handed Z to OBJ right-handed Z.
    # An additional negative object transform changes the parity again.
    if det<0:faces=faces[:,[0,2,1]]
    assignment=np.full(len(faces),-1,dtype=np.int32)
    if not collision:
        for b in o['blocks']:
            start=b['start'];count=b['triangles'];mat=b['material']
            need(start%3==0 and start//3+count<=len(faces),'Non-triangle-aligned material block')
            sl=slice(start//3,start//3+count)
            need(np.all((assignment[sl]==-1)|(assignment[sl]==mat)),'Conflicting overlapping native material blocks')
            assignment[sl]=mat
    return pos,uv,norms,good,faces,assignment

def obj_file(doc,objects,mtl_name,texture_export,collision=False):
    matrices_=([np.eye(4)] if collision else matrices(doc,objects))
    lines=['# Original Studio geometry exchange; model-space bind pose','# Right-handed coordinates: x, y, -z; UV v = 1 - native v','mtllib '+mtl_name]
    mtl=['# Original Studio material preview'];summaries=[];vo=to=no=0;face_total=0
    for i,(o,m) in enumerate(zip(objects,matrices_)):
        if not o['vertex_count'] or not o['index_count']:continue
        name='collision' if collision else f'lod{ o["group"] }_object{i}_{o["id"]}'
        p,uv,norms,good,faces,materials=geometry(o,m,collision)
        need(vo+len(p)<=MAX_VERTICES and face_total+len(faces)<=MAX_TRIANGLES,'Model export exceeds geometry budget')
        lines.append('o '+name)
        for x in p:lines.append('v '+' '.join(map(fmt,x)))
        for x in uv:lines.append('vt '+' '.join(map(fmt,x)))
        # A zero-length native normal (common in collision geometry) is
        # omitted rather than inventing a normal. Keep indices exact.
        normal_index=np.zeros(len(p),dtype=np.int64)
        for k in np.flatnonzero(good):
            no+=1;normal_index[k]=no;lines.append('vn '+' '.join(map(fmt,norms[k])))
        mapped={}
        for mid in sorted(set(int(x) for x in materials)):
            native=o['materials'][mid] if 0<=mid<len(o['materials']) else None
            label=f'{name}_mat{mid}' if native else f'{name}_default'
            mapped[mid]=label
            rgba=native['diffuse'] if native else [.65,.65,.65,1.]
            mtl.extend(['newmtl '+label,'Kd '+' '.join(fmt(max(0,min(1,x))) for x in rgba[:3]),'d '+fmt(max(0,min(1,rgba[3]))),
                        'Ns '+fmt(max(0,min(1000,native['power'] if native else 0))),'illum 2'])
            ref=texture_export.get(native['texture']) if native else None
            if ref:mtl.append('map_Kd '+ref)
            mtl.append('')
        previous=None
        for f,mid in zip(faces,materials):
            label=mapped[int(mid)]
            if label!=previous:lines.append('usemtl '+label);previous=label
            refs=[]
            for k in f:
                ref=f'{vo+int(k)+1}/{to+int(k)+1}'
                if normal_index[k]:ref+='/'+str(normal_index[k])
                refs.append(ref)
            lines.append('f '+' '.join(refs))
        summaries.append({'name':name,'native_id':o.get('id'),'kind':o['kind'],'vertices':len(p),'triangles':len(faces),
                          'normals':int(good.sum()),'material_blocks':len(o['blocks']),'unassigned_triangles':int((materials==-1).sum()),
                          'bounds':[p.min(axis=0).tolist(),p.max(axis=0).tolist()]})
        vo+=len(p);to+=len(p);face_total+=len(faces)
    need(vo and face_total,'No exportable indexed geometry')
    return ('\n'.join(lines)+'\n').encode('ascii'),('\n'.join(mtl)+'\n').encode('ascii'),summaries

def build(catalog,data):
    need(isinstance(data,dict) and set(data)=={'id','sha256','lod','collision','textures'},'Invalid native model export request')
    need(type(data['collision']) is bool and type(data['textures']) is bool,'Invalid export options')
    p,raw=nm.source(catalog,data['id'])
    need(sha(raw)==data['sha256'],'Model changed; reopen editor')
    base=nm.parse(raw,p.name)
    lod=data['lod']
    need(lod=='all' or type(lod) is int and 0<=lod<base['lod_groups'],'Invalid LOD selection')
    levels=list(range(base['lod_groups'])) if lod=='all' else [lod]
    files={};entries=[];tex=TextureExport(catalog.root,data['textures'])
    for level in levels:
        doc=nm.parse(raw,p.name,True,level,export_detail=True)
        objects=[o for o in doc['objects'] if o['group']==level]
        if not any(o['vertex_count'] and o['index_count'] for o in objects):
            entries.append({'lod':level,'empty':True,'objects':[]});continue
        key=f'lod{level}';obj,mtl,rows=obj_file(doc,objects,key+'.mtl',tex)
        files[key+'.obj']=obj;files[key+'.mtl']=mtl;entries.append({'lod':level,'empty':False,'objects':rows})
    collision=None
    if data['collision'] and base['collision']:
        doc=nm.parse(raw,p.name,True,0,export_detail=True)
        if doc['collision']['vertex_count'] and doc['collision']['index_count']:
            obj,mtl,rows=obj_file(doc,[doc['collision']],'collision.mtl',tex,True)
            files['collision.obj']=obj;files['collision.mtl']=mtl;collision=rows[0]
    files.update(tex.files)
    need(any(k.endswith('.obj') for k in files),'No exportable model or collision geometry')
    need(sum(map(len,files.values()))<=MAX_ARCHIVE,'Uncompressed exchange package exceeds limit')
    meta={'source':data['id'],'source_sha256':sha(raw),'format':base['format'],'native_id':base['native_id'],'lods':entries,
          'collision_exported':collision is not None,'collision':collision,'native_collision_present':bool(base['collision']),
          'bind_pose_only':True,'native_engine_verified':False,'native_import_supported':False,
          'texture_dependencies':tex.dependencies,'missing_textures':sorted(set(tex.missing)),
          'files':[{'path':name,'bytes':len(b),'sha256':sha(b)} for name,b in files.items()],
          'coordinate_system':'Right-handed Y-up, reflected native Z; reflected face winding; V coordinate flipped.',
          'note':'OBJ/MTL static geometry and available PNG textures only. Native bone weights, rig/animation, D3D effects, physics and collision semantics are not transferable through OBJ. Collision is separate reference geometry; no runtime asset changes.'}
    return files,meta

def archive(catalog,data):
    files,meta=build(catalog,data)
    out=io.BytesIO()
    with zipfile.ZipFile(out,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=5) as z:
        for name,b in files.items():z.writestr(name,b)
        z.writestr('manifest.json',json.dumps(meta,indent=2,ensure_ascii=True)+'\n')
        z.writestr('README.txt',meta['note']+'\n'+meta['coordinate_system']+'\nImport the LOD OBJ(s) independently in your external 3D editor. Review collision separately.\n')
    return out.getvalue(),meta

def inspect_obj(raw):
    """Read bounded standalone OBJ geometry; never resolve mtllib or paths."""
    need(isinstance(raw,bytes) and 0<len(raw)<=MAX_OBJ,'OBJ review limit is 4 MiB')
    try:text=raw.decode('utf-8-sig')
    except UnicodeError as e:raise ValueError('OBJ review requires UTF-8 or ASCII') from e
    need('\x00' not in text,'Invalid OBJ text')
    verts=[];uvs=[];norms=[];faces=[];objects=0;materials=set();libraries=0
    def vector(parts,n):
        need(len(parts)==n,'Unsupported OBJ vector format')
        try:r=[float(x) for x in parts]
        except ValueError as e:raise ValueError('Invalid OBJ numeric field') from e
        need(all(math.isfinite(x) and abs(x)<=1e7 for x in r),'Nonfinite or oversized OBJ coordinates')
        return r
    def index(token,count):
        need(re.fullmatch(r'-?[0-9]{1,9}',token) is not None,'Invalid OBJ face index')
        i=int(token);i=i-1 if i>0 else count+i if i<0 else -1
        need(0<=i<count,'OBJ face index out of range');return i
    for line in text.splitlines():
        need(len(line)<=16384,'OBJ line too long')
        line=line.split('#',1)[0].strip()
        if not line:continue
        k,*p=line.split()
        if k=='v':verts.append(vector(p,3));need(len(verts)<=MAX_VERTICES,'OBJ vertex budget exceeded')
        elif k=='vt':uvs.append(vector(p,2));need(len(uvs)<=MAX_VERTICES,'OBJ UV budget exceeded')
        elif k=='vn':norms.append(vector(p,3));need(len(norms)<=MAX_VERTICES,'OBJ normal budget exceeded')
        elif k=='f':
            need(len(p)==3,'Triangulate the OBJ before review')
            f=[]
            for token in p:
                parts=token.split('/');need(1<=len(parts)<=3 and parts[0],'Invalid OBJ face reference')
                v=index(parts[0],len(verts))
                if len(parts)>=2 and parts[1]:index(parts[1],len(uvs))
                if len(parts)==3 and parts[2]:index(parts[2],len(norms))
                f.append(v)
            faces.append(f);need(len(faces)<=MAX_TRIANGLES,'OBJ triangle budget exceeded')
        elif k=='o':objects+=1;need(objects<=4096,'Too many OBJ objects')
        elif k=='usemtl':materials.add(' '.join(p));need(len(materials)<=4096,'Too many OBJ materials')
        elif k=='mtllib':libraries+=1 # Reference only; never opened.
        elif k in ('g','s'):pass
        else:raise ValueError('Unsupported OBJ directive: '+k[:40])
    need(verts and faces,'OBJ contains no triangle geometry')
    return np.asarray(verts,dtype=np.float64),np.asarray(faces,dtype=np.int64),{'objects':objects,'vertices':len(verts),'triangles':len(faces),'uvs':len(uvs),'normals':len(norms),'materials':len(materials),'unresolved_material_libraries':libraries}

def review_import(catalog,data):
    need(isinstance(data,dict) and set(data)=={'id','sha256','lod','obj'},'Invalid OBJ import review request')
    need(isinstance(data['obj'],str) and len(data['obj'])<=MAX_OBJ,'OBJ review limit is 4 MiB')
    p,raw=nm.source(catalog,data['id']);need(sha(raw)==data['sha256'],'Model changed; reopen')
    lod=data['lod'];need(type(lod) is int,'Choose one native LOD to compare')
    doc=nm.parse(raw,p.name,True,lod,export_detail=True)
    objects=[o for o in doc['objects'] if o['group']==lod]
    native,_,_=obj_file(doc,objects,'review.mtl',TextureExport(catalog.root,False))
    v,f,m=inspect_obj(data['obj'].encode('utf-8'));ref,rf,r=inspect_obj(native)
    same=len(v)==len(ref) and np.array_equal(f,rf)
    delta=np.linalg.norm(v-ref,axis=1) if same else None
    return {'source':data['id'],'source_sha256':sha(raw),'lod':lod,'obj_sha256':sha(data['obj'].encode('utf-8')),
            'imported':m,'native_export':r,'bounds':[v.min(axis=0).tolist(),v.max(axis=0).tolist()],
            'same_indexed_topology':bool(same),'changed_positions':int((delta>1e-5).sum()) if same else None,
            'maximum_position_delta':float(delta.max()) if same else None,
            'native_import_supported':False,'runtime_modified':False,
            'note':'Geometry inspection only; matching index order does not establish native compatibility. UV/normal/material changes, original vertex mappings, bounds, skin weights and collision must be reviewed before any O3D write. No material library path was opened.'}
