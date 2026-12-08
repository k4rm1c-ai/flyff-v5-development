"""Full native UI field and child-list drafts, retaining untouched bytes."""
from __future__ import annotations
import copy,re
from pathlib import Path
from native_ui import Layout,APP,CTRL,sha
import workspace as ws,ui_usage

BLOCK=re.compile(r'(?m)[ \t]*\{[ \t]*\r?\n(?:(?![ \t]*\}[ \t]*\r?$)[^\r\n]*\r?\n)*[ \t]*\}[ \t]*\r?\n')
LANG=re.compile(r'(?m)^[ \t]*(LANG_[A-Z]+)(?:[ \t]+([^\r\n]*))?[ \t]*\r?$')
EXTRA=re.compile(r'[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]*\r?(?=\n)')
TYPES=('WTYPE_STATIC','WTYPE_BUTTON','WTYPE_EDITCTRL','WTYPE_TEXT','WTYPE_CUSTOM','WTYPE_TABCTRL','WTYPE_LISTBOX','WTYPE_COMBOBOX','WTYPE_TREECTRL','WTYPE_LISTCTRL')
AFIELDS={'width','height','texture','tile','style','format','labels','help'}
CFIELDS={'id','type','texture','tile','rect','style','extra','labels','help'}
LANGS=('LANG_KOR','LANG_ENG','LANG_JAP','LANG_CHI','LANG_THA','LANG_TWN')
def need(ok,msg):
    if not ok:raise ValueError(msg)
def block(s,pos):
    m=BLOCK.match(s,pos);need(m is not None,'Native language block is irregular; use full-text review')
    rows={};spans={};duplicates=set()
    for l in LANG.finditer(s,m.start(),m.end()):
        k=l[1]
        if k in rows:duplicates.add(k);continue
        rows[k]=l[2] or '';spans[k]=(l.span(2) if l[2] is not None else (l.end(1),l.end(1)))
    for k in duplicates:rows.pop(k,None);spans.pop(k,None)
    return rows,spans,m.end()
def field_meta(doc,key):
    a=doc.bykey[key];s=doc.text;ix=int(key.rsplit(':',1)[1]);apps=list(APP.finditer(s));m=apps[ix]
    end=apps[ix+1].start() if ix+1<len(apps) else len(s)
    pos=m.end()+1
    labels,ls,pos=block(s,pos);help_,hs,pos=block(s,pos)
    opening=re.match(r'[ \t]*\{[ \t]*\r?\n',s[pos:]);need(opening,'Native child list is irregular; use full-text review')
    start=pos+opening.end();pos=start
    ar={'values':{**{k:a[k] for k in ('width','height','texture','tile','style')},'format':int(m[7]),'labels':labels,'help':help_},
        'spans':{'texture':m.span(2),'tile':m.span(3),'width':m.span(4),'height':m.span(5),'style':m.span(6),'format':m.span(7),'labels':ls,'help':hs}}
    controls={};structural=True
    cs=list(CTRL.finditer(s,start,end))
    need(len(cs)==len(a['controls']),'Native child count drift')
    for c,cm in zip(a['controls'],cs):
        if s[pos:cm.start()].strip():structural=False
        tail=EXTRA.match(s,cm.end());need(tail,'Unrecognized native control fields')
        labels,ls,stop=block(s,tail.end()+1);help_,hs,stop=block(s,stop)
        controls[c['key']]={'span':(cm.start(),stop),'values':{**{k:c[k] for k in ('id','type','texture','tile','rect','style')},'extra':[int(tail[i]) for i in range(1,5)],'labels':labels,'help':help_},
            'spans':{'type':cm.span(1),'id':cm.span(2),'texture':cm.span(3),'tile':cm.span(4),'rect':[cm.span(i) for i in range(5,9)],'style':cm.span(9),'extra':[tail.span(i) for i in range(1,5)],'labels':ls,'help':hs}}
        pos=stop
    closing=re.match(r'[ \t\r\n]*\}',s[pos:end]);need(closing,'Native child closing brace missing')
    insert=pos+closing.end()-1
    if not re.fullmatch(r'\s*',s[pos+closing.end():end]):structural=False
    return ar,controls,insert,structural
def inspect(doc,key):
    try:
        a,c,_,structural=field_meta(doc,key)
        return {'editable':True,'structural':structural,'applet':a['values'],'controls':{k:v['values'] for k,v in c.items()},'types':list(TYPES),
                'note':'All recognized fields editable. Irregular/commented records retain geometry editing and full-text review.'}
    except ValueError as e:return {'editable':False,'structural':False,'note':str(e)}
