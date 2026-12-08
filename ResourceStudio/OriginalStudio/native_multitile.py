"""Bounded connected landscape windows and seam-safe review-only height drafts.

CWorld::ReadWorld selects filenames and world origins; LoadLandscape reads each
129x129 map independently. The 128th vertex is duplicated in neighboring files.
Native flags are encoded as additive height thresholds and may differ by owner.
"""
from __future__ import annotations
import base64,math,re,struct
from pathlib import Path
import numpy as np
import native_world as nw,workspace as ws,promotion as pm
from native_ui import sha

KIND='Native multi-tile terrain draft'
STEP=128
SIZE=129
MAX_CHANGES=2048
MAX_TILE_BYTES=16*1024*1024
SEAM_TOLERANCE=.001
QUANTUM=2048 # common float32 precision across all supported additive flag bands

def need(ok,msg):
    if not ok:raise ValueError(msg)
def world_spec(root,world):
    need(isinstance(world,str) and re.fullmatch(r'Client/World/([A-Za-z0-9_]+)/\1\.rgn',world,re.I),'Select a canonical world region')
    pm.safe(root,world)
    rel=world[:-4]+'.wld'
    raw=pm.safe(root,rel).read_bytes()
    other=pm.safe(root,'Server/Resource/'+rel[7:]).read_bytes()
    need(raw==other,'World dimensions copies differ')
    text,_,_=ws.decode_text(raw)
    m=re.findall(r'(?m)^\s*size\s+(\d+)\s*,\s*(\d+)\b',text)
    need(len(m)==1,'Unknown world dimensions')
    w,h=map(int,m[0]);need(1<=w<=100 and 1<=h<=100,'Unsupported world grid')
    return w,h,sha(raw)
def tile_id(world,x,z):
    name=Path(world).parent.name
    return f'Client/World/{name}/{name}{x:02d}-{z:02d}.lnd'
def window_bounds(w,h,x,z):
    need(type(x) is int and type(z) is int and 0<=x<w and 0<=z<h,'Window center outside world')
    nx,nz=min(3,w),min(3,h)
    a=max(0,min(w-nx,x-1));b=max(0,min(h-nz,z-1))
    return a,b,nx,nz
