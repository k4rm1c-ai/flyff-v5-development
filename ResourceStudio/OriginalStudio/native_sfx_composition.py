"""Source-backed effect asset retargeting, billboard creation and same-version merge.

Original's GetTextureName, OldLoad/Load/Load2/LoadVersioned and
CSfxPartMesh loader establish the native filename and part formats.
All new dependencies are pinned; untouched part payloads are retained.
"""
from __future__ import annotations
import io,re,struct
from pathlib import Path
from PIL import Image
import workspace as ws,promotion as pm,native_motion_fx as fx,native_model as nm
from native_ui import sha

KIND='Native effect composition draft'
MAX_BYTES=16*1024*1024
MAX_DEPS=256
MAX_DEP_BYTES=128*1024*1024

class Pins(dict):
    total_bytes=0
    def record(self,rel,raw):
        if rel not in self:
            need(len(self)<MAX_DEPS and self.total_bytes+len(raw)<=MAX_DEP_BYTES,'Effect dependency budget exceeded')
            self.total_bytes+=len(raw)
        self[rel]=sha(raw)

def record_pin(dep,rel,raw):
    if isinstance(dep,Pins):dep.record(rel,raw)
    else:dep[rel]=sha(raw)
NAME=re.compile(r'[A-Za-z0-9_(). -]{1,120}\.(?:dds|tga|bmp|png|jpg|o3d)',re.I|re.ASCII)
KINDS=('Billboard','Particle','Mesh','Custom mesh')

def need(ok,msg):
    if not ok:raise ValueError(msg)

def integer(v,lo,hi):
    need(type(v) is int and lo<=v<=hi,f'Expected integer {lo} to {hi}')
    return v

def native_file(root,rel):
    p=pm.safe(root,rel)
    need(0<p.stat().st_size<=MAX_BYTES,'Effect dependency exceeds size limit: '+rel)
    raw=p.read_bytes()
    need(0<len(raw)<=MAX_BYTES,'Effect dependency exceeds size limit')
    return p,raw

def effect(root,rel):
    need(isinstance(rel,str) and re.fullmatch(r'Client/SFX/[A-Za-z0-9_(). -]{1,120}\.sfx',rel,re.I|re.ASCII) is not None and rel.startswith('Client/SFX/'),'Select a canonical native SFX file')
    p,raw=native_file(root,rel)
    return raw,fx.sfx(raw)

def image_asset(root,rel,dep):
    if rel in dep:return
    p,raw=native_file(root,rel)
    try:
        with Image.open(io.BytesIO(raw)) as im:
            need(0<im.width*im.height<=8_000_000,'Invalid native texture size')
            im.verify()
    except (OSError,Image.DecompressionBombError) as e:raise ValueError('Texture could not be decoded: '+rel) from e
    record_pin(dep,rel,raw)

def assets(root,kind,name,frames,dep):
    need(kind in KINDS and isinstance(name,str) and NAME.fullmatch(name) is not None,'Choose an existing native asset filename')
    if kind=='Mesh':
        need(name.lower().endswith('.o3d'),'Mesh part requires an O3D model')
        rel='Client/Model/'+name
        if rel not in dep:
            p,raw=native_file(root,rel);d=nm.parse(raw,p.name)
            record_pin(dep,rel,raw)
            for o in d['objects']:
                for mat in o['materials']:
                    tex=mat['texture']
                    if not tex:continue
                    need(NAME.fullmatch(tex) and not tex.lower().endswith('.o3d'),'Unsupported native mesh texture reference')
                    image_asset(root,'Client/Model/Texture/'+tex,dep)
        return
    need(not name.lower().endswith('.o3d'),'Texture-based part requires an image')
    frames=integer(frames,1,64)
    if frames>1:
        m=re.fullmatch(r'(.+?)([0-9]{2})(\.[A-Za-z0-9]{3})',name)
        need(m is not None and int(m[2])+frames-1<=99,'Animated textures require a complete two-digit filename sequence')
        names=[m[1]+f'{int(m[2])+i:02d}'+m[3] for i in range(frames)]
    else:names=[name]
    for n in names:image_asset(root,'Client/SFX/Texture/'+n,dep)

def catalog(root=ws.ROOT):
    rows={}
    for key,folder,ext in [('textures','Client/SFX/Texture',{'.dds','.tga','.bmp','.png','.jpg'}),('meshes','Client/Model',{'.o3d'}),('effects','Client/SFX',{'.sfx'})]:
        p=pm.check_chain(root,folder,directory=True);names=[]
        for f in p.iterdir():
            if f.suffix.lower() not in ext or not f.is_file() or f.is_symlink() or ws.is_reparse(f):continue
            if key=='effects':
                if not re.fullmatch(r'[A-Za-z0-9_(). -]{1,120}\.sfx',f.name,re.I|re.ASCII):continue
            elif not NAME.fullmatch(f.name):continue
            if 0<f.stat().st_size<=MAX_BYTES:names.append(f.name)
        need(len(names)<=6000,'Native catalog exceeds review limit')
        rows[key]=sorted(names,key=str.casefold)
    return rows

