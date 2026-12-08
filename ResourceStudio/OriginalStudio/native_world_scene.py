'''Native landscape object records and bounded 3D scene preview.
Source contracts: CLandscape::LoadLandscape, RenderPatches, CreateObj::ReadObj,
CObj::Read and UpdateLocalMatrix. No runtime/gameplay equivalence claim.
'''
from __future__ import annotations
import base64,io,math,re,struct,collections,concurrent.futures
from pathlib import Path
import numpy as np
from PIL import Image
import native_world as nw,native_placement as npd,native_model as nm,workspace as ws
from native_ui import sha
KIND='Native landscape object draft'
BASE=12+16641*4
LAYER=2+1024+65536
TRI_BUDGET=160000
VERTEX_BUDGET=280000
INSTANCE_BUDGET=300
def parse(raw):
    t=nw.terrain(raw);off=BASE+768+1+t['layers']*LAYER
    rows=[];counts=[]
    for kind in (0,3):
        if off+4>len(raw):raise ValueError('Truncated landscape object count')
        count=struct.unpack_from('<I',raw,off)[0];off+=4
        if count>100000 or off+count*64>len(raw):raise ValueError('Truncated or oversized landscape object list')
        counts.append(count)
        for _ in range(count):
            a=struct.unpack_from('<I10f5I',raw,off)
            if a[0]!=kind or a[11]!=kind or not all(math.isfinite(v) for v in a[1:11]):raise ValueError('Invalid landscape object record')
            rows.append({'id':len(rows),'type':kind,'object_id':a[12],'angle':a[1],'axis':list(a[2:5]),'x':a[5]*4,'y':a[6],'z':a[7]*4,'scale':list(a[8:11]),'motion':a[13],'offset':off,'editable':kind==0,'structural_editable':kind==0 and a[14]==0 and a[15]==0})
            off+=64
    if off!=len(raw):raise ValueError('Unexpected landscape object tail')
    return t,rows,counts
def transform_patch(raw,changes):
    t,rows,counts=parse(raw);out=bytearray(raw);seen=set()
    if not isinstance(changes,list) or not 1<=len(changes)<=200:raise ValueError('Choose one to 200 landscape objects')
    for e in changes:
        if not isinstance(e,dict) or set(e)!={'id','fields'}:raise ValueError('Invalid object edit')
        i,f=e['id'],e['fields']
        if type(i) is not int or not 0<=i<len(rows) or i in seen or not rows[i]['editable'] or not isinstance(f,dict) or not f or set(f)-{'x','y','z','angle','scale'}:raise ValueError('Unsupported landscape object edit')
        seen.add(i);at=rows[i]['offset']
        for k,v in f.items():
            if k=='scale':
                if not isinstance(v,list) or len(v)!=3 or not all(type(x) in (int,float) and math.isfinite(x) and .01<=x<=100 for x in v):raise ValueError('Invalid positive object scale')
                struct.pack_into('<3f',out,at+32,*v)
            else:
                if type(v) not in (int,float) or not math.isfinite(v):raise ValueError('Invalid object coordinate')
                lo,hi={'x':(0,512),'z':(0,512),'y':(-999,999),'angle':(-360,360)}[k]
                if not lo<=v<=hi or (k in ('x','z') and struct.unpack('<f',struct.pack('<f',v/4))[0]*4>=512):raise ValueError('Object must remain in this landscape tile')
                struct.pack_into('<f',out,at+{'angle':4,'x':20,'y':24,'z':28}[k],v/4 if k in ('x','z') else v)
    if out==raw:raise ValueError('No object changes')
    t2,r2,c2=parse(bytes(out))
    if t!=t2 or counts!=c2:raise ValueError('Terrain or landscape record counts changed')
    restored=bytearray(out)
    for i in seen:
        at=rows[i]['offset']
        restored[at+4:at+44]=raw[at+4:at+44]
    if restored!=raw:raise ValueError('Unrelated landscape bytes changed')
    for a,b in zip(rows,r2):
        if any(a[k]!=b[k] for k in ('id','type','object_id','axis','motion','offset')):raise ValueError('Object identity changed')
    return bytes(out),{'records_edited':len(seen),'terrain_water_layers_preserved':True,'object_ids_and_effects_preserved':True,'native_engine_verified':False}
