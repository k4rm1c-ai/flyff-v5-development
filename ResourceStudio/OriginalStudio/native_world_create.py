"""Independent Original V5 starter-world authoring.

Creates only new files in a review bundle, never a live world or registration.
Native contracts: CWorld::SaveWorld/SaveRegion/SaveObject (worldfile.cpp),
CLandscape::SaveLandscape/LoadLandscape (lod.cpp), and ReadObj (CreateObj.cpp).
"""
from __future__ import annotations
import base64,io,json,math,re,struct,time,uuid,zipfile
from pathlib import Path
import numpy as np
from PIL import Image
import workspace as ws,promotion as pm,native_world as nw,native_world_scene as scene
import native_world_surface as surface,native_world_minimap as minimap,native_placement as placement
from native_ui import sha

KIND='Native new world package'
MAX_AXIS=8
REGISTRY=tuple(f'{r}/{f}' for r in ('Client','Server/Resource','Source/resource') for f in ('World.inc','defineWorld.h'))
REQUIRED_KEYS={'name','tiles_x','tiles_z','texture_id','catalog_sha256','texture_sha256','base_height','relief','water_level','indoor','fly'}
CHECKLIST=[
    'Choose and review a unique native numeric world ID and register the world name/title in all authoritative resource mirrors.',
    'Review WorldServer world ownership and enabled channels; do not reuse an existing world ID or reserved world.',
    'Author entry, return and revival locations; review region rules, PK mode, movement boundaries, spawn/NPC placement and music.',
    'Generate native minimap DDS assets separately if required, and review resource manifests and deployment paths.',
    'Test an isolated native build: world load, login/entry, terrain seams, collision, water, portals, logout/re-entry and rollback.',
    'Do not install this review bundle into the active game until registration, package approval and native acceptance are complete.'
]

def need(ok,msg):
    if not ok:raise ValueError(msg)

def integer(v,lo,hi,label):
    need(type(v) is int and lo<=v<=hi,f'{label} must be an integer from {lo} to {hi}')
    return v

def validate(root,data):
    need(isinstance(data,dict) and set(data)==REQUIRED_KEYS,'Invalid new world request')
    name=data['name']
    need(isinstance(name,str) and re.fullmatch(r'(?:Wd|Du)[A-Za-z][A-Za-z0-9_]{1,17}',name,re.ASCII),'Use a new Wd or Du name (4-20 ASCII letters, numbers or underscores)')
    need(not ws.restricted('Client/World/'+name+'/'+name+'.wld'),'Protected world name')
    x=integer(data['tiles_x'],1,MAX_AXIS,'Width in tiles');z=integer(data['tiles_z'],1,MAX_AXIS,'Depth in tiles')
    base=integer(data['base_height'],1,254,'Base height');amp=integer(data['relief'],0,80,'Relief amplitude')
    need(1<=base-amp<=base+amp<=254,'Base height plus/minus relief must remain within 1-254')
    water=data['water_level']
    if water is not None:integer(water,0,255,'Water level')
    need(type(data['indoor']) is bool and type(data['fly']) is bool,'Indoor and fly options must be boolean')
    need(not data['indoor'] or not data['fly'],'Indoor starter worlds cannot enable flight')
    symbol='WI_WORLD_'+name.upper()
    deps={}
    for prefix in ('Client/World','Server/Resource/World','Source/resource/World'):
        parent=pm.check_chain(root,prefix,must_exist=False)
        if parent.exists():
            need(parent.is_dir(),'World root is not a directory')
            need(not any(p.name.casefold()==name.casefold() for p in parent.iterdir()),'World folder already exists: '+prefix+'/'+name)
        path=pm.check_chain(root,prefix+'/'+name,must_exist=False)
        need(not path.exists(),'World target already exists')
    # World names can already be reserved even without their directories.
    for rel in REGISTRY:
        p=pm.safe(root,rel);raw=p.read_bytes();need(0<len(raw)<=2_000_000,'Invalid world registry')
        text,_,_=ws.decode_text(raw);deps[rel]=sha(raw)
        if rel.endswith('World.inc'):
            names=re.findall(r'(?mi)^\s*WI_[A-Z0-9_]+\s+"([^"]+)"',text)
            need(name.casefold() not in {n.casefold() for n in names},'World name is already registered or reserved')
        need(not re.search(r'\b'+re.escape(symbol)+r'\b',text,re.I),'Proposed world symbol is already defined')
    ids,catalog_sha=surface.read_catalog(root)
    tid=integer(data['texture_id'],0,65535,'Texture ID')
    need(tid in ids and data['catalog_sha256']==catalog_sha,'Terrain catalog changed; reload registered textures')
    rel,p=surface.asset_path(root,ids[tid]);raw=p.read_bytes()
    need(data['texture_sha256']==sha(raw),'Terrain texture changed; reload registered textures')
    try:
        with Image.open(io.BytesIO(raw)) as im:
            need(0<im.width*im.height<=8_000_000,'Invalid texture dimensions')
            im.verify()
    except (OSError,Image.DecompressionBombError) as e:raise ValueError('Registered texture could not be decoded') from e
    deps[surface.CATALOG]=catalog_sha;deps[rel]=sha(raw)
    return {'name':name,'symbol':symbol,'x':x,'z':z,'base':base,'amp':amp,'texture_id':tid,'texture_name':ids[tid],'water':water,'dependencies':deps}

