"""Shared character rig composition, bounded pose preview, and local quaternion transitions.

Native evidence: MoverEquip.cpp::LoadElement / SetParent, ModelObject.cpp::Render,
Bone.cpp::AnimateBone. No inventory eligibility, live state, or resource writes.
"""
from __future__ import annotations
import math,re
from pathlib import Path
import numpy as np
import native_rig_preview as nr
import native_model as nm
from native_ui import sha

BODY=('Head','Hair','Upper','Lower','Hand','Foot','Cap','Cloak')
ATTACH={'Sword':'Right hand','Left sword':'Left hand','Shield':'Shield','Knuckle':'Knuckle','Bow':'Left hand'}
MAX_VERTICES=18000
MAX_FLOATS=2000000
MAX_FRAMES=80

def need(ok,msg):
    if not ok:raise ValueError(msg)
def slot_for(rel,sex):
    name=Path(rel).stem.casefold()
    if name.startswith('part_'+sex[0]):
        if name.startswith('part_'+sex+'cloak'):return 'Cloak'
        for slot in BODY:
            if re.search(re.escape(slot.casefold())+r'\d*$',name):return slot
    if name.startswith(('item_weaswo','item_weaaxe')):return 'Sword'
    if name.startswith('item_armshi'):return 'Shield'
    if name.startswith('item_weaknu'):return 'Knuckle'
    if name.startswith('item_weabow'):return 'Bow'
    return None
def ids(catalog):
    with catalog.lock:
        return sorted((x for x in catalog.byid if x.casefold().startswith('client/model/') and x.count('/')==2),key=str.casefold)
def char_rig(catalog,sex):
    need(sex in ('male','female'),'Select male or female native rig')
    rid=nr.resolve_id(catalog,'Client/Model/mvr_'+sex+'.chr')
    _,raw=nr.get_file(catalog,rid,'.chr')
    return rid,raw,nr.rig(raw)
def choices(catalog,sex):
    rid,raw,rg=char_rig(catalog,sex)
    parts={k:[] for k in (*BODY,*ATTACH)}
    clips=[]
    for rel in ids(catalog):
        if rel.lower().endswith('.o3d'):
            slot=slot_for(rel,sex)
            if slot:
                parts[slot].append(rel)
                if slot=='Sword':parts['Left sword'].append(rel)
        elif rel.lower().endswith('.ani') and Path(rel).stem.casefold().startswith('mvr_'+sex+'_'):
            clips.append(rel)
    stem='Part_'+sex
    defaults={}
    for k,name in {'Head':stem+'Head01','Hair':stem+'Hair01','Upper':'Part_'+sex[0]+'Vag01Upper','Hand':'Part_'+sex[0]+'Vag01Hand','Foot':'Part_'+sex[0]+'Vag01Foot'}.items():
        defaults[k]=nr.resolve_id(catalog,'Client/Model/'+name+'.o3d')
        need(defaults[k] in parts[k],'Default native character part unavailable')
    default_clip=nr.resolve_id(catalog,'Client/Model/Mvr_'+sex+'_AtkStand-01.ani')
    return {'sex':sex,'rig':rid,'rig_sha256':sha(raw),'bones':len(rg['bones']),'parts':parts,'clips':clips,'defaults':defaults,'default_clip':default_clip,
            'attachments':nr.attachment_info(rg),'note':'Filename-classified candidates; exact mesh and rig validation occurs on preview. Choose visible parts manually. Not an inventory/equipment eligibility simulator.'}

def slerp(a,b,t):
    a=np.asarray(a,dtype=np.float64);b=np.asarray(b,dtype=np.float64)
    a=a/np.linalg.norm(a);b=b/np.linalg.norm(b)
    dot=float(np.dot(a,b))
    if dot<0:b=-b;dot=-dot
    dot=min(1,max(-1,dot))
    if dot>.9995:
        q=a+(b-a)*t;return q/np.linalg.norm(q)
    angle=math.acos(dot);den=math.sin(angle)
    return (math.sin((1-t)*angle)*a+math.sin(t*angle)*b)/den
