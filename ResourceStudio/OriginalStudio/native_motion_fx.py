'''Native ANI/CHR and SFX inspector and exact-field draft writers.
Contracts: Bone.cpp / Bone.h, Model.cpp, sfxbase.cpp. No guessed mesh conversion.
'''
from __future__ import annotations
import math,struct
from pathlib import Path
from native_ui import sha
from native_world import pair
import workspace as ws
class Reader:
    def __init__(self,raw):self.raw=raw;self.i=0
    def take(self,n):
        if n<0 or self.i+n>len(self.raw):raise ValueError('Truncated native asset')
        v=self.raw[self.i:self.i+n];self.i+=n;return v
    def get(self,fmt):return struct.unpack('<'+fmt,self.take(struct.calcsize('<'+fmt)))
    def integer(self):return self.get('i')[0]
    def floats(self,n):
        v=self.get(str(n)+'f')
        if not all(math.isfinite(x) for x in v):raise ValueError('Nonfinite native transform')
        return list(v)
    def text(self,limit=254,allow_empty=True):
        n=self.integer()
        if not int(not allow_empty)<=n<=limit:raise ValueError('Invalid native string length')
        return self.take(n).split(b'\0',1)[0].decode('latin1')
    def done(self):
        if self.i!=len(self.raw):raise ValueError('Unknown trailing native asset bytes')
def int_bound(v,lo,hi):
    if type(v) is not int or not lo<=v<=hi:raise ValueError('Integer outside supported bounds')
    return v
def number(v,lo=-10000,hi=10000):
    if type(v) not in (int,float) or not math.isfinite(v) or not lo<=v<=hi:raise ValueError('Invalid numeric transform')
    return v
def bone_rows(r,n,matrices):
    out=[]
    if not 1<=n<=1024:raise ValueError('Invalid native bone count')
    for i in range(n):
        name=r.text(31,False);m=r.floats(matrices*16);parent=r.integer()
        if not -1<=parent<i:raise ValueError('Invalid bone hierarchy')
        out.append({'name':name,'parent':parent,'local_translation':m[-4:-1]})
    return out
def motion(raw):
    r=Reader(raw);ver,id,speed=r.get('IIf')
    if ver!=10 or not math.isfinite(speed):raise ValueError('Unsupported native animation')
    r.take(32);n,frames,path=r.get('iii')
    if not 1<=frames<=20000 or path not in (0,1):raise ValueError('Invalid frame count or path')
    if path:r.floats(frames*3)
    bones=bone_rows(r,n,2);pool=r.integer()
    if not 0<=pool<=len(raw)//28:raise ValueError('Invalid native animation pool')
    used=0
    for b in bones:
        flag=r.integer()
        if flag==1:
            b['animated']=True;b['offset']=r.i
            r.floats(frames*7);used+=frames
        elif flag==0:b['animated']=False;b['local_translation']=r.floats(16)[12:15]
        else:raise ValueError('Invalid animation track type')
    if pool!=used:raise ValueError('Animation pool count mismatch')
    attrs=[]
    for i in range(frames):
        flags,sound,time=r.get('Iif')
        if not math.isfinite(time):raise ValueError('Invalid motion event frame')
        if flags:attrs.append({'frame':i,'flags':flags,'sound':sound,'exact_frame':time})
    events=r.integer()
    if not 0<=events<=4:raise ValueError('Invalid event count')
    r.floats(events*3);r.done()
    return {'format':'ANI v10','version':ver,'native_id':id,'speed':speed,'frames':frames,'bone_count':n,'path':bool(path),'bones':bones,'events':attrs,'event_points':events}
def skeleton(raw):
    r=Reader(raw);ver,id,n=r.get('III')
    if ver not in (4,5,6,7):raise ValueError('Unsupported native skeleton')
    bones=bone_rows(r,n,3);send_vs=r.integer()
    r.floats(48)
    count=0 if ver==4 else 4 if ver==5 else 8
    if count:r.floats(count*3);r.take(count*4)
    if ver==7:r.floats(16)
    r.done()
    return {'format':'CHR v'+str(ver),'native_id':id,'bone_count':n,'bones':bones,'event_points':count,'send_vs':send_vs}
