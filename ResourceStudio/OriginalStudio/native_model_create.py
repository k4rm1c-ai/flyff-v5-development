"""Independent static O3D v22 creation from triangulated OBJ inputs.

Native contract: CObject3D::LoadObject/LoadGMObject and NORMALVERTEX/
MATERIAL_BLOCK in Original Object3D.cpp/.h. One static object per LOD;
one existing native texture, no bone/motion/event records. New-file
review only; no registration or replacement of an existing model.
"""
from __future__ import annotations
import base64,io,json,math,re,struct,time,uuid,zipfile
from pathlib import Path
import numpy as np
from PIL import Image
import workspace as ws,promotion as pm,native_model as nm,native_lod_simplify as simplify,native_model_materials as materials_codec
from native_ui import sha

KIND='Native new model package'
PREFIXES=('Client','Server/Resource','Source/resource')
REGISTRIES=tuple(f'{p}/{n}' for p in PREFIXES for n in ('mdlDyna.inc','mdlObj.inc','defineObj.h'))
MAX_OBJ=1024*1024
MAX_INPUT=2*1024*1024
MAX_TRIANGLES=20000
MAX_VERTICES=60000
TEXTURE=re.compile(r'[A-Za-z0-9_(). -]{1,55}\.(?:dds|tga|bmp|png|jpg)',re.I|re.ASCII)
CHECKLIST=[
    'Review model serial, unique native world-object/model ID and the intended mdlObj.inc or mdlDyna.inc registration. No numeric registration ID is assigned.',
    'Review material, scale, pivot and LOD transitions in the native client; lower-detail meshes are artist-supplied, not automatically simplified.',
    'Review collision mesh winding, coverage and gameplay behavior; a bounding box or artist mesh is not verified collision acceptance.',
    'Review resource packaging, existing texture dependencies and authoritative client/server/source registration mirrors.',
    'Approve an isolated native load and render/collision test and new-file deployment/rollback plan before installing anything.'
]

def need(ok,msg):
    if not ok:raise ValueError(msg)

def identity(root,name):
    need(isinstance(name,str) and re.fullmatch(r'obj_[A-Za-z][A-Za-z0-9_]{1,39}',name,re.ASCII),'Use an unused obj_ name (ASCII letters, digits and underscores; no extension)')
    rel='Client/Model/'+name+'.o3d';need(not ws.restricted(rel),'Protected model target')
    for prefix in PREFIXES:
        folder=pm.check_chain(root,prefix+'/Model',must_exist=False)
        if folder.exists():
            need(folder.is_dir(),'Invalid model directory')
            need(not any(p.name.casefold()==(name+'.o3d').casefold() for p in folder.iterdir()),'Model file already exists: '+prefix+'/Model/'+name+'.o3d')
        need(not pm.check_chain(root,prefix+'/Model/'+name+'.o3d',must_exist=False).exists(),'Model target already exists')
    stem=name[4:];symbol='OI_'+stem.upper();deps={}
    for relpath in REGISTRIES:
        p=pm.safe(root,relpath);need(0<p.stat().st_size<=4*1024*1024,'Native registry size limit')
        raw=p.read_bytes();t,_,_=ws.decode_text(raw);deps[relpath]=sha(raw)
        if relpath.endswith('.inc'):
            rows=re.findall(r'"([^"\r\n]+)"\s+\S+\s+MODELTYPE_\w+\b',t,re.I)
            need(not {name.casefold(),stem.casefold()} & {x.casefold().removesuffix('.o3d') for x in rows},'Model name already registered or reserved: '+relpath)
        need(re.search(r'\b'+re.escape(symbol)+r'\b',t,re.I) is None,'Proposed OI_ symbol already reserved')
    return rel,symbol,deps

