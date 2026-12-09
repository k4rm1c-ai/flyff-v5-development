"""Conservative topology-changing replacement of one existing static O3D object.

OBJ coordinates are object-local (right-handed); no live writes. The initial
supported subset is a root identity transform with one full material block.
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

def patch(raw,filename,group,index,obj):
    before=nm.parse(raw,filename,edit_detail=True)
    need(type(group) is int and 0<=group<before['lod_groups'],'Invalid replacement LOD')
    need(type(index) is int and 0<=index<before['group_counts'][group],'Invalid replacement object')
    need(before['bone_count']==before['frames']==before['event_points']==0 and all(
        o['kind']=='normal' and not o['physique'] and not o['bone_ids'] and o['parent_type']!=2
        for o in before['objects']),'Only static non-rigged models without motion or events')
    target=next(o for o in before['objects'] if (o['group'],o['index'])==(group,index))
    need(target['parent']==-1 and target['local_matrix']==nm.IDENTITY,
         'Replacement currently requires an identity root object')
    need(not any(o['group']==group and o['parent']==index for o in before['objects']),
         'Replacement of parent objects requires additional native review')
    need(len(target['materials'])==len(target['blocks'])==1 and
         target['blocks'][0]=={'start':0,'triangles':target['face_count'],'material':0},
         'Replacement requires one full existing material block')
    need(target['flags'][1:]==(0,0) or target['flags'][1:]==[0,0],
         'Bump or rigid object replacement is unsupported')
    affine.positions(raw,target)
    a=target['edit_offsets']
    end_arrays=a['mapping']+2*target['vertex_count']
    material=target['materials'][0]
    block_count=material['name_offset']+4+material['name_length']
    need(struct.unpack_from('<i',raw,block_count)[0]==1,'Unexpected material block count')
    block=block_count+4
    need(struct.unpack_from('<34i',raw,block)[3:]==(0,)*31,
         'Special material effects or bone palettes require review')
    g=create.parse_obj(obj)
    n,v=len(g['original']),len(g['indexed'])
    f,i=g['triangles'],len(g['indices'])
    # The old flags, reserved bytes, physique flag, material record and
    # all block fields other than primitive count are copied verbatim.
    counts=a['original']-16
    geometry=g['bounds'].tobytes()+raw[a['bounds']+24:counts]
    geometry+=struct.pack('<4i',n,v,f,i)
    geometry+=g['original'].tobytes()+g['indexed'].tobytes()+g['indices'].tobytes()+g['mapping'].tobytes()
    geometry+=raw[end_arrays:block+4]+struct.pack('<i',f)+raw[block+8:block+136]
    start=a['bounds'];end=block+136
    out=bytearray(raw[:start]+geometry+raw[end:])
    b=before['bounds_offset']
    old=np.asarray(before['bounds'],dtype='<f4')
    new=np.concatenate((np.minimum(old[:3],g['bounds'][:3]),np.maximum(old[3:],g['bounds'][3:]))).astype('<f4')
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
    need(replacement['blocks']==[{'start':0,'triangles':f,'material':0}],'Replacement material coverage mismatch')
    m=replacement['materials'][0]
    need(out[m['offset']:m['name_offset']+4+m['name_length']]==raw[material['offset']:block_count],
         'Original material bytes changed')
    # Prove every byte outside the intended object and model bounds
    # survives, even when the changed array lengths shift later offsets.
    restored=bytearray(out[:start]+raw[start:end]+out[start+len(geometry):])
    restored[b:b+24]=raw[b:b+24]
    need(bytes(restored)==raw,'Unrelated native bytes changed')
    return out,{'group':group,'index':index,'before_triangles':target['face_count'],
                'after_triangles':f,'collision_preserved':True,'other_native_bytes_preserved':True,
                'native_engine_verified':False,'review_only':True}