def heights(v):
    # Shared global samples guarantee exactly equal float32 seam vertices.
    # Quantize a deterministic low-frequency relief to sixteenth-world units.
    x=np.arange(v['x']*128+1,dtype=np.float64)
    z=np.arange(v['z']*128+1,dtype=np.float64)
    wave=(np.cos(2*np.pi*x/(v['x']*128))[None,:]+np.cos(2*np.pi*z/(v['z']*128))[:,None])*.5
    return (np.rint((v['base']+v['amp']*wave)*16)/16).astype('<f4')

def make_tile(v,h,x,z):
    local=h[z*128:z*128+129,x*128:x*128+129]
    # The native water cell is 32 world units / 8 terrain vertices wide.
    water=bytearray(512)
    if v['water'] is not None:
        for j in range(16):
            for i in range(16):
                if float(local[j*8+4,i*8+4])<v['water']:
                    at=2*(j*16+i);water[at:at+2]=bytes((v['water'],2))
    raw=struct.pack('<III',3,x,z)+local.tobytes()+bytes(water)+bytes(256)+b'\x01'
    raw+=struct.pack('<H',v['texture_id'])+struct.pack('<256i',*([1]*256))+bytes((127,127,127,255))*16384+struct.pack('<II',0,0)
    t,rows,counts=scene.parse(raw)
    need(t['version']==3 and (t['tile_x'],t['tile_z'])==(x,z) and t['texture_ids']==[v['texture_id']] and not rows and counts==[0,0],'Generated native landscape failed round-trip')
    need(not any(t['flags']) and np.array_equal(np.asarray(t['heights'],dtype='<f4').reshape(129,129),local),'Generated height/collision round-trip failed')
    return raw

def world_script(data,v):
    x,z=v['x'],v['z'];camera_y=v['base']+v['amp']+120
    # Only fields supported by CWorld::SaveWorld/Load. Revival 0 is an
    # intentionally unassigned placeholder: registration checklist blocks use.
    text=(f'// World script\r\n\r\nsize {x}, {z}\r\n'
          f'indoor {int(data["indoor"])}\r\nambient 0xff808080\r\nbgColor 0xffe0e0ff\r\n'
          f'fly {int(data["fly"])}\r\ncamera {x*256:.3f} {camera_y:.3f} {z*256:.3f} 0.885 0.000 \r\n'
          'revival 0 "" \r\ndiffuse 0x0\r\nlightDir 0.000 0.000 0.000 \r\nfogSetting 70.000 400.000 0.000 \r\nbgm 0 \r\n')
    return text.encode('ascii')

