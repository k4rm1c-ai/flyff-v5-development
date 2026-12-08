"""Native UI locations and conservative structural-edit dependency checks."""
from pathlib import Path
import re,collections,threading
import workspace as ws
from native_ui import APP,CTRL,sha

TOKEN=re.compile(rb'\b(?:APP|WIDC)_[A-Za-z0-9_]+\b')
DEFINITION=re.compile(rb'(?m)^\s*#define\s+((?:APP|WIDC)_\w+)\s+(\d+|0x[0-9a-fA-F]+)\b')
EXT={'.cpp','.c','.h','.hpp','.inl','.rc','.def'}
SKIP={'thirdparty','third_party','external','vendor','corejsonvendor','debug','release','build','run','backups','private','secrets'}
LOCK=threading.RLock()
_cache={}
RUNTIME={
 'Element Change':{'path':'Source/Program/_Interface/WndElementChangeV1.h','symbol':'class CWndElementChangeV1','opening':'Use Scroll of Element Change; controls are constructed in C++.'},
 'Duration removal confirmation':{'path':'Source/Program/_Interface/wndcommitem.cpp','symbol':'class CWndDurationCancelConfirmV1','opening':'In game: J > Duration > double-click or right-click a removable effect.'},
 'Message boxes (dynamic children)':{'path':'Source/Program/_Interface/WndMessageBox.cpp','symbol':'void CWndMessageBox::OnInitialUpdate','opening':'Login, confirmations and notices; message text and buttons are created by C++.'},
}
def need(ok,msg):
    if not ok:raise ValueError(msg)
def scan(root=ws.ROOT, fresh=False):
    root=Path(root).resolve();base=root/'Source/Program';paths=[]
    for p in base.rglob('*'):
        rel=p.relative_to(root).as_posix()
        if p.suffix.lower() not in EXT or not p.is_file() or any(x.casefold() in SKIP for x in p.relative_to(base).parts[:-1]):continue
        if ws.restricted(rel):continue
        if p.is_symlink() or ws.is_reparse(p):continue
        if p.name.casefold()=='resdata.h':continue
        paths.append(p)
    need(0<len(paths)<=6000,'Source reference scan unavailable or too large')
    paths.sort()
    headers=[root/'Client/resdata.h',root/'Source/resource/resdata.h']
    signature=tuple((str(p),p.stat().st_size,p.stat().st_mtime_ns) for p in paths+headers)
    with LOCK:
        if not fresh and str(root) in _cache and _cache[str(root)][0]==signature:return _cache[str(root)][1]
        values=collections.defaultdict(set);aliases=collections.defaultdict(set)
        for p in headers:
            for n,v in DEFINITION.findall(p.read_bytes()):
                name=n.decode();number=int(v,16 if v.lower().startswith(b'0x') else 10);values[name].add(number);aliases[number].add(name)
        refs=collections.defaultdict(list);counts=collections.Counter();literal_refs=set();errors=[]
        for p in paths:
            rel=p.relative_to(root).as_posix()
            try:
                need(p.stat().st_size<=5_000_000,'Source file too large')
                raw=p.read_bytes()
            except (OSError,ValueError) as e:errors.append(rel);continue
            # Scan even commented and inactive source to fail closed on deletion.
            # Literal GetDlgItem/Find control calls are also conservatively protected.
            for x in re.findall(rb'\b(?:GetDlgItem|GetWndBase|GetApplet)\s*\(\s*(\d+|0x[0-9a-fA-F]+)\s*\)',raw):
                literal_refs.add(int(x,16 if x.lower().startswith(b'0x') else 10))
            matches=list(TOKEN.finditer(raw))
            if not matches:continue
            lines=raw.splitlines();digest=sha(raw)
            for i,line in enumerate(lines,1):
                for t in set(TOKEN.findall(line)):
                    k=t.decode();counts[k]+=1
                    if len(refs[k])<30:
                        refs[k].append({'path':rel,'line':i,'sha256':digest,'preview':line.decode('cp949',errors='replace').strip()[:220]})
        result={'values':values,'aliases':aliases,'refs':refs,'counts':counts,'literal_refs':literal_refs,'scanned_files':len(paths),'errors':errors}
        _cache[str(root)]=(signature,result)
        return result
