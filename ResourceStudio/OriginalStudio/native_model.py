'''Original O3D v20-v22 geometry and bounded material draft editor.
The format follows ValidateMeshResource, LoadObject and LoadGMObject in object3d.cpp.
Decoded vertices are preview geometry, not an animated native D3D rendering.
'''
from __future__ import annotations
import struct,math,base64,re,functools
from pathlib import Path
from native_motion_fx import Reader,number,int_bound
from native_world import pair
from native_ui import sha
import workspace as ws

ALIASES={**{f'part_fclosailor{i:02}hat.o3d':'part_fass01cap.o3d' for i in range(1,5)},'part_mclokorean01hat.o3d':'part_mass01cap.o3d'}
MAX=16*1024*1024
IDENTITY=[1.,0.,0.,0.,0.,1.,0.,0.,0.,0.,1.,0.,0.,0.,0.,1.]
def limit(n,max_,label):
    if not 0<=n<=max_:raise ValueError('Invalid '+label)
    return n
def matrix(r):return r.floats(16)
def packed(b):return base64.b64encode(b).decode('ascii')
def geom(r,kind,detail,rig_detail=False,export_detail=False,edit_detail=False):
    bounds_offset=r.i;bounds=r.floats(6);flags=r.get('3i');r.take(28)
    n,v,f,i=r.get('4i')
    limit(n,300000,'vertex count');limit(v,65536,'indexed vertex count');limit(f,300000,'face count');limit(i,900000,'index count')
    original_offset=r.i;r.take(n*12)
    stride=44 if kind==1 else 32
    indexed_offset=r.i;vertex_bytes=r.take(v*stride);index_bytes=r.take(i*2)
    mapping_offset=r.i;ids=r.get(str(v)+'H')
    indices=struct.unpack('<'+str(i)+'H',index_bytes)
    if any(x>=v for x in indices) or any(x>=n for x in ids):raise ValueError('Index outside native geometry')
    physique=r.integer()
    if physique:r.take(n*4)
    material_flag=r.integer();materials=[]
    if material_flag:
        count=r.integer() or 1;limit(count,16,'material count')
        for j in range(count):
            at=r.i;mat=r.floats(17);start=r.i;length=r.integer();limit(length,64,'texture reference length');name=r.take(length)
            if length and name[-1]!=0:raise ValueError('Unterminated texture name')
            materials.append({'index':j,'diffuse':mat[:4],'power':mat[16],'texture':name.split(b'\0',1)[0].decode('latin1'),'offset':at,'name_offset':start,'name_length':length})
    nblocks=limit(r.integer(),31,'material block count');blocks=[]
    for j in range(nblocks):
        b=r.get('34i');start,tri,tex=b[:3]
        if start<0 or tri<0 or start+tri*3>i or not 0<=b[5]<=28 or (material_flag and not 0<=tex<len(materials)):raise ValueError('Invalid material block')
        blocks.append({'start':start,'triangles':tri,'material':tex,**({'bone_palette':list(b[6:6+b[5]])} if rig_detail else {})})
    info={'kind':'skin' if kind else 'normal','vertex_count':v,'original_vertex_count':n,'face_count':f,'index_count':i,'bounds':bounds,'flags':flags,'physique':bool(physique),'materials':materials,'blocks':blocks}
    if edit_detail:info['edit_offsets']={'bounds':bounds_offset,'original':original_offset,'indexed':indexed_offset,'mapping':mapping_offset,'stride':stride}
    if detail:
        vertices=bytearray(v*20)
        for j in range(v):
            p=struct.unpack_from('<3f',vertex_bytes,j*stride);uv=struct.unpack_from('<2f',vertex_bytes,(j+1)*stride-8)
            if not all(math.isfinite(x) for x in (*p,*uv)):raise ValueError('Nonfinite preview vertex')
            struct.pack_into('<5f',vertices,j*20,*p,*uv)
        info['vertices']=packed(vertices);info['indices']=packed(index_bytes)
        if export_detail:
            normals=bytearray(v*12)
            for j in range(v):
                nrm=struct.unpack_from('<3f',vertex_bytes,j*stride+(24 if kind==1 else 12))
                if not all(math.isfinite(x) for x in nrm):raise ValueError('Nonfinite native normal')
                struct.pack_into('<3f',normals,j*12,*nrm)
            info['normals']=packed(normals)
        if rig_detail and kind==1:
            skin=bytearray(v*12)
            for j in range(v):skin[j*12:(j+1)*12]=vertex_bytes[j*stride+12:j*stride+24]
            info['skin_weights']=packed(skin)
    return info
