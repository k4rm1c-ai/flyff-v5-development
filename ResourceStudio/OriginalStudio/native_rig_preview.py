'''Source-backed preview for external CHR+ANI model rigs.
Matrix conventions: Bone.cpp::AnimateBone, ModelObject.cpp::LoadBone/Render,
object3d.cpp::RenderSkin and Neuz/WinMain.rc IDR_DATA1.
No active resource edits, no arbitrary rig pairing, no native playback claim.
'''
from __future__ import annotations
import base64,math,struct
from pathlib import Path
import numpy as np
import native_model as nm
from native_motion_fx import Reader,skeleton,motion
from native_ui import sha
import workspace as ws
MAX_OUTPUT_FLOATS=2_000_000
MAX_FRAMES=96
I=np.eye(4,dtype=np.float64)
def matrix(r):
    return np.asarray(r.floats(16),dtype=np.float64).reshape(4,4)
def rig(raw):
    meta=skeleton(raw);r=Reader(raw);ver,id,n=r.get('III');bones=[]
    for i in range(n):
        name=r.text(31,False);world,inverse,local=matrix(r),matrix(r),matrix(r);parent=r.integer()
        bones.append({'name':name,'parent':parent,'world':world,'inverse':inverse,'local':local})
    send=r.integer()
    offset_positions={};offsets={}
    for k in ('Right hand','Shield','Knuckle'):
        offset_positions[k]=r.i;offsets[k]=matrix(r)
    count=0 if ver==4 else 4 if ver==5 else 8
    if count:
        r.floats(count*3);r.take(count*4)
    if ver==7:offset_positions['Left hand']=r.i;offsets['Left hand']=matrix(r)
    r.done()
    # Bone.cpp recognizes these attachment bones by the suffix after six
    # characters (e.g. "Bip01 R Hand"). No invented bone mapping.
    names={'Right hand':'r hand','Left hand':'l hand','Shield':'l forearm','Knuckle':'r forearm'}
    attachments=[]
    for label,local in offsets.items():
        ids=[i for i,b in enumerate(bones) if b['name'][6:].casefold()==names[label]]
        if len(ids)==1:attachments.append({'name':label,'bone':ids[0],'local':local,'offset':offset_positions[label]})
    return {'meta':meta,'bones':bones,'send':bool(send),'attachments':attachments}
def clip(raw,rg):
    d=motion(raw);r=Reader(raw);r.take(44);n,frames,path=r.get('iii')
    if path:r.take(frames*12)
    if n!=len(rg['bones']):raise ValueError('Animation and skeleton bone counts differ')
    inverse_differences=0
    for i in range(n):
        name=r.text(31,False);inv,local=matrix(r),matrix(r);parent=r.integer();bone=rg['bones'][i]
        if name.casefold()!=bone['name'].casefold() or parent!=bone['parent']:raise ValueError('Animation bone identity/hierarchy does not match skeleton')
        # ModelObject::LoadBone copies CHR inverse matrices; AnimateBone
        # uses the ANI local tracks, and RenderSkin uses the external CHR
        # inverse array. The ANI inverse copy is diagnostic, not a gate.
        if not np.allclose(inv,bone['inverse'],atol=.025,rtol=.002):inverse_differences+=1
    r.integer();tracks=[]
    for i in range(n):
        if r.integer()==1:
            arr=np.asarray(r.floats(frames*7),dtype=np.float64).reshape(frames,7)
            norm=np.sum(arr[:,:4]**2,axis=1)
            if not np.all(np.abs(norm-1)<.03):raise ValueError('Non-unit native animation quaternion')
            tracks.append(arr)
        else:tracks.append(matrix(r))
    d['inverse_bind_differences']=inverse_differences
    return d,tracks
def rotation(q,pos):
    # D3DXMatrixRotationQuaternion uses row-vector convention.
    x,y,z,w=q
    return np.array([[1-2*y*y-2*z*z,2*x*y+2*z*w,2*x*z-2*y*w,0],
                     [2*x*y-2*z*w,1-2*x*x-2*z*z,2*y*z+2*x*w,0],
                     [2*x*z+2*y*w,2*y*z-2*x*w,1-2*x*x-2*y*y,0],
                     [*pos,1]],dtype=np.float64)