def symbols(index,name):
    vals=index['values'].get(name,set())
    names={name}
    for v in vals:names.update(index['aliases'][v])
    return vals,names
def control_policy(index,c):
    vals,names=symbols(index,c['id'])
    count=sum(index['counts'][n] for n in names)
    if c['type']!='WTYPE_STATIC':reason='Interactive or runtime control; removal requires source review.'
    elif len(vals)!=1:reason='Native numeric control identity is ambiguous or missing.'
    elif count or vals&index['literal_refs']:reason='Control ID or numeric alias is referenced by source; removal requires source review.'
    elif index['errors']:reason='Source scan incomplete; removal requires source review.'
    else:reason=''
    return {'key':c['key'],'allowed':not reason,'reason':reason or 'Unreferenced static element; paired resource deletion available.','reference_count':count}
def references(index,name):
    _,names=symbols(index,name)
    rows={ (x['path'],x['line']):x for n in names for x in index['refs'].get(n,[]) }
    def order(x):
        text=x['preview'];return (0 if 'AddAppletFunc(' in text else 1 if 'InitDialog(' in text else 2 if 'CreateApplet(' in text else 3 if 'AppendMenu(' in text else 4,x['path'],x['line'])
    return sorted(rows.values(),key=order)[:18]
def location(doc,key,root=ws.ROOT):
    a=doc.bykey[key];idx=scan(root)
    refs=references(idx,a['id'])
    shortcut=''
    for r in refs:
        if 'AddAppletFunc(' in r['preview'] and not r['preview'].lstrip().startswith('//'):
            m=re.search(r",\s*'([A-Z0-9])'\s*\)",r['preview'])
            if m:shortcut=m[1];break
    paths=[]
    for r in refs:
        if 'InitDialog(' in r['preview'] or 'CreateApplet(' in r['preview'] or 'AddAppletFunc(' in r['preview'] or 'AppendMenu(' in r['preview']:
            paths.append(r)
    m=list(APP.finditer(doc.text))[int(key.split(':')[-1])]
    line=doc.text.count('\n',0,m.start())+1
    used={n for c in a['controls'] for n in symbols(idx,c['id'])[1]}
    available=[]
    for name,vals in sorted(idx['values'].items()):
        if not name.startswith('WIDC_') or len(vals)!=1 or name in used:continue
        number=next(iter(vals));aliases=idx['aliases'][number]
        if aliases&used or number in idx['literal_refs'] or any(idx['counts'][n] or n.startswith('APP_') for n in aliases):continue
        if not idx['errors']:available.append(name)
    return {'resource':'Client/resdata.inc','mirror':'Source/resource/resdata.inc','line':line,'available_static_ids':available[:150],
            'applet':a['id'],'numeric_ids':sorted(idx['values'].get(a['id'],set())),
            'shortcut':shortcut or None,'references':refs,'opening_references':paths[:8],
            'deletion':[control_policy(idx,c) for c in a['controls']],
            'scanned_files':idx['scanned_files'],'scan_complete':not idx['errors'],
            'note':'Source references include inactive branches and shared control IDs. Runtime placement and generated controls can differ from resource preview.'}
def runtime_locations(root=ws.ROOT):
    out=[]
    for name,row in RUNTIME.items():
        p=Path(root)/row['path']
        if not p.is_file():continue
        raw=p.read_bytes();lines=raw.decode('latin1').splitlines()
        line=next((i for i,l in enumerate(lines,1) if row['symbol'] in l),None)
        if line:out.append({'name':name,**row,'line':line,'sha256':sha(raw)})
    return out
def deletion_review(doc,patches,root=ws.ROOT,fresh=True):
    targets={p['key'] for p in patches if p.get('delete') is True}
    if not targets:return []
    try:idx=scan(root,fresh=fresh)
    except (ValueError,OSError):return [{'key':k,'allowed':False,'reason':'Source reference scan unavailable; structural review only.'} for k in sorted(targets)]
    return [control_policy(idx,c) for a in doc.apps for c in a['controls'] if c['key'] in targets]