def valid_field(k,v,old=None):
    if k in ('labels','help'):
        need(isinstance(v,dict) and set(v)<=set(LANGS),'Unknown localization field')
        need(all(isinstance(x,str) and len(x)<=240 and not any(ord(c)<32 or c in '\r\n' for c in x) for x in v.values()),'Invalid native localized string')
    elif k=='texture':
        need(isinstance(v,str) and (v=='' or re.fullmatch(r'[A-Za-z0-9_ .()-]{1,120}\.(?:tga|bmp|dds|png|jpg)',v,re.I)),'Use a native texture filename, not a path')
    elif k=='style':
        need(isinstance(v,str) and re.fullmatch(r'(?:0[xX][0-9a-fA-F]{1,8}|\d{1,10})',v) and 0<=int(v,16 if v.lower().startswith('0x') else 10)<=0xffffffff,'Invalid DWORD style')
    elif k in ('width','height'):need(type(v) is int and 16<=v<=4096,'Invalid window size')
    elif k=='tile':need(type(v) is int and -2147483648<=v<=2147483647,'Invalid tile field')
    elif k=='format':need(type(v) is int and v in (21,26),'Unsupported native surface format')
    elif k=='rect':need(isinstance(v,list) and len(v)==4 and all(type(i) is int and abs(i)<=8192 for i in v) and v[0]<v[2] and v[1]<v[3],'Invalid rectangle')
    elif k=='extra':need(isinstance(v,list) and len(v)==4 and all(type(i) is int and -2147483648<=i<=2147483647 for i in v),'Invalid native control flags')
    elif k=='id':need(isinstance(v,str) and re.fullmatch(r'WIDC_\w{1,100}',v,re.ASCII),'Use a WIDC_ identifier')
    elif k=='type':need(v in TYPES,'Unsupported native control type')
    else:raise ValueError('Unsupported native field: '+k)
def edits_for(meta,fields,allowed,changes):
    need(isinstance(fields,dict) and set(fields)<=allowed,'Unsupported native fields')
    result=copy.deepcopy(meta['values'])
    for k,v in fields.items():
        valid_field(k,v)
        old=result[k]
        if k in ('labels','help'):
            need(set(v)<=set(meta['spans'][k]),'Missing or ambiguous language field; use full-text review')
            for lang,value in v.items():
                if value==old[lang]:continue
                span=meta['spans'][k][lang]
                # Empty field without a separating space needs one.
                changes.append((span,(' ' if span[0]==span[1] and not old[lang] else '')+value))
                result[k][lang]=value
        elif v!=old:
            if k in ('extra','rect'):changes.extend((span,str(i)) for span,i in zip(meta['spans'][k],v))
            else:changes.append((meta['spans'][k],str(v)))
            result[k]=copy.deepcopy(v)
    return result
def record_text(v,nl):
    # Added record follows the exact V5 native control header + title/tooltip structure.
    header='    '+v['type']+' '+v['id']+' "'+v['texture']+'" '+str(v['tile'])+' '+' '.join(map(str,v['rect']))+' '+v['style']+' '+' '.join(map(str,v['extra']))
    lines=[header]
    for field,comment in (('labels','Title String'),('help','ToolTip')):
        lines+=['    {','    // '+comment]+['    '+k+' '+v[field].get(k,'') for k in LANGS]+['    }']
    return nl.join(lines)+nl