def matrix_quaternion(mat):
    # Convert native row-vector rotation to the conventional column-vector
    # matrix for extraction. Reject non-rigid static matrices rather than
    # inventing scale/shear behavior.
    r=np.asarray(mat[:3,:3],dtype=np.float64).T
    need(np.isfinite(mat).all() and np.allclose(r@r.T,np.eye(3),atol=.003) and abs(np.linalg.det(r)-1)<.003 and np.allclose(mat[:,3],[0,0,0,1],atol=.003),'Non-rigid static bone; transition unsupported')
    trace=np.trace(r)
    if trace>0:
        s=math.sqrt(trace+1)*2;w=s/4;x=(r[2,1]-r[1,2])/s;y=(r[0,2]-r[2,0])/s;z=(r[1,0]-r[0,1])/s
    elif r[0,0]>r[1,1] and r[0,0]>r[2,2]:
        s=math.sqrt(1+r[0,0]-r[1,1]-r[2,2])*2;x=s/4;y=(r[0,1]+r[1,0])/s;z=(r[0,2]+r[2,0])/s;w=(r[2,1]-r[1,2])/s
    elif r[1,1]>r[2,2]:
        s=math.sqrt(1+r[1,1]-r[0,0]-r[2,2])*2;y=s/4;x=(r[0,1]+r[1,0])/s;z=(r[1,2]+r[2,1])/s;w=(r[0,2]-r[2,0])/s
    else:
        s=math.sqrt(1+r[2,2]-r[0,0]-r[1,1])*2;z=s/4;x=(r[0,2]+r[2,0])/s;y=(r[1,2]+r[2,1])/s;w=(r[1,0]-r[0,1])/s
    q=np.array([x,y,z,w]);return q/np.linalg.norm(q)
def local_sample(track,frame):
    if track.shape==(4,4):return matrix_quaternion(track),track[3,:3]
    i=int(frame);j=min(i+1,len(track)-1);t=frame-i
    return slerp(track[i,:4],track[j,:4],t),track[i,4:]*(1-t)+track[j,4:]*t
def blended_pose(rg,tracks,frame,old_tracks=None,old_frame=0,weight=1):
    if old_tracks is None and int(frame)==frame:return nr.pose(rg,tracks,int(frame))
    out=[]
    for i,(b,track) in enumerate(zip(rg['bones'],tracks)):
        q,p=local_sample(track,frame)
        if old_tracks is not None:
            oq,op=local_sample(old_tracks[i],old_frame)
            q=slerp(oq,q,weight);p=op*(1-weight)+p*weight
        m=nr.rotation(q,p);out.append(m@out[b['parent']] if b['parent']>=0 else m)
    return out
def read_clip(catalog,sex,rg,rel):
    need(isinstance(rel,str) and Path(rel).stem.casefold().startswith('mvr_'+sex+'_'),'Animation must match the selected character rig')
    _,raw=nr.get_file(catalog,rel,'.ani');meta,tracks=nr.clip(raw,rg)
    need(meta['frames']>0,'Empty native animation');return raw,meta,tracks
def mesh(catalog,sex,rg,slot,rel):
    need(slot in (*BODY,*ATTACH),'Unknown preview slot')
    expected='Sword' if slot=='Left sword' else slot
    need(slot_for(rel,sex)==expected,'Asset does not match selected rig/slot')
    p,raw=nr.get_file(catalog,rel,'.o3d')
    d=nm.parse(raw,p.name,True,0,True)
    need(not d['frames'] and not d['bone_count'],'Embedded animated or private-rig mesh unsupported in composition')
    objects=[o for o in d['objects'] if o['group']==0]
    need(objects and any(o['vertex_count'] for o in objects),'No geometry in selected part')
    attach=None
    if slot in ATTACH:
        attach=next((a for a in rg['attachments'] if a['name']==ATTACH[slot]),None)
        need(attach is not None,'Native equipment attachment unavailable')
        need(all(o['kind']=='normal' and o['parent_type']!=2 for o in objects),'Equipment needs an independent animated rig')
    else:
        need(all(o['kind']=='skin' or not o['vertex_count'] for o in objects),'Character part is not a verified shared-rig skin')
    result=[]
    for i,o in enumerate(objects):
        if not o['vertex_count']:continue
        v=nr.decode(o['vertices'],'<f4').reshape(-1,5)
        h=np.column_stack((v[:,:3],np.ones(len(v))))
        binding=nr.skin_binding(o,rg) if slot in BODY else None
        result.append({'obj':o,'slot':slot,'id':rel,'attach':attach,'binding':binding,'h':h,'vertices':v,'object_list':objects,'index':i})
    return raw,result
