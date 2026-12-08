"""Read-only, bounded full-world minimap from Original's native landscapes.

World origins use registered .wld filename coordinates. Layer mask/lightmap
compositing follows Original's lod.cpp format; at minimap scale texture
detail is averaged, not a native game render. Never creates runtime assets.
"""
from __future__ import annotations
import io,struct,json,threading
from pathlib import Path
import numpy as np
from PIL import Image
import native_world_scene as scene,native_world_surface as surface,native_multitile as mt,promotion as pm,workspace as ws
from native_ui import sha

BASE=scene.BASE
START=surface.START
LAYER=scene.LAYER
MAX_TILES=1024
MAX_READ_BYTES=1024*1024*1024
RESOLUTIONS=(16,32,64)
RENDER_LOCK=threading.Lock()
MISSING=(45,48,51)
WATER=(.17,.40,.59)

def need(ok,msg):
    if not ok:raise ValueError(msg)

def landscape(raw,size):
    need(len(raw)>=START+8,'Truncated native landscape')
    ver,x,z=struct.unpack_from('<III',raw)
    need(ver in (2,3) and x<=255 and z<=255,'Unsupported landscape header')
    n=raw[START-1]
    end=START+n*LAYER
    need(1<=n<=20 and end+8<=len(raw),'Invalid native layer count')
    # Check the object/effect section bounds without decoding thousands of
    # records that do not contribute to the terrain-only preview.
    off=end
    for kind in (0,3):
        need(off+4<=len(raw),'Truncated landscape object count')
        count=struct.unpack_from('<I',raw,off)[0]
        need(count<=100000 and off+4+count*64<=len(raw),'Truncated landscape object section')
        off+=4+count*64
    need(off==len(raw),'Unexpected native landscape tail')
    h=np.frombuffer(raw,dtype='<f4',count=16641,offset=12).reshape(129,129)
    need(np.isfinite(h).all() and np.max(np.abs(h))<100000,'Invalid native elevation')
    flags=np.clip(np.floor(h/1000),0,4)
    h=(h-flags*1000).astype(np.float32)
    # Average four corners of each native 4-unit height cell before
    # downsampling; collision-class offsets are never used as elevation.
    cells=(h[:-1,:-1]+h[:-1,1:]+h[1:,:-1]+h[1:,1:])*.25
    b=128//size
    height=cells.reshape(size,b,size,b).mean(axis=(1,3))
    layers=[];ids=set()
    for i in range(n):
        at=START+i*LAYER;tid=struct.unpack_from('<H',raw,at)[0]
        need(tid not in ids,'Duplicate native texture layer');ids.add(tid)
        mask=np.frombuffer(raw,dtype='<i4',count=256,offset=at+2).reshape(16,16)
        need(np.all((mask==0)|(mask==1)),'Invalid native patch mask')
        lm=np.frombuffer(raw,dtype=np.uint8,count=65536,offset=at+1026).reshape(128,128,4)
        # BGRA lightmap channels, sampled at minimap pixel footprint.
        light=lm.reshape(size,b,size,b,4).mean(axis=(1,3)).astype(np.float32)/255.
        enabled=np.repeat(np.repeat(mask.astype(bool),size//16,axis=0),size//16,axis=1)
        layers.append((tid,enabled,light))
    water=np.frombuffer(raw,dtype=np.uint8,count=512,offset=BASE).reshape(16,16,2)
    water_mask=np.repeat(np.repeat((water[:,:,1]&3)==2,size//16,axis=0),size//16,axis=1)
    return (x,z),height,layers,water_mask

def texture_color(root,names,tid,cache,asset_hashes,missing):
    if tid in cache:return cache[tid]
    name=names.get(tid)
    try:
        need(name is not None,'Unregistered texture ID')
        _,p=surface.asset_path(root,name)
        raw=p.read_bytes();need(0<len(raw)<=16*1024*1024,'Texture size limit')
        with Image.open(io.BytesIO(raw)) as im:
            need(0<im.width*im.height<=8_000_000,'Texture pixel limit')
            col=np.asarray(im.convert('RGB').resize((1,1),Image.Resampling.BOX),dtype=np.float32)[0,0]/255.
        asset_hashes[tid]=sha(raw);cache[tid]=col
    except (ValueError,OSError,KeyError,Image.DecompressionBombError):
        missing[tid]=name or 'Unregistered texture';cache[tid]=None
    return cache[tid]

def render_tile(root,names,raw,size,cache,asset_hashes,missing):
    header,height,layers,water=landscape(raw,size)
    result=np.full((size,size,3),.24,np.float32)
    painted=np.zeros((size,size),bool)
    for tid,enabled,light in layers:
        if not enabled.any():continue
        color=texture_color(root,names,tid,cache,asset_hashes,missing)
        if color is None:continue
        rgb=np.clip(color*light[:,:,[2,1,0]]*2,0,1)
        alpha=np.where(painted,light[:,:,3],1)*enabled
        result=result*(1-alpha[:,:,None])+rgb*alpha[:,:,None];painted|=enabled
    return header,height,result,water,int((~painted).sum())

def shade_height(elev,covered,size):
    # Avoid treating missing neighboring landscapes as cliffs. Approximate
    # a directional light using the sampled surface gradient in world units.
    dx=np.zeros_like(elev);dz=np.zeros_like(elev)
    if elev.shape[1]>1:
        good=covered[:,1:]&covered[:,:-1];d=(elev[:,1:]-elev[:,:-1])/(512./size)
        dx[:,1:]=np.where(good,d,0)
    if elev.shape[0]>1:
        good=covered[1:,:]&covered[:-1,:];d=(elev[1:,:]-elev[:-1,:])/(512./size)
        dz[1:,:]=np.where(good,d,0)
    return np.clip(1+.42*(dz-dx)/np.sqrt(1+dx*dx+dz*dz),.55,1.35)

def generate(data,root=ws.ROOT):
    need(isinstance(data,dict) and set(data)=={'world','resolution','water','relief'},'Invalid minimap request')
    world,size=data['world'],data['resolution']
    need(type(size) is int and size in RESOLUTIONS and type(data['water']) is bool and type(data['relief']) is bool,'Unsupported minimap options')
    need(RENDER_LOCK.acquire(blocking=False),'Another minimap preview is already rendering')
    try:return _generate(data,root,world,size)
    finally:RENDER_LOCK.release()

def _generate(data,root,world,size):
    w,h,worldhash=mt.world_spec(root,world)
    need(w*h<=MAX_TILES and w*size<=4096 and h*size<=4096,'World exceeds the bounded minimap preview size')
    names,catalog_hash=surface.read_catalog(root)
    result=np.empty((h*size,w*size,3),dtype=np.float32);result[:]=np.array(MISSING,np.float32)/255
    elev=np.zeros((h*size,w*size),dtype=np.float32);covered=np.zeros_like(elev,dtype=bool);water_mask=np.zeros_like(covered)
    textures={};asset_hashes={};missing_textures={};missing_tiles=[];legacy=[];tile_hashes={};unpainted=0;total=0
    for z in range(h):
        for x in range(w):
            rel=mt.tile_id(world,x,z);p=pm.check_chain(root,rel,must_exist=False)
            if not p.exists():
                missing_tiles.append([x,z]);continue
            p=pm.safe(root,rel);n=p.stat().st_size
            need(0<n<=16*1024*1024 and total+n<=MAX_READ_BYTES,'Landscape read budget exceeded')
            raw=p.read_bytes();total+=len(raw)
            try:header,height,rgb,water,noblend=render_tile(root,names,raw,size,textures,asset_hashes,missing_textures)
            except ValueError as e:raise ValueError(f'{rel}: {e}') from e
            if header!=(x,z):legacy.append([x,z,list(header)])
            sl=np.s_[z*size:(z+1)*size,x*size:(x+1)*size]
            result[sl]=rgb;elev[sl]=height;covered[sl]=True;water_mask[sl]=water;unpainted+=noblend
            tile_hashes[rel]=sha(raw)
    need(tile_hashes,'No available landscapes in this world')
    if data['relief']:result[covered]*=shade_height(elev,covered,size)[covered,None]
    if data['water']:result[water_mask]=result[water_mask]*.40+np.array(WATER,np.float32)*.60
    pixels=np.rint(np.clip(result,0,1)*255).astype(np.uint8)
    buf=io.BytesIO();Image.fromarray(pixels).save(buf,format='PNG',compress_level=4)
    encoded=buf.getvalue()
    fingerprint=sha(json.dumps({'options':data,'world_sha256':worldhash,'catalog_sha256':catalog_hash,'tiles':tile_hashes,'texture_sha256':asset_hashes,'missing_textures':missing_textures,'missing_tiles':missing_tiles},sort_keys=True,separators=(',',':')).encode())
    return {'world':world,'name':Path(world).parent.name,'width':w*size,'height':h*size,'tiles_x':w,'tiles_z':h,'resolution':size,
            'rendered_tiles':len(tile_hashes),'declared_tiles':w*h,'missing_tiles':missing_tiles,'legacy_headers':legacy,
            'missing_textures':[{'id':i,'name':n} for i,n in sorted(missing_textures.items())],'available_textures_used':len(asset_hashes),
            'unpainted_pixels':unpainted,'water_patches':int(water_mask.sum())//((size//16)**2),'water':data['water'],'relief':data['relief'],
            'image':scene.b64(encoded),'image_sha256':sha(encoded),'source_fingerprint':fingerprint,
            'note':'Client terrain preview only: registered texture averages, native patch masks/lightmaps, optional water and elevation relief. Filename tile origins; no scenery, NPCs, cloud rendering, native minimap registration or live asset writes.'}
