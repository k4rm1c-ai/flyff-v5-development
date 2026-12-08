"""Original native landscape surface edits (v2/v3).

Native contract: CLandscape::LoadLandscape/SaveLandscape in lod.cpp,
WATERHEIGHT and WTYPE_* in landscape.h. Layer masks are 256 BOOLs;
lightmaps are 128x128 little-endian D3DCOLOR (BGRA). No height,
collision, land-attribute or object records are regenerated.
"""
from __future__ import annotations
import math,re,struct
from pathlib import Path
import workspace as ws,promotion as pm,native_world as nw,native_world_scene as ns
from native_ui import sha

KIND='Native terrain surface draft'
BASE=ns.BASE
COUNT=BASE+768
START=COUNT+1
LAYER=ns.LAYER
LM=1026
CATALOG='Client/Terrain.inc'

def need(ok,msg):
    if not ok:raise ValueError(msg)

def integer(v,lo,hi):
    need(type(v) is int and lo<=v<=hi,f'Integer outside {lo}–{hi}')
    return v

def read_catalog(root):
    p=pm.safe(root,CATALOG);raw=p.read_bytes();need(len(raw)<=2_000_000,'Terrain catalog too large')
    names={}
    for id_,name in re.findall(r'(?m)^\s*(\d+)\s+\d+\s+"([^"]+)"',ws.decode_text(raw)[0]):
        i=int(id_);need(0<=i<=65535 and i not in names,'Duplicate or invalid terrain ID');names[i]=name
    return names,sha(raw)

def asset_path(root,name):
    need(isinstance(name,str) and re.fullmatch(r'[A-Za-z0-9_ .()-]{1,120}\.(?:dds|tga|bmp|png|jpg)',name,re.I),'Invalid native terrain texture name')
    rel='Client/World/Texture/'+name
    p=pm.safe(root,rel);need(0<p.stat().st_size<=16*1024*1024,'Terrain texture exceeds native review limit')
    return rel,p

def texture_catalog(root=ws.ROOT):
    names,digest=read_catalog(root);rows=[]
    for i,name in sorted(names.items()):
        try:_,p=asset_path(root,name)
        except (ValueError,OSError):continue
        rows.append({'id':i,'name':name,'sha256':sha(p.read_bytes())})
    return {'catalog_sha256':digest,'textures':rows}

def dependencies(root,changes):
    """Resolve only exact registered texture paths for added layers.
    The same pinned dependencies are checked at preview, save, replay/recovery.
    """
    adds=[c for c in changes if isinstance(c,dict) and c.get('operation')=='add_layer']
    if not adds:return []
    names,digest=read_catalog(root);paths=[CATALOG]
    for c in adds:
        need(set(c)=={'operation','texture_id','catalog_sha256','texture_sha256'},'Invalid layer creation request')
        i=integer(c['texture_id'],0,65535)
        need(i in names and c['catalog_sha256']==digest,'Terrain catalog changed; reload textures')
        rel,p=asset_path(root,names[i])
        need(c['texture_sha256']==sha(p.read_bytes()),'Terrain texture changed; reload textures')
        paths.append(rel)
    return sorted(set(paths))

def sections(raw):
    t,_,counts=ns.parse(raw);n=t['layers']
    need(n>=1,'Landscape has no existing terrain base; use new-world review')
    layers=[bytearray(raw[START+i*LAYER:START+(i+1)*LAYER]) for i in range(n)]
    ids=[struct.unpack_from('<H',b)[0] for b in layers]
    need(len(ids)==len(set(ids)),'Repeated terrain textures require native review')
    for b in layers:
        need(all(v in (0,1) for v in struct.unpack_from('<256i',b,2)),'Nonstandard native patch masks require review')
    return t,layers,raw[START+n*LAYER:],counts

