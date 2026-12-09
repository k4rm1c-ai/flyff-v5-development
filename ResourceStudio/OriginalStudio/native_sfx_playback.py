"""Bounded read-only SFX playback data and texture previews for Original Studio.

Native references: sfxbase.cpp GetPrevKey/GetNextKey/GetKey, Render,
GetTextureName, CSfxModel::Process and RenderParticles. Browser rendering
is approximate, and no native runtime files are modified.
"""
from __future__ import annotations
import io,re,base64
import numpy as np
from pathlib import Path
from PIL import Image
import native_sfx_composition as comp,native_motion_fx as fx,native_model as nm
import native_model_exchange as exchange
from native_ui import sha

MAX_TEXTURES=128
MAX_MESHES=12
MAX_MESH_TRIANGLES=3000

def need(ok,msg):
    if not ok:raise ValueError(msg)

def texture_names(p):
    n=p['texture_frames'];name=p['texture']
    need(isinstance(name,str) and comp.NAME.fullmatch(name) and not name.lower().endswith('.o3d'),'Unsupported native image reference')
    need(1<=n<=64,'Texture sequence exceeds preview frame limit')
    if n==1:return [name]
    need(p['texture_loop']>0,'Invalid texture animation loop')
    m=re.fullmatch(r'(.+?)([0-9]{2})(\.[A-Za-z0-9]{3})',name)
    need(m and int(m[2])+n-1<=99,'Unsupported numbered texture sequence')
    return [m[1]+f'{int(m[2])+i:02d}'+m[3] for i in range(n)]

def texture(root,name,digest=None):
    need(isinstance(name,str) and comp.NAME.fullmatch(name) and not name.lower().endswith('.o3d'),'Invalid preview texture filename')
    p,raw=comp.native_file(root,'Client/SFX/Texture/'+name)
    pin=sha(raw)
    if digest is not None:need(pin==digest,'Preview texture changed; reload effect')
    with Image.open(io.BytesIO(raw)) as im:
        need(0<im.width*im.height<=8_000_000,'Preview texture pixel limit exceeded')
        im=im.convert('RGBA');im.thumbnail((256,256),Image.Resampling.LANCZOS)
        out=io.BytesIO();im.save(out,format='PNG')
    return pin,out.getvalue()

def mesh(catalog,name):
    need(isinstance(name,str) and comp.NAME.fullmatch(name) and name.lower().endswith('.o3d'),'Invalid native mesh reference')
    rel='Client/Model/'+name;p,raw=comp.native_file(catalog.root,rel)
    d=nm.parse(raw,p.name)
    need(d['frames']==d['bone_count']==0 and all(o['kind']=='normal' and o['parent_type']!=2 for o in d['objects']),'Animated or rigged SFX mesh preview is unavailable')
    lod0=[o for o in d['objects'] if o['group']==0]
    total=sum(o['index_count']//3 for o in lod0)
    need(0<total<=MAX_MESH_TRIANGLES and sum(o['vertex_count'] for o in lod0)<=20000,'Mesh exceeds wireframe preview budget')
    d=nm.parse(raw,p.name,True,0)
    objs=[o for o in d['objects'] if o['group']==0]
    result=[]
    for o,m in zip(objs,exchange.matrices(d,objs)):
        v=exchange.decode(o['vertices'],'<f4',5).copy()
        v[:,:3]=v[:,:3]@m[:3,:3]+m[3,:3]
        need(np.isfinite(v).all(),'Invalid static mesh transform')
        result.append({'vertices':base64.b64encode(v.astype('<f4').tobytes()).decode('ascii'),'indices':o['indices'],'vertex_count':o['vertex_count']})
    return {'sha256':sha(raw),'objects':result,'triangles':total}

def prepare(catalog,data):
    need(isinstance(data,dict) and set(data)=={'id','sha256','mode','changes'},'Invalid SFX playback request')
    raw,baseline=comp.effect(catalog.root,data['id'])
    need(data['sha256']==sha(raw),'Effect changed; reopen')
    mode=data['mode']
    if mode=='original':need(data['changes']==[],'Original preview does not accept edits');out=raw
    elif mode=='edits':out,_=fx.sfx_patch(raw,data['changes'])
    elif mode=='composition':out,_=comp.compose(catalog.root,data['id'],raw,data['changes'])
    else:raise ValueError('Invalid playback source mode')
    result=prepare_bytes(catalog,data['id'],raw,out,mode)
    need(sha(comp.effect(catalog.root,data['id'])[0])==data['sha256'],'Effect changed during playback preparation')
    return result

def prepare_bytes(catalog,rel,raw,out,mode):
    d=fx.sfx(out);parts=[];textures={};meshes={};failures={};warnings=[]
    for p in d['parts']:
        # Native AddKeyFrame sorts frames and AdjustKeyFrame overwrites
        # duplicate keys. Represent that loader behavior for preview only.
        by={k['frame']:k for k in p['keys']}
        keys=[by[k] for k in sorted(by)]
        if len(keys)!=len(p['keys']):warnings.append(f'Part {p["index"]}: duplicate native frame; last authored key used in preview.')
        q={k:p[k] for k in ('index','kind','name','texture','enabled','bill_type','alpha_type','texture_frames','texture_loop')}
        q['keys']=[{k:v for k,v in a.items() if k not in ('offset','index')} for a in keys]
        q['textures']=[];q['asset_status']='ready'
        if len(keys)==0: q['asset_status']='no keyframes'
        if 'particle' in p:
            q['particle']=p['particle']
            if p['particle'].get('repeat') or p['particle'].get('repeat_scale'):
                warnings.append(f'Part {p["index"]}: repeat-window/repeat-scale behavior is not simulated exactly.')
        if 'points' in p:q['points']=p['points']
        if p['enabled'] and keys:
            try:
                if p['kind']=='Mesh':
                    name=p['texture']
                    if name in failures:raise ValueError(failures[name])
                    if name not in meshes:
                        need(len(meshes)<MAX_MESHES,'Wireframe mesh budget exceeded')
                        try:meshes[name]=mesh(catalog,name)
                        except (ValueError,OSError,KeyError) as e:failures[name]=str(e);raise
                    q['mesh']=name
                else:
                    names=texture_names(p)
                    for name in names:
                        if name in failures:continue
                        if name not in textures:
                            if len(textures)>=MAX_TEXTURES:failures[name]='Texture preview budget exceeded';continue
                            try:pin,_=texture(catalog.root,name);textures[name]=pin
                            except (ValueError,OSError,Image.DecompressionBombError) as e:failures[name]=str(e)
                    q['textures']=names
                    if any(n not in textures for n in names):q['asset_status']='Some texture frames unavailable'
            except (ValueError,OSError,KeyError,Image.DecompressionBombError) as e:q['asset_status']=str(e)[:180]
        parts.append(q)
    maximum=max((k['frame'] for p in parts for k in p['keys']),default=0)
    return {'id':rel,'source_sha256':sha(raw),'preview_sha256':sha(out),'mode':mode,'format':d['format'],
            'max_frame':maximum,'parts':parts,'textures':textures,'meshes':meshes,'missing_assets':failures,
            'warnings':warnings,'native_engine_verified':False,'runtime_modified':False,
            'note':'Textured billboard and bounded particle preview, custom cylinder and static mesh wireframes. Approximate Canvas rendering, deterministic particle random samples, no native repeat-window simulation, no game timing, D3D depth/blending/texture precision or animation parity.'}
