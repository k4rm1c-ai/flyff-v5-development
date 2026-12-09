"""Conservative topology-changing replacement of one existing static O3D object.

OBJ coordinates are object-local (right-handed); no live writes. The initial
supported subset is a positive, well-conditioned affine root transform with contiguous supported static material blocks.
Retain the original material bytes, identity, other LODs and collision.
"""
from __future__ import annotations
import struct
import numpy as np
import native_model as nm
import native_model_create as create
import native_model_geometry as affine

def need(ok,msg):
    if not ok:
        raise ValueError(msg)

def world_bounds(target,g,old_bounds):
    # D3D row-vector convention; OBJ vertices have already been converted
    # to native object-local coordinates. Preserve the matrix exactly.
    m=np.asarray(target['local_matrix'],dtype=np.float64).reshape(4,4)
    need(np.isfinite(m).all() and np.array_equal(m[:,3],[0,0,0,1]),
         'Replacement requires a finite affine root matrix')
    linear=m[:3,:3]
    singular=np.linalg.svd(linear,compute_uv=False)
    need(singular[-1]>=1e-6 and singular[0]<=10000 and singular[0]/singular[-1]<=1e5
         and np.linalg.det(linear)>0,'Singular, reflected or ill-conditioned root matrix')
    world=g['original'].astype(np.float64)@linear+m[3,:3]
    need(np.isfinite(world).all() and np.max(np.abs(world))<=100000,
         'Replacement model-space vertices exceed review bounds')
    # Reject float32 world-space triangle collapse, including translation
    # cancellation at large coordinates.
    indexed=world.astype('<f4')[g['mapping']].astype(np.float64)
    tri=indexed[g['indices'].reshape(-1,3)]
    area=np.linalg.norm(np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]),axis=1)
    need(np.all(area>0),'Float32 model-space transform collapses triangles')
    old=np.asarray(old_bounds,dtype=np.float64)
    need(np.isfinite(old).all() and np.all(old[:3]<=old[3:]),'Invalid original model bounds')
    lo=np.minimum(old[:3],world.min(axis=0));hi=np.maximum(old[3:],world.max(axis=0))
    a=lo.astype('<f4');b=hi.astype('<f4')
    a=np.where(a.astype(np.float64)>lo,np.nextafter(a,np.float32(-np.inf)),a)
    b=np.where(b.astype(np.float64)<hi,np.nextafter(b,np.float32(np.inf)),b)
    new=np.concatenate((a,b)).astype('<f4')
    # Preserve unchanged float32 bounds bit-for-bit (including signed zero).
    return np.where(new.astype(np.float64)==old,old.astype('<f4'),new).astype('<f4')