def pose(rg,tracks,frame):
    world=[]
    for i,(bone,track) in enumerate(zip(rg['bones'],tracks)):
        local=rotation(track[frame,:4],track[frame,4:]) if track.ndim==2 and track.shape[1]==7 else track
        world.append(local@world[bone['parent']] if bone['parent']>=0 else local)
    return world
def decode(text,dtype):return np.frombuffer(base64.b64decode(text),dtype=dtype)
def encode(a):return base64.b64encode(np.asarray(a,dtype='<f4').tobytes()).decode('ascii')
def skin_binding(obj,rg):
    v=decode(obj['vertices'],'<f4').reshape(-1,5)
    # Exact packed vertex declaration: FLOAT2 weights and SHORT2 register indices.
    st=np.frombuffer(base64.b64decode(obj['skin_weights']),dtype=[('w','<f4',(2,)),('i','<i2',(2,))])
    if len(st)!=len(v) or not np.isfinite(st['w']).all() or np.any(st['w']<-.0001) or np.any(st['w']>1.0001) or not np.allclose(st['w'].sum(axis=1),1,atol=.003):raise ValueError('Invalid native skin weights')
    if np.any(st['i']<0) or np.any(st['i']%3):raise ValueError('Unsupported skin matrix register layout')
    slots=st['i']//3;ids=np.full(slots.shape,-1,dtype=np.int32)
    indices=decode(obj['indices'],'<u2');n=len(rg['bones'])
    palette=list(range(n)) if rg['send'] and n<=28 else []
    def update(p):
        nonlocal palette
        if not p:return
        if any(not 0<=i<n for i in p):raise ValueError('Skin palette references unavailable bone')
        # D3D sets only the prefix of palette registers. Preserve the tail.
        palette=list(p)+palette[len(p):]
    update(obj['bone_ids'])
    blocks=obj['blocks']
    if not blocks:raise ValueError('No native material palette blocks')
    for block in blocks:
        update(block.get('bone_palette',[]))
        used=np.unique(indices[block['start']:block['start']+block['triangles']*3])
        if len(used)==0:continue
        if not palette or np.any(slots[used]>=len(palette)):raise ValueError('Skin palette incomplete for material block')
        mapped=np.asarray(palette,dtype=np.int32)[slots[used]]
        prev=ids[used];active=st['w'][used]>1e-7
        if np.any((prev>=0)&(prev!=mapped)&active):raise ValueError('Vertex reused with conflicting material palettes')
        ids[used]=mapped
    # Unreferenced vertices never render; preserve their bind positions.
    unseen=np.any(ids<0,axis=1);ids[ids<0]=0
    return v,st['w'].astype(np.float64),ids,unseen
def get_file(catalog,rel,ext):
    p,row=catalog.resolve(rel)
    if row['protected'] or not rel.startswith('Client/Model/') or len(Path(rel).parts)!=3 or p.suffix.lower()!=ext or p.stat().st_size>16*1024*1024:raise ValueError('Select a canonical native model companion')
    return p,p.read_bytes()
def resolve_id(catalog,rel):
    with catalog.lock:
        matches=[x for x in catalog.byid if x.casefold()==rel.casefold()]
    if len(matches)!=1:raise ValueError('Native companion is missing or ambiguous')
    return matches[0]
def companion(catalog,rel):
    p,raw=get_file(catalog,rel,'.o3d')
    rid=str(Path(rel).with_suffix('.chr')).replace('\\','/')
    # Character-part naming follows ModelMng::MakePartsName and
    # MoverEquip::LoadElement. Restrict to the explicit male/female family.
    if p.stem.casefold().startswith(('part_m','part_f')):
        rid='Client/Model/mvr_'+('male' if p.stem.casefold().startswith('part_m') else 'female')+'.chr'
    try:
        rid=resolve_id(catalog,rid);rp,rr=get_file(catalog,rid,'.chr')
    except (ValueError,OSError):return p,raw,None,None
    return p,raw,rid,rr
def attachment_info(rg):
    return [{'name':x['name'],'bone':rg['bones'][x['bone']]['name'],'translation':x['local'][3,:3].tolist()} for x in rg['attachments']]
