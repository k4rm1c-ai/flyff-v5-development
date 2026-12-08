'''Native linked text review drafts. English prose only; other languages
are inspectable. Preserve format arguments, markup, numeric IDs and BOM.
'''
from __future__ import annotations
import re,collections
from functools import lru_cache
from pathlib import Path
import linked_text_codec as lc,workspace as ws,promotion as pm
from native_ui import sha
PATHS=tuple(d+'/textClient.inc' for d in ('Client','Server/Resource','Source/resource'))
DEFS=tuple(d+'/defineText.h' for d in ('Client','Server/Resource','Source/resource'))
LANGS=lc.LANGUAGES
MAX_ENGLISH=238 # conservative: largest current English entry; scanner limit is 1024
FORMAT=re.compile(r'%(?:%|[-+ #0]*(?:\d+|\*)?(?:\.(?:\d*|\*))?(?:I64|I32|ll|hh|[hlLzjt])?[diouxXfFeEgGaAcCsSp])')
MARK=re.compile(r'#(?:c[0-9a-fA-F]{8}|nb|nc|b)')
def need(ok,msg):
    if not ok:raise ValueError(msg)
def same(root,paths):
    b=pm.safe(root,paths[0]).read_bytes()
    need(all(pm.safe(root,x).read_bytes()==b for x in paths[1:]),'Linked text counterparts differ')
    return b
def tokens(value):
    # Exact ordered tokens, including width, precision and length modifier.
    # Unrecognized formatting is blocked rather than guessed.
    result=[];i=0
    while i<len(value):
        if value[i] in '%#':
            m=(FORMAT if value[i]=='%' else MARK).match(value,i)
            if not m:raise ValueError('Uncharacterized format or markup token')
            result.append(m[0]);i=m.end()
        else:i+=1
    return result
def supported(value):
    if not value or value!=value.strip() or len(value)>MAX_ENGLISH or not value.isascii() or any(ord(c)<32 or ord(c)>126 for c in value) or any(c in value for c in ('\\','"','{','}','//','/*','*/')):
        return False
    try:tokens(value);return True
    except ValueError:return False
@lru_cache(maxsize=2)
def parse(raw,defines):
    need(raw.startswith(b'\xff\xfe'),'Expected native UTF-16LE')
    t=raw[2:].decode('utf-16le','strict')
    need(t.count('\r\n')==t.count('\n') and t.count('\r\n')==t.count('\r'),'Expected native CRLF lines')
    # Existing linked codec offsets assume BMP characters. Fail closed on
    # any surrogate pair rather than using an incorrect byte offset.
    need(all(ord(c)<=65535 for c in t),'Supplementary code points need a new native scanner contract')
    d=lc.parse_text(raw)['entries'];ids=lc.parse_defines(defines)['entries']
    names=[x['id'] for x in d];keys=[x['id'] for x in ids]
    need(len(set(names))==len(names) and len(set(keys))==len(keys) and set(names)<=set(keys),'Duplicate or unresolved text IDs')
    by={x['id']:x['value'] for x in ids};rows=[]
    for x in d:
        need(set(x['languages'])==set(LANGS),'Incomplete language block')
        for a in x['languages'].values():
            need(raw[a['start']:a['end']].decode('utf-16le')==a['value'],'Native text offset mismatch')
        value=x['languages']['ENG']['value']
        rows.append({'id':x['id'],'numeric_id':by[x['id']],'line':x['line'],'languages':x['languages'],'editable':x['id']!='TID_BLANK' and supported(value)})
    return rows
def load(root=ws.ROOT):
    raw=same(root,PATHS);defines=same(root,DEFS)
    return raw,defines,parse(raw,defines)
def listing(q='',page=1,root=ws.ROOT):
    b,defs,rows=load(root);q=str(q).casefold()[:120];page=max(1,min(int(page),10000))
    matches=[x for x in rows if q in (x['id']+' '+x['languages']['ENG']['value']).casefold()]
    return {'sha256':sha(b),'defines_sha256':sha(defs),'total':len(matches),'all_records':len(rows),'editable_records':sum(x['editable'] for x in rows),'page':page,'rows':[{'id':x['id'],'english':x['languages']['ENG']['value'],'editable':x['editable'],'line':x['line']} for x in matches[(page-1)*50:page*50]]}
def inspect(id,root=ws.ROOT):
    b,defs,rows=load(root);x=next((x for x in rows if x['id']==id),None);need(x is not None,'Unknown localization ID')
    value=x['languages']['ENG']['value']
    return {'id':id,'numeric_id':x['numeric_id'],'line':x['line'],'editable':x['editable'],'languages':{k:v['value'] for k,v in x['languages'].items()},'format_tokens':tokens(value) if x['editable'] else [],'sha256':sha(b),'defines_sha256':sha(defs),'max_english':MAX_ENGLISH}
def patch(raw,defines,changes):
    rows=parse(raw,defines);by={x['id']:x for x in rows}
    need(isinstance(changes,list) and 1<=len(changes)<=100,'Choose 1 to 100 English text IDs')
    edits=[];report=[];seen=set()
    for e in changes:
        need(isinstance(e,dict) and set(e)=={'id','english'},'Invalid text edit')
        id=e['id'];v=e['english'];need(isinstance(id,str) and id in by and id not in seen and by[id]['editable'],'Unsupported or repeated English ID')
        seen.add(id);old=by[id]['languages']['ENG']['value']
        need(isinstance(v,str) and supported(v),'Use a nonempty single-line ASCII value within the native draft limit; unsupported escapes or delimiters are blocked')
        need(tokens(old)==tokens(v),'Preserve ordered printf placeholders and native markup exactly')
        if old!=v:
            edits.append({'id':id,'language':'ENG','old_value':old,'new_value':v})
            report.append({'id':id,'before':old,'after':v})
    need(edits,'No changed English values')
    new=lc.render_text_draft(raw,lc.digest(raw),edits)
    after=parse(new,defines);expected={e['id']:e['english'] for e in changes}
    need(len(after)==len(rows),'Text block count changed')
    for a,b in zip(rows,after):
        need(all(a[k]==b[k] for k in ('id','numeric_id','line')),'Linked text identity changed')
        for lang in LANGS:
            need(b['languages'][lang]['value']==(expected.get(a['id'],a['languages'][lang]['value']) if lang=='ENG' else a['languages'][lang]['value']),'Unexpected localization value change')
    return new,report
def draft(data,root=ws.ROOT,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'sha256','defines_sha256','changes'},'Invalid localization draft request')
    b,defs,_=load(root)
    need(data['sha256']==sha(b) and data['defines_sha256']==sha(defs),'Text or linked ID definitions changed; reload')
    new,report=patch(b,defs,data['changes'])
    return ws.export_bundle([(p,b,new) for p in PATHS],'Native localization draft',{'changes':report,'language':'ENG','linked_define_sha256':sha(defs),'preserved_languages':list(LANGS),'format_tokens_preserved':True,'native_engine_verified':False,'note':'Review only; native loading and display QA required.'},drafts=drafts)
