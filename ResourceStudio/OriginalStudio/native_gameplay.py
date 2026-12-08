'''Bounded native gameplay script review drafts.
Reuse the existing lossless parsers. No edits to identity, references,
comments, record counts, script structure, or live game files.
'''
from __future__ import annotations
import re,math,copy,sys,json,collections
from pathlib import Path
from functools import lru_cache
import workspace as ws,promotion as pm
from native_ui import sha
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
import semantic_four as four,semantic_six as six,quest_graph_json as quest,npc_shop_json as shop
from Tools import legacy_blocks as packs
from Tools import legacy_resources as legacy
DOMAINS={
 'quests':tuple(quest.FILES)+('propQuest-RequestBox2.inc','propQuest-Scenario.inc'),
 'npcs':tuple(shop.FILES),
 'drops':('propMoverEx.inc','propPackItem.inc'),
 'events':('propDropEvent.inc',),
 'settings':('Constant.inc','expTable.inc','jobItem.inc','etc.inc','propKarma.txt','propMotion.txt','propTroupeSkill.txt','propItemEtc.inc')}
MAXINT=2147483647
INTEGER=re.compile(r'[+-]?\d+\Z')
NUMBER=re.compile(r'[+-]?(?:\d+(?:\.\d*)?|\.\d+)\Z')
QUEST_EDIT={
 'SetBeginCondLevel':(2,{0:('Minimum level',1,120),1:('Maximum level',1,120)}),
 'SetEndRewardGold':(2,{0:('Minimum gold',0,MAXINT),1:('Maximum gold',0,MAXINT)}),
 'SetEndRewardExp':(2,{0:('Minimum EXP',0,MAXINT),1:('Maximum EXP',0,MAXINT)}),
 'SetBeginCondItem':(5,{4:('Required quantity',1,32767)}),
 'SetEndCondItem':(5,{4:('Required quantity',1,32767)}),
 'SetEndRewardItem':(5,{4:('Reward quantity',1,32767)}),
 'SetEndRemoveItem':(3,{2:('Removal quantity',1,32767)}),
 'SetEndCondKillNPC':(3,{2:('Required kills',1,32767)})}
def need(ok,msg):
    if not ok:raise ValueError(msg)
def paths(name):return tuple(f'{d}/{name}' for d in ('Client','Server/Resource','Source/resource'))
def load(domain,name,root):
    need(domain in DOMAINS and name in DOMAINS[domain],'Unknown gameplay resource')
    p=paths(name);a=pm.safe(root,p[0]).read_bytes()
    need(all(pm.safe(root,x).read_bytes()==a for x in p[1:]),'Canonical resource copies differ')
    return a
def field(key,label,value,span=None,lo=None,hi=None,decimal=False):
    value=str(value);pattern=NUMBER if decimal else INTEGER
    editable=span is not None and lo is not None and bool(pattern.fullmatch(value))
    if editable:
        n=float(value) if decimal else int(value);editable=lo<=n<=hi
    return {'key':str(key),'label':label,'value':value,'editable':editable,'min':lo,'max':hi,'decimal':decimal,'span':span}
def qrows(raw,name):
    d=quest.parse(raw,name);text,encoding,bom=legacy.decode(raw);rows=[]
    # Convert character offsets to byte offsets once, including supplementary
    # Unicode characters. Preserve native encoding and line endings.
    offsets=[len(bytes.fromhex(bom))]
    for ch in text:offsets.append(offsets[-1]+len(ch.encode(encoding)))
    for node in d['quests']:
        title=node['key']
        for st in node['statements']:
            if st['command']=='SetTitle':
                m=re.search(r'\bLANG_ENG\s*,\s*"([^"\r\n]*)"',st['source'])
                if m and m[1]:title=m[1]
        def visit(block,trail):
            for st in block['statements']:
                cmd=st['command'];args=st['args'];guides=QUEST_EDIT.get(cmd);fs=[]
                # Edit only simple numeric/symbol argument lists in setting
                # blocks. Multiline dialog and all reference fields are read only.
                m=re.fullmatch(r'\s*'+re.escape(cmd)+r'\s*\(([^()]*)\)\s*;',text[st['start_offset']:st['end_offset']],re.S)
                spans=[]
                if m:
                    pos=st['start_offset']+m.start(1)
                    for part in m[1].split(','):
                        a=pos+len(part)-len(part.lstrip());b=pos+len(part.rstrip())
                        spans.append((a,b));pos+=len(part)+1
                enabled=guides and len(args)==guides[0] and len(spans)==len(args) and block['key']=='setting'
                for i,arg in enumerate(args):
                    g=guides[1].get(i) if enabled else None
                    span=None
                    if g:
                        a,b=spans[i]
                        if text[a:b]==arg:span=[offsets[a],offsets[b]]
                    fs.append(field(i,g[0] if g else 'Argument '+str(i+1),arg,span,g[1] if g else None,g[2] if g else None))
                rows.append({'id':str(st['line'])+'/'+str(st['start_offset']),'group':node['key'],'name':title,'kind':cmd,'line':st['line'],'fields':fs,'trail':trail})
            for b in block['children']:visit(b,trail+'/'+b['key'])
        visit(node,node['key'])
    return rows