def scenery_catalog(root=ws.ROOT):
    import promotion as pm
    p=pm.safe(root,'Client/mdlObj.inc');raw=p.read_bytes()
    if len(raw)>2_000_000:raise ValueError('Static model catalog too large')
    entries=[];seen=set()
    for name,id_,kind in re.findall(r'(?m)^\s*"([^"]+)"\s+(\d+)\s+MODELTYPE_(\w+)',ws.decode_text(raw)[0]):
        i=int(id_)
        if i in seen:raise ValueError('Duplicate native model ID')
        seen.add(i)
        if kind!='MESH' or not 0<=i<=0xffffffff or not re.fullmatch(r'[A-Za-z0-9_ -]{1,100}',name):continue
        rel='Client/Model/obj_'+name+'.o3d'
        try:
            asset=pm.safe(root,rel)
            if not 0<asset.stat().st_size<=16*1024*1024:continue
        except (ValueError,OSError):continue
        entries.append({'object_id':i,'name':name,'path':rel})
    return {'catalog_sha256':sha(raw),'rows':sorted(entries,key=lambda x:(x['name'].casefold(),x['object_id']))}

def scenery_asset(root,object_id):
    import promotion as pm
    if type(object_id) is not int:raise ValueError('Invalid static model ID')
    catalog=scenery_catalog(root)
    row=next((x for x in catalog['rows'] if x['object_id']==object_id),None)
    if row is None:raise ValueError('Choose an available registered static mesh')
    p=pm.safe(root,row['path']);raw=p.read_bytes()
    nm.parse(raw,p.name)
    return {**row,'catalog_sha256':catalog['catalog_sha256'],'model_sha256':sha(raw)}

def placement_dependencies(root,changes):
    paths=set()
    for e in changes:
        if not isinstance(e,dict) or e.get('operation')!='place':continue
        if set(e)!={'operation','object_id','catalog_sha256','model_sha256','fields'}:raise ValueError('Invalid new scenery operation')
        a=scenery_asset(root,e['object_id'])
        if e['catalog_sha256']!=a['catalog_sha256'] or e['model_sha256']!=a['model_sha256']:raise ValueError('Static model dependency changed; reload asset')
        paths.update(('Client/mdlObj.inc',a['path']))
    return sorted(paths)

def terrain_height(raw,x,z):
    # CLandscape::GetHeight(float,float) uses bilinear interpolation at
    # world coordinates divided by MPU=4. Remove encoded collision class.
    if type(x) not in (int,float) or type(z) not in (int,float) or not math.isfinite(x) or not math.isfinite(z) or not 0<=x<512 or not 0<=z<512:raise ValueError('Choose local X/Z inside the landscape')
    a,b=x/4,z/4;i,j=int(a),int(b);dx,dz=a-i,b-j
    h=lambda x,z:nw.split_height(struct.unpack_from('<f',raw,12+(z*129+x)*4)[0])[0]
    return h(i,j)*(1-dx)*(1-dz)+h(i+1,j)*dx*(1-dz)+h(i,j+1)*(1-dx)*dz+h(i+1,j+1)*dx*dz

def placement_record(e):
    f=e['fields']
    if not isinstance(f,dict) or set(f)!={'x','y','z','angle','scale'}:raise ValueError('New static mesh needs a complete transform')
    for k,lo,hi in (('x',0,512),('z',0,512),('y',-999,999),('angle',-360,360)):
        v=f[k]
        if type(v) not in (int,float) or not math.isfinite(v) or not lo<=v<=hi:raise ValueError('Invalid new scenery transform')
        if k in ('x','z') and struct.unpack('<f',struct.pack('<f',v/4))[0]*4>=512:raise ValueError('New scenery must stay inside tile')
    scale=f['scale']
    if not isinstance(scale,list) or len(scale)!=3 or not all(type(v) in (int,float) and math.isfinite(v) and .01<=v<=100 for v in scale):raise ValueError('Invalid positive object scale')
    # CObj constructor + native static records: zero axis, motion UINT_MAX,
    # AI/reserved zero. Never construct an NPC, control, or effect record.
    return struct.pack('<I10f5I',0,f['angle'],0,0,0,f['x']/4,f['y'],f['z']/4,*scale,0,e['object_id'],0xffffffff,0,0)