def patch(raw,changes,root=ws.ROOT):
    need(isinstance(changes,list) and 1<=len(changes)<=256,'Choose one to 256 surface operations')
    need(all(isinstance(c,dict) for c in changes),'Invalid surface operation')
    deps=dependencies(root,changes)
    t,layers,tail,counts=sections(raw)
    prefix=bytearray(raw[:COUNT]);old_n=len(layers)
    activated=0;skipped=0;strokes=0;water_edits=0;new_ids=[]
    for c in changes:
        op=c.get('operation')
        if op=='add_layer':
            i=integer(c['texture_id'],0,65535)
            need(len(layers)<20 and i not in [struct.unpack_from('<H',b)[0] for b in layers],'Layer limit or duplicate texture')
            layers.append(bytearray(struct.pack('<H',i)+bytes(1024)+bytes((128,128,128,0))*16384))
            new_ids.append(i)
        elif op=='water':
            need(set(c)=={'operation','x','z','height','type'},'Invalid water patch edit')
            x,z=integer(c['x'],0,15),integer(c['z'],0,15)
            h,typ=integer(c['height'],0,255),integer(c['type'],0,2)
            at=BASE+2*(z*16+x);old_h,old_type=prefix[at:at+2]
            # WTYPE_NONE/CLOUD/WATER; keep the frame bits only if retaining
            # the same native type. New type uses existing default frame 0.
            value=bytes((h,(old_type&0xfc)|typ if old_type&3==typ else typ))
            if prefix[at:at+2]!=value:prefix[at:at+2]=value;water_edits+=1
        elif op in ('blend','tint'):
            need(set(c)=={'operation','layer','x','z','radius','strength','value'},'Invalid surface brush')
            i=integer(c['layer'],0,len(layers)-1);x,z=integer(c['x'],1,126),integer(c['z'],1,126)
            r=integer(c['radius'],0,12);strength=integer(c['strength'],1,100)
            value=c['value']
            if op=='blend':value=integer(value,0,255)
            else:
                need(isinstance(value,list) and len(value)==3,'RGB tint requires three bytes')
                value=[integer(v,0,255) for v in value][::-1] # BGRA order
            layer=layers[i];strokes+=1
            for zz in range(max(1,z-r),min(126,z+r)+1):
                for xx in range(max(1,x-r),min(126,x+r)+1):
                    distance=math.hypot(xx-x,zz-z)
                    if distance>r:continue
                    px,pz=xx//8,zz//8;mask=2+4*(pz*16+px)
                    enabled=struct.unpack_from('<i',layer,mask)[0]!=0
                    under=any(struct.unpack_from('<i',b,mask)[0] for b in layers[:i])
                    if op=='blend':
                        if not under:skipped+=1;continue
                        if not enabled:
                            # A newly active patch must not expose dormant alpha
                            # or implicitly alter the boundary of another tile.
                            if value==0 or px in (0,15) or pz in (0,15):skipped+=1;continue
                            struct.pack_into('<i',layer,mask,1);activated+=1
                            for py in range(pz*8,pz*8+8):
                                for pxx in range(px*8,px*8+8):layer[LM+(py*128+pxx)*4+3]=0
                        channels=[(3,value)]
                    else:
                        if not enabled:skipped+=1;continue
                        channels=list(enumerate(value))
                    weight=strength/100*(1-distance/(r+1))
                    at=LM+(zz*128+xx)*4
                    for channel,target in channels:
                        prior=layer[at+channel]
                        layer[at+channel]=round(prior+(target-prior)*weight)
        else:raise ValueError('Unknown surface operation')
    for layer in layers[old_n:]:
        need(any(struct.unpack_from('<256i',layer,2)) and any(layer[LM+3::4]),'A new layer must have visible interior blend paint')
    out=bytes(prefix)+bytes((len(layers),))+b''.join(layers)+tail
    need(out!=raw and len(out)<=16*1024*1024,'No applicable surface changes or resource too large')
    t2,_,c2=ns.parse(out)
    need(out[:BASE]==raw[:BASE] and out[BASE+512:COUNT]==raw[BASE+512:COUNT] and out[START+len(layers)*LAYER:]==tail and c2==counts,'Height, land attributes or object records changed unexpectedly')
    need(t2['texture_ids']==[struct.unpack_from('<H',l)[0] for l in layers] and t2['layers']==len(layers),'Terrain layer round trip failed')
    return out,{'brush_strokes':strokes,'water_edits':water_edits,'activated_patches':activated,'skipped_pixels':skipped,'added_texture_ids':new_ids,'dependencies':deps,'height_collision_land_attributes_preserved':True,'scenery_effect_bytes_preserved':True,'native_engine_verified':False}