def textures(root=ws.ROOT):
    folder=pm.check_chain(root,'Client/Model/Texture',directory=True)
    return sorted([p.name for p in folder.iterdir() if TEXTURE.fullmatch(p.name) and p.is_file() and not p.is_symlink() and not ws.is_reparse(p) and 0<p.stat().st_size<=16*1024*1024],key=str.casefold)

def texture_pin(root,name):
    need(isinstance(name,str) and TEXTURE.fullmatch(name) is not None,'Select a valid existing model texture')
    rel='Client/Model/Texture/'+name;p=pm.safe(root,rel)
    need(0<p.stat().st_size<=16*1024*1024,'Model texture size limit')
    raw=p.read_bytes()
    try:
        with Image.open(io.BytesIO(raw)) as im:
            need(0<im.width*im.height<=8_000_000,'Model texture pixel limit')
            im.verify()
    except (OSError,Image.DecompressionBombError) as e:raise ValueError('Native texture is unreadable') from e
    return rel,sha(raw)

def parse_obj(text,collision=False,material_names=None):
    """Parse only geometry directives; never open a material/library path."""
    need(isinstance(text,str) and 0<len(text.encode('utf-8'))<=MAX_OBJ and '\x00' not in text,'Each OBJ must be nonempty UTF-8 text up to 1 MiB')
    pos=[];uv=[];norm=[];faces=[];materials=set();assign=[];current=None
    def vec(tokens,n,limit):
        need(len(tokens)==n,'Unsupported OBJ vector size')
        try:v=[float(x) for x in tokens]
        except ValueError as e:raise ValueError('Invalid OBJ numeric value') from e
        need(all(math.isfinite(x) and abs(x)<=limit for x in v),'OBJ nonfinite or oversized vector')
        return v
    def idx(s,n):
        need(re.fullmatch(r'-?[0-9]{1,8}',s) is not None,'Invalid OBJ index')
        k=int(s);k=k-1 if k>0 else n+k if k<0 else -1
        need(0<=k<n,'OBJ index out of range');return k
    for line in text.splitlines():
        need(len(line)<=16384,'OBJ line limit')
        line=line.split('#',1)[0].strip()
        if not line:continue
        tag,*a=line.split()
        if tag=='v':pos.append(vec(a,3,10000));need(len(pos)<=MAX_VERTICES,'OBJ position count exceeds native authoring limit')
        elif tag=='vt':uv.append(vec(a,2,1000));need(len(uv)<=MAX_VERTICES,'OBJ UV count exceeds limit')
        elif tag=='vn':norm.append(vec(a,3,10000));need(len(norm)<=MAX_VERTICES,'OBJ normal count exceeds limit')
        elif tag=='f':
            need(len(a)==3,'Triangulate the OBJ before importing')
            f=[]
            for ref in a:
                r=ref.split('/');need(1<=len(r)<=3 and r[0],'Invalid OBJ face reference')
                v=idx(r[0],len(pos));u=idx(r[1],len(uv)) if len(r)>1 and r[1] else None
                n=idx(r[2],len(norm)) if len(r)==3 and r[2] else None
                need(collision or u is not None,'Render mesh needs UV coordinates for every face corner')
                f.append((v,u,n))
            if material_names is not None:
                need(current in material_names,"Every render face must have an explicitly mapped usemtl name")
                assign.append(material_names.index(current))
            faces.append(f);need(len(faces)<=MAX_TRIANGLES,'OBJ triangle count exceeds 20000')
        elif tag=='usemtl':
            current=' '.join(a);materials.add(current)
            if material_names is None:need(len(materials)<=1 or collision,'Use explicit material mappings for multi-material OBJ')
            else:need(current in material_names,'Unmapped OBJ material: '+current[:80])
        elif tag in ('o','g','s','mtllib'):pass
        else:raise ValueError('Unsupported OBJ directive: '+tag[:40])
    need(pos and faces,'OBJ has no triangle geometry')
    # Reflect right-handed Z to native coordinates and reverse winding.
    p=np.asarray(pos,dtype=np.float64)*[1,1,-1];p=p.astype('<f4')
    original=[];original_map={};indexed=[];mapping=[];face_indices=[];vertices={}
    for fi,f in enumerate(faces):
        corners=[f[0],f[2],f[1]]
        a,b,c=[p[v].astype(np.float64) for v,_,_ in corners]
        normal=np.cross(b-a,c-a);length=np.linalg.norm(normal)
        need(math.isfinite(length) and length>1e-9,'Degenerate triangle after float32 conversion')
        normal/=length
        for v,u,n in corners:
            if v not in original_map:
                original_map[v]=len(original);original.append(p[v])
            original_id=original_map[v]
            if n is not None and not collision:
                nn=np.asarray(norm[n],np.float64)*[1,1,-1];size=np.linalg.norm(nn)
                need(size>1e-10,'Zero-length OBJ normal')
                nn=nn/size
            else:nn=normal
            tex=(uv[u][0],1-uv[u][1]) if u is not None and not collision else (0,0)
            row=np.asarray([*p[v],*nn,*tex],dtype='<f4')
            key=(original_id,row.tobytes()) if material_names is None else (original_id,assign[fi],row.tobytes())
            if key not in vertices:
                need(len(indexed)<65536,'Native indexed vertex count exceeds WORD capacity')
                vertices[key]=len(indexed);indexed.append(row);mapping.append(original_id)
            face_indices.append(vertices[key])
    original=np.asarray(original,dtype='<f4');indexed=np.asarray(indexed,dtype='<f4')
    indices=np.asarray(face_indices,dtype='<u2');mapping=np.asarray(mapping,dtype='<u2')
    need(np.array_equal(original[mapping],indexed[:,:3]),'Native mapping construction failed')
    bounds=np.concatenate((original.min(axis=0),original.max(axis=0))).astype('<f4')
    g={'original':original,'indexed':indexed,'indices':indices,'mapping':mapping,'bounds':bounds,
            'triangles':len(faces),'input_sha256':sha(text.encode('utf-8'))}
    if material_names is not None:
        order=np.argsort(np.asarray(assign),kind='stable')
        g['indices']=indices.reshape(-1,3)[order].reshape(-1).astype('<u2')
        g['face_materials']=np.asarray(assign,dtype=np.int32)[order]
    return g