def donor(root,rel):
    raw,d=effect(root,rel)
    return {'id':rel,'sha256':sha(raw),'format':d['format'],'parts':[{'index':p['index'],'kind':p['kind'],'name':p['name'],'texture':p['texture'],'keys':len(p['keys'])} for p in d['parts']]}

def text_field(payload,at):
    need(at+4<=len(payload),'Truncated native asset string')
    n=struct.unpack_from('<i',payload,at)[0];need(0<=n<=254 and at+4+n<=len(payload),'Invalid native asset string')
    return at+4+n

def name_field(s):
    b=s.encode('ascii');need(0<len(b)<=254,'Native string too long')
    return struct.pack('<i',len(b))+b

def payload(raw,p):
    return raw[p['part_offset']:p['part_end']]

def retarget(raw,p,version,name,frames):
    old=payload(raw,p);end=text_field(old,4);start=4
    if version in ('SFX0.2','SFX0.3'):start=end;end=text_field(old,start)
    # Old formats couple the part name to its resource. Modern formats
    # retain the independent authored name, replacing only the asset string.
    new=old[:start]+name_field(name)+old[end:]
    if version!='legacy' and p['kind']!='Mesh':
        at=start+4+len(name.encode('ascii'))
        new=new[:at]+struct.pack('<H',frames)+new[at+2:]
    return new

def new_billboard(version,name,frames,duration):
    part=struct.pack('<i',1)
    part+=name_field('Studio Billboard' if version in ('SFX0.2','SFX0.3') else name)
    if version in ('SFX0.2','SFX0.3'):part+=name_field(name)
    if version!='legacy':part+=struct.pack('<HH',frames,1)
    if version in ('SFX0.2','SFX0.3'):part+=struct.pack('<i',1)
    part+=struct.pack('<iii',1,1,2)
    def key(frame,alpha):
        return struct.pack('<H12fi',frame,0.,0.,0.,0.,0.,0.,1.,1.,1.,0.,0.,0.,alpha)
    return part+key(0,255)+key(duration,0)

def compose(root,rel,raw,operations):
    d=fx.sfx(raw);version=d['format']
    need(isinstance(operations,list) and 1<=len(operations)<=64 and all(isinstance(o,dict) for o in operations),'Choose one to 64 composition operations')
    parts=d['parts'];retargeted={};appended=[];dep=Pins();summary=[];merged=set()
    for op in operations:
        kind=op.get('operation')
        if kind=='retarget':
            need(set(op)=={'operation','part','asset','frames'},'Invalid asset retarget operation')
            i=integer(op['part'],0,len(parts)-1);p=parts[i];name=op['asset'];frames=integer(op['frames'],1,64)
            need(i not in retargeted,'Duplicate part retarget')
            need(p['kind']!='Mesh' or frames==1,'Mesh retarget has no texture sequence; choose one frame')
            need(version!='legacy' or frames==1,'Legacy effect has no animated texture sequence')
            assets(root,p['kind'],name,frames,dep)
            b=retarget(raw,p,version,name,frames)
            need(b!=payload(raw,p),'No asset change')
            retargeted[i]=b
            summary.append({'record':f'Part {i} / {p["kind"]}','field':'Asset reference','before':{'asset':p['texture'],'frames':p['texture_frames']},'after':{'asset':name,'frames':p['texture_frames'] if p['kind']=='Mesh' else frames}})
        elif kind=='create_billboard':
            need(set(op)=={'operation','asset','frames','duration'},'Invalid new billboard operation')
            name=op['asset'];frames=integer(op['frames'],1,64);duration=integer(op['duration'],1,65535)
            need(version!='legacy' or frames==1,'Legacy effect has no animated texture sequence')
            assets(root,'Billboard',name,frames,dep);appended.append(new_billboard(version,name,frames,duration))
            summary.append({'record':'New billboard','field':'Part created','before':None,'after':{'asset':name,'frames':frames,'duration':duration}})
        elif kind=='merge':
            need(set(op)=={'operation','source','source_sha256','parts'},'Invalid merge operation')
            donor_id=op['source'];need(isinstance(donor_id,str) and donor_id.casefold()!=rel.casefold(),'Select a different source effect')
            a,b=effect(root,donor_id)
            need(sha(a)==op['source_sha256'],'Source effect changed; reopen donor')
            need(b['format']==version,'Merge requires the same native SFX version')
            ids=op['parts']
            need(isinstance(ids,list) and 1<=len(ids)<=64 and all(type(i) is int and 0<=i<b['part_count'] for i in ids) and len(set(ids))==len(ids),'Choose 1 to 64 distinct source part IDs')
            record_pin(dep,donor_id,a)
            for i in ids:
                need((donor_id.casefold(),i) not in merged,'Source part already queued for merge');merged.add((donor_id.casefold(),i))
                p=b['parts'][i];assets(root,p['kind'],p['texture'],p['texture_frames'],dep)
                # Source part is copied exactly, including unknown reserved
                # bytes, authored names, emitter properties and keyframes.
                appended.append(payload(a,p))
                summary.append({'record':donor_id.rsplit('/',1)[-1]+f' / part {i}','field':'Part merged','before':None,'after':{'kind':p['kind'],'asset':p['texture'],'keyframes':len(p['keys'])}})
        else:raise ValueError('Unknown effect composition operation')
        need(len(dep)<=MAX_DEPS and len(parts)+len(appended)<=255,'Effect part or dependency count limit exceeded')
    expected=[retargeted.get(p['index'],payload(raw,p)) for p in parts]+appended
    head=8 if version!='legacy' else 0
    out=raw[:head]+struct.pack('<i',len(expected))+b''.join(expected)
    need(out!=raw and len(out)<=MAX_BYTES,'No effect composition changes or size limit exceeded')
    after=fx.sfx(out)
    need(after['format']==version and [payload(out,p) for p in after['parts']]==expected,'Native part round-trip failed')
    for i,p in enumerate(parts):
        q=after['parts'][i]
        if i in retargeted:
            # All non-reference fields and every authored key/particle byte
            # survive the variable-length string replacement.
            need(q['kind']==p['kind'] and out[q['key_count_offset']:q['part_end']]==raw[p['key_count_offset']:p['part_end']],'Retarget changed authored keys or custom geometry')
            if p['kind']=='Particle':need(out[q['particle_offset']:q['key_count_offset']]==raw[p['particle_offset']:p['key_count_offset']],'Retarget changed particle parameters')
    return out,{'format':version,'parts_before':len(parts),'parts_after':after['part_count'],'keyframes_after':after['key_count'],
                'retargeted_parts':len(retargeted),'appended_parts':len(appended),'dependencies':dict(sorted(dep.items())),
                'composition_changes':summary,'untouched_parts_preserved':True,'native_engine_verified':False}