def plan(data,root=ws.ROOT):
    v=validate(root,data);h=heights(v);name=v['name']
    region=b'\xff\xfe'+'// Region Script File\r\n\r\n'.encode('utf-16le')
    dynamic=b'\xff'*4
    need(not nw.Regions(region).rows and placement.parse(dynamic)==[],'Empty region/object format verification failed')
    native={name+'.wld':world_script(data,v),name+'.rgn':region,name+'.dyo':dynamic}
    tiles={}
    for z in range(v['z']):
        for x in range(v['x']):
            raw=make_tile(v,h,x,z);tiles[x,z]=raw
            native[f'{name}{x:02d}-{z:02d}.lnd']=raw
    # Explicit seam byte comparisons; no tolerance or collision rewrite.
    grids={k:np.frombuffer(raw,dtype='<f4',count=16641,offset=12).reshape(129,129) for k,raw in tiles.items()}
    seams=0
    for (x,z),g in grids.items():
        if (x+1,z) in grids:
            need(g[:,-1].tobytes()==grids[x+1,z][:,0].tobytes(),'Horizontal seam mismatch');seams+=1
        if (x,z+1) in grids:
            need(g[-1,:].tobytes()==grids[x,z+1][0,:].tobytes(),'Vertical seam mismatch');seams+=1
    files=[(f'{prefix}/World/{name}/{fn}',raw) for prefix in ('Client','Server/Resource') for fn,raw in native.items()]
    need(len(files)==2*(v['x']*v['z']+3) and sum(len(raw) for _,raw in files)<=20*1024*1024,'New world package exceeds limits')
    rows=[{'path':p,'before':None,'after':sha(raw),'bytes':len(raw),'creation':True} for p,raw in files]
    identity={'request':data,'dependencies':v['dependencies'],'files':rows}
    digest=sha(json.dumps(identity,sort_keys=True,separators=(',',':'),allow_nan=False).encode('utf-8'))
    meta={'name':name,'symbol_proposal':v['symbol'],'world_id_assigned':False,'tiles_x':v['x'],'tiles_z':v['z'],
          'tile_count':len(tiles),'native_file_count':len(files),'world_size':[v['x']*512,v['z']*512],
          'height_min':float(h.min()),'height_max':float(h.max()),'texture_id':v['texture_id'],'texture_name':v['texture_name'],
          'shared_seams_verified':seams,'static_objects':0,'dynamic_objects':0,'spawn_regions':0,
          'water_patches':sum(sum(raw[scene.BASE+1:scene.BASE+512:2][i]==2 for i in range(256)) for raw in tiles.values()),
          'dependencies':v['dependencies'],'creation_only':True,'deployment_supported':False,'native_engine_verified':False,
          'registration_checklist':CHECKLIST,'plan_sha256':digest}
    return files,rows,meta,tiles

def map_image(root,data,tiles):
    size=64;x,z=data['tiles_x'],data['tiles_z'];names,_=surface.read_catalog(root)
    rgb=np.empty((z*size,x*size,3),dtype=np.float32);elev=np.empty((z*size,x*size),dtype=np.float32);wet=np.zeros((z*size,x*size),bool)
    cache={};hashes={};missing={}
    for (tx,tz),raw in tiles.items():
        _,height,r,water,unpainted=minimap.render_tile(root,names,raw,size,cache,hashes,missing)
        need(not missing and not unpainted,'New world preview could not resolve its base texture')
        sl=np.s_[tz*size:(tz+1)*size,tx*size:(tx+1)*size]
        rgb[sl]=r;elev[sl]=height;wet[sl]=water
    rgb*=minimap.shade_height(elev,np.ones_like(wet),size)[:,:,None]
    rgb[wet]=rgb[wet]*.40+np.array(minimap.WATER,np.float32)*.60
    img=Image.fromarray(np.rint(np.clip(rgb,0,1)*255).astype(np.uint8));out=io.BytesIO();img.save(out,format='PNG')
    return base64.b64encode(out.getvalue()).decode('ascii')

