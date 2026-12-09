"""Topology-preserving Original V5 static geometry edits.

Only positive axis-aligned model-space affine transforms. Update both
native vertex arrays, transform existing normals, recompute edited object
bounds and conservatively expand the model bounds. Never edit topology,
local matrices, bone/animation records, UVs or materials.
"""
from __future__ import annotations
import math,struct
from pathlib import Path
import numpy as np
import native_model as nm,native_model_exchange as ex,workspace as ws,promotion as pm
from native_ui import sha

KIND='Native static geometry draft'
def need(ok,msg):
    if not ok:raise ValueError(msg)

def vector(v,lo,hi,label):
    need(isinstance(v,list) and len(v)==3 and all(type(x) in (float,int) and math.isfinite(x) and lo<=x<=hi for x in v),'Invalid '+label)
    return np.asarray(v,np.float64)

def settings(doc,changes):
    need(isinstance(changes,dict) and set(changes)=={'scope','scale','translation'},'Invalid geometry edit')
    scope=changes['scope']
    need(scope in ('collision','all','all+collision') or type(scope) is int and 0<=scope<doc['lod_groups'],'Invalid native geometry scope')
    need(doc['bone_count']==doc['frames']==doc['event_points']==0 and all(o['kind']=='normal' and not o['physique'] and not o['bone_ids'] and o['parent_type']!=2 for o in doc['objects']),'Only static non-rigged models without embedded motion/events are supported')
    if scope in ('collision','all+collision'):need(doc['collision'] is not None,'No native collision mesh')
    s=vector(changes['scale'],.1,10,'positive XYZ scale (0.1-10)')
    t=vector(changes['translation'],-1000,1000,'XYZ translation (-1000 to 1000)')
    need(not (np.array_equal(s,[1,1,1]) and np.array_equal(t,[0,0,0])),'No geometry transform changes')
    return scope,s,t

def positions(raw,o):
    a=o['edit_offsets'];n=o['original_vertex_count'];v=o['vertex_count']
    need(a['stride']==32 and n>0 and v>0 and o['index_count']>0 and not o['physique'],'Unsupported or empty static vertex record')
    need(o['index_count']==3*o['face_count'],'Native triangle counts differ')
    original=np.frombuffer(raw,dtype='<f4',count=n*3,offset=a['original']).reshape(n,3)
    indexed=np.frombuffer(raw,dtype='<f4',count=v*8,offset=a['indexed']).reshape(v,8)
    ids=np.frombuffer(raw,dtype='<u2',count=v,offset=a['mapping'])
    need(np.isfinite(original).all() and np.isfinite(indexed).all(),'Nonfinite native geometry')
    need(np.array_equal(original[ids],indexed[:,:3]),'Original/indexed vertex mapping differs; geometry edit requires review')
    return original,indexed,ids

def selected(doc,scope):
    if scope=='collision':return [('Collision',doc['collision'],np.eye(4))]
    result=[]
    for group in range(doc['lod_groups']):
        if scope not in ('all','all+collision') and scope!=group:continue
        objs=[o for o in doc['objects'] if o['group']==group]
        for i,(o,m) in enumerate(zip(objs,ex.matrices(doc,objs))):
            if o['vertex_count'] and o['index_count']:result.append((f'LOD {group} / object {o["id"]}',o,m))
    need(result,'No editable native geometry in selected LOD')
    if scope=='all+collision':result.append(('Collision',doc['collision'],np.eye(4)))
    return result