def list_clips(catalog,rel):
    p,raw,rid,rr=companion(catalog,rel);model=nm.parse(raw,p.name)
    rg=rig(rr) if rid else None;clips=[];rejected=[]
    if model['frames']:
        clips.append({'id':'@embedded','name':'Embedded model motion','frames':model['frames'],'speed':model['frame_advance'],'inverse_bind_differences':0})
        # A model with embedded object tracks has its own frame count.
        # Do not combine arbitrary external clip lengths with those tracks.
        return {'id':rel,'available':True,'rig_id':rid,'bones':model['bone_count'] or (len(rg['bones']) if rg else 0),'clips':clips,'rejected':rejected,'attachments':attachment_info(rg) if rg and not model['bone_count'] else [],'embedded':True}
    if not rid:return {'id':rel,'available':False,'clips':[],'rejected':[],'note':'No verified external CHR or embedded animation companion.'}
    prefix=Path(rid).stem.casefold()+'_'
    with catalog.lock:candidates=sorted((x for x in catalog.byid if x.casefold().startswith('client/model/'+prefix) and x.casefold().endswith('.ani') and x.count('/')==2),key=str.casefold)
    for aid in candidates:
        q=catalog.root/aid
        try:
            _,ar=get_file(catalog,aid,'.ani');d,_=clip(ar,rg)
            clips.append({'id':aid,'name':q.stem[len(prefix):],'frames':d['frames'],'speed':d['speed'],'inverse_bind_differences':d['inverse_bind_differences']})
        except (ValueError,OSError,KeyError) as e:rejected.append({'id':aid,'reason':str(e)[:120]})
    return {'id':rel,'available':bool(clips),'rig_id':rid,'bones':rg['meta']['bone_count'],'clips':clips,'rejected':rejected,'attachments':attachment_info(rg),'shared_character_rig':p.stem.casefold().startswith(('part_m','part_f'))}
def frame_track(raw,offset,frames):
    arr=np.frombuffer(raw,dtype='<f4',count=frames*7,offset=offset).astype(np.float64).reshape(frames,7)
    if not np.isfinite(arr).all() or not np.all(np.abs(np.sum(arr[:,:4]**2,axis=1)-1)<.03):raise ValueError('Invalid native embedded quaternion track')
    return arr
def embedded_rig(raw,d,external):
    if not d['frames']:raise ValueError('No embedded animation')
    if d['bone_count']:
        if len(d['embedded_nodes'])!=d['bone_count']:raise ValueError('Incomplete embedded bone data')
        bones=[];tracks=[]
        for i,b in enumerate(d['embedded_nodes']):
            base=np.asarray(d['base_bones'][i],dtype=np.float64).reshape(4,4);inv=np.asarray(d['inverse_bones'][i],dtype=np.float64).reshape(4,4)
            bones.append({'name':b['name'],'parent':b['parent'],'world':base,'inverse':inv})
            tracks.append(frame_track(raw,b['track_offset'],d['frames']) if b['animated'] else np.asarray(struct.unpack_from('<16f',raw,b['track_offset']),dtype=np.float64).reshape(4,4))
        return {'bones':bones,'send':d['send_vs'],'attachments':[]},tracks
    # Rigid embedded model tracks can coexist with an external CHR.
    # Use its bind pose only; do not guess a motion for that skeleton.
    if external:return external,[b['local'] for b in external['bones']]
    return {'bones':[],'send':False,'attachments':[]},[]