def patch(raw,changes,root=ws.ROOT):
    """Modify, duplicate or remove static scenery without reserializing terrain."""
    if not isinstance(changes,list) or not 1<=len(changes)<=200:raise ValueError('Choose one to 200 landscape edits')
    deps=placement_dependencies(root,changes)
    structural=[e for e in changes if isinstance(e,dict) and 'operation' in e]
    if not structural:return transform_patch(raw,changes)
    fields=[e for e in changes if not isinstance(e,dict) or 'operation' not in e]
    current=transform_patch(raw,fields)[0] if fields else raw
    t,rows,counts=parse(current);n=counts[0];prefix=BASE+768+1+t['layers']*LAYER
    removed=set();copies=[];seen=set()
    for e in structural:
        op=e.get('operation')
        if op=='place':
            copies.append(placement_record(e));continue
        i=e.get('id')
        if type(i) is not int or not 0<=i<n or i in seen or not rows[i]['editable']:
            raise ValueError('Only distinct static scenery records may be duplicated or removed')
        seen.add(i);at=rows[i]['offset']
        # CObj::Read/Write: AI interface and reserved DWORDs are the final
        # two words. Refuse structural operations on special authored records.
        if struct.unpack_from('<II',current,at+56)!=(0,0):
            raise ValueError('This scenery record carries special flags; use native source review')
        if op=='delete':
            if set(e)!={'id','operation'} or any(x.get('id')==i for x in fields):raise ValueError('Remove other edits before deleting scenery')
            removed.add(i)
        elif op=='duplicate':
            if set(e)!={'id','operation','fields'} or not isinstance(e['fields'],dict) or not e['fields']:
                raise ValueError('A duplicate requires a reviewed transform')
            changed,_=transform_patch(current,[{'id':i,'fields':e['fields']}])
            clone=changed[at:at+64]
            if clone==current[at:at+64]:raise ValueError('Duplicate must have a different transform')
            copies.append(clone)
        else:raise ValueError('Unsupported landscape structural edit')
    count=n-len(removed)+len(copies)
    if not 0<=count<=100000:raise ValueError('Landscape object count exceeds native bounds')
    retained=[current[r['offset']:r['offset']+64] for r in rows[:n] if r['id'] not in removed]
    tail=current[prefix+4+n*64:]
    out=current[:prefix]+struct.pack('<I',count)+b''.join(retained+copies)+tail
    if out==raw or len(out)>16*1024*1024:raise ValueError('No landscape changes or resource too large')
    t2,r2,c2=parse(out)
    if any(t2[k]!=t[k] for k in t if k!='unparsed_bytes') or t2['unparsed_bytes']!=t['unparsed_bytes']+(count-n)*64 or c2!=[count,counts[1]] or out[:prefix]!=raw[:prefix] or out[prefix+4+count*64:]!=tail:
        raise ValueError('Landscape or effect data changed unexpectedly')
    if [out[r['offset']:r['offset']+64] for r in r2[:count]]!=retained+copies:
        raise ValueError('Static placement round trip failed')
    return out,{'records_edited':len(fields),'objects_added':len(copies),'objects_removed':len(removed),'terrain_water_layers_preserved':True,'effect_records_preserved':True,'dependencies':deps,'native_engine_verified':False}

def draft(catalog,data,*,drafts=None):
    rel=data.get('id');p=nw.client_file(catalog,rel,'.lnd');raw=p.read_bytes()
    if sha(raw)!=data.get('sha256'):raise ValueError('Landscape changed; reopen')
    paths=nw.pair(catalog.root,rel,raw);out,meta=patch(raw,data.get('changes'),catalog.root)
    return ws.export_bundle([(q,raw,out) for q in paths],KIND,{**meta,'replay_v1':{'id':rel,'sha256':sha(raw),'changes':data['changes']}},drafts=drafts)
def local_asset(catalog,rel):
    p,row=catalog.resolve(rel)
    if row['protected'] or p.stat().st_size>16*1024*1024:raise ValueError('Resource unavailable')
    return p
def case_index(catalog,prefix,ext=None):
    with catalog.lock:
        return {x.casefold():x for x in catalog.byid if x.casefold().startswith(prefix.casefold()) and (ext is None or x.casefold().endswith(ext))}
def text(catalog,rel):
    return ws.decode_text(local_asset(catalog,rel).read_bytes())[0]
def objmap(catalog):
    t=text(catalog,'Client/mdlObj.inc');m={}
    for name,id,kind in re.findall(r'(?m)^\s*"([^"]+)"\s+(\d+)\s+MODELTYPE_(\w+)',t):
        id=int(id)
        if id in m:raise ValueError('Duplicate static model ID')
        m[id]=(name,kind)
    return m
