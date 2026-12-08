"""Atomic review bundle for static scenery moved between native landscapes.

Only registered world tiles are accepted. No new model, NPC, effect or
collision data is synthesized. Source/destination records and paired
counterparts must match the exact reviewed fingerprints.
"""
from __future__ import annotations
import math,struct,re
from pathlib import Path
import workspace as ws,promotion as pm,native_multitile as mt,native_world_scene as scene
from native_ui import sha

KIND='Native cross-tile scenery draft'
MAX_OBJECTS=50
MAX_TILE_BYTES=16*1024*1024

def need(ok,msg):
    if not ok:raise ValueError(msg)

def load_tile(root,world,rel,width,height):
    name=Path(world).parent.name
    m=re.fullmatch(r'Client/World/'+re.escape(name)+r'/'+re.escape(name)+r'(\d{2})-(\d{2})\.lnd',rel)
    need(m is not None,'Select a landscape inside the same registered world')
    x,z=map(int,m.groups())
    need(0<=x<width and 0<=z<height and rel==mt.tile_id(world,x,z),'Landscape coordinates outside world')
    paths=pm.native_paths(root,scene.KIND,rel)
    need(len(paths)==2,'Client/server landscape pair required')
    p=pm.safe(root,paths[0]);q=pm.safe(root,paths[1])
    need(0<p.stat().st_size<=MAX_TILE_BYTES and q.stat().st_size==p.stat().st_size,'Landscape size mismatch or limit exceeded')
    raw=p.read_bytes()
    need(q.read_bytes()==raw,'Client/server landscape copies differ: '+rel)
    meta,rows,counts=scene.parse(raw)
    # Unlike connected height inspection, transferring an object must be
    # unambiguous about the actual native origin.
    need((meta['tile_x'],meta['tile_z'])==(x,z),'Legacy header does not match filename coordinates; transfer requires review')
    prefix=scene.BASE+768+1+meta['layers']*scene.LAYER
    return {'id':rel,'paths':paths,'x':x,'z':z,'raw':raw,'sha256':sha(raw),'rows':rows,'counts':counts,'prefix':prefix}

def load(root,world,source,destination):
    need(all(isinstance(v,str) for v in (world,source,destination)) and source!=destination,'Select two distinct landscape tiles')
    w,h,worldhash=mt.world_spec(root,world)
    a=load_tile(root,world,source,w,h);b=load_tile(root,world,destination,w,h)
    return {'world':world,'world_sha256':worldhash,'source':a,'destination':b}

def fingerprint(data):
    return {'world_sha256':data['world_sha256'],'source_sha256':data['source']['sha256'],'destination_sha256':data['destination']['sha256']}

def inspect(root,world,source,destination):
    d=load(root,world,source,destination)
    return {'world':world,'source':source,'destination':destination,'fingerprint':fingerprint(d),
            'source_count':d['source']['counts'][0],'destination_count':d['destination']['counts'][0],
            'source_origin':[d['source']['x']*512,d['source']['z']*512],
            'destination_origin':[d['destination']['x']*512,d['destination']['z']*512]}

def records(tile):
    raw=tile['raw'];n=tile['counts'][0];p=tile['prefix']
    return [raw[p+4+i*64:p+4+(i+1)*64] for i in range(n)]

def replace_records(tile,payloads):
    raw=tile['raw'];p=tile['prefix'];n=tile['counts'][0]
    need(len(payloads)<=100000 and all(len(b)==64 for b in payloads),'Native scenery count or record size exceeded')
    tail=raw[p+4+n*64:]
    new=raw[:p]+struct.pack('<I',len(payloads))+b''.join(payloads)+tail
    need(len(new)<=MAX_TILE_BYTES,'Landscape exceeds deployment size limit')
    meta,rows,counts=scene.parse(new)
    need(counts==[len(payloads),tile['counts'][1]],'Object/effect count round-trip failed')
    need(new[:p]==raw[:p] and new[p+4+len(payloads)*64:]==tail,'Terrain or effect bytes changed')
    need([new[r['offset']:r['offset']+64] for r in rows[:counts[0]]]==payloads,'Static record round-trip failed')
    return new

def coordinate(v):
    need(type(v) in (int,float) and math.isfinite(v) and 0<=v<512,'Destination local X/Z must be inside the tile')
    result=struct.unpack('<f',struct.pack('<f',v/4))[0]*4
    need(0<=result<512,'Float32 coordinate rounds outside destination')
    return result

