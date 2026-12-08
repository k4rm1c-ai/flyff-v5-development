'''Native V5 spawn and terrain drafts. Loader contracts: worldfile.cpp, landscape.h, lod.cpp.'''
from __future__ import annotations
import math,re,struct,json
from collections import Counter
from pathlib import Path
from functools import lru_cache
from native_ui import sha
import workspace as ws

SIZE=129;VERTICES=SIZE*SIZE;LAND_SCALE=512
FIELDS={'x':3,'y':4,'z':5,'count':6,'respawn_time':7,'attack_limit':8,'left':9,'top':10,'right':11,'bottom':12,'day_min':13,'day_max':14,'hour_min':15,'hour_max':16,'item_min':17,'item_max':18}
NUM=re.compile(r'[+-]?\d+(?:\.\d+)?\Z')
INT=re.compile(r'[+-]?\d+\Z')
def client_file(catalog,rel,ext):
    p,row=catalog.resolve(rel)
    if row['protected'] or not rel.startswith('Client/World/') or p.suffix.lower()!=ext or p.stat().st_size>16*1024*1024:raise ValueError('Select a canonical Client world file')
    return p
def pair(root,rel,raw,required=True):
    if not rel.startswith('Client/'):raise ValueError('Select the Client-side resource')
    other='Server/Resource/'+rel[len('Client/'):]
    p=root/other
    if p.exists():
        if p.is_symlink() or ws.is_reparse(p) or not p.resolve().is_relative_to(root.resolve()) or p.read_bytes()!=raw:raise ValueError('Client and Server files differ; no paired export')
        return (rel,other)
    if required:raise ValueError('Matching server file unavailable')
    return (rel,)
def dimensions(root,rel):
    p=(root/rel).with_suffix('.wld')
    t,_,_=ws.decode_text(p.read_bytes());m=re.search(r'(?m)^\s*size\s+(\d+)\s*,\s*(\d+)\b',t)
    if not m or any(not 1<=int(x)<=256 for x in m.groups()):raise ValueError('Unknown world dimensions')
    return int(m[1])*LAND_SCALE,int(m[2])*LAND_SCALE
@lru_cache(maxsize=2)
def mover_names(root):
    doc=json.loads((root/'Client/CoreJson/propMover.txt.runtime.json').read_text(encoding='utf-8'))
    return {str(x['properties']['dwID']):x.get('names',['',x['symbol']])[1] or x['symbol'] for x in doc['rows']}