def embedded_motion(r,bones,frames,detail=False):
    nodes=[]
    for i in range(bones):
        name=r.text(31,False);r.take(128);parent=r.integer()
        if not -1<=parent<i:raise ValueError('Invalid embedded skeleton parent')
        if detail:nodes.append({'name':name,'parent':parent})
    pool=limit(r.integer(),len(r.raw)//28,'motion pool');used=0
    for i in range(bones):
        animated=r.integer();offset=r.i
        if animated==1:r.take(frames*28);used+=frames
        elif animated==0:r.take(64)
        else:raise ValueError('Invalid embedded motion track')
        if detail:nodes[i].update(animated=bool(animated),track_offset=offset)
    if pool!=used:raise ValueError('Embedded motion pool mismatch')
    return nodes
def parse(raw,filename,detail=False,lod_view=0,rig_detail=False,export_detail=False,edit_detail=False):
    if not 96<=len(raw)<=MAX:raise ValueError('Mesh size outside preview limit')
    r=Reader(raw);n=r.get('B')[0];limit(n,63,'mesh name length')
    embedded=bytes(x^0xcd for x in r.take(n)).decode('ascii')
    name=Path(filename).name.casefold()
    if not n or (embedded.casefold()!=name and ALIASES.get(name)!=embedded.casefold()):raise ValueError('Mesh name differs from native loader contract')
    version,id=r.get('iI')
    if version not in (20,21,22):raise ValueError('Unsupported O3D version')
    r.take(24+(24 if version>=22 else 0));scroll_offset=r.i;scroll=r.floats(2);r.take(16);bounds_offset=r.i;bounds=r.floats(6);speed=r.floats(1)[0]
    if any(bounds[i]>bounds[i+3] for i in range(3)):raise ValueError('Inverted model bounds')
    frames,events=r.get('ii');limit(frames,20000,'embedded frame count');limit(events,8,'event count');r.take(events*12)
    coll=r.integer();collision=geom(r,0,detail,export_detail=export_detail,edit_detail=edit_detail) if coll else None
    lod,bones=r.get('ii');limit(bones,1024,'mesh bone count')
    embedded_nodes=[];inverse=[];send_vs=False
    if bones:
        base=[matrix(r) for _ in range(bones)]
        if rig_detail:inverse=[matrix(r) for _ in range(bones)]
        else:r.take(64*bones)
        if frames:embedded_nodes=embedded_motion(r,bones,frames,rig_detail)
        send_vs=bool(r.integer())
    else:base=[]
    pool=limit(r.integer(),4096,'object pool');groups=3 if lod else 1;limit(lod_view,groups-1,'LOD')
    objects=[];total=0;counts=[]
    for g in range(groups):
        count=limit(r.integer(),pool-total,'group count');counts.append(count);total+=count
        for i in range(count):
            kind,nb=r.get('Ii');kind&=65535
            if kind not in (0,1):raise ValueError('Unknown mesh object kind')
            limit(nb,28,'used bone count');ids=r.get(str(nb)+'i');oid,parent=r.get('ii');ptype=r.integer() if parent!=-1 else -1
            if parent<-1 or (parent!=-1 and (ptype not in (0,2) or ptype==0 and parent>=i)):raise ValueError('Invalid object hierarchy')
            local=matrix(r);d=geom(r,kind,detail and g==lod_view,rig_detail and g==lod_view,export_detail and g==lod_view,edit_detail)
            d.update(group=g,index=i,id=oid,parent=parent,parent_type=ptype,local_matrix=local,bone_ids=list(ids))
            if kind==0 and frames:
                animated=r.integer()
                if animated:
                    if rig_detail and g==lod_view:d['object_track_offset']=r.i
                    r.take(frames*28)
            objects.append(d)
    if total!=pool:raise ValueError('Object pool mismatch')
    attr_count=0
    if version>=21 and r.i<len(raw):
        attrs=limit(r.integer(),20000,'motion attribute count')
        if attrs==frames:r.take(frames*12);attr_count=attrs
    r.done()
    return {'format':'O3D v'+str(version),'version':version,'embedded_name':embedded,'native_id':id,'bounds':bounds,'scroll':scroll,'scroll_offset':scroll_offset,'frame_advance':speed,'frames':frames,'event_points':events,'motion_attributes':attr_count,'bone_count':bones,'lod_groups':groups,'group_counts':counts,'collision':collision,'objects':objects,'base_bones':base if detail else [],'parsed_bytes':len(raw),**({'bounds_offset':bounds_offset} if edit_detail else {}),**({'embedded_nodes':embedded_nodes,'inverse_bones':inverse,'send_vs':send_vs} if rig_detail else {}),'preview_note':'Native bind geometry. Skin deformation, embedded motion and D3D effects are not reproduced by this viewer.'}
def source(catalog,rel):
    p,row=catalog.resolve(rel)
    if row['protected'] or not rel.startswith('Client/') or p.suffix.lower()!='.o3d' or p.stat().st_size>MAX:raise ValueError('Select a canonical client O3D file')
    return p,p.read_bytes()
def inspect(catalog,rel,lod=0):
    p,b=source(catalog,rel);return {'id':rel,'sha256':sha(b),**parse(b,p.name,True,lod)}
def patch(raw,filename,changes,texture_check):
    d=parse(raw,filename);out=bytearray(raw)
    if not isinstance(changes,dict) or not changes or set(changes)-{'scroll','materials'}:raise ValueError('Unsupported model edit')
    if 'scroll' in changes:
        v=changes['scroll']
        if not isinstance(v,list) or len(v)!=2:raise ValueError('Expected U/V scroll values')
        struct.pack_into('<2f',out,d['scroll_offset'],*[number(x,-100,100) for x in v])
    edits=changes.get('materials',[])
    if not isinstance(edits,list) or len(edits)>128:raise ValueError('Too many material edits')
    replacements=[];seen=set()
    for edit in edits:
        if not isinstance(edit,dict) or set(edit)!={'object','material','fields'}:raise ValueError('Invalid material edit')
        i=int_bound(edit['object'],0,len(d['objects'])-1);obj=d['objects'][i];j=int_bound(edit['material'],0,len(obj['materials'])-1);m=obj['materials'][j];f=edit['fields']
        if (i,j) in seen or not isinstance(f,dict) or not f or set(f)-{'diffuse','power','texture'}:raise ValueError('Repeated or unsupported material edit')
        seen.add((i,j))
        if 'diffuse' in f:
            v=f['diffuse']
            if not isinstance(v,list) or len(v)!=4:raise ValueError('Expected RGBA')
            struct.pack_into('<4f',out,m['offset'],*[number(x,0,1) for x in v])
        if 'power' in f:struct.pack_into('<f',out,m['offset']+64,number(f['power'],0,128))
        if 'texture' in f:
            name=f['texture']
            if not isinstance(name,str) or not re.fullmatch(r'[A-Za-z0-9_(). -]{1,59}\.(?:dds|tga|bmp|png|jpg)',name,re.I) or not texture_check(name):raise ValueError('Select an existing native model texture name')
            data=name.encode('ascii')+b'\0';limit(len(data),64,'texture filename');at=m['name_offset'];replacements.append((at,at+4+m['name_length'],struct.pack('<i',len(data))+data))
    for a,b,v in sorted(replacements,reverse=True):out[a:b]=v
    if out==raw:raise ValueError('No material or scroll changes')
    e=parse(bytes(out),filename)
    for key in ('version','native_id','bounds','frames','event_points','motion_attributes','bone_count','lod_groups','group_counts'):
        if e[key]!=d[key]:raise ValueError('Model structure changed unexpectedly')
    for a,b in zip(d['objects'],e['objects']):
        if any(a[k]!=b[k] for k in ('id','kind','vertex_count','index_count','face_count','bone_ids','local_matrix','blocks','parent','parent_type')):raise ValueError('Mesh geometry changed unexpectedly')
    return bytes(out),{'format':d['format'],'materials_edited':len(seen),'geometry_preserved':True,'collision_preserved':True,'native_engine_verified':False}
def draft(catalog,data,*,drafts=None):
    rel=data.get('id');p,raw=source(catalog,rel)
    if sha(raw)!=data.get('sha256'):raise ValueError('Model changed; reopen')
    texture_dir=catalog.root/'Client/Model/Texture'
    def check(name):
        q=texture_dir/name
        return q.is_file() and not q.is_symlink() and not ws.is_reparse(q) and q.resolve().is_relative_to(texture_dir.resolve())
    b,meta=patch(raw,p.name,data.get('changes'),check)
    paths=pair(catalog.root,rel,raw,required=False)
    return ws.export_bundle([(q,raw,b) for q in paths],'Native model material draft',{**meta,'replay_v1':{'id':rel,'sha256':sha(raw),'changes':data['changes']}},drafts=drafts)