def patch(raw,filename,group,index,obj):
    before=nm.parse(raw,filename,edit_detail=True)
    need(type(group) is int and 0<=group<before['lod_groups'],'Invalid replacement LOD')
    need(type(index) is int and 0<=index<before['group_counts'][group],'Invalid replacement object')
    need(before['bone_count']==before['frames']==before['event_points']==0 and all(
        o['kind']=='normal' and not o['physique'] and not o['bone_ids'] and o['parent_type']!=2
        for o in before['objects']),'Only static non-rigged models without motion or events')
    target=next(o for o in before['objects'] if (o['group'],o['index'])==(group,index))
    need(target['parent']==-1,'Replacement currently requires a root object')
    need(not any(o['group']==group and o['parent']==index for o in before['objects']),
         'Replacement of parent objects requires additional native review')
    materials=target['materials'];blocks=target['blocks']
    need(1<=len(materials)==len(blocks)<=16,'Replacement requires one ordinary block per existing material')
    cursor=0
    for slot,b in enumerate(blocks):
        need(b['material']==slot and b['start']==cursor and b['triangles']>0,
             'Replacement requires ordered, contiguous complete material blocks')
        cursor+=3*b['triangles']
    need(cursor==target['index_count']==3*target['face_count'],
         'Replacement requires complete existing material coverage')
    need(target['flags'][1:]==(0,0) or target['flags'][1:]==[0,0],
         'Bump or rigid object replacement is unsupported')
    affine.positions(raw,target)
    a=target['edit_offsets']
    end_arrays=a['mapping']+2*target['vertex_count']
    material=materials[-1]
    block_count=material['name_offset']+4+material['name_length']
    need(struct.unpack_from('<i',raw,block_count)[0]==len(blocks),'Unexpected material block count')
    block=block_count+4
    # GameSource/Program/_Common/ModelGlobal.h and Object3D.h:
    # XE_2SIDE, XE_OPACITY and XE_SELF_ILLUMINATE use normal vertex data.
    # SetState in object3d.cpp treats opacity and self illumination as
    # mutually exclusive branches; do not admit ambiguous combinations.
    # Reflection, bump, specular, unknown flags and bone palettes stay protected.
    for slot in range(len(blocks)):
        effect,amount,bones,*palette=struct.unpack_from('<31i',raw,block+136*slot+12)
        need(effect in (0,2,4,6,8,12) and 0<=amount<=255 and bones==0 and not any(palette),
             'Special material effects or bone palettes require review')
    labels=['material_'+str(i) for i in range(len(materials))]
    g=create.parse_obj(obj,material_names=labels if len(labels)>1 else None)
    expected=create.materials_codec.blocks(g,len(labels)) if len(labels)>1 else [{'start':0,'triangles':g['triangles'],'material':0}]
    need([b['material'] for b in expected]==list(range(len(labels))),
         'Replacement must use every existing material slot')
    n,v=len(g['original']),len(g['indexed'])
    f,i=g['triangles'],len(g['indices'])
    # The old flags, reserved bytes, physique flag, material record and
    # all block fields other than primitive count are copied verbatim.
    counts=a['original']-16
    geometry=g['bounds'].tobytes()+raw[a['bounds']+24:counts]
    geometry+=struct.pack('<4i',n,v,f,i)
    geometry+=g['original'].tobytes()+g['indexed'].tobytes()+g['indices'].tobytes()+g['mapping'].tobytes()
    geometry+=raw[end_arrays:block]
    for slot,b in enumerate(expected):
        at=block+136*slot
        geometry+=struct.pack('<2i',b['start'],b['triangles'])+raw[at+8:at+136]
    start=a['bounds'];end=block+136*len(blocks)
    need(geometry!=raw[start:end],'No replacement changes')
    out=bytearray(raw[:start]+geometry+raw[end:])
    b=before['bounds_offset']
    new=world_bounds(target,g,before['bounds'])
    out[b:b+24]=new.tobytes()
    out=bytes(out)
    need(out!=raw,'No replacement changes')
    after=nm.parse(out,filename,edit_detail=True)
    for key in ('version','embedded_name','native_id','scroll','frame_advance','frames','event_points','bone_count','lod_groups','group_counts','motion_attributes'):
        need(before[key]==after[key],'Model metadata changed: '+key)
    replacement=next(o for o in after['objects'] if (o['group'],o['index'])==(group,index))
    create.verify_geometry(out,replacement,g)
    need(replacement['bounds']==g['bounds'].tolist(),'Replacement bounds mismatch')
    for key in ('kind','id','parent','parent_type','local_matrix','bone_ids','flags','physique'):
        need(replacement[key]==target[key],'Object metadata changed: '+key)
    need(replacement['blocks']==expected,'Replacement material coverage mismatch')
    last=replacement['materials'][-1]
    new_block=last['name_offset']+4+last['name_length']+4
    for slot in range(len(blocks)):
        old_at=block+136*slot
        new_at=new_block+136*slot
        need(out[new_at+8:new_at+136]==raw[old_at+8:old_at+136],
             'Original material block bytes changed')
    need(len(replacement['materials'])==len(materials),'Original material count changed')
    for m,old_m in zip(replacement['materials'],materials):
        need(out[m['offset']:m['name_offset']+4+m['name_length']]==raw[old_m['offset']:old_m['name_offset']+4+old_m['name_length']],
             'Original material bytes changed')
    # Prove every byte outside the intended object and model bounds
    # survives, even when the changed array lengths shift later offsets.
    restored=bytearray(out[:start]+raw[start:end]+out[start+len(geometry):])
    restored[b:b+24]=raw[b:b+24]
    need(bytes(restored)==raw,'Unrelated native bytes changed')
    return out,{'group':group,'index':index,'before_triangles':target['face_count'],
                'after_triangles':f,'collision_preserved':True,'other_native_bytes_preserved':True,
                'model_bounds':new.tolist(),'local_matrix_preserved':True,
                'material_slots':[{'label':label,'texture':m['texture'],'before_triangles':old['triangles'],'after_triangles':new['triangles']}
                                  for label,m,old,new in zip(labels,materials,blocks,expected)],
                'native_engine_verified':False,'review_only':True}