class Regions:
    def __init__(self,raw):
        self.raw=raw;self.text,self.encoding,self.bom=ws.decode_text(raw);self.rows=[];self.tokens={}
        # Every respawn record is inspectable; only the characterized simple
        # respawn3 records (no control-event tail) can be changed.
        for line,m in enumerate(re.finditer(r'(?m)^[ \t]*respawn[23]?\b[^\r\n]*',self.text)):
            matches=list(re.finditer(r'\S+',m[0]));values=[x[0] for x in matches]
            if len(values)<13 or not all(NUM.fullmatch(v) for v in values[1:13]):raise ValueError('Unrecognized respawn record')
            row={'id':str(line),'version':values[0],'type':int(values[1]),'object_id':int(values[2]),'line':self.text.count('\n',0,m.start())+1,
                 'editable':len(values)==20 and values[0]=='respawn3' and values[19]=='0' and values[1] in ('4','5')}
            for k,i in FIELDS.items():
                if i<len(values) and NUM.fullmatch(values[i]):
                    row[k]=float(values[i]) if i in (3,4,5) else int(values[i])
            if not all(math.isfinite(v) for v in row.values() if isinstance(v,float)):raise ValueError('Nonfinite world coordinates')
            self.rows.append(row)
            self.tokens[row['id']]=[(m.start()+v.start(),m.start()+v.end()) for v in matches]
    def patch(self,changes,w,h):
        if not isinstance(changes,list) or not 1<=len(changes)<=200:raise ValueError('Choose 1 to 200 spawn records')
        by={x['id']:x for x in self.rows};seen=set();spans=[];expected={}
        for edit in changes:
            if not isinstance(edit,dict) or set(edit)!={'id','fields'}:raise ValueError('Malformed spawn edit')
            id=edit['id'];old=by.get(id);f=edit['fields']
            if id in seen or not old or not old['editable'] or not isinstance(f,dict) or not f or set(f)-FIELDS.keys():raise ValueError('Unsupported spawn record or field')
            seen.add(id);new=dict(old)
            for k,v in f.items():
                if type(v) not in (int,float) or not math.isfinite(v):raise ValueError('Invalid numeric value')
                if k in ('x','y','z'):
                    if abs(v)>100000 or (k=='x' and not 0<=v<=w) or (k=='z' and not 0<=v<=h):raise ValueError('Coordinate outside supported world bounds')
                    v=round(v,6);token=('%0.6f'%v)
                else:
                    if type(v) is not int:raise ValueError('Expected integer')
                    bounds={'count':(1,32767),'respawn_time':(0,32767),'attack_limit':(0,32767),'left':(0,w),'right':(0,w),'top':(0,h),'bottom':(0,h),'day_min':(1,31),'day_max':(1,31),'hour_min':(0,24),'hour_max':(0,24),'item_min':(0,32767),'item_max':(0,32767)}
                    lo,hi=bounds[k]
                    if not lo<=v<=hi:raise ValueError(k+' outside supported native bounds')
                    token=str(v)
                if new[k]==v:continue
                new[k]=v;spans.append((*self.tokens[id][FIELDS[k]],token))
            if {'left','right','top','bottom'}&f.keys() and (new['left']>new['right'] or new['top']>new['bottom']):raise ValueError('Spawn rectangle is inverted')
            for a,b in [('day_min','day_max'),('item_min','item_max')]:
                if {a,b}&f.keys() and new[a]>new[b]:raise ValueError('Minimum exceeds maximum')
            expected[id]=new
        if not spans:raise ValueError('No changed spawn fields')
        t=self.text
        for a,b,v in sorted(spans,reverse=True):t=t[:a]+v+t[b:]
        raw=self.bom+t.encode(self.encoding,'strict');again=Regions(raw)
        if len(again.rows)!=len(self.rows) or any(new!=expected.get(old['id'],old) for old,new in zip(self.rows,again.rows)):raise ValueError('Native respawn round-trip mismatch')
        return raw,{'records':len(self.rows),'changed_tokens':len(spans),'source':'CWorld::ReadRespawn','native_engine_verified':False}
def worlds(root=ws.ROOT):
    out=[]
    for p in sorted((root/'Client/World').glob('*/*.rgn')):
        rel=p.relative_to(root).as_posix();w,h=dimensions(root,rel);doc=Regions(p.read_bytes())
        out.append({'id':rel,'name':p.parent.name,'width':w,'height':h,'spawns':len(doc.rows),'editable':sum(x['editable'] for x in doc.rows),'tiles':len(list(p.parent.glob('*.lnd')))})
    return out
def world(catalog,rel):
    p=client_file(catalog,rel,'.rgn');raw=p.read_bytes();w,h=dimensions(catalog.root,rel);doc=Regions(raw);names=mover_names(catalog.root)
    return {'id':rel,'sha256':sha(raw),'width':w,'height':h,'spawns':[{**x,'name':names.get(str(x['object_id']),str(x['object_id'])) if x['type']==5 else str(x['object_id'])} for x in doc.rows],
            'tiles':[q.relative_to(catalog.root).as_posix() for q in sorted(p.parent.glob('*.lnd'))]}
def world_draft(catalog,data,*,drafts=None):
    rel=data.get('id');p=client_file(catalog,rel,'.rgn');raw=p.read_bytes()
    if sha(raw)!=data.get('sha256'):raise ValueError('World source changed; reload')
    paths=pair(catalog.root,rel,raw);w,h=dimensions(catalog.root,rel);new,meta=Regions(raw).patch(data.get('changes'),w,h)
    return ws.export_bundle([(p,raw,new) for p in paths],'Native world spawn draft',{**meta,'replay_v1':{'id':rel,'sha256':sha(raw),'changes':data['changes']}},drafts=drafts)