def apply_controls(doc,specs,root=ws.ROOT,check_source=True):
    need(isinstance(specs,list) and 1<=len(specs)<=206,'Select one or more native applets')
    changes=[];review=[];seen=set();expected={};missing_ids=set();count=0;removed=added=reordered=0
    idx=None
    def source():
        nonlocal idx
        if idx is None:idx=ui_usage.scan(root,fresh=check_source)
        return idx
    def policy(c):
        try:return ui_usage.control_policy(source(),c)
        except (ValueError,OSError):return {'allowed':False,'reason':'Source dependency scan unavailable'}
    def identity(name):
        try:return source()['values'].get(name,set())
        except (ValueError,OSError):return set()
    nl='\r\n' if '\r\n' in doc.text else '\n'
    for spec in specs:
        need(isinstance(spec,dict) and set(spec) in ({'key','fields','controls'},{'key','fields','controls','order'}),'Invalid applet edit')
        key=spec['key'];need(key in doc.bykey and key not in seen,'Unknown or duplicate applet')
        seen.add(key);a=doc.bykey[key];am,cm,insert,structural=field_meta(doc,key)
        av=edits_for(am,spec['fields'],AFIELDS,changes);count+=len(spec['fields'])
        desired={k:copy.deepcopy(x['values']) for k,x in cm.items()}
        base_by={c['key']:c for c in a['controls']}
        need(isinstance(spec['controls'],list) and len(spec['controls'])<=500,'Invalid control edits')
        control_seen=set();append=[]
        for e in spec['controls']:
            need(isinstance(e,dict) and 'key' in e,'Invalid control edit')
            k=e['key'];need(k not in control_seen,'Duplicate control edit');control_seen.add(k);count+=1
            if e.get('delete') is True:
                need(set(e)=={'key','delete'} and k in cm and structural,'Structural change requires a regular native child list')
                pol=policy(base_by[k])
                if not pol['allowed']:review.append(base_by[k]['id']+': '+pol['reason'])
                changes.append((cm[k]['span'],''));desired.pop(k);removed+=1
            elif 'add' in e:
                need(set(e)=={'key','add'} and structural and isinstance(k,str) and re.fullmatch(r'new:\d+',k),'Invalid new control')
                v=e['add'];need(isinstance(v,dict) and set(v)==CFIELDS,'New control needs all native fields')
                for field,value in v.items():valid_field(field,value)
                need(set(v['labels'])<=set(LANGS) and set(v['help'])<=set(LANGS),'Unknown language')
                v=copy.deepcopy(v)
                for field in ('labels','help'):v[field]={x:v[field].get(x,'') for x in LANGS}
                pol=policy({**v,'key':k})
                if not pol['allowed']:review.append(v['id']+': '+pol['reason'])
                if len(identity(v['id']))!=1:
                    review.append(v['id']+': define or resolve native ID in resdata.h before deployment.')
                    if not identity(v['id']):missing_ids.add(v['id'])
                desired[k]=v;append.append(record_text(v,nl));added+=1
            else:
                need(set(e)=={'key','fields'} and k in cm,'Invalid existing control edit')
                v=edits_for(cm[k],e['fields'],CFIELDS,changes)
                if any(v[f]!=cm[k]['values'][f] for f in ('id','type')):
                    review.append(base_by[k]['id']+': identity/type change requires source review.')
                    if v['id']!=cm[k]['values']['id'] and not identity(v['id']):missing_ids.add(v['id'])
                if v['extra']!=cm[k]['values']['extra']:review.append(v['id']+': group/flag fields changed; review native behavior.')
                desired[k]=v
        if append:changes.append(((insert,insert),''.join(append)))
        if 'order' in spec:
            order=spec['order'];natural=list(desired)
            need(structural and isinstance(order,list) and all(isinstance(k,str) for k in order) and len(order)==len(natural) and set(order)==set(natural),'Invalid or irregular native control order')
            if order!=natural:
                # Preserve each authored record including its original indentation,
                # localized strings and whitespace. Only move whole child records.
                start=next(iter(cm.values()))['span'][0] if cm else insert
                previous=start;payloads={}
                for k,m in cm.items():
                    lo,hi=m['span'];gap=doc.text[previous:lo];previous=hi
                    if k not in desired:continue
                    payload=doc.text[lo:hi]
                    for (l,h),value in sorted((x for x in changes if lo<=x[0][0] and x[0][1]<=hi and x[0]!=(insert,insert)),reverse=True):
                        payload=payload[:l-lo]+value+payload[h-lo:]
                    payloads[k]=gap+payload
                tail=doc.text[previous:insert]
                for k in natural:
                    if k not in cm:payloads[k]=record_text(desired[k],nl)
                # Tab/notification order of code-dependent controls needs review.
                protected={k for k in natural if not policy({**desired[k],'key':k})['allowed']}
                if [k for k in order if k in protected]!=[k for k in natural if k in protected]:
                    review.append(a['id']+': native interactive/control initialization order changed; review C++ and tab order.')
                changes=[x for x in changes if not (start<=x[0][0] and x[0][1]<=insert)]
                changes.append(((start,insert),''.join(payloads[k] for k in order)+tail))
                desired={k:desired[k] for k in order}
                reordered+=sum(k!=v for k,v in zip(natural,order))
        # Preserve old exceptions; reject introduced rectangle violations.
        for k,v in desired.items():
            if k not in cm or v['rect']!=cm[k]['values']['rect'] or ((av['width'],av['height'])!=(a['width'],a['height']) and Layout.rect_ok(cm[k]['values']['rect'],a['width'],a['height'])):
                need(Layout.rect_ok(v['rect'],av['width'],av['height']),v['id']+': rectangle outside applet')
        ids=[v['id'] for v in desired.values()]
        need(len(ids)==len(set(ids)),'Duplicate control identifier within applet')
        if added or any('id' in e.get('fields',{}) for e in spec['controls']):
            # Numeric aliases can share a name-independent native ID.
            numbers={}
            for k,v in desired.items():
                for n in identity(v['id']):
                    if n in numbers and (k not in cm or numbers[n] not in cm or v['id']!=cm[k]['values']['id'] or desired[numbers[n]]['id']!=cm[numbers[n]]['values']['id']):
                        raise ValueError('Duplicate numeric control ID in applet')
                    numbers[n]=k
        expected[key]=(av,desired)
    need(count<=1000,'Too many native edits')
    need(changes,'No changed fields')
    text=doc.text
    for (lo,hi),value in sorted(changes,key=lambda x:x[0],reverse=True):text=text[:lo]+value+text[hi:]
    raw=doc.bom+text.encode(doc.enc,'strict');need(len(raw)<=16*1024*1024,'Native UI resource too large')
    after=Layout(raw)
    need(len(after.apps)==len(doc.apps) and [a['id'] for a in after.apps]==[a['id'] for a in doc.apps],'Unexpected applet structure')
    for old,new in zip(doc.apps,after.apps):
        if old['key'] not in expected:
            need(old==new,'Unedited applet changed');continue
        av,desired=expected[old['key']]
        am,cm,_,_=field_meta(after,new['key'])
        need(am['values']==av,'Applet field round-trip mismatch')
        need(list(x['values'] for x in cm.values())==list(desired.values()),'Control field round-trip mismatch')
    return raw,{'applet_count':len(after.apps),'control_count':sum(len(a['controls']) for a in after.apps),'changed_fields':len(changes),'removed_controls':removed,'added_controls':added,'reordered_controls':reordered,'review_reasons':sorted(set(review)),'missing_ids':sorted(missing_ids),'deployment_supported':not review,'runtime_modified':False,'ui_edit_v2':{'sha256':sha(doc.raw),'applets':specs}}