def box_collision(bounds):
    x,y,z,X,Y,Z=map(float,bounds);need(x<X and y<Y and z<Z,'Bounding-box collision needs a nonzero 3D volume')
    # Right-handed OBJ source coordinates: native z is reflected.
    verts=[(x,y,-Z),(X,y,-Z),(X,Y,-Z),(x,Y,-Z),(x,y,-z),(X,y,-z),(X,Y,-z),(x,Y,-z)]
    faces=[(1,3,2),(1,4,3),(5,6,7),(5,7,8),(1,2,6),(1,6,5),(4,8,7),(4,7,3),(1,5,8),(1,8,4),(2,3,7),(2,7,6)]
    text='\n'.join(['v '+' '.join(map(str,v)) for v in verts]+['f '+' '.join(map(str,f)) for f in faces])
    return parse_obj(text,True)

def effect_for(index,cutouts,blends):
    if index in blends:return materials_codec.BLEND_EFFECT,blends[index]
    if index in cutouts:return materials_codec.CUTOUT_EFFECT,materials_codec.CUTOUT_AMOUNT
    return 0,0


def geom(g,tex,collision=False,*,cutouts=frozenset(),blends=None):
    blends=blends or {}
    n,v=len(g['original']),len(g['indexed']);f=g['triangles'];i=len(g['indices'])
    textures=[tex] if isinstance(tex,str) else tex
    blocks=[] if collision else materials_codec.blocks(g,len(textures)) if 'face_materials' in g else [{'start':0,'triangles':f,'material':0}]
    has_cutout=not collision and any(b['material'] in cutouts or b['material'] in blends for b in blocks)
    raw=g['bounds'].tobytes()+struct.pack('<3i',int(has_cutout),0,0)+bytes(28)+struct.pack('<4i',n,v,f,i)
    raw+=g['original'].tobytes()+g['indexed'].tobytes()+g['indices'].tobytes()+g['mapping'].tobytes()
    # No physique or skin palette. Explicit cutout blocks use the native
    # XE_OPACITY flag with amount 255 (alpha test, not partial blending).
    # Collision remains untextured and does not carry render effects.
    raw+=struct.pack('<ii',0,0 if collision else 1)
    if not collision:
        raw+=struct.pack('<i',len(textures))
        for texture in textures:
            name=texture.encode('ascii')+b'\x00'
            raw+=struct.pack('<17f',*([1.,1.,1.,1.]*2),0.,0.,0.,0.,0.,0.,0.,0.,0.)+struct.pack('<i',len(name))+name
        raw+=struct.pack('<i',len(blocks))
        for block in blocks:
            effect,amount=effect_for(block['material'],cutouts,blends)
            raw+=struct.pack('<34i',block['start'],block['triangles'],block['material'],effect,amount,0,*([0]*28))
    else:raw+=struct.pack('<i',0)
    return raw

