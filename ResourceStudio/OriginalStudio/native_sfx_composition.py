"""Source-backed effect asset retargeting, billboard creation and same-version merge.

Original's GetTextureName, OldLoad/Load/Load2/LoadVersioned and
CSfxPartMesh loader establish the native filename and part formats.
All new dependencies are pinned; untouched part payloads are retained.
"""
from __future__ import annotations
import io,re,struct,math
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

# The native constructor has zero-sized, non-emitting particles. Studio's
# independently authored starter values are intentionally visible; the user
# supplies the emission and transform fields. Optional modern repeat/rotation
# fields default to the native constructor's exact zero/false values.
NEW_COMMON={'operation','kind','asset','frames','texture_loop','start','duration','label','bill_type','alpha_type','scale'}
CUSTOM_POINTS=(2,3,4,5,6,9,10,12,15,18,20,30,36,45,60)
def real(v,lo,hi,label):
    need(type(v) in (int,float) and math.isfinite(v) and lo<=v<=hi,'Invalid '+label)
    return float(v)

def fresh_part(root,version,op,dep):
    kind=op.get('kind')
    need(kind in KINDS,'Unknown new native part type')
    extra={'particle'} if kind=='Particle' else {'points'} if kind=='Custom mesh' else set()
    need(set(op)==NEW_COMMON|extra,'Invalid fresh native part fields')
    name=op['asset'];frames=integer(op['frames'],1,64);loop=integer(op['texture_loop'],1,65535)
    start=integer(op['start'],1 if kind=='Particle' else 0,65534);duration=integer(op['duration'],1,65535-start)
    modern=version in ('SFX0.2','SFX0.3')
    label=op['label']
    need(isinstance(label,str) and (label=='' or re.fullmatch(r'[A-Za-z0-9_ .()-]{1,80}',label) is not None),'Invalid new part name')
    need(modern or label=='','Legacy SFX couples the part name to the asset filename')
    if version=='legacy' or kind=='Mesh':need(frames==loop==1,'Legacy or mesh part requires one texture frame and loop')
    if frames==1:need(loop==1,'Single-image part requires loop 1')
    bill=integer(op['bill_type'],1,4);alpha=integer(op['alpha_type'],1,2)
    scale=op['scale']
    need(isinstance(scale,list) and len(scale)==3,'Expected three key scale values')
    scale=[real(v,.01,100,'initial key scale') for v in scale]
    if kind=='Particle':need(scale==[1.,1.,1.],'Particle size is set by emitter scale, not key scale')
    assets(root,kind,name,frames,dep)
    if kind=='Mesh':
        _,raw=native_file(root,'Client/Model/'+name);d=nm.parse(raw,name)
        need(d['frames']==d['bone_count']==d['event_points']==0 and
             all(o['kind']=='normal' and not o['physique'] and not o['bone_ids'] and o['parent_type']!=2 for o in d['objects']),
             'New mesh parts require a static non-rigged O3D without embedded motion/events')
        need(any(o['group']==0 and o['index_count'] for o in d['objects']),'New mesh part has no native LOD0 geometry')
    out=struct.pack('<i',KINDS.index(kind)+1)
    out+=name_field((label or 'Studio '+kind) if modern else name)
    if modern:out+=name_field(name)
    if version!='legacy':out+=struct.pack('<HH',frames,loop)
    if modern:out+=struct.pack('<i',1)
    out+=struct.pack('<ii',bill,alpha)
    peak=0;details={}
    if kind=='Particle':
        p=op['particle']
        need(isinstance(p,dict) and set(p)==set(fx.PARTICLE_SHORTS+fx.PARTICLE_BASE_FLOATS),'New particle requires all base emitter fields')
        interval=integer(p['create_interval'],0,65535);count=integer(p['create_count'],1,256)
        life=integer(p['disappear_frames'],1,min(duration,600))
        appear=integer(p['appear_frames'],0,life-1);keep=integer(p['keep_frames'],appear,life-1)
        # Births are restricted to start..end-lifetime. Native Process
        # increments its frame before spawning, so new emitters start >=1.
        peak=count if not interval else count*min((duration-life)//interval+1,(life+interval-1)//interval)
        need(peak<=2000,'New emitter exceeds 2000 simultaneously alive particles')
        q={}
        for k in fx.PARTICLE_BASE_FLOATS:
            if k.startswith('position_variance'):lo,hi=0,100
            elif k.startswith('velocity_'):lo,hi=-10,10
            elif k.startswith('acceleration_') or k.startswith('scale_speed_'):lo,hi=-1,1
            else:lo,hi=.01,100
            q[k]=real(p[k],lo,hi,k)
        need(q['velocity_y_low']<=q['velocity_y_high'] and q['velocity_xz_low']<=q['velocity_xz_high'],'Particle velocity low must not exceed high')
        # Check float32 endpoint size (linear evolution) to avoid a
        # negative/zero size or an oversized live sprite.
        q={k:struct.unpack('<f',struct.pack('<f',v))[0] for k,v in q.items()}
        for axis in 'xyz':
            end=q['scale_'+axis]+q['scale_speed_'+axis]*(life-1)
            need(.001<=end<=1000,'Particle scale becomes invalid during its lifetime')
        out+=struct.pack('<5H15f',interval,count,appear,keep,life,*[q[k] for k in fx.PARTICLE_BASE_FLOATS])
        if modern:
            out+=struct.pack('<9fi',*([0.]*9),0)
            if version=='SFX0.3':out+=struct.pack('<i',0)
            out+=struct.pack('<12f',*([0.]*12))
        details={'particle_lifetime':life,'maximum_alive_particles':peak,'emission_count':count,'emission_interval':interval,'emitter':{**{k:p[k] for k in fx.PARTICLE_SHORTS},**q}}
    # Custom geometry's position_rotation is actually UV control.
    # Original AddKeyFrame initializes V end to 1 for custom meshes.
    uv_or_rotation=[0.,0.,1.] if kind=='Custom mesh' else [0.,0.,0.]
    def key(frame,a):
        return struct.pack('<H12fi',frame,0.,0.,0.,*uv_or_rotation,*scale,0.,0.,0.,a)
    out+=struct.pack('<i',2)+key(start,255)+key(start+duration,0)
    if kind=='Custom mesh':
        points=integer(op['points'],2,64)
        # Native 360/(points*2) is integer arithmetic; use exact divisors
        # so the authored cylinder closes rather than leaving a seam.
        need(points in CUSTOM_POINTS,'Choose a custom mesh point count that closes its native integer-angle cylinder')
        out+=struct.pack('<i',points);details={'points':points,'top_radius':scale[0],'height':scale[1],'bottom_radius':scale[2]}
    return out,{'kind':kind,'asset':name,'frames':frames,'texture_loop':loop,'start':start,'duration':duration,
                'label':(label or 'Studio '+kind) if modern else name,'bill_type':bill,'alpha_type':alpha,'scale':scale,**details},peak

def compose(root,rel,raw,operations):
    d=fx.sfx(raw);version=d['format']
    need(isinstance(operations,list) and 1<=len(operations)<=64 and all(isinstance(o,dict) for o in operations),'Choose one to 64 composition operations')
    parts=d['parts'];retargeted={};appended=[];dep=Pins();summary=[];merged=set();new_particle_peak=0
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
        elif kind=='create_native_part':
            b,details,peak=fresh_part(root,version,op,dep)
            new_particle_peak+=peak
            need(new_particle_peak<=4000,'New particle parts exceed combined 4000-particle peak budget')
            appended.append(b);summary.append({'record':'New '+op['kind'].lower(),'field':'Part created','before':None,'after':details})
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
                'retargeted_parts':len(retargeted),'appended_parts':len(appended),'new_particle_peak_bound':new_particle_peak,'dependencies':dict(sorted(dep.items())),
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