import hashlib, io, json, zipfile
import promotion as pm

def sha(raw):
    return hashlib.sha256(raw).hexdigest()

def plan(catalog,data):
    need(isinstance(data,dict) and set(data)=={'id','sha256','group','index','obj'},
         'Invalid replacement request')
    rel=data['id']
    need(isinstance(rel,str) and rel.startswith('Client/Model/'),'Select a canonical client model')
    p,raw=nm.source(catalog,rel)
    need(pm.safe(catalog.root,rel)==p,'Noncanonical model path')
    need(sha(raw)==data['sha256'],'Model changed; reopen')
    # Pin all known copies. Never generate a package over divergent mirrors.
    tail=rel[len('Client/'):]
    paths=[rel]
    for mirror in ('Server/Resource/'+tail,'Source/resource/'+tail):
        q=pm.check_chain(catalog.root,mirror,must_exist=False)
        if q.exists():
            need(mirror.startswith('Server/'),'Additional source copy requires native review')
            need(q.is_file() and q.stat().st_size==len(raw) and q.read_bytes()==raw,
                 'Native model copies differ')
            paths.append(mirror)
    out,meta=patch(raw,p.name,data['group'],data['index'],data['obj'])
    result={**meta,'format':'Original Studio native geometry replacement review v1',
            'id':rel,'source_sha256':sha(raw),'preview_sha256':sha(out),
            'obj_sha256':sha(data['obj'].encode('utf-8')),
            'files':[{'path':path,'before_sha256':sha(raw),'after_sha256':sha(out),
                      'before_bytes':len(raw),'after_bytes':len(out)} for path in paths],
            'runtime_modified':False,'direct_deployment':False,
            'note':'Review only. Original material and collision retained; verify LOD transitions, collision alignment and rendering in an isolated native environment before any installation.'}
    # Detect changes during encoding before returning a candidate.
    need(all(pm.safe(catalog.root,path).read_bytes()==raw for path in paths),
         'Model changed during review; reopen')
    result['review_sha256']=sha(json.dumps(result,sort_keys=True,separators=(',',':')).encode('utf-8'))
    return out,result

def preview(catalog,data):
    return plan(catalog,data)[1]

def archive(catalog,data):
    need(isinstance(data,dict) and 'review_sha256' in data,'Validate replacement first')
    intent={k:v for k,v in data.items() if k!='review_sha256'}
    out,meta=plan(catalog,intent)
    need(data['review_sha256']==meta['review_sha256'],'Replacement differs from validated preview')
    buf=io.BytesIO()
    with zipfile.ZipFile(buf,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=5) as z:
        for row in meta['files']:
            z.writestr('candidate/'+row['path'],out)
        z.writestr('manifest.json',json.dumps(meta,indent=2,ensure_ascii=True)+'\n')
        z.writestr('README.txt',meta['note']+'\nNo automatic deployment or registration is supported.\n')
    return buf.getvalue(),meta