def bake(catalog,rel,animation,lod=0):
    p,raw,rid,rr=companion(catalog,rel);d=nm.parse(raw,p.name,True,lod,True)
    ar=None;rig_source='embedded';external=rig(rr) if rr is not None else None
    if animation=='@embedded':
        rg,tracks=embedded_rig(raw,d,external)
        meta={'frames':d['frames'],'speed':d['frame_advance'],'inverse_bind_differences':0}
        rig_source='embedded O3D' if d['bone_count'] else 'embedded object tracks'
    else:
        if not rid:raise ValueError('No verified external CHR skeleton')
        q,ar=get_file(catalog,animation,'.ani')
        if q.parent!=p.parent or not q.stem.casefold().startswith(Path(rid).stem.casefold()+'_'):raise ValueError('Animation must belong to the native companion rig')
        if d['frames'] or d['bone_count']:raise ValueError('Use embedded model animation for this mesh')
        rg=external;meta,tracks=clip(ar,rg);rig_source='shared character CHR' if p.stem.casefold().startswith(('part_m','part_f')) else 'companion CHR'
    objects=[x for x in d['objects'] if x['group']==lod];total=sum(x['vertex_count'] for x in objects)
    if not total:raise ValueError('No geometry in selected LOD')
    frame_cost=3*(total+len(rg['bones'])+len(rg['attachments']))
    if frame_cost>MAX_OUTPUT_FLOATS:raise ValueError('Model exceeds animation preview memory limit')
    stride=max(1,math.ceil(meta['frames']/MAX_FRAMES),math.ceil(meta['frames']*frame_cost/MAX_OUTPUT_FLOATS))
    frames=list(range(0,meta['frames'],stride))
    if frames[-1]!=meta['frames']-1 and (len(frames)+1)*frame_cost<=MAX_OUTPUT_FLOATS and len(frames)<MAX_FRAMES:frames.append(meta['frames']-1)
    bindings={i:skin_binding(x,rg) for i,x in enumerate(objects) if x['kind']=='skin'}
    object_tracks={i:frame_track(raw,x['object_track_offset'],meta['frames']) for i,x in enumerate(objects) if 'object_track_offset' in x}
    if not bindings and not object_tracks and not any(x['parent_type']==2 for x in objects):raise ValueError('No verified animated geometry in this model')
    arrays=[[] for _ in objects];joints=[];attachment_points=[]
    verts=[decode(o['vertices'],'<f4').reshape(-1,5) for o in objects]
    homogeneous=[np.column_stack((v[:,:3],np.ones(len(v)))) for v in verts]
    for frame in frames:
        world=pose(rg,tracks,frame)
        skin=np.asarray([b['inverse']@w for b,w in zip(rg['bones'],world)])
        joints.append([w[3,:3].tolist() for w in world])
        attachment_points.append([(a['local']@world[a['bone']])[3,:3].tolist() for a in rg['attachments']])
        transforms=[]
        for i,obj in enumerate(objects):
            track=object_tracks.get(i);m=rotation(track[frame,:4],track[frame,4:]) if track is not None else np.asarray(obj['local_matrix']).reshape(4,4)
            if obj['parent']>=0:
                if obj['parent_type']==0:m=m@transforms[obj['parent']]
                elif obj['parent_type']==2:
                    if obj['parent']>=len(world):raise ValueError('Rigid object references unavailable rig bone')
                    m=m@world[obj['parent']]
            transforms.append(m);h=homogeneous[i]
            if i in bindings:
                v,w,ids,unseen=bindings[i]
                a=np.einsum('vi,vij->vj',h,skin[ids[:,0]])[:,:3];b=np.einsum('vi,vij->vj',h,skin[ids[:,1]])[:,:3]
                xyz=a*w[:,0,None]+b*w[:,1,None];xyz[unseen]=v[unseen,:3]
            else:xyz=(h@m)[:,:3]
            if not np.isfinite(xyz).all() or np.any(np.abs(xyz)>1e6):raise ValueError('Unbounded deformed geometry')
            arrays[i].append(xyz)
    return {'id':rel,'animation':animation,'model_sha256':sha(raw),'rig_sha256':sha(rr) if rr is not None else None,'animation_sha256':sha(ar) if ar is not None else sha(raw),'native_frames':meta['frames'],'frames':frames,'stride':stride,'speed':meta['speed'],'inverse_bind_differences':meta['inverse_bind_differences'],'rig_source':rig_source,
            'objects':[{'index':obj['index'],'vertex_count':obj['vertex_count'],'positions':encode(arr)} for obj,arr in zip(objects,arrays)],
            'bones':[{'name':b['name'],'parent':b['parent']} for b in rg['bones']],'joint_positions':encode(joints),'attachments':[{'name':x['name'],'bone':x['bone']} for x in rg['attachments']],'attachment_positions':encode(attachment_points),
            'preview_note':'Sampled native integer poses with embedded rigid tracks and two-weight skinning. No motion transitions, root path playback, character composition or exact Direct3D parity.'}