def coordinates(w,h,x,z):
    # Global grid coordinate, not game units. Every containing tile owns a copy.
    if type(x) is not int or type(z) is not int or not 0<=x<=w*STEP or not 0<=z<=h*STEP:return []
    xs=[x//STEP] if x%STEP else [x//STEP-1,x//STEP]
    zs=[z//STEP] if z%STEP else [z//STEP-1,z//STEP]
    return [(a,b,x-a*STEP,z-b*STEP) for b in zs for a in xs if 0<=a<w and 0<=b<h]
def load_window(root,world,x,z):
    w,h,worldhash=world_spec(root,world);a,b,nx,nz=window_bounds(w,h,x,z)
    tiles={}
    for tz in range(b,b+nz):
        for tx in range(a,a+nx):
            rel=tile_id(world,tx,tz);p=pm.safe(root,rel)
            need(p.stat().st_size<=MAX_TILE_BYTES,'Landscape tile too large')
            raw=p.read_bytes();server='Server/Resource/'+rel[7:]
            need(pm.safe(root,server).read_bytes()==raw,'Client/server landscape copies differ: '+rel)
            need(not pm.check_chain(root,'Source/resource/'+rel[7:],must_exist=False).exists(),'Additional authoritative landscape copy requires review')
            meta=nw.terrain(raw)
            stored=np.frombuffer(raw,dtype='<f4',count=nw.VERTICES,offset=12).astype(np.float64)
            flags=np.asarray(meta['flags'],dtype=np.uint8)
            heights=stored-flags.astype(np.float64)*1000
            need(np.isfinite(heights).all(),'Invalid native elevation')
            tiles[tx,tz]={'id':rel,'server':server,'raw':raw,'sha256':sha(raw),'heights':heights,'flags':flags,'header':[meta['tile_x'],meta['tile_z']],'version':meta['version'],'layers':meta['layers']}
    return {'world':world,'center':[x,z],'width':w,'height':h,'world_sha256':worldhash,'bounds':[a,b,nx,nz],'tiles':tiles}

def owners(data,x,z):
    coords=coordinates(data['width'],data['height'],x,z)
    if not coords or any((a,b) not in data['tiles'] for a,b,_,_ in coords):return []
    return [(data['tiles'][a,b],j*SIZE+i) for a,b,i,j in coords]
def fingerprint(data):
    return {'world_sha256':data['world_sha256'],'tiles':{t['id']:t['sha256'] for t in data['tiles'].values()}}
def seam_stats(data):
    a,b,nx,nz=data['bounds'];tiles=data['tiles'];out=[]
    for (x,z),t in tiles.items():
        for dx,dz in ((1,0),(0,1)):
            other=tiles.get((x+dx,z+dz))
            if other is None:continue
            ah=t['heights'].reshape(SIZE,SIZE);bh=other['heights'].reshape(SIZE,SIZE)
            af=t['flags'].reshape(SIZE,SIZE);bf=other['flags'].reshape(SIZE,SIZE)
            av,bv=(ah[:,-1],bh[:,0]) if dx else (ah[-1,:],bh[0,:])
            fa,fb=(af[:,-1],bf[:,0]) if dx else (af[-1,:],bf[0,:])
            diff=np.abs(av-bv)
            out.append({'from':[x,z],'to':[x+dx,z+dz],'samples':SIZE,'height_mismatches':int(np.count_nonzero(diff>SEAM_TOLERANCE)),'flag_mismatches':int(np.count_nonzero(fa!=fb)),'max_delta':float(diff.max())})
    return out
def b64(raw):return base64.b64encode(raw).decode('ascii')
def view(root,world,x,z):
    d=load_window(root,world,x,z);a,b,nx,nz=d['bounds']
    return {'world':world,'center':d['center'],'width':d['width'],'height':d['height'],'bounds':d['bounds'],'fingerprint':fingerprint(d),'grid_step':4,'seam_tolerance':SEAM_TOLERANCE,
            'tiles':[{'id':t['id'],'x':tx,'z':tz,'header':t['header'],'version':t['version'],'layers':t['layers'],'sha256':t['sha256'],'heights':b64(t['heights'].astype('<f4').tobytes()),'flags':b64(t['flags'].tobytes())} for (tx,tz),t in d['tiles'].items()],
            'seams':seam_stats(d),'note':'Filename coordinates follow the native loader; legacy header bytes remain unchanged. Only height editing is supported; objects, textures, water and flags are locked. Outer world/window edges and existing height discontinuities are protected.'}
def patch(data,changes):
    need(isinstance(changes,list) and 1<=len(changes)<=MAX_CHANGES,'Choose 1 to 2048 distinct global vertices')
    seen=set();buffers={};records=[];seam_count=0;written=0
    for e in changes:
        need(isinstance(e,dict) and set(e)=={'x','z','height'},'Invalid connected height edit')
        x,z,v=e['x'],e['z'],e['height']
        need(type(x) is int and type(z) is int and (x,z) not in seen,'Invalid or duplicate global vertex')
        seen.add((x,z))
        need(0<x<data['width']*STEP and 0<z<data['height']*STEP,'World outer boundary is locked')
        points=owners(data,x,z)
        need(points,'Every owning landscape tile must be inside the current window')
        need(type(v) in (int,float) and math.isfinite(v) and -999<=v<999,'Height outside supported native range')
        before=[float(t['heights'][i]) for t,i in points];flags=[int(t['flags'][i]) for t,i in points]
        need(max(before)-min(before)<=SEAM_TOLERANCE,'Existing height discontinuity is locked; inspect or move to another vertex')
        need(not any(flags) or v>=0,'Negative elevation would change a native collision flag')
        # Shared coordinates use a common exactly representable elevation even
        # where the additive flag offsets and float32 precisions are different.
        if len(points)>1:v=round(v*QUANTUM)/QUANTUM
        actual=[];changed=0
        for (t,i),flag in zip(points,flags):
            packed=struct.pack('<f',v+flag*1000)
            elev,stored_flag=nw.split_height(struct.unpack('<f',packed)[0])
            need(stored_flag==flag,'Native collision flag would change')
            actual.append(elev)
            at=12+4*i
            if packed!=t['raw'][at:at+4]:
                buf=buffers.setdefault(t['id'],bytearray(t['raw']));buf[at:at+4]=packed;changed+=1
        need(len(points)==1 or max(actual)==min(actual),'Shared elevation not exactly representable')
        if changed:
            written+=changed;seam_count+=len(points)>1
            records.append({'x':x,'z':z,'height':actual[0],'owners':len(points),'before':before,'flags':flags})
    need(buffers,'No changed height bytes')
    outputs=[]
    for t in data['tiles'].values():
        if t['id'] not in buffers:continue
        old=t['raw'];new=bytes(buffers[t['id']]);a=nw.terrain(old);b=nw.terrain(new)
        need(a['flags']==b['flags'] and new[:12]==old[:12] and new[12+nw.VERTICES*4:]==old[12+nw.VERTICES*4:],'Nonheight bytes or native flags changed')
        outputs.extend(((t['id'],old,new),(t['server'],old,new)))
    return outputs,{'vertices':len(records),'shared_vertices':seam_count,'stored_vertices_changed':written,'tiles_changed':len(buffers),'collision_flags_preserved':True,'nonheight_bytes_preserved':True,'shared_height_exact':True,'native_engine_verified':False,'records':records}
def intent(data):
    need(isinstance(data,dict) and set(data)=={'world','center','fingerprint','changes'},'Invalid connected terrain draft request')
    center=data['center'];need(isinstance(center,list) and len(center)==2 and all(type(v) is int for v in center),'Invalid window center')
    return center
def replay(root,data):
    x,z=intent(data);d=load_window(root,data['world'],x,z)
    need(fingerprint(d)==data['fingerprint'],'Landscape window or world source changed; reload')
    return patch(d,data['changes'])
def draft(data,root=ws.ROOT,*,drafts=None):
    files,meta=replay(root,data)
    # Recheck all dependencies immediately before producing a review bundle.
    x,z=data['center'];need(fingerprint(load_window(root,data['world'],x,z))==data['fingerprint'],'Landscape changed during review')
    return ws.export_bundle(files,KIND,{**meta,'replay_v1':data,'note':'Review-only coordinated multi-tile height draft. No direct Apply. Native engine and navigation/collision acceptance required.'},drafts=drafts)
def verify_review(root,folder,manifest):
    data=manifest.get('validation',{}).get('replay_v1')
    files,meta=replay(root,data)
    expected=[{'path':p,'before':sha(old),'after':sha(new),'bytes':len(new)} for p,old,new in files]
    need(manifest.get('files')==expected,'Connected terrain review file list or fingerprints differ')
    for p,old,new in files:
        need(pm.safe(folder,'files/'+p).read_bytes()==new,'Connected terrain draft differs from exact native replay')
    return meta