def motion_key(raw,bone,frame):
    d=motion(raw);b=d['bones'][int_bound(bone,0,d['bone_count']-1)]
    frame=int_bound(frame,0,d['frames']-1)
    if not b['animated']:raise ValueError('Bone has no per-frame track')
    values=struct.unpack_from('<7f',raw,b['offset']+frame*28)
    return {'bone':bone,'frame':frame,'quaternion':values[:4],'translation':values[4:]}
def motion_patch(raw,changes):
    d=motion(raw);out=bytearray(raw)
    if not isinstance(changes,dict) or not changes or set(changes)-{'speed','keys'}:raise ValueError('Unsupported motion fields')
    if 'speed' in changes:
        speed=number(changes['speed'],0.01,10);struct.pack_into('<f',out,8,speed)
    keys=changes.get('keys',[])
    if not isinstance(keys,list) or len(keys)>200:raise ValueError('At most 200 animation key edits')
    seen=set()
    for k in keys:
        if not isinstance(k,dict) or not {'bone','frame'}<=set(k) or set(k)-{'bone','frame','translation','quaternion'} or not ({'translation','quaternion'}&set(k)):raise ValueError('Invalid animation key edit')
        b=int_bound(k['bone'],0,d['bone_count']-1);f=int_bound(k['frame'],0,d['frames']-1)
        if (b,f) in seen or not d['bones'][b]['animated']:raise ValueError('Unsupported or repeated animated key')
        seen.add((b,f));at=d['bones'][b]['offset']+28*f
        if 'translation' in k:
            v=k['translation']
            if not isinstance(v,list) or len(v)!=3:raise ValueError('Expected XYZ translation')
            struct.pack_into('<3f',out,at+16,*[number(x) for x in v])
        if 'quaternion' in k:
            q=k['quaternion']
            if not isinstance(q,list) or len(q)!=4:raise ValueError('Expected XYZW quaternion')
            q=[number(x,-1,1) for x in q]
            if abs(sum(x*x for x in q)-1)>.003:raise ValueError('Rotation quaternion must be unit length; normalize before saving')
            struct.pack_into('<4f',out,at,*q)
    if out==raw:raise ValueError('No animation changes')
    after=motion(bytes(out))
    for field in ('bone_count','frames','events','event_points','native_id','path','bones'):
        if after[field]!=d[field]:raise ValueError('Motion structure changed')
    return bytes(out),{'format':'ANI v10','edited_keys':len(keys),'motion_events_preserved':True,'native_engine_verified':False}
def sfx(raw):
    r=Reader(raw);ver='legacy'
    if raw[:3]==b'SFX':
        magic=r.take(8)[:6]
        if magic not in (b'SFX0.1',b'SFX0.2',b'SFX0.3'):raise ValueError('Unsupported SFX version')
        ver=magic.decode('ascii')
    count=r.integer()
    if not 0<=count<=255:raise ValueError('Invalid SFX part count')
    parts=[]
    for i in range(count):
        part_start=r.i
        kind=r.integer()
        if kind not in (1,2,3,4):raise ValueError('Unknown native SFX part kind')
        name=r.text();texture=r.text() if ver in ('SFX0.2','SFX0.3') else name
        frames,loop=(1,1) if ver=='legacy' else r.get('HH')
        using=r.integer() if ver in ('SFX0.2','SFX0.3') else 1
        bill,alpha=r.get('ii')
        if using not in (0,1) or not 1<=bill<=4 or not 1<=alpha<=2:raise ValueError('Unsupported SFX part flags')
        p={'index':i,'kind':('','Billboard','Particle','Mesh','Custom mesh')[kind],'name':name,'texture':texture,'texture_frames':frames,'texture_loop':loop,'enabled':bool(using),'bill_type':bill,'alpha_type':alpha,'keys':[],'part_offset':part_start}
        if kind==2:
            p['particle_offset']=r.i
            creation=r.get('5H')
            p['particle']={k:v for k,v in zip(('create_interval','create_count','appear_frames','keep_frames','disappear_frames'),creation)}
            r.floats(15)
            if ver in ('SFX0.2','SFX0.3'):
                r.floats(9);r.take(4)
                if ver=='SFX0.3':
                    repeat=r.integer()
                    if repeat not in (0,1):raise ValueError('Invalid repeat field')
                    p['repeat']=bool(repeat)
                r.floats(12)
        p['key_count_offset']=r.i
        n=r.integer()
        if not 0<=n<=255:raise ValueError('Invalid keyframe count')
        for k in range(n):
            at=r.i;frame=r.get('H')[0];v=r.floats(12);a=r.integer()
            p['keys'].append({'index':k,'offset':at,'frame':frame,'position':v[0:3],'position_rotation':v[3:6],'scale':v[6:9],'rotation':v[9:12],'alpha':a})
        p['key_end']=r.i
        if kind==4:p['points']=r.integer()
        p['part_end']=r.i
        parts.append(p)
    r.done();return {'format':ver,'parts':parts,'part_count':count,'key_count':sum(len(x['keys']) for x in parts)}