def terrainmap(catalog):
    t=text(catalog,'Client/Terrain.inc');m={}
    for id,name in re.findall(r'(?m)^\s*(\d+)\s+\d+\s+"([^"]+)"',t):
        if int(id) in m:raise ValueError('Duplicate terrain texture ID')
        m[int(id)]=name
    return m
def b64(a):return base64.b64encode(a).decode('ascii')
def png(im):
    b=io.BytesIO();im.save(b,format='PNG');return 'data:image/png;base64,'+b64(b.getvalue())
def composite(catalog,raw,t,size=512):
    names=terrainmap(catalog);idx=case_index(catalog,'Client/World/Texture/')
    result=np.zeros((size,size,3),np.float32);result[:]=[.22,.25,.22];rendered=np.zeros((size,size),bool);missing=[]
    # Native patch UV repeats 3 times per 8-vertex patch; 16 patches
    # per landscape. Approximate the fixed-function MODULATE2X and
    # per-patch first-layer/alpha compositing at a bounded preview resolution.
    uv=(np.arange(size)+.5)/size*48;uv=uv%1
    for i in range(t['layers']):
        at=BASE+768+1+i*LAYER;id=struct.unpack_from('<H',raw,at)[0];name=names.get(id)
        rel=idx.get(('Client/World/Texture/'+name).casefold()) if name else None
        if not rel:missing.append(str(id)+': '+str(name));continue
        try:
            with Image.open(local_asset(catalog,rel)) as im:
                if not 0<im.width*im.height<=8_000_000:raise ValueError('Texture too large')
                im=im.convert('RGB');im.thumbnail((512,512));arr=np.asarray(im,dtype=np.float32)/255
            # Match native repeat coordinates. Pixel-center samples.
            xx=np.minimum(arr.shape[1]-1,(uv*arr.shape[1]).astype(int));zz=np.minimum(arr.shape[0]-1,(uv*arr.shape[0]).astype(int));col=arr[zz[:,None],xx[None,:]]
            lm=np.frombuffer(raw,dtype=np.uint8,count=65536,offset=at+1026).reshape(128,128,4)
            # D3DCOLOR little endian BGRA. Lightmap sampling approximated.
            light=np.asarray(Image.fromarray(lm[:,:,[2,1,0,3]],'RGBA').resize((size,size),Image.Resampling.BILINEAR),dtype=np.float32)/255
            col=np.clip(col*light[:,:,:3]*2,0,1)
            patch=np.frombuffer(raw,dtype='<i4',count=256,offset=at+2).reshape(16,16)!=0
            enabled=np.repeat(np.repeat(patch,size//16,axis=0),size//16,axis=1)
            alpha=np.where(rendered,light[:,:,3],1)*enabled
            result=result*(1-alpha[:,:,None])+col*alpha[:,:,None];rendered|=enabled
        except (ValueError,OSError):missing.append(str(id)+': '+str(name))
    return png(Image.fromarray(np.uint8(np.clip(result,0,1)*255),'RGB')),missing
def geometry(catalog,rel):
    p=local_asset(catalog,rel);doc=nm.parse(p.read_bytes(),p.name,True,0);objs=[o for o in doc['objects'] if o['group']==0]
    result=[];matrices=[]
    for o in objs:
        m=np.asarray(o['local_matrix'],np.float64).reshape(4,4)
        if o['kind']=='skin':m=np.eye(4)
        elif o['parent']>=0:
            if o['parent_type']==0:m=m@matrices[o['parent']]
            elif o['parent_type']==2 and o['parent']<len(doc['base_bones']):m=m@np.asarray(doc['base_bones'][o['parent']]).reshape(4,4)
            else:raise ValueError('Unresolved external bone in static mesh')
        matrices.append(m)
        if not o.get('vertices'):continue
        v=np.frombuffer(base64.b64decode(o['vertices']),dtype='<f4').reshape(-1,5).copy()
        v[:,:3]=(np.column_stack((v[:,:3],np.ones(len(v))))@m)[:,:3]
        if not np.isfinite(v).all():raise ValueError('Invalid mesh transform')
        blocks=[]
        for b in o['blocks']:
            mat=o['materials'][b['material']] if 0<=b['material']<len(o['materials']) else {}
            blocks.append({'start':b['start'],'triangles':b['triangles'],'texture':mat.get('texture',''),'diffuse':mat.get('diffuse',[.68,.7,.72,1])})
        if not blocks:blocks=[{'start':0,'triangles':o['index_count']//3,'texture':'','diffuse':[.68,.7,.72,1]}]
        result.append({'vertices':b64(v.astype('<f4').tobytes()),'indices':o['indices'],'vertex_count':o['vertex_count'],'triangles':sum(b['triangles'] for b in blocks),'blocks':blocks})
    if not result:raise ValueError('No renderable static geometry')
    return result
def scene(catalog,rel):
    p=nw.client_file(catalog,rel,'.lnd');raw=p.read_bytes();t,objects,counts=parse(raw)
    worlddir=p.parent;worldrel=(worlddir/(worlddir.name+'.rgn')).relative_to(catalog.root).as_posix()
    nx,nz=t['tile_x']*512,t['tile_z']*512
    obj=objmap(catalog);modelidx=case_index(catalog,'Client/Model/','.o3d')
    for o in objects:
        name,kind=obj.get(o['object_id'],('Object '+str(o['object_id']),'UNKNOWN')) if o['type']==0 else ('Effect '+str(o['object_id']),'SFX')
        o['name']=name;o['model_kind']=kind;o['model']=modelidx.get(('Client/Model/obj_'+name+'.o3d').casefold()) if kind in ('MESH','ANIMATED_MESH') else None
        o['mesh_status']='Marker only'
    # Choose near-center placements first, with bounded triangle/draw budget.
    meshes={};errors={};tri=0;vertices=0;instances=0
    for o in sorted(objects,key=lambda o:(math.hypot(o['x']-256,o['z']-256),o['id'])):
        path=o['model']
        if not path:continue
        if path in errors:o['mesh_status']=errors[path];continue
        if instances>=INSTANCE_BUDGET or tri>=TRI_BUDGET:continue
        try:
            if path not in meshes:
                g=geometry(catalog,path)
                if sum(x['vertex_count'] for x in g)+vertices>VERTEX_BUDGET:continue
                meshes[path]=g;vertices+=sum(x['vertex_count'] for x in g)
            cost=sum(x['triangles'] for x in meshes[path])
            if tri+cost>TRI_BUDGET:continue
            o['mesh_status']='Native mesh';tri+=cost;instances+=1
        except (ValueError,OSError,KeyError,UnicodeError,IndexError) as e:
            errors[path]=str(e)[:100];o['mesh_status']=errors[path]
    texture,missing=composite(catalog,raw,t)
    # World-wide dynamic records are filtered into this tile. They are
    # intentionally marker-only here; DYO edits have their own editor.
    dynamic=[];spawns=[]
    try:
        dyo=str(Path(worldrel).with_suffix('.dyo')).replace('\\','/')
        for x in npd.inspect(catalog,dyo)['rows']:
            if nx<=x['x']<nx+512 and nz<=x['z']<nz+512:dynamic.append({**x,'x':x['x']-nx,'z':x['z']-nz})
        for x in nw.world(catalog,worldrel)['spawns']:
            if nx<=x['x']<nx+512 and nz<=x['z']<nz+512:spawns.append({**x,'x':x['x']-nx,'z':x['z']-nz})
    except (ValueError,OSError,KeyError) as e:raise ValueError('World placement lookup failed: '+str(e)) from e
    water=[]
    for i,(h,typ) in enumerate(struct.iter_unpack('<BB',raw[BASE:BASE+512])):
        if typ&3==2:water.append({'x':(i%16)*32,'z':(i//16)*32,'height':h,'texture_frame':typ>>2})
    used={o['model'] for o in objects if o['mesh_status']=='Native mesh'}
    return {'id':rel,'sha256':sha(raw),'tile_x':t['tile_x'],'tile_z':t['tile_z'],'origin':[nx,nz],'grid':129,'heights':b64(np.asarray(t['heights'],dtype='<f4').tobytes()),'texture':texture,'missing_textures':missing,'texture_ids':t['texture_ids'],'objects':objects,'dynamic':dynamic,'spawns':spawns,'water':water,'meshes':{k:v for k,v in meshes.items() if k in used},'rendered_instances':instances,'triangle_count':tri,'object_count':counts[0],'effect_count':counts[1],'preview_note':'Native terrain heights, approximate layer/lightmap compositing, budgeted native bind-pose scenery, water planes and NPC/spawn markers. Not native game rendering.'}