def preview(data,root=ws.ROOT):
    files,rows,meta,tiles=plan(data,root)
    return {**meta,'files':rows,'image':map_image(root,data,tiles),'note':'Fresh starter world; no registered world ID, live deployment, native minimap assets or native-engine acceptance.'}

def draft(data,root=ws.ROOT,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'request','plan_sha256'},'Invalid new world draft request')
    files,rows,meta,_=plan(data['request'],root)
    need(data['plan_sha256']==meta['plan_sha256'],'World plan changed; preview again')
    base=Path(drafts or ws.DRAFTS);base.mkdir(parents=True,exist_ok=True)
    need(not base.is_symlink() and not ws.is_reparse(base),'Linked draft root')
    uid=uuid.uuid4().hex[:16];folder=base/uid;folder.mkdir(exist_ok=False)
    doc={'id':uid,'kind':KIND,'created':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),'files':rows,'runtime_modified':False,
         'status':'New files only - registration review required','validation':{**meta,'request':data['request']}}
    for rel,raw in files:
        p=pm.check_chain(folder,'files/'+rel,must_exist=False)
        p.parent.mkdir(parents=True,exist_ok=True);pm.atomic_bytes(p,raw)
    # Recheck the plan after writing; incomplete folders have no manifest.
    _,again,check,_=plan(data['request'],root)
    need(check['plan_sha256']==meta['plan_sha256'] and again==rows,'World dependencies changed while drafting')
    pm.atomic_bytes(folder/'manifest.json',(json.dumps(doc,indent=2,ensure_ascii=False)+'\n').encode('utf-8'))
    return doc

def verify_review(root,folder,manifest):
    need(isinstance(manifest,dict) and manifest.get('kind')==KIND and manifest.get('id')==folder.name,'Unknown world creation draft')
    files,rows,meta,_=plan(manifest.get('validation',{}).get('request'),root)
    need(manifest['files']==rows and manifest['validation'].get('plan_sha256')==meta['plan_sha256'],'New world plan or dependency fingerprint changed')
    for p,raw in files:need(pm.safe(folder,'files/'+p).read_bytes()==raw,'New world draft bytes differ from native replay')
    return files,meta

def review(root,folder,manifest):
    files,meta=verify_review(root,folder,manifest)
    out=[]
    for row,(rel,raw) in zip(manifest['files'],files):
        if rel.endswith(('.wld','.rgn')):
            text,_,_=ws.decode_text(raw);diff='\n'.join('+'+line for line in text.splitlines())
        else:diff=f'New native resource: {len(raw)} bytes. No existing world file is replaced.'
        out.append({**row,'before':'Absent (new file)','stale':False,'diff':diff,'truncated':False})
    return {**manifest,'files':out,'validation':{**meta,'request':manifest['validation']['request']}}

def archive(uid,root=ws.ROOT,*,drafts=None):
    need(isinstance(uid,str) and re.fullmatch(r'[a-f0-9]{16}',uid),'Invalid world draft ID')
    folder=pm.check_chain(Path(drafts or ws.DRAFTS),uid,directory=True)
    doc=json.loads(pm.safe(folder,'manifest.json').read_bytes())
    files,meta=verify_review(root,folder,doc)
    doc={**doc,'runtime_modified':False,'validation':{**meta,'request':doc['validation']['request']}}
    out=io.BytesIO()
    with zipfile.ZipFile(out,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
        for p,raw in files:z.writestr(p,raw)
        z.writestr('manifest.json',json.dumps(doc,indent=2,ensure_ascii=False)+'\n')
        z.writestr('REGISTRATION-REVIEW.txt','Original Studio - unregistered world starter package\n\n'+
                   'World folder: '+meta['name']+'\nSuggested symbol: '+meta['symbol_proposal']+'\nNo numeric world ID assigned.\n\n'+
                   '\n'.join(f'{i+1}. {line}' for i,line in enumerate(CHECKLIST))+'\n')
    return out.getvalue(),meta['name']