def sfx_field_patch(raw,changes):
    d=sfx(raw);out=bytearray(raw)
    if not isinstance(changes,list) or not 1<=len(changes)<=200:raise ValueError('Choose 1 to 200 effect key/particle edits')
    seen=set()
    for c in changes:
        if not isinstance(c,dict) or set(c) not in ({'part','key','fields'},{'part','particle'}):raise ValueError('Invalid effect edit')
        p=d['parts'][int_bound(c['part'],0,d['part_count']-1)]
        if 'particle' in c:
            f=c['particle'];id=(c['part'],-1)
            if 'particle' not in p or not isinstance(f,dict) or not f or set(f)-p['particle'].keys():raise ValueError('Unsupported particle field')
            for k,v in f.items():
                j=list(p['particle']).index(k)
                # Deliberately conservative UI-draft bounds; engine QA is separate.
                struct.pack_into('<H',out,p['particle_offset']+j*2,int_bound(v,0,1000 if k=='create_count' else 32767))
        else:
            key=p['keys'][int_bound(c['key'],0,len(p['keys'])-1)];f=c['fields'];id=(c['part'],c['key'])
            vecs={'position':2,'position_rotation':14,'scale':26,'rotation':38}
            if not isinstance(f,dict) or not f or set(f)-set(vecs)-{'alpha'}:raise ValueError('Unsupported keyframe field')
            for k,v in f.items():
                if k=='alpha':struct.pack_into('<i',out,key['offset']+50,int_bound(v,0,255))
                else:
                    if not isinstance(v,list) or len(v)!=3:raise ValueError('Expected three component values')
                    struct.pack_into('<3f',out,key['offset']+vecs[k],*[number(x) for x in v])
        if id in seen:raise ValueError('Repeated effect record')
        seen.add(id)
    if out==raw:raise ValueError('No effect changes')
    after=sfx(bytes(out))
    if (after['part_count'],after['key_count'],after['format'])!=(d['part_count'],d['key_count'],d['format']):raise ValueError('Effect structure changed')
    return bytes(out),{'format':d['format'],'edited_records':len(seen),'native_engine_verified':False,'texture_references_preserved':True}