def encode(name,lods,collision,tex,*,cutouts=frozenset(),blends=None):
    filename=name+'.o3d';serial=int.from_bytes(bytes.fromhex(sha(filename.casefold().encode('ascii')))[:4],'little') or 1
    allg=lods+([collision] if collision else [])
    bounds=np.concatenate((np.min([g['bounds'][:3] for g in allg],axis=0),np.max([g['bounds'][3:] for g in allg],axis=0))).astype('<f4')
    raw=bytes([len(filename)])+bytes(x^0xcd for x in filename.encode('ascii'))
    raw+=struct.pack('<iI',22,serial)+bytes(48+8+16)+bounds.tobytes()+struct.pack('<fiii',.5,0,0,int(collision is not None))
    if collision:raw+=geom(collision,'',True)
    raw+=struct.pack('<iii',int(len(lods)==3),0,len(lods))
    for g in lods:
        raw+=struct.pack('<iIiii',1,0,0,0,-1)+np.eye(4,dtype='<f4').tobytes()+geom(g,tex,cutouts=cutouts,blends=blends)
    raw+=struct.pack('<i',0)
    need(len(raw)<=nm.MAX,'Native mesh exceeds supported resource size')
    return raw

def _plan(data,root=ws.ROOT):
    fields={'name','texture','lods','collision_mode','collision_obj'}
    need(isinstance(data,dict) and set(data) in (fields,fields|{'lod_generation'},fields|{'materials'},fields|{'lod_generation','materials'}),'Invalid new model request')
    name=data['name'];rel,symbol,pins=identity(root,name)
    tex=data['texture'];labels=None;new_assets={};material_meta=None;cutouts=frozenset();blends={};blend_pins={}
    if 'materials' in data:
        need(tex=='','Explicit material mappings replace the single-texture selection')
        labels,asset_pins,new_assets,material_meta=materials_codec.resolve(root,data['materials'],texture_pin)
        pins.update(asset_pins);tex=[r['texture'] for r in material_meta]
        cutouts=frozenset(r['index'] for r in material_meta if r.get('alpha_mode')=='cutout')
        blends={r['index']:r['native_amount'] for r in material_meta if r.get('alpha_mode')=='blend'}
        if blends:
            need(len(blends)==1 and next(iter(blends))==len(labels)-1,
                 'Legacy blended review supports one blended material, mapped last after all opaque/cutout materials')
            blend_pins=materials_codec.blend_pins(root);pins.update(blend_pins)
    else:
        p,digest=texture_pin(root,tex);pins[p]=digest
    lods=data['lods'];mode=data['collision_mode'];ct=data['collision_obj']
    need(isinstance(lods,list) and len(lods) in (1,3) and all(isinstance(x,str) for x in lods),'Provide one render LOD or exactly three LODs')
    need(mode in ('none','box','obj') and isinstance(ct,str) and (bool(ct)==(mode=='obj')),'Invalid collision mode or OBJ')
    need(sum(len(x.encode('utf-8')) for x in lods)+len(ct.encode('utf-8'))<=MAX_INPUT,'Combined OBJ inputs exceed 2 MiB')
    gs=[parse_obj(t,material_names=labels) for t in lods];generated=None
    if labels is not None:need(set(range(len(labels)))=={int(i) for g in gs for i in g['face_materials']},'Every explicit material mapping must be used by at least one input LOD')
    if cutouts:
        # ModelObject::LoadElement derives REFF_ALPHA from the first GMOBJECT.
        need(cutouts<=set(map(int,gs[0]['face_materials'])),'Every cutout material must appear in LOD 0 for native opacity classification')
    if blends:
        need(set(blends)<=set(map(int,gs[0]['face_materials'])),'Every blended material must appear in LOD 0 for native opacity classification')
    if 'lod_generation' in data:
        need(len(gs)==1,'Automatic LOD generation takes exactly one high-detail OBJ')
        reduced,generated=simplify.generate(gs[0],data['lod_generation'])
        gs.extend(reduced)
    if len(gs)==3:
        need(gs[0]['triangles']>=gs[1]['triangles']>=gs[2]['triangles'],'LOD triangle counts must be nonincreasing')
        # Use an identical model-space pivot; grossly displaced low LODs
        # must be fixed by the artist rather than silently recentered.
        b=gs[0]['bounds'];margin=np.maximum((b[3:]-b[:3])*.05,.01)
        for g in gs[1:]:
            need(np.all(g['bounds'][:3]>=b[:3]-margin) and np.all(g['bounds'][3:]<=b[3:]+margin),'Lower LOD bounds extend outside LOD0 review margin')
    coll=box_collision(gs[0]['bounds']) if mode=='box' else parse_obj(ct,True) if mode=='obj' else None
    raw=encode(name,gs,coll,tex,cutouts=cutouts,blends=blends);filename=name+'.o3d'
    rows=[]
    for i,g in enumerate(gs):
        d=nm.parse(raw,filename,True,i,export_detail=True,edit_detail=True);o=next(o for o in d['objects'] if o['group']==i)
        verify_geometry(raw,o,g)
        expected=materials_codec.blocks(g,len(tex)) if labels is not None else [{'start':0,'triangles':g['triangles'],'material':0}]
        need([a['texture'] for a in o['materials']]==(tex if labels is not None else [tex]) and o['blocks']==expected,'Native render material block mismatch')
        # Exact readback of serialized opacity flag and every material block,
        # including zero bone palette; no change to the shared mesh parser.
        has_cutout=any(b['material'] in cutouts or b['material'] in blends for b in expected)
        need(o['flags']==(int(has_cutout),0,0),'Native opacity flag mismatch')
        last=o['materials'][-1];start=last['name_offset']+4+last['name_length']+4
        for k,b in enumerate(expected):
            effect,amount=effect_for(b['material'],cutouts,blends)
            want=(b['start'],b['triangles'],b['material'],effect,amount,0,*([0]*28))
            need(struct.unpack_from('<34i',raw,start+k*136)==want,'Native material effect block round-trip failed')
        row=summary(g,'LOD '+str(i))
        if labels is not None:row['materials']=[{**b,'name':labels[b['material']],**({'alpha_mode':'cutout'} if b['material'] in cutouts else {'alpha_mode':'blend','native_amount':blends[b['material']]} if b['material'] in blends else {})} for b in expected]
        rows.append(row)
    d=nm.parse(raw,filename,True,0,edit_detail=True)
    need(d['version']==22 and d['group_counts']==[1]*len(gs) and d['bone_count']==d['frames']==d['event_points']==0 and bool(d['collision'])==bool(coll),'Native static model round-trip failed')
    if coll:
        verify_geometry(raw,d['collision'],coll)
        need(d['collision']['flags']==(0,0,0),'Collision geometry must not carry render effects')
    payloads={rel:raw,'Server/Resource/'+rel[7:]:raw,**new_assets}
    files=[{'path':r,'before':None,'after':sha(b),'bytes':len(b),'creation':True} for r,b in payloads.items()]
    stamp=sha(json.dumps({'request':data,'dependencies':pins,'files':files},sort_keys=True,separators=(',',':'),allow_nan=False).encode('utf-8'))
    meta={'name':name,'format':d['format'],'native_serial':d['native_id'],'symbol_proposal':symbol,'registered':False,'numeric_id_assigned':False,
          'lods':rows,'collision':summary(coll,'Collision') if coll else None,'collision_mode':mode,'bounds':d['bounds'],'texture':tex,
          'dependencies':pins,'files':files,'plan_sha256':stamp,'preview_sha256':sha(raw),'creation_only':True,'runtime_modified':False,
          'deployment_supported':False,'native_engine_verified':False,'registration_checklist':CHECKLIST,
          'note':'Independent single-material static O3D v22, matching client/server files. Artist-supplied LODs; no automatic decimation. Embedded serial is a deterministic candidate, not a registered numeric model ID. Native rendering/collision and registration require separate review.'}
    if generated is not None:
        meta['lod_generation']=generated
        meta['registration_checklist']=[x.replace('lower-detail meshes are artist-supplied, not automatically simplified.','lower-detail meshes are conservative generated candidates; inspect actual achieved reduction and shading.') for x in CHECKLIST]
        meta['note']='Independent static O3D v22 with protected-edge endpoint-collapse LODs, identical client/server files. High-detail and collision geometry unchanged. Targets may be missed; displacement bound is for source vertices, not a global surface-error or intersection proof. Native registration and rendering require review.'
    if material_meta is not None:
        meta['materials']=material_meta;meta['new_texture_files']=len(new_assets);meta['model_file_count']=2
        meta['note']='Explicit opaque material mappings and contiguous native blocks. Existing texture variants are pinned where available; new PNGs are converted to verified legacy 32-bit DDS quality variants. '+meta['note'].replace('single-material ','')
        if any(row.get('mipmaps') for row in material_meta):
            meta['registration_checklist']=[*meta['registration_checklist'],'Review opaque material appearance and all texture quality variants in the native renderer. Opted-in DDS files include full mip chains; other new DDS files have one image level. The checkout native Material.cpp loader requests four levels; verify actual filtering, selected quality variant and resource packaging in isolated native acceptance.']
        else:
            meta['registration_checklist']=[*meta['registration_checklist'],'Review opaque material appearance and all texture quality variants in the native renderer. New DDS files have one image level, no generated mip chain; verify texture filtering and resource packaging.']
    if cutouts:
        meta['note']='Explicit native alpha-tested cutout mappings (binary source alpha, XE_OPACITY=2, amount 255, GMOBJECT opacity flag). '+meta['note'].replace('Explicit opaque material mappings','Explicit material mappings')
        meta['registration_checklist']=[s.replace('Review opaque material appearance','Review material appearance') for s in meta['registration_checklist']]
        meta['registration_checklist']=[*meta['registration_checklist'],'Cutout only: verify native alpha testing at reference 176, LODs, texture quality, filtered alpha edges, render ordering and shadows in the native engine. Lower mip levels can lose all or part of the visible mask; review measured alpha coverage. Partial-alpha blending is not supported. The Studio wireframe does not render alpha.']
    if blends:
        meta['note']='Explicit legacy blended-alpha material review (one final material block; opacity amount 1-254). '+meta['note'].replace('Explicit opaque material mappings','Explicit material mappings')
        meta['registration_checklist']=[s.replace('Review opaque material appearance','Review material appearance').replace('Partial-alpha blending is not supported.','Cutout blocks use alpha testing; blended blocks are reviewed separately.') for s in meta['registration_checklist']]
        meta['registration_checklist']=[*meta['registration_checklist'],materials_codec.BLEND_NOTE,'Verify the native render order, depth writing, texture filtering, alpha edges, overlapping geometry and shadows before activation. Wireframe is not a blended render.']
        meta['blend_review']={'native_source_pins':blend_pins,'alpha_reference':0,'native_triangle_sort_verified':False,
             'depth_write_disabled_by_material':False,'native_render_verified':False,'native_world_sort_verified':False,
             'lod_block_order':[{'lod':row['name'],'materials':[b['name'] for b in row['materials']],
                                 'blend_last':not any(b.get('alpha_mode')=='blend' for b in row['materials']) or row['materials'][-1].get('alpha_mode')=='blend'} for row in rows],
             'warning':materials_codec.BLEND_NOTE}
        need(all(v['blend_last'] for v in meta['blend_review']['lod_block_order']),'Blended block must draw last within each LOD')
    return raw,meta,gs,coll,payloads