def patch(raw,name,changes):
    d=nm.parse(raw,name,edit_detail=True)
    scope,s,t=settings(d,changes)
    targets=selected(d,scope)
    out=bytearray(raw);spans=[];rows=[]
    whole_min=np.asarray(d['bounds'][:3],np.float64);whole_max=np.asarray(d['bounds'][3:],np.float64)
    def write(at,data):
        data=bytes(data);need(0<=at<=len(out)-len(data),'Geometry write outside native record')
        if raw[at:at+len(data)]!=data:
            out[at:at+len(data)]=data;spans.append((at,len(data)))
    for label,o,m in targets:
        a=o['edit_offsets'];original,indexed,ids=positions(raw,o)
        linear=m[:3,:3];origin=m[3,:3]
        need(abs(np.linalg.det(linear))>1e-9,'Singular native object matrix')
        inv=np.linalg.inv(linear)
        # Convert global model-space scale/translation to this object's local
        # coordinates without touching its authored hierarchy or matrices.
        if s[0]==s[1]==s[2]:
            transform=np.eye(3)*s[0]
        else:transform=linear@np.diag(s)@inv
        offset=(origin*s+t-origin)@inv
        updated=(original.astype(np.float64)@transform+offset).astype('<f4')
        need(np.isfinite(updated).all() and np.max(np.abs(updated))<=100000,'Transformed native vertices exceed review bounds')
        updated_indexed=updated[ids]
        index_offset=a['indexed']+o['vertex_count']*a['stride']
        tri=np.frombuffer(raw,dtype='<u2',count=o['index_count'],offset=index_offset).reshape(-1,3)
        def area(p):
            q=p.astype(np.float64)[tri]
            return np.linalg.norm(np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]),axis=1)
        old_area=area(indexed[:,:3]);new_area=area(updated_indexed)
        need(not np.any((old_area>0)&(new_area==0)),'Float32 transform collapses native triangles')
        world=updated.astype(np.float64)@linear+origin
        need(np.isfinite(world).all() and np.max(np.abs(world))<=100000,'Transformed model-space bounds exceed review limit')
        # Quantization must retain the shape in model space (no collapse).
        expected=(original.astype(np.float64)@linear+origin)*s+t
        need(np.allclose(world,expected,rtol=1e-6,atol=1e-5),'Float32 precision insufficient for this transform')
        local_bounds=np.concatenate((updated.min(axis=0),updated.max(axis=0))).astype('<f4')
        write(a['bounds'],local_bounds.tobytes());write(a['original'],updated.tobytes())
        normals=indexed[:,3:6]
        nn=normals
        if s[0]!=s[1] or s[1]!=s[2]:
            nd=normals.astype(np.float64)@np.linalg.inv(transform).T
            lengths=np.linalg.norm(nd,axis=1);old_lengths=np.linalg.norm(normals.astype(np.float64),axis=1)
            nonzero=old_lengths>1e-10
            need(np.all(lengths[nonzero]>1e-10),'Invalid transformed native normals')
            nd[nonzero]*=(old_lengths[nonzero]/lengths[nonzero])[:,None]
            nn=nd.astype('<f4')
            need(np.isfinite(nn).all(),'Invalid transformed native normals')
        # Preserve indexed UVs and all non-position attributes byte-for-byte.
        vb=indexed.copy();vb[:,:3]=updated_indexed;vb[:,3:6]=nn
        write(a['indexed'],vb.astype('<f4').tobytes())
        whole_min=np.minimum(whole_min,world.min(axis=0));whole_max=np.maximum(whole_max,world.max(axis=0))
        rows.append({'record':label,'before':{'bounds':o['bounds'],'vertices':o['vertex_count']},
                     'after':{'bounds':local_bounds.tolist(),'vertices':o['vertex_count'],'changed_indexed_positions':int(np.count_nonzero(np.any(updated_indexed!=indexed[:,:3],axis=1)))}})
    # Retain conservative original model bounds: changing just one LOD or
    # collision cannot shrink the culling envelope of untouched groups.
    lo=whole_min.astype('<f4');hi=whole_max.astype('<f4')
    lo=np.where(lo.astype(np.float64)>whole_min,np.nextafter(lo,np.float32(-np.inf)),lo).astype('<f4')
    hi=np.where(hi.astype(np.float64)<whole_max,np.nextafter(hi,np.float32(np.inf)),hi).astype('<f4')
    write(d['bounds_offset'],np.concatenate((lo,hi)).tobytes())
    result=bytes(out)
    need(result!=raw and any(r['after']['changed_indexed_positions'] for r in rows),'No representable native vertex changes')
    after=nm.parse(result,name,edit_detail=True)
    for k in ('version','embedded_name','native_id','frames','event_points','bone_count','lod_groups','group_counts','motion_attributes'):
        need(after[k]==d[k],'Native model structure changed')
    for a,b in zip(d['objects']+([d['collision']] if d['collision'] else []),after['objects']+([after['collision']] if after['collision'] else [])):
        for k in a:
            if k!='bounds':need(a[k]==b[k],'Unrelated native geometry metadata changed')
        if a['edit_offsets'] in [o['edit_offsets'] for _,o,_ in targets]:
            old,vi,ids=positions(raw,a);new,vj,ids2=positions(result,b)
            need(np.array_equal(ids,ids2) and np.array_equal(vi[:,6:],vj[:,6:]),'UVs or vertex mapping changed')
    restored=bytearray(result)
    for at,size in spans:restored[at:at+size]=raw[at:at+size]
    need(bytes(restored)==raw,'Unrelated model bytes changed')
    if after['bounds']!=d['bounds']:
        rows.append({'record':'Model','before':{'bounds':d['bounds']},'after':{'bounds':after['bounds']}})
    return result,{'scope':scope,'scale':s.tolist(),'translation':t.tolist(),'geometry_changes':rows,'updated_records':len(targets),
                   'topology_materials_uvs_hierarchy_preserved':True,'collision_edited':scope in ('collision','all+collision'),
                   'model_bounds_conservative':True,'native_engine_verified':False}