def transfer(data,ids,x,z,snap):
    need(isinstance(ids,list) and 1<=len(ids)<=MAX_OBJECTS and all(type(i) is int for i in ids) and len(set(ids))==len(ids),'Choose 1 to 50 distinct static record IDs')
    need(type(snap) is bool,'Specify whether to sample destination terrain height')
    x,z=coordinate(x),coordinate(z)
    a,b=data['source'],data['destination'];an,bn=a['counts'][0],b['counts'][0]
    ids=sorted(ids)
    need(all(0<=i<an for i in ids),'Only original static scenery can be transferred')
    selected=[a['rows'][i] for i in ids]
    need(all(r['structural_editable'] and 0<=r['x']<512 and 0<=r['z']<512 for r in selected),'Special flags or invalid original transforms require separate review')
    anchor=selected[0];dx=x-anchor['x'];dz=z-anchor['z']
    ar,br=records(a),records(b);incoming=[];moves=[]
    for r in selected:
        nx=coordinate(r['x']+dx);nz=coordinate(r['z']+dz)
        ny=scene.terrain_height(b['raw'],nx,nz) if snap else r['y']
        need(math.isfinite(ny) and -999<=ny<=999,'Destination elevation outside supported native range')
        raw=ar[r['id']];out=bytearray(raw)
        struct.pack_into('<f',out,20,nx/4)
        if snap:struct.pack_into('<f',out,24,ny)
        struct.pack_into('<f',out,28,nz/4)
        stored=struct.unpack_from('<3f',out,20);new_x,new_y,new_z=stored[0]*4,stored[1],stored[2]*4
        need(raw[:20]==out[:20] and raw[32:]==out[32:] and (snap or raw[24:28]==out[24:28]),'Non-position object fields changed')
        incoming.append(bytes(out))
        moves.append({'record_id':r['id'],'object_id':r['object_id'],'before_local':[r['x'],r['y'],r['z']],
                      'after_local':[new_x,new_y,new_z],'before_world':[a['x']*512+r['x'],r['y'],a['z']*512+r['z']],
                      'after_world':[b['x']*512+new_x,new_y,b['z']*512+new_z]})
    wanted=set(ids)
    aa=replace_records(a,[r for i,r in enumerate(ar) if i not in wanted])
    bb=replace_records(b,br+incoming)
    need(scene.parse(aa)[2][0]+scene.parse(bb)[2][0]==an+bn,'Transfer must conserve static object count')
    files=[(p,a['raw'],aa) for p in a['paths']]+[(p,b['raw'],bb) for p in b['paths']]
    return files,{'moved_objects':len(ids),'source_before':an,'source_after':an-len(ids),'destination_before':bn,'destination_after':bn+len(ids),
                  'anchor_record':anchor['id'],'snap_to_terrain':snap,'moves':moves,'tile_pairs':2,
                  'native_record_fields_preserved':True,'terrain_collision_water_effect_bytes_preserved':True,
                  'native_engine_verified':False,'deployment_supported':False}

def replay(root,request):
    need(isinstance(request,dict) and set(request)=={'world','source','destination','fingerprint','ids','x','z','snap'},'Invalid scenery transfer request')
    d=load(root,request['world'],request['source'],request['destination'])
    need(request['fingerprint']==fingerprint(d),'Source, destination or world dimensions changed; preview again')
    return transfer(d,request['ids'],request['x'],request['z'],request['snap'])

def preview(request,root=ws.ROOT):
    files,meta=replay(root,request)
    return {**meta,'files':[{'path':p,'before':sha(a),'after':sha(b),'bytes':len(b)} for p,a,b in files],
            'note':'Coordinated review only. Both tile pairs must move together; direct live Apply is disabled.'}

def draft(request,root=ws.ROOT,*,drafts=None):
    files,meta=replay(root,request)
    files2,_=replay(root,request)
    need(files2==files,'Landscape changed while preparing transfer review')
    return ws.export_bundle(files,KIND,{**meta,'replay_v1':request,'note':'Review-only four-file transfer. Select in Coordinated release to verify and rehearse exact package rollback. Native deployment and collision acceptance remain separate.'},drafts=drafts)

def verify_review(root,folder,manifest):
    files,meta=replay(root,manifest.get('validation',{}).get('replay_v1'))
    expected=[{'path':p,'before':sha(a),'after':sha(b),'bytes':len(b)} for p,a,b in files]
    need(manifest.get('files')==expected,'Transfer file list or fingerprints differ')
    for p,a,b in files:
        need(pm.safe(folder,'files/'+p).read_bytes()==b,'Transfer payload differs from exact native replay')
    return files,meta