def plan(data,root=ws.ROOT):
    return _plan(data,root)[:4]

def verify_geometry(raw,o,g):
    a=o['edit_offsets'];n,v=len(g['original']),len(g['indexed'])
    need((o['original_vertex_count'],o['vertex_count'],o['face_count'],o['index_count'])==(n,v,g['triangles'],len(g['indices'])),'Native geometry counts differ')
    for at,b in ((a['original'],g['original'].tobytes()),(a['indexed'],g['indexed'].tobytes()),(a['indexed']+v*32,g['indices'].tobytes()),(a['mapping'],g['mapping'].tobytes())):
        need(raw[at:at+len(b)]==b,'Native geometry bytes differ')

def summary(g,name):
    return {'name':name,'original_vertices':len(g['original']),'indexed_vertices':len(g['indexed']),'triangles':g['triangles'],
            'bounds':g['bounds'].tolist(),'input_sha256':g['input_sha256']}

def preview(data,root=ws.ROOT):
    raw,m,gs,coll=plan(data,root)
    def wire(g):
        # Cap only visualization triangles, never the native encoded data.
        i=g['indices'].reshape(-1,3);step=max(1,math.ceil(len(i)/4000));i=i[::step]
        return {'positions':base64.b64encode(g['indexed'][:,:3].astype('<f4').tobytes()).decode(),
                'indices':base64.b64encode(i.astype('<u2').tobytes()).decode(),'drawn_triangles':len(i),**({'materials':g['face_materials'][::step].tolist()} if 'face_materials' in g else {})}
    return {**m,'wireframes':[wire(g) for g in gs],'collision_wireframe':wire(coll) if coll else None}