def split_height(v):
    # CLandscape::GetHeightMap uses descending additive collision thresholds.
    flag=4 if v>=4000 else 3 if v>=3000 else 2 if v>=2000 else 1 if v>=1000 else 0
    return v-flag*1000,flag
def terrain(raw):
    if len(raw)<12+VERTICES*4+768+9:raise ValueError('Truncated landscape')
    ver,x,z=struct.unpack_from('<III',raw)
    if ver not in (2,3) or x>255 or z>255:raise ValueError('Unsupported native landscape header')
    h=struct.unpack_from('<16641f',raw,12)
    if not all(math.isfinite(v) and abs(v)<100000 for v in h):raise ValueError('Invalid native height value')
    off=12+VERTICES*4+512+256
    layers=raw[off]
    if layers>20 or off+1+layers*(2+256*4+128*128*4)+8>len(raw):raise ValueError('Truncated terrain layer block')
    info=[split_height(v) for v in h]
    return {'version':ver,'tile_x':x,'tile_z':z,'grid':SIZE,'layers':layers,
            'texture_ids':[struct.unpack_from('<H',raw,off+1+i*(2+1024+65536))[0] for i in range(layers)],
            'heights':[round(v,5) for v,_ in info],'flags':[f for _,f in info],'min':min(v for v,_ in info),'max':max(v for v,_ in info),
            'unparsed_bytes':len(raw)-(off+1+layers*(2+1024+65536))}
def terrain_patch(raw,changes):
    old=terrain(raw);out=bytearray(raw)
    if not isinstance(changes,list) or not 1<=len(changes)<=2048:raise ValueError('Select 1 to 2048 vertices')
    seen=set();actual=0
    for c in changes:
        if not isinstance(c,dict) or set(c)!={'x','z','height'}:raise ValueError('Invalid height edit')
        x,z,v=c['x'],c['z'],c['height']
        if type(x) is not int or type(z) is not int or not 1<=x<128 or not 1<=z<128:raise ValueError('Tile-edge vertices require a multi-tile seam editor; no change')
        if type(v) not in (float,int) or not math.isfinite(v) or not -999<=v<999:raise ValueError('Height outside safe native range')
        i=z*SIZE+x
        if i in seen:raise ValueError('Repeated vertex')
        seen.add(i);current,flag=split_height(struct.unpack_from('<f',raw,12+4*i)[0])
        if flag and v<0:raise ValueError('Negative height would change native collision flag')
        packed=struct.pack('<f',v+flag*1000);stored=struct.unpack('<f',packed)[0]
        if split_height(stored)[1]!=flag:raise ValueError('Collision flag would change')
        if packed!=raw[12+4*i:16+4*i]:out[12+4*i:16+4*i]=packed;actual+=1
    if not actual:raise ValueError('No height changes')
    new=terrain(bytes(out))
    if new['flags']!=old['flags'] or out[12+VERTICES*4:]!=raw[12+VERTICES*4:]:raise ValueError('Nonheight terrain bytes changed')
    return bytes(out),{'vertices':actual,'grid':SIZE,'collision_flags_preserved':True,'tile_edges_preserved':True,'texture_water_object_bytes_preserved':True,'native_engine_verified':False}
def terrain_info(catalog,rel):
    p=client_file(catalog,rel,'.lnd');raw=p.read_bytes();return {'id':rel,'sha256':sha(raw),**terrain(raw)}
def terrain_draft(catalog,data,*,drafts=None):
    rel=data.get('id');raw=client_file(catalog,rel,'.lnd').read_bytes()
    if sha(raw)!=data.get('sha256'):raise ValueError('Terrain changed; reload')
    paths=pair(catalog.root,rel,raw);out,meta=terrain_patch(raw,data.get('changes'))
    return ws.export_bundle([(p,raw,out) for p in paths],'Native terrain height draft',{**meta,'replay_v1':{'id':rel,'sha256':sha(raw),'changes':data['changes']}},drafts=drafts)