def window_record(v,nl):
    # A new resource definition is deliberately not a C++ registration.
    lines=[f'{v["id"]} "{v["texture"]}" {v["tile"]} {v["width"]} {v["height"]} {v["style"]} {v["format"]}']
    for field,comment in (('labels','Title String'),('help','Help Key')):
        lines+=['{','// '+comment]+[k+' '+v[field].get(k,'') for k in LANGS]+['}']
    return nl.join(lines+['{'])+nl+''.join(record_text(c,nl) for c in v['controls'])+'}'+nl

def apply(doc,specs,root=ws.ROOT,check_source=True):
    need(isinstance(specs,list) and 1<=len(specs)<=256,'Select one or more native applets')
    lifecycle=[s for s in specs if isinstance(s,dict) and ('create' in s or 'delete_window' in s)]
    if not lifecycle:return apply_controls(doc,specs,root,check_source)
    existing=[s for s in specs if not (isinstance(s,dict) and ('create' in s or 'delete_window' in s))]
    need(all(isinstance(s,dict) and isinstance(s.get('key'),str) for s in specs),'Invalid applet identity')
    need(len({s['key'] for s in specs})==len(specs),'Duplicate applet edit')
    need(len(lifecycle)<=32,'Up to 32 new or removed windows per draft')
    current,meta=apply_controls(doc,existing,root,check_source) if existing else (doc.raw,{'changed_fields':0,'added_controls':0,'removed_controls':0,'reordered_controls':0,'review_reasons':[],'missing_ids':[]})
    d=Layout(current);idx=ui_usage.scan(root,fresh=check_source);need(not idx['errors'],'Incomplete source reference scan')
    names={a['id'].casefold() for a in doc.apps}
    declarations={n.casefold() for n in idx['values']}
    nl='\r\n' if '\r\n' in d.text else '\n'
    additions=[];removed=set();ids=set(meta['missing_ids']);review=list(meta['review_reasons']);added_controls=0;removed_controls=0
    for s in lifecycle:
        k=s['key']
        if 'create' in s:
            need(set(s)=={'key','create'} and re.fullmatch(r'draft:\d+',k),'Invalid draft window identity')
            v=copy.deepcopy(s['create'])
            need(isinstance(v,dict) and set(v)==AFIELDS|{'id','controls'},'New applet needs all native fields')
            appid=v['id'];need(isinstance(appid,str) and re.fullmatch(r'APP_[A-Z0-9_]{1,90}',appid),'Use a new APP_ identifier')
            need(appid.casefold() not in names|declarations and not idx['counts'].get(appid,0),'Applet identifier already defined or referenced')
            names.add(appid.casefold());ids.add(appid)
            for f in AFIELDS:valid_field(f,v[f])
            for field in ('labels','help'):v[field]={x:v[field].get(x,'') for x in LANGS}
            controls=v['controls'];need(isinstance(controls,list) and len(controls)<=200,'Too many new window controls')
            control_names=set();numeric=set()
            for c in controls:
                need(isinstance(c,dict) and set(c)==CFIELDS,'New window control needs all native fields')
                for f in CFIELDS:valid_field(f,c[f])
                for f in ('labels','help'):c[f]={x:c[f].get(x,'') for x in LANGS}
                need(Layout.rect_ok(c['rect'],v['width'],v['height']),c['id']+': rectangle outside applet')
                name=c['id'];need(name.casefold() not in control_names,'Duplicate control identifier')
                control_names.add(name.casefold())
                vals=idx['values'].get(name,set())
                need(len(vals)<=1 and not numeric.intersection(vals),'Duplicate or ambiguous native numeric control ID')
                numeric.update(vals)
                if not vals:
                    need(name.casefold() not in declarations,'Control identifier casing differs from header')
                    ids.add(name)
            additions.append((k,v));added_controls+=len(controls)
            review.append(appid+': new resource window and proposed ID; register/open it in native C++ and rebuild before use.')
        else:
            need(set(s)=={'key','delete_window'} and s['delete_window'] is True and k in doc.bykey,'Invalid window deletion')
            _,_,_,structural=field_meta(doc,k);need(structural,'Commented/irregular applet requires full-text review')
            removed.add(k);removed_controls+=len(doc.bykey[k]['controls'])
            review.append(doc.bykey[k]['id']+': removing whole window requires review of all native callers and registrations.')
    need(len(doc.apps)-len(removed)+len(additions)>0,'Keep at least one applet')
    # Delete only regular, complete records, after applying existing field edits.
    # The canonical document is not rewritten or renumbered in memory until all
    # exact preimage edits are complete.
    matches=list(APP.finditer(d.text));chunks=[]
    for i,a in enumerate(d.apps):
        if a['key'] not in removed:continue
        start=matches[i].start();end=matches[i+1].start() if i+1<len(matches) else len(d.text)
        chunks.append((start,end))
    text=d.text
    for lo,hi in reversed(chunks):text=text[:lo]+text[hi:]
    if additions:
        if not text.endswith('\n'):text+=nl
        text+=nl+''.join(window_record(v,nl) for _,v in additions)
    raw=d.bom+text.encode(d.enc,'strict');need(len(raw)<=16*1024*1024,'Native UI resource too large')
    after=Layout(raw)
    retained=[a for a in d.apps if a['key'] not in removed]
    need([a['id'] for a in after.apps]==[a['id'] for a in retained]+[v['id'] for _,v in additions],'Window lifecycle round trip failed')
    # Exact retained record slices prove that all fields, comments and
    # non-English strings survive even when the positional keys shift.
    before_records=[d.text[m.start():matches[i+1].start() if i+1<len(matches) else len(d.text)] for i,m in enumerate(matches) if d.apps[i]['key'] not in removed]
    final_matches=list(APP.finditer(after.text))
    after_records=[after.text[m.start():final_matches[i+1].start() if i+1<len(final_matches) else len(after.text)] for i,m in enumerate(final_matches[:len(retained)])]
    need(len(before_records)==len(after_records) and all(x==y or (i==len(before_records)-1 and additions and y==x+nl) for i,(x,y) in enumerate(zip(before_records,after_records))),'Retained window bytes changed')
    for (_,v),a in zip(additions,after.apps[len(retained):]):
        am,cm,_,_=field_meta(after,a['key'])
        need(am['values']=={k:v[k] for k in AFIELDS} and [x['values'] for x in cm.values()]==v['controls'],'New applet fields changed')
    return raw,{**meta,'applet_count':len(after.apps),'control_count':sum(len(a['controls']) for a in after.apps),'changed_fields':meta['changed_fields']+len(lifecycle),'added_windows':len(additions),'removed_windows':len(removed),'added_controls':meta['added_controls']+added_controls,'removed_controls':meta['removed_controls']+removed_controls,'missing_ids':sorted(ids),'review_reasons':sorted(set(review)),'deployment_supported':False,'runtime_modified':False,'ui_edit_v2':{'sha256':sha(doc.raw),'applets':specs}}