def source(catalog,data):
    need(isinstance(data,dict) and set(data)=={'id','sha256','changes'},'Invalid effect composition request')
    rel=data['id'];raw,d=effect(catalog.root,rel)
    need(sha(raw)==data['sha256'],'Effect changed; reopen')
    return rel,raw

def preview(catalog,data):
    rel,raw=source(catalog,data)
    operations=data['changes'];out,meta=compose(catalog.root,rel,raw,operations)
    return {**meta,'id':rel,'source_sha256':sha(raw),'preview_sha256':sha(out),
            'changes':{'operations':operations,'dependencies':meta['dependencies']},
            'parts':[{'index':p['index'],'kind':p['kind'],'name':p['name'],'texture':p['texture'],'keys':len(p['keys'])} for p in fx.sfx(out)['parts']],
            'note':'Native record composition, not rendered playback. Existing unedited part references are preserved, not revalidated.'}

def draft(catalog,data,*,drafts=None):
    rel,raw=source(catalog,data);changes=data['changes']
    need(isinstance(changes,dict) and set(changes)=={'operations','dependencies'},'Use an exact validated composition preview')
    out,meta=compose(catalog.root,rel,raw,changes['operations'])
    need(changes['dependencies']==meta['dependencies'],'Effect asset dependencies changed; preview again')
    paths=pm.native_paths(catalog.root,KIND,rel)
    need(all(pm.safe(catalog.root,p).read_bytes()==raw for p in paths),'Native effect copies differ')
    return ws.export_bundle([(p,raw,out) for p in paths],KIND,{**meta,'replay_v1':data},drafts=drafts)

def dependencies(root,changes):
    need(isinstance(changes,dict) and set(changes)=={'operations','dependencies'} and isinstance(changes['dependencies'],dict) and len(changes['dependencies'])<=MAX_DEPS,'Invalid pinned composition dependencies')
    # Recovery stages only narrow effect/model/texture dependency paths.
    paths=[];total=0
    for rel,digest in changes['dependencies'].items():
        need(isinstance(rel,str) and isinstance(digest,str) and re.fullmatch(r'[0-9a-f]{64}',digest) is not None,'Invalid effect dependency')
        p=Path(rel)
        need(rel.startswith(('Client/SFX/','Client/Model/')) and str(p.parent).replace(chr(92),'/') in ('Client/SFX','Client/SFX/Texture','Client/Model','Client/Model/Texture') and not ws.restricted(rel),'Unsupported effect dependency path')
        _,raw=native_file(root,rel);total+=len(raw);need(total<=MAX_DEP_BYTES,'Effect dependency budget exceeded');need(sha(raw)==digest,'Pinned effect dependency changed')
        paths.append(rel)
    return sorted(paths)