def source(catalog,data):
    need(isinstance(data,dict) and set(data)=={'id','sha256','changes'},'Invalid static geometry request')
    rel=data['id'];need(isinstance(rel,str) and rel.startswith('Client/Model/'),'Select a native client model')
    p,raw=nm.source(catalog,rel);need(pm.safe(catalog.root,rel)==p,'Noncanonical model path')
    need(sha(raw)==data['sha256'],'Model changed; reopen')
    return rel,p,raw

def preview(catalog,data):
    rel,p,raw=source(catalog,data);out,meta=patch(raw,p.name,data['changes'])
    return {**meta,'id':rel,'source_sha256':sha(raw),'preview_sha256':sha(out),'changes':data['changes'],
            'note':'Exact native transform preview. Collision, LOD transitions and gameplay rendering still require native QA.'}

def draft(catalog,data,*,drafts=None):
    rel,p,raw=source(catalog,data);out,meta=patch(raw,p.name,data['changes'])
    paths=pm.native_paths(catalog.root,KIND,rel)
    need(all(pm.safe(catalog.root,q).read_bytes()==raw for q in paths),'Native model copies differ')
    return ws.export_bundle([(q,raw,out) for q in paths],KIND,{**meta,'replay_v1':data},drafts=drafts)

def import_preview(catalog,data):
    need(isinstance(data,dict) and set(data)=={'id','sha256','scope','obj'},'Invalid OBJ transform import')
    rel=data['id'];p,raw=nm.source(catalog,rel);need(sha(raw)==data['sha256'],'Model changed; reopen')
    scope=data['scope'];need(scope=='collision' or type(scope) is int,'Choose one native LOD or collision for OBJ import')
    lod=0 if scope=='collision' else scope
    d=nm.parse(raw,p.name,True,lod,export_detail=True,edit_detail=True)
    # Verify supported target before accepting the imported vertices.
    settings(d,{'scope':scope,'scale':[1,1,1],'translation':[1,0,0]})
    need(isinstance(data['obj'],str) and len(data['obj'])<=ex.MAX_OBJ,'OBJ review limit is 4 MiB')
    collision=scope=='collision';objects=[d['collision']] if collision else [o for o in d['objects'] if o['group']==scope]
    reference,_,_=ex.obj_file(d,objects,'review.mtl',ex.TextureExport(catalog.root,False),collision)
    old,faces,_=ex.inspect_obj(reference)
    new,imported,_=ex.inspect_obj(data['obj'].encode('utf-8'))
    need(len(old)==len(new) and np.array_equal(faces,imported),'OBJ indexed topology differs; preserve vertex and face order')
    scales=[];offsets=[]
    for k in range(3):
        a,b=old[:,k],new[:,k];center=a-a.mean()
        if np.ptp(a)<1e-7:s=1.
        else:s=float(np.dot(center,b-b.mean())/np.dot(center,center))
        scales.append(round(s,7));offsets.append(round(float((b-a*scales[-1]).mean()),7))
    fit=old*np.asarray(scales)+np.asarray(offsets)
    error=float(np.max(np.abs(new-fit)))
    need(error<=max(1e-5,float(np.max(np.abs(new)))*1e-7),'OBJ contains non-affine deformation; only axis-aligned positive scale and translation supported')
    changes={'scope':scope,'scale':scales,'translation':[offsets[0],offsets[1],-offsets[2]]}
    result=preview(catalog,{'id':rel,'sha256':sha(raw),'changes':changes})
    # Check the actual encoded native result against the uploaded positions.
    out,_=patch(raw,p.name,changes);after=nm.parse(out,p.name,True,lod,export_detail=True)
    new_objects=[after['collision']] if collision else [o for o in after['objects'] if o['group']==scope]
    exported,_,_=ex.obj_file(after,new_objects,'review.mtl',ex.TextureExport(catalog.root,False),collision)
    check,fi,_=ex.inspect_obj(exported)
    need(np.array_equal(fi,imported) and np.allclose(check,new,rtol=1e-6,atol=1e-5),'Imported OBJ differs from encoded native transform')
    return {**result,'obj_sha256':sha(data['obj'].encode('utf-8')),'maximum_fit_error':error,'imported_positions':len(new),
            'note':'OBJ-derived positive XYZ scale/translation verified against exact native encoding. External UV, normal, material and rig edits are not imported.'}