def replay(old,new,intent,root=ws.ROOT):
    need(isinstance(intent,dict) and set(intent)=={'sha256','applets'} and intent['sha256']==sha(old),'Structural UI baseline changed')
    raw,meta=apply(Layout(old),intent['applets'],root,check_source=True)
    need(meta['deployment_supported'],'UI change requires C++/native dependency review; no direct deployment')
    need(raw==new,'UI draft does not match structural edit replay')
    return meta

def preview(doc,data,root=ws.ROOT):
    import native_ui_preview as p
    need(isinstance(data,dict) and set(data)=={'sha256','applet'},'Invalid UI edit preview')
    need(data['sha256']==sha(doc.raw),'Native resource changed; reopen editor')
    spec=data['applet'];raw,meta=apply(doc,[spec],root,check_source=False)
    edited=Layout(raw)
    if 'create' in spec:
        a=edited.apps[-1];keys=[f'draft-control:{i}' for i in range(len(a['controls']))]
    else:
        a=edited.bykey[spec['key']]
        removed={x['key'] for x in spec['controls'] if x.get('delete') is True}
        keys=[x['key'] for x in doc.bykey[a['key']]['controls'] if x['key'] not in removed]+[x['key'] for x in spec['controls'] if 'add' in x]
        keys=spec.get('order',keys)
    need(len(keys)==len(a['controls']),'Preview identity mismatch')
    result=p.render_skin(edited,{'key':a['key'],'sha256':sha(raw),'width':a['width'],'height':a['height'],'rects':{}},root)
    appearance=p.appearance(edited,a['key'],root)
    for k,c in zip(keys,appearance['controls']):c['key']=k
    if 'create' in spec:appearance['key']=spec['key'];appearance['effective_record']=None
    return {**result,'appearance':appearance,'review_reasons':meta['review_reasons'],'deployment_supported':meta['deployment_supported']}