def bake(catalog,data):
    need(isinstance(data,dict) and set(data)=={'sex','parts','clip','previous','previous_frame'},'Invalid composition preview request')
    sex=data['sex'];rid,rr,rg=char_rig(catalog,sex)
    parts=data['parts'];need(isinstance(parts,dict) and 1<=len(parts)<=len(BODY)+len(ATTACH) and set(parts)<=set((*BODY,*ATTACH)) and all(isinstance(v,str) for v in parts.values()),'Invalid character slots')
    need(any(k in parts for k in BODY),'Select at least one character part')
    need(len(set(parts)&{'Sword','Knuckle','Bow'})<=1 and not ('Bow' in parts and ('Shield' in parts or 'Left sword' in parts)) and not ('Shield' in parts and 'Left sword' in parts),'Conflicting preview attachment slots')
    clip_raw,meta,tracks=read_clip(catalog,sex,rg,data['clip'])
    old_tracks=None;old_raw=None;old_frame=data['previous_frame']
    need(type(old_frame) is int and old_frame>=0,'Invalid previous animation frame')
    if data['previous'] is not None:
        old_raw,old_meta,old_tracks=read_clip(catalog,sex,rg,data['previous'])
        need(old_frame<old_meta['frames'],'Previous frame outside native animation')
    else:need(old_frame==0,'Previous frame needs a previous clip')
    sources={rid:sha(rr),data['clip']:sha(clip_raw)}
    if old_raw is not None:sources[data['previous']]=sha(old_raw)
    meshes=[]
    for slot,rel in parts.items():
        raw,objects=mesh(catalog,sex,rg,slot,rel);meshes.extend(objects);sources[rel]=sha(raw)
    total=sum(len(x['vertices']) for x in meshes)
    need(0<total<=MAX_VERTICES,'Composition exceeds geometry budget')
    cost=3*(total+len(rg['bones']))
    max_frames=min(MAX_FRAMES,MAX_FLOATS//cost)
    need(max_frames>=2,'Composition exceeds pose budget')
    # Native weight progression 0.05 per update, previous integer pose fixed.
    # The target advances one preview frame per step (not engine wall-clock).
    transition=21 if old_tracks is not None else 0
    need(max_frames>transition,'Composition exceeds transition pose budget')
    timeline=[]
    if transition:
        timeline=[(min(i,meta['frames']-1),i/20) for i in range(21)]
        start=min(20,meta['frames']-1)+1
    else:start=0
    remaining=max_frames-len(timeline)
    stride=max(1,math.ceil(max(0,meta['frames']-start)/remaining))
    timeline.extend((i,1.) for i in range(start,meta['frames'],stride))
    need(timeline,'No sampled pose')
    arrays=[[] for _ in meshes];joints=[]
    for frame,weight in timeline:
        world=blended_pose(rg,tracks,frame,old_tracks if weight<1 else None,old_frame,weight)
        skin=np.asarray([b['inverse']@w for b,w in zip(rg['bones'],world)])
        joints.append([w[3,:3] for w in world])
        for j,x in enumerate(meshes):
            h=x['h']
            if x['binding']:
                v,w,ii,unseen=x['binding']
                a=np.einsum('vi,vij->vj',h,skin[ii[:,0]])[:,:3];b=np.einsum('vi,vij->vj',h,skin[ii[:,1]])[:,:3]
                xyz=a*w[:,0,None]+b*w[:,1,None];xyz[unseen]=v[unseen,:3]
            else:
                matrices=[]
                for o in x['object_list']:
                    m=np.asarray(o['local_matrix']).reshape(4,4)
                    if o['parent']>=0:m=m@matrices[o['parent']]
                    matrices.append(m)
                attach=x['attach'];xyz=(h@matrices[x['index']]@attach['local']@world[attach['bone']])[:,:3]
            need(np.isfinite(xyz).all() and np.max(np.abs(xyz))<10000,'Invalid composed geometry')
            arrays[j].append(xyz)
    out=[]
    for j,(x,a) in enumerate(zip(meshes,arrays)):
        o=x['obj']
        out.append({'slot':x['slot'],'id':x['id'],'vertex_count':o['vertex_count'],'vertices':o['vertices'],'indices':o['indices'],'materials':o['materials'],'blocks':o['blocks'],'positions':nr.encode(a),'attachment':x['attach']['name'] if x['attach'] else None})
    return {'sex':sex,'clip':data['clip'],'previous':data['previous'],'sources':sources,'native_frames':meta['frames'],'timeline':[{'frame':f,'blend':w} for f,w in timeline],'transition_samples':transition,'vertices':total,'objects':out,'bones':[{'name':b['name'],'parent':b['parent']} for b in rg['bones']],'joint_positions':nr.encode(joints),
            'note':'Shared-rig skinning and native attachment transforms. Local quaternion transition preview; no root motion, exact engine timing, item eligibility, fashion hiding rules, or native shader parity.'}