def draft(data,root=ws.ROOT,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'request','plan_sha256'},'Invalid new model draft')
    raw,m,_,_,payloads=_plan(data['request'],root);need(m['plan_sha256']==data['plan_sha256'],'New model plan changed; preview again')
    base=Path(drafts or ws.DRAFTS);base.mkdir(parents=True,exist_ok=True);need(not base.is_symlink() and not ws.is_reparse(base),'Linked draft root')
    uid=uuid.uuid4().hex[:16];folder=base/uid;folder.mkdir(exist_ok=False)
    doc={'id':uid,'kind':KIND,'created':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),'files':m['files'],'runtime_modified':False,
         'status':'New static model only - registration review required','validation':{**m,'request':data['request']}}
    for row in m['files']:
        path=pm.check_chain(folder,'files/'+row['path'],must_exist=False);path.parent.mkdir(parents=True,exist_ok=True);pm.atomic_bytes(path,payloads[row['path']])
    _,q,_,_=plan(data['request'],root);need(q['plan_sha256']==m['plan_sha256'],'New model plan changed while drafting')
    pm.atomic_bytes(folder/'manifest.json',(json.dumps(doc,indent=2,ensure_ascii=False)+'\n').encode('utf-8'))
    return doc

def verify_payloads(root,folder,doc):
    need(isinstance(doc,dict) and doc.get('kind')==KIND and doc.get('id')==folder.name,'Unknown new model package')
    raw,m,_,_,payloads=_plan(doc.get('validation',{}).get('request'),root)
    need(doc['files']==m['files'] and doc['validation'].get('plan_sha256')==m['plan_sha256'],'New model plan or dependency fingerprint changed')
    for row in m['files']:need(pm.safe(folder,'files/'+row['path']).read_bytes()==payloads[row['path']],'New model payload differs from exact replay')
    return raw,m,payloads