def srows(raw,name):
    if name=='Constant.inc' or name in four.NAMES:
        records=four.inspect(name,raw)['records'];out=[]
        for i,r in enumerate(records):
            fields=[]
            for j,f in enumerate(r['fields']):
                editable=name=='Constant.inc' and r['kind']=='rate' and f['name']=='multiplier'
                fields.append(field(j,f['name'],f['value'],[f['start'],f['end']] if editable else None,0 if editable else None,100 if editable else None,editable))
            out.append({'id':str(i),'group':r['key'].rsplit('/',1)[0],'name':r['key'],'kind':r['kind'],'line':r['line'],'fields':fields})
        return out
    records=six.inspect(name,'Client',raw,raw)['records'];out=[];group='Global event drops' if name=='propDropEvent.inc' else name
    for i,r in enumerate(records):
        if r['kind']=='mover_block':group=r['key'];continue
        guides={}
        if name=='propMoverEx.inc':
            if r['key']=='DropItem' and len(r['fields'])==4:guides={1:('Native probability / 3 billion',0,3000000000),3:('Generated quantity',1,32767)}
            elif r['key']=='DropGold' and len(r['fields'])==2:guides={0:('Minimum gold',0,MAXINT),1:('Maximum gold',0,MAXINT)}
            elif r['key']=='DropKind' and len(r['fields'])==3:guides={1:('Minimum rarity index',0,399),2:('Maximum rarity index',0,399)}
        elif name=='propDropEvent.inc' and r['key']=='DropItem' and len(r['fields'])==6:guides={1:('Native probability / 3 billion',0,3000000000)}
        fields=[]
        for j,f in enumerate(r['fields']):
            g=guides.get(j);fields.append(field(j,g[0] if g else f.get('name','Argument '+str(j+1)),f['value'],[f['start'],f['end']] if g else None,g[1] if g else None,g[2] if g else None))
        label=r['key']+(' / '+r['fields'][0]['value'] if r['key'] in ('DropItem','DropKind') else '')
        out.append({'id':str(i),'group':group,'name':label,'kind':r['key'],'line':r['line'],'fields':fields})
    return out
def shoprows(raw,name):
    out=[]
    for r in shop.records(raw,name):
        fs=[]
        for k,v in r['fields'].items():
            bounds={'vendor_slot':(0,3),'item_job':(-1,15),'unique_min':(0,399),'unique_max':(0,399)}.get(k)
            fs.append(field(k,k.replace('_',' '),v,[] if bounds else None,*bounds if bounds else (None,None)))
        out.append({'id':r['id'],'group':r['npc'],'name':r['npc_name'] or r['npc'],'kind':'Vendor category','line':r['line'],'fields':fs})
    return out
def packrows(raw,name):
    d=packs.parse(name,raw);out=[]
    for r in d['records']:
        out.append({'id':r['id'],'group':'Pack items','name':'Pack '+r['id'],'kind':'Pack duration (minutes)','line':r['line'],'fields':[field('duration_minutes','Duration (minutes)',r['duration_minutes'],[],0,5256000)],'items':r['items']})
    return out
@lru_cache(maxsize=6)
def parsed(domain,name,raw):
    if domain=='quests':return qrows(raw,name)
    if domain=='npcs':return shoprows(raw,name)
    if name=='propPackItem.inc':return packrows(raw,name)
    return srows(raw,name)
def sources(domain,root=ws.ROOT):
    need(domain in DOMAINS,'Unknown gameplay editor')
    out=[]
    for name in DOMAINS[domain]:
        try:
            raw=load(domain,name,root);rows=parsed(domain,name,raw)
            out.append({'name':name,'records':len(rows),'editable_records':sum(any(f['editable'] for f in r['fields']) for r in rows),'sha256':sha(raw),'available':True})
        except (ValueError,OSError,KeyError,UnicodeError) as e:out.append({'name':name,'available':False,'reason':str(e)[:200]})
    return out