def sfx_patch(raw,changes):
    """Apply exact-field edits, then native structural operations by preimage index."""
    if not isinstance(changes,list) or not 1<=len(changes)<=200:raise ValueError('Choose one to 200 effect edits')
    structural=[c for c in changes if isinstance(c,dict) and 'operation' in c]
    if not structural:return sfx_field_patch(raw,changes)
    fields=[c for c in changes if not isinstance(c,dict) or 'operation' not in c]
    current=sfx_field_patch(raw,fields)[0] if fields else raw
    d=sfx(current);parts=d['parts'];removed=set();duplicated=[];key_ops={}
    seen=set()
    for c in structural:
        op=c.get('operation');part=int_bound(c.get('part'),0,len(parts)-1)
        if op in ('delete_part','duplicate_part'):
            if set(c)!={'operation','part'} or (part,op) in seen:raise ValueError('Invalid or duplicate part operation')
            seen.add((part,op))
            if op=='delete_part':removed.add(part)
            else:duplicated.append(part)
        elif op in ('delete_key','duplicate_key'):
            required={'operation','part','key'}|({'frame'} if op=='duplicate_key' else set())
            if set(c)!=required:raise ValueError('Invalid key operation')
            key=int_bound(c['key'],0,len(parts[part]['keys'])-1)
            if (part,key,op) in seen:raise ValueError('Duplicate key operation')
            seen.add((part,key,op))
            if op=='duplicate_key':int_bound(c['frame'],0,65535)
            key_ops.setdefault(part,[]).append(c)
        else:raise ValueError('Unsupported effect structural operation')
    if removed&(set(duplicated)|set(key_ops)) or any(c.get('part') in removed for c in fields):
        raise ValueError('Do not edit or duplicate a removed effect part')
    payloads=[]
    for p in parts:
        i=p['index']
        if i in removed:continue
        start,end=p['part_offset'],p['part_end']
        if i not in key_ops:payload=current[start:end]
        else:
            keys=p['keys'];drop={c['key'] for c in key_ops[i] if c['operation']=='delete_key'}
            copies=[c for c in key_ops[i] if c['operation']=='duplicate_key']
            if any(c['key'] in drop for c in copies):raise ValueError('Cannot duplicate a removed keyframe')
            retained=[(k['frame'],current[k['offset']:k['offset']+54]) for k in keys if k['index'] not in drop]
            if len({f for f,_ in retained})!=len(retained):raise ValueError('Existing duplicate frame needs manual review')
            used={f for f,_ in retained}
            for c in copies:
                frame=c['frame']
                if frame in used:raise ValueError('A key already exists at that frame')
                key=keys[c['key']];used.add(frame)
                retained.append((frame,struct.pack('<H',frame)+current[key['offset']+2:key['offset']+54]))
            if not 1<=len(retained)<=255:raise ValueError('Effect part must retain 1 to 255 keyframes')
            retained.sort(key=lambda x:x[0])
            payload=current[start:p['key_count_offset']]+struct.pack('<i',len(retained))+b''.join(v for _,v in retained)+current[p['key_end']:end]
        payloads.append((i,payload))
    by=dict(payloads)
    payloads.extend((i,by[i]) for i in duplicated)
    if not 1<=len(payloads)<=255:raise ValueError('Effect must retain 1 to 255 parts')
    header=8 if d['format']!='legacy' else 0
    out=current[:header]+struct.pack('<i',len(payloads))+b''.join(b for _,b in payloads)
    if len(out)>16*1024*1024 or out==raw:raise ValueError('No effect changes or asset too large')
    after=sfx(out)
    if after['format']!=d['format'] or after['part_count']!=len(payloads):raise ValueError('Effect structure round trip failed')
    if [out[p['part_offset']:p['part_end']] for p in after['parts']]!=[b for _,b in payloads]:
        raise ValueError('Unrelated effect payload changed')
    return out,{'format':d['format'],'edited_records':len(fields),'structural_operations':len(structural),'parts_before':d['part_count'],'parts_after':after['part_count'],'keyframes_after':after['key_count'],'texture_references_preserved':True,'native_engine_verified':False}

def resource(catalog,rel):
    p,row=catalog.resolve(rel)
    if row['protected'] or not rel.startswith('Client/') or p.suffix.lower() not in ('.ani','.chr','.sfx') or p.stat().st_size>16*1024*1024:raise ValueError('Select a canonical Client animation, skeleton or effect')
    return p,p.read_bytes()
def inspect(catalog,rel):
    p,raw=resource(catalog,rel);ext=p.suffix.lower()
    doc={'.ani':motion,'.chr':skeleton,'.sfx':sfx}[ext](raw)
    return {'id':rel,'sha256':sha(raw),'extension':ext,**doc}
def key(catalog,rel,bone,frame):
    p,raw=resource(catalog,rel)
    if p.suffix.lower()!='.ani':raise ValueError('Not a native animation')
    return {'sha256':sha(raw),**motion_key(raw,bone,frame)}
def draft(catalog,data,*,drafts=None):
    rel=data.get('id');p,raw=resource(catalog,rel);ext=p.suffix.lower()
    if sha(raw)!=data.get('sha256'):raise ValueError('Asset changed; reload')
    if ext=='.chr':raise ValueError('Skeleton matrices are read only until inverse/attachment validation exists')
    new,meta=(motion_patch if ext=='.ani' else sfx_patch)(raw,data.get('changes'))
    paths=pair(catalog.root,rel,raw,required=False)
    return ws.export_bundle([(p,raw,new) for p in paths], 'Native animation draft' if ext=='.ani' else 'Native effect draft',{**meta,'replay_v1':{'id':rel,'sha256':sha(raw),'changes':data['changes']}},drafts=drafts)