def verify_review(root,folder,doc):
    return verify_payloads(root,folder,doc)[:2]

def review(root,folder,doc):
    raw,m=verify_review(root,folder,doc)
    cutout_paths={v['path'] for r in m.get('materials',[]) if r.get('alpha_mode')=='cutout' for v in r['quality_variants']}
    blend_paths={v['path'] for r in m.get('materials',[]) if r.get('alpha_mode')=='blend' for v in r['quality_variants']}
    rows=[{**row,'before':'Absent (new file)','stale':False,'diff':(f'New native O3D v22: {row["bytes"]} bytes; {len(m["lods"])} render LODs. Registration and native acceptance required.' if row['path'].endswith('.o3d') else f'New {"alpha-tested cutout" if row["path"] in cutout_paths else "legacy blended" if row["path"] in blend_paths else "opaque"} DDS quality variant: {row["bytes"]} bytes. No existing texture replaced.'),'truncated':False} for row in m['files']]
    # Do not duplicate large imported OBJ strings in review's visible metadata.
    return {**doc,'files':rows,'runtime_modified':False,'validation':m}

def archive(uid,root=ws.ROOT,*,drafts=None):
    need(isinstance(uid,str) and re.fullmatch(r'[a-f0-9]{16}',uid),'Unknown new model package')
    folder=pm.check_chain(Path(drafts or ws.DRAFTS),uid,directory=True);doc=json.loads(pm.safe(folder,'manifest.json').read_bytes())
    raw,m,payloads=verify_payloads(root,folder,doc);req=doc['validation']['request'];doc={**doc,'runtime_modified':False,'validation':m}
    out=io.BytesIO()
    with zipfile.ZipFile(out,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for row in m['files']:z.writestr(row['path'],payloads[row['path']])
        z.writestr('manifest.json',json.dumps(doc,indent=2)+'\n')
        z.writestr('REGISTRATION-REVIEW.txt','Original Studio - unregistered static O3D review\n\nModel: '+m['name']+'\nProposed symbol: '+m['symbol_proposal']+'\nNo registered numeric ID assigned.\n\n'+'\n'.join(f'{i+1}. {s}' for i,s in enumerate(m['registration_checklist']))+'\n')
        # Retain the precise artist inputs in the review package, not in
        # runtime paths or visible review JSON.
        for i,text in enumerate(req['lods']):z.writestr('inputs/lod'+str(i)+'.obj',text)
        if req['collision_mode']=='obj':z.writestr('inputs/collision.obj',req['collision_obj'])
        if 'materials' in req:
            seen=set()
            for row in req['materials']:
                if row['png'] and row['texture'] not in seen:
                    seen.add(row['texture']);z.writestr('inputs/textures/'+row['texture'][:-4]+'.png',materials_codec.png_bytes(row['png']))
            z.writestr('inputs/materials.json',json.dumps([{k:v for k,v in row.items() if k!='png'} for row in req['materials']],indent=2)+'\n')
    return out.getvalue(),m['name']
