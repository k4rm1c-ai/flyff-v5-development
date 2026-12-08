'''Native DYO placement records: CObj::Read, CMover::Read, CCommonCtrl::Read.
Original MAX_JOB=16; 64-byte base object, 136-byte mover tail,
368-byte control structure with legacy/versioned serialization.
'''
import math,struct
from pathlib import Path
from native_ui import sha
from native_world import client_file,pair,dimensions
import workspace as ws
KINDS={0:'Object',2:'Control',3:'Effect',4:'Item',5:'NPC'}
CTRL=4*(6+16+3+8+9+3+6)+128+36
def parse(raw):
    rows=[];at=0
    while at<len(raw)-4:
        if at+64>len(raw):raise ValueError('Truncated placement record')
        vals=struct.unpack_from('<I10f5I',raw,at)
        kind=vals[0];angle=vals[1];axis=vals[2:5];pos=vals[5:8];scale=vals[8:11];inner,idx,motion,ai,reserved=vals[11:]
        if kind not in KINDS or inner!=kind or not all(math.isfinite(v) for v in vals[1:11]):raise ValueError('Invalid native placement header')
        start=at;at+=64;name='';dialog='';character=''
        if kind==5:
            if at+136>len(raw):raise ValueError('Truncated NPC record')
            name=raw[at:at+64].split(b'\0',1)[0].decode('latin1')
            dialog=raw[at+64:at+96].split(b'\0',1)[0].decode('latin1')
            character=raw[at+96:at+128].split(b'\0',1)[0].decode('latin1')
            at+=136
        elif kind==2:
            if at+4>len(raw):raise ValueError('Truncated control')
            marker=struct.unpack_from('<I',raw,at)[0];at+=4+CTRL if marker==0x90000000 else CTRL-36
        elif kind==3:raise ValueError('SFX placement extension not characterized')
        if at>len(raw)-4:raise ValueError('Placement tail exceeds file')
        rows.append({'id':len(rows),'kind':KINDS[kind],'type':kind,'object_id':idx,'name':name or KINDS[kind]+' '+str(idx),'dialog':dialog,'character':character,'angle':angle,'axis':list(axis),'x':pos[0]*4,'y':pos[1],'z':pos[2]*4,'scale':list(scale),'motion':motion,'offset':start,'length':at-start,'editable':kind in (0,2,4,5)})
    if at!=len(raw)-4 or raw[at:]!=b'\xff'*4:raise ValueError('Missing exact placement terminator')
    return rows
def inspect(catalog,rel):
    p=client_file(catalog,rel,'.dyo');raw=p.read_bytes();w,h=dimensions(catalog.root,rel)
    return {'id':rel,'sha256':sha(raw),'width':w,'height':h,'rows':parse(raw)}
def patch(raw,changes,w,h):
    rows=parse(raw);out=bytearray(raw);seen=set()
    if not isinstance(changes,list) or not 1<=len(changes)<=200:raise ValueError('Choose 1 to 200 placement records')
    for c in changes:
        if not isinstance(c,dict) or set(c)!={'id','fields'}:raise ValueError('Invalid placement edit')
        i=c['id'];f=c['fields']
        if type(i) is not int or not 0<=i<len(rows) or i in seen or not rows[i]['editable'] or not isinstance(f,dict) or not f or set(f)-{'x','y','z','angle','scale'}:raise ValueError('Unsupported placement edit')
        seen.add(i);at=rows[i]['offset']
        for key,v in f.items():
            if key=='scale':
                if not isinstance(v,list) or len(v)!=3 or not all(type(x) in (int,float) and math.isfinite(x) and .01<=x<=100 for x in v):raise ValueError('Invalid positive object scale')
                struct.pack_into('<3f',out,at+32,*v)
            else:
                if type(v) not in (int,float) or not math.isfinite(v):raise ValueError('Invalid placement coordinate')
                lo,hi={'x':(0,w),'z':(0,h),'y':(-999,999),'angle':(-360,360)}[key]
                if not lo<=v<=hi:raise ValueError('Placement outside supported world bounds')
                struct.pack_into('<f',out,at+{'angle':4,'x':20,'y':24,'z':28}[key],v/4 if key in ('x','z') else v)
    if out==raw:raise ValueError('No placement changes')
    after=parse(bytes(out))
    if len(after)!=len(rows):raise ValueError('Placement record count changed')
    for a,b in zip(rows,after):
        if any(a[k]!=b[k] for k in ('id','type','object_id','name','dialog','character','motion','offset','length','axis')):raise ValueError('Placement identity or script data changed')
        i=a['offset'];end=i+a['length']
        if out[i+44:end]!=raw[i+44:end]:raise ValueError('Object or trigger tail changed')
    return bytes(out),{'records_edited':len(seen),'identity_and_trigger_bytes_preserved':True,'native_engine_verified':False}
def draft(catalog,data,*,drafts=None):
    rel=data.get('id');p=client_file(catalog,rel,'.dyo');raw=p.read_bytes()
    if sha(raw)!=data.get('sha256'):raise ValueError('Placement file changed; reopen')
    paths=pair(catalog.root,rel,raw);w,h=dimensions(catalog.root,rel);b,meta=patch(raw,data.get('changes'),w,h)
    return ws.export_bundle([(q,raw,b) for q in paths],'Native world placement draft',{**meta,'replay_v1':{'id':rel,'sha256':sha(raw),'changes':data['changes']}},drafts=drafts)