def view(catalog,rel,raw=None):
    p=nw.client_file(catalog,rel,'.lnd')
    original=p.read_bytes()
    raw=original if raw is None else raw
    t,layers,_,_=sections(raw);names,_=read_catalog(catalog.root)
    img,missing=ns.composite(catalog,raw,t)
    return {'id':rel,'sha256':sha(original),'preview_sha256':sha(raw),'tile_x':t['tile_x'],'tile_z':t['tile_z'],'version':t['version'],
            'layers':[{'index':i,'texture_id':tid,'name':names.get(tid,'Unknown texture'),'enabled_patches':sum(struct.unpack_from('<256i',b,2))} for i,(b,tid) in enumerate(zip(layers,t['texture_ids']))],
            'water':[{'x':i%16,'z':i//16,'height':h,'type':typ&3,'frame':typ>>2} for i,(h,typ) in enumerate(struct.iter_unpack('<BB',raw[BASE:BASE+512]))],
            'texture':img,'missing_textures':missing,'note':'Approximate native texture composite; no live game rendering or collision changes.'}

def preview(catalog,data):
    need(isinstance(data,dict) and set(data)=={'id','sha256','changes'},'Invalid surface preview request')
    rel=data['id'];raw=nw.client_file(catalog,rel,'.lnd').read_bytes()
    need(data['sha256']==sha(raw),'Terrain changed; reload')
    out,meta=patch(raw,data['changes'],catalog.root)
    result=view(catalog,rel,out)
    need(result['sha256']==data['sha256'],'Terrain changed during preview')
    return {**result,'validation':meta}

def draft(catalog,data,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'id','sha256','changes'},'Invalid terrain surface draft')
    rel=data['id'];raw=nw.client_file(catalog,rel,'.lnd').read_bytes()
    need(sha(raw)==data['sha256'],'Terrain changed; reload')
    paths=nw.pair(catalog.root,rel,raw);out,meta=patch(raw,data['changes'],catalog.root)
    return ws.export_bundle([(p,raw,out) for p in paths],KIND,{**meta,'replay_v1':{'id':rel,'sha256':sha(raw),'changes':data['changes']}},drafts=drafts)

def compare(old,new):
    t,a,_,_=sections(old);u,b,_,_=sections(new);rows=[]
    for i,(x,y) in enumerate(zip(a,b)):
        patches=sum(v!=w for v,w in zip(struct.unpack_from('<256i',x,2),struct.unpack_from('<256i',y,2)))
        colors=sum(x[j:j+3]!=y[j:j+3] for j in range(LM,len(x),4))
        alpha=sum(v!=w for v,w in zip(x[LM+3::4],y[LM+3::4]))
        if patches or colors or alpha:rows.append({'record':f'Layer {i} / texture {t["texture_ids"][i]}','field':'Surface changes','before':{'sha256':sha(bytes(x))},'after':{'sha256':sha(bytes(y)),'changed_masks':patches,'changed_RGB_pixels':colors,'changed_alpha_pixels':alpha}})
    for i in range(len(a),len(b)):rows.append({'record':f'Layer {i}','field':'Texture layer added','before':None,'after':{'texture_id':u['texture_ids'][i],'sha256':sha(bytes(b[i])),'enabled_patches':sum(struct.unpack_from('<256i',b[i],2))}})
    for i,(a_,b_) in enumerate(zip(struct.iter_unpack('<BB',old[BASE:BASE+512]),struct.iter_unpack('<BB',new[BASE:BASE+512]))):
        if a_!=b_:rows.append({'record':f'Water patch {i%16}, {i//16}','field':'Height/type byte','before':list(a_),'after':list(b_)})
    need(rows,'No changed native surface fields')
    return rows