def public(r):return {**r,'fields':[{k:v for k,v in f.items() if k!='span'} for f in r['fields']]}
def list_rows(domain,name,q='',page=1,root=ws.ROOT):
    raw=load(domain,name,root);rows=parsed(domain,name,raw);q=str(q).casefold()[:120];page=max(1,min(10000,int(page)))
    matches=[x for x in rows if q in (x['group']+' '+x['name']+' '+x['kind']+' '+str(x['line'])).casefold()]
    return {'name':name,'sha256':sha(raw),'total':len(matches),'page':page,'rows':[{'id':r['id'],'group':r['group'],'name':r['name'],'kind':r['kind'],'line':r['line'],'editable':any(f['editable'] for f in r['fields'])} for r in matches[(page-1)*50:page*50]]}
def inspect(domain,name,id,root=ws.ROOT):
    raw=load(domain,name,root);r=next((r for r in parsed(domain,name,raw) if r['id']==id),None);need(r is not None,'Unknown gameplay record')
    return {**public(r),'sha256':sha(raw)}
def patch(domain,name,raw,id,changes):
    rows=parsed(domain,name,raw);r=next((x for x in rows if x['id']==id),None);need(r is not None,'Unknown gameplay record')
    need(isinstance(changes,dict) and 1<=len(changes)<=8,'Choose 1 to 8 supported fields')
    allowed={f['key']:f for f in r['fields'] if f['editable']};edit={};report=[]
    for k,v in changes.items():
        f=allowed.get(k);need(f is not None,'Read-only or unknown field')
        need(type(v) in ((int,float) if f['decimal'] else (int,)) and f['min']<=v<=f['max'] and math.isfinite(v),'Value outside supported range')
        if float(f['value'])==v:continue
        if f['decimal']:v=round(v,6);value=format(v,'.6f').rstrip('0').rstrip('.');value=value or '0'
        else:value=str(v)
        if float(f['value'])==float(value):continue
        edit[k]=value;report.append({'record':r['group']+' / '+r['kind'],'field':f['label'],'before':f['value'],'after':value})
    need(edit,'No changed values')
    vals={f['key']:edit.get(f['key'],f['value']) for f in r['fields']}
    for a,b in ([('0','1')] if r['kind'] in ('SetBeginCondLevel','SetEndRewardGold','SetEndRewardExp','DropGold') else [('1','2')] if r['kind']=='DropKind' else [('unique_min','unique_max')] if domain=='npcs' else []):
        need(int(vals[a])<=int(vals[b]),'Minimum exceeds maximum')
    if domain=='npcs':
        desired=copy.deepcopy(shop.records(raw,name));record=next(x for x in desired if x['id']==id);record['fields'].update(edit);new=shop.edit_bytes(raw,name,desired)
    elif name=='propPackItem.inc':
        need(set(edit)=={'duration_minutes'},'Only pack duration can be changed')
        base=packs.parse(name,raw);new=packs.export(packs.staged_edit(base,id,'duration_minutes',int(edit['duration_minutes'])))
    else:
        encoding='utf-16le' if raw.startswith(b'\xff\xfe') else 'utf-16be' if raw.startswith(b'\xfe\xff') else 'ascii'
        spans=[(*allowed[k]['span'],v.encode(encoding)) for k,v in edit.items()]
        new=bytearray(raw)
        for a,b,v in sorted(spans,reverse=True):new[a:b]=v
        new=bytes(new)
    after=parsed(domain,name,new)
    need(len(after)==len(rows),'Gameplay record count changed')
    # Byte-offset-based quest identities shift when earlier values get wider.
    # Compare stable row order, line, command, grouping and actual argument values.
    for a,b in zip(rows,after):
        need(all(a[k]==b[k] for k in ('group','name','kind','line')),'Record identity changed')
        expected=[edit.get(f['key'],f['value']) if a is r else f['value'] for f in a['fields']]
        need(expected==[f['value'] for f in b['fields']],'Unexpected gameplay field change')
        if 'items' in a:need(a['items']==b['items'],'Pack contents changed')
    return new,report
def draft(data,root=ws.ROOT,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'domain','name','id','sha256','changes'},'Invalid gameplay draft request')
    domain,name=data['domain'],data['name'];raw=load(domain,name,root);need(sha(raw)==data['sha256'],'Gameplay source changed; reload')
    new,report=patch(domain,name,raw,data['id'],data['changes'])
    return ws.export_bundle([(p,raw,new) for p in paths(name)],'Native gameplay script draft',{'domain':domain,'resource':name,'changes':report,'record_structure_preserved':True,'native_engine_verified':False,'note':'Review-only three-copy draft; coordinated native loader/startup validation is required.'},drafts=drafts)