def header_proposal(root,names):
    # Generate a review-only header pair for newly authored identities.
    # Never promote this bundle directly: C++ registration and a matched build
    # remain required for new identifiers.
    paths=('Client/resdata.h','Source/resource/resdata.h')
    raw=(Path(root)/paths[0]).read_bytes()
    need((Path(root)/paths[1]).read_bytes()==raw,'Native ID headers differ; review separately')
    text,enc,bom=ws.decode_text(raw)
    declarations=re.findall(r'(?m)^\s*#define[ \t]+(\w+)[ \t]+([^\r\n]+)',text)
    existing={k for k,_ in declarations}
    used={int(x,16 if x.lower().startswith('0x') else 10) for _,value in declarations for x in re.findall(r'\b(?:0x[0-9a-fA-F]+|[0-9]+)\b',value)}
    names=sorted(set(names));need(len(names)<=100 and len({n.casefold() for n in names})==len(names),'Too many or ambiguous new native IDs')
    result={};next_id=2300
    for name in names:
        need(re.fullmatch(r'(?:WIDC_|APP_)\w{1,100}',name,re.ASCII) and name.casefold() not in {n.casefold() for n in existing},'Native ID already declared or invalid')
        while next_id in used:next_id+=1
        need(next_id<30000,'No proposed native control IDs available')
        result[name]=next_id;used.add(next_id);next_id+=1
    if not result:return [],{}
    matches=list(re.finditer(r'(?m)^[ \t]*#endif\b[^\r\n]*',text));need(matches,'Header guard not found')
    nl='\r\n' if '\r\n' in text else '\n'
    anchor=matches[-1].start()
    addition='// Original Studio proposed control IDs; source review required.'+nl+''.join('#define '+k+' '+str(v)+nl for k,v in result.items())+nl
    out=bom+(text[:anchor]+addition+text[anchor:]).encode(enc,'strict')
    return [(p,raw,out) for p in paths],result
