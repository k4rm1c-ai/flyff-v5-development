"""Project-wide catalog and review-only drafts. Never executes project files."""
from __future__ import annotations
import base64, concurrent.futures, difflib, hashlib, json, os, re, stat, threading, time, uuid
from collections import Counter
from pathlib import Path
from native_ui import Layout,sha
ROOT=Path(__file__).resolve().parents[2]
STUDIO=ROOT/'ResourceStudio'
DRAFTS=STUDIO/'Drafts'/'OriginalStudio'
ROOTS=('Client','Server','Source','Database','ResourceStudio','Tools','Tests','Build','Run','Docs','Deploy','scripts')
MAX_TEXT=2_000_000
IMAGE={'.dds','.tga','.bmp','.png','.jpg','.jpeg','.gif','.webp'}
AUDIO={'.wav','.mp3','.ogg'}
MODEL={'.o3d','.chr','.ani','.sfx'}
TEXT={'.txt','.inc','.h','.hpp','.cpp','.c','.inl','.json','.jsonl','.csv','.ini','.cfg','.md','.xml','.sql','.py','.ps1','.bat','.cmd','.html','.css','.js','.ts','.vcxproj','.sln','.cmake','.log','.yml','.yaml','.rgn','.wld','.rc','.def','.lua','.prj','.in','.rst','.filters','.sh','.props','.targets','.dyo'}
PROTECTED_EXT={'.key','.pem','.pfx','.p12','.crt','.der','.cer','.savepacket','.bak','.mdf','.ldf','.dpapi','.kdbx','.pdb','.dmp','.env','.ini','.cfg'}
PROTECTED_NAME=re.compile(r'(?i)(password|credential|secret|private.?key|auth.?token|\.env(?:\.|$)|account(?:server|client)?\.ini|voice.*\.ini)')
def restricted(rel):
    p=Path(rel);parts={s.casefold() for s in p.parts}
    return p.suffix.casefold() in PROTECTED_EXT or bool(PROTECTED_NAME.search(p.name)) or bool(parts&{'backups','revisionbackups','originalstudiopromotions','corejsoncandidates','pendingsaves','pendingsavesv2','.git','certificates','private','secrets'}) or ('database' in parts and ('diagnostics' in parts or p.suffix.lower() in ('.log','.json','.out','.err'))) or p.suffix.lower()=='.log'
def category(rel):
    p=Path(rel);ext=p.suffix.lower();n=p.name.lower();d=p.parts[0] if p.parts else ''
    if restricted(rel):return 'Protected / metadata'
    if n=='resdata.inc' or n=='resdata.h' or n.startswith(('wndstyle','appdefine')):return 'UI resources'
    if ext in IMAGE:return 'Textures & images'
    if ext in AUDIO:return 'Audio'
    if ext in MODEL:return 'Models / animation / effects'
    if ext in ('.lnd','.wld','.rgn','.dyo'):return 'World & terrain'
    if re.search(r'(?i)propSkill|defineSkill|skilltree|skilltitle',n):return 'Skills'
    if re.search(r'(?i)propItem|defineItem|packitem|itemupgrade',n):return 'Items'
    if re.search(r'(?i)propMover|defineObj|monstercoll',n):return 'Monsters & NPCs'
    if re.search(r'(?i)drop|treasure|reward',n):return 'Drops & rewards'
    if re.search(r'(?i)quest|character\\.inc',n):return 'Quests & NPC scripts'
    if re.search(r'(?i)weather|moon|event',n):return 'Events & weather'
    if re.search(r'(?i)textclient|textserver|definetext|locale|\\.txt\\.txt',n):return 'Localization'
    if d=='Database' or ext=='.sql':return 'Database & SQL'
    if d in ('Build','Run','Tests','Deploy','scripts'):return 'Builds & QA'
    if d=='Source':return 'Source code'
    if d in ('Docs','ResourceStudio','Tools'):return 'Studio & documentation'
    if d in ('Client','Server'):return 'Game files & settings'
    return 'Project files'
def is_reparse(p):
    try:return bool(getattr(p.lstat(),'st_file_attributes',0)&getattr(stat,'FILE_ATTRIBUTE_REPARSE_POINT',1024))
    except OSError:return True
class Catalog:
    def __init__(self,root=ROOT):
        self.root=root.resolve();self.lock=threading.RLock();self.rows=[];self.byid={};self.errors=[];self.updated=0
    def _tree(self,p):
        rows=[];errors=[]
        def err(e):errors.append(type(e).__name__)
        for base,dirs,files in os.walk(p,followlinks=False,onerror=err):
            dirs[:]=[d for d in dirs if not is_reparse(Path(base)/d) and d.casefold() not in ('.git','__pycache__','.vs','node_modules')]
            for f in files:
                q=Path(base)/f
                try:
                    if q.is_symlink() or is_reparse(q):continue
                    st=q.stat();rel=q.relative_to(self.root).as_posix();rows.append(self._row(rel,st))
                except OSError:errors.append('unreadable entry')
        return rows,errors
    def _row(self,rel,st):
        p=Path(rel);return {'id':rel,'name':p.name,'folder':p.parent.as_posix(),'root':p.parts[0] if len(p.parts)>1 else '(root)','extension':p.suffix.lower() or '(none)','category':category(rel),'size':st.st_size,'mtime':int(st.st_mtime),'protected':restricted(rel)}
    def refresh(self):
        entries=[self.root/d for d in ROOTS if (self.root/d).is_dir() and not is_reparse(self.root/d)]
        rows=[];errors=[]
        with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:
            for a,b in pool.map(self._tree,entries):rows.extend(a);errors.extend(b)
        for p in self.root.iterdir():
            if p.is_file() and not is_reparse(p):rows.append(self._row(p.name,p.stat()))
        rows.sort(key=lambda x:x['id'].casefold())
        with self.lock:self.rows=rows;self.byid={x['id']:x for x in rows};self.errors=errors;self.updated=time.time()
        return self.stats()
    def stats(self):
        with self.lock:
            return {'count':len(self.rows),'bytes':sum(x['size'] for x in self.rows),'roots':dict(Counter(x['root'] for x in self.rows)),'categories':dict(Counter(x['category'] for x in self.rows)),'extensions':dict(Counter(x['extension'] for x in self.rows)),'errors':len(self.errors),'updated':self.updated,'workers':16,'root':str(self.root)}
    def search(self,q='',root='',kind='',page=1,limit=80):
        q=q.casefold().strip();page=max(1,min(100000,int(page)));limit=max(1,min(200,int(limit)))
        with self.lock:
            found=[x for x in self.rows if (not q or all(v in x['id'].casefold() for v in q.split())) and (not root or x['root']==root) and (not kind or x['category']==kind)]
        return {'total':len(found),'page':page,'limit':limit,'rows':found[(page-1)*limit:page*limit]}
    def resolve(self,rel):
        with self.lock:row=self.byid.get(rel)
        if row is None:raise ValueError('File is not in the project catalog')
        original=self.root/rel
        p=self.root
        for part in Path(rel).parts:
            p=p/part
            if p.is_symlink() or is_reparse(p):raise ValueError('File is linked or moved')
        p=original.resolve()
        if not p.is_relative_to(self.root) or not p.is_file():raise ValueError('File moved or is outside project')
        return p,row
    def inspect(self,rel):
        p,row=self.resolve(rel);result=dict(row,mode='metadata',size=p.stat().st_size)
        if row['protected']:result['note']='Protected file. Metadata only; no credentials, private backup contents or raw logs are served.';return result
        ext=p.suffix.lower();size=result['size']
        if size>16*1024*1024:result['note']='Large binary or text file; metadata only in this release.';return result
        raw=p.read_bytes();result['sha256']=sha(raw)
        if ext in IMAGE|AUDIO|{'.o3d'}:
            try:
                import asset_preview
                result.update(asset_preview.preview(p,result['sha256']));result['mode']='asset'
            except (ValueError,OSError,ImportError) as e:result['note']='Specialized preview unavailable: '+str(e)[:200]
        elif ext in TEXT and size<=MAX_TEXT:
            try:
                t,encoding,bom=decode_text(raw);result.update(mode='text',text=t,encoding=encoding,bom=bom.hex(),editable=editable(row))
            except (UnicodeError,ValueError):result['note']='Unknown or binary encoding. Metadata only.'
        return result
def editable(row):
    # Unprotected text is editable as a review draft, not a direct write.
    # Source, SQL, configuration and generated resource changes need their own deployment checks.
    return not row['protected'] and row['extension'] in TEXT
def decode_text(raw):
    if raw.startswith(b'\xff\xfe'):enc,bom='utf-16le',b'\xff\xfe'
    elif raw.startswith(b'\xfe\xff'):enc,bom='utf-16be',b'\xfe\xff'
    elif raw.startswith(b'\xef\xbb\xbf'):enc,bom='utf-8',b'\xef\xbb\xbf'
    else:
        bom=b''
        if b'\0' in raw:raise ValueError('Binary')
        for enc in ('utf-8','cp949','cp1252'):
            try:raw.decode(enc,'strict');break
            except UnicodeError:pass
        else:raise ValueError('Unknown encoding')
    text=raw[len(bom):].decode(enc,'strict')
    if any(ord(c)<9 or 13<ord(c)<32 for c in text[:8192]):raise ValueError('Binary')
    if bom+text.encode(enc,'strict')!=raw:raise ValueError('Lossless decoding unavailable')
    return text,enc,bom
def export_bundle(files,kind,meta=None,*,drafts=None):
    # Exclusively new, local draft directories; never overwrite game files.
    uid=uuid.uuid4().hex[:16];dest=Path(drafts or DRAFTS)/uid;dest.mkdir(parents=True,exist_ok=False)
    records=[]
    for rel,original,new in files:
        q=dest/'files'/rel;assert q.resolve().is_relative_to(dest.resolve())
        q.parent.mkdir(parents=True,exist_ok=True);q.write_bytes(new)
        records.append({'path':rel,'before':sha(original),'after':sha(new),'bytes':len(new)})
    m={'id':uid,'kind':kind,'created':time.strftime('%Y-%m-%dT%H:%M:%SZ',time.gmtime()),'files':records,'runtime_modified':False,'status':'Draft only - review required','validation':meta or {}}
    (dest/'manifest.json').write_text(json.dumps(m,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    return m
def text_draft(catalog,data):
    p,row=catalog.resolve(data['id'])
    if not editable(row) or p.stat().st_size>MAX_TEXT:raise ValueError('Use the format-specific editor or metadata view')
    raw=p.read_bytes()
    if sha(raw)!=data.get('sha256'):raise ValueError('Source changed; reopen it')
    old,enc,bom=decode_text(raw);new=data.get('text')
    if not isinstance(new,str) or '\0' in new:raise ValueError('Invalid text')
    # Browser textareas normalize line endings. Preserve uniform native EOL;
    # mixed endings require a lossless format-specific editor.
    if '\r\n' in old and '\n' not in old.replace('\r\n',''):new=new.replace('\r\n','\n').replace('\n','\r\n')
    elif '\r' in old:raise ValueError('Mixed or CR-only endings: use the native text editor')
    out=bom+new.encode(enc,'strict')
    if len(out)>MAX_TEXT or out==raw:raise ValueError('No changes or draft too large')
    if row['id'] in ('Client/resdata.inc','Source/resource/resdata.inc'):
        paths=('Client/resdata.inc','Source/resource/resdata.inc')
        if any((catalog.root/x).read_bytes()!=raw for x in paths):raise ValueError('Paired native UI resources differ; review separately in native editor')
        return export_bundle([(x,raw,out) for x in paths],'Native UI full-text review',{'encoding':enc,'semantic_validation':False,'note':'Arbitrary resource text changes require native/source review; no direct deployment.'})
    return export_bundle([(row['id'],raw,out)],'Generic text',{'encoding':enc,'semantic_validation':False})
def ui_draft(data,root=ROOT):
    p=root/'Client/resdata.inc';raw=p.read_bytes()
    if sha(raw)!=data.get('sha256'):raise ValueError('UI source changed; reopen the editor')
    mirror=root/'Source/resource/resdata.inc'
    if mirror.read_bytes()!=raw:raise ValueError('Client and Source UI resources differ; no export')
    if 'applets' in data:
        import ui_edit
        out,validation=ui_edit.apply(Layout(raw),data['applets'],root)
    else:out,validation=Layout(raw).patch(data.get('patches'))
    validation['server_resource']='Distinct server resource intentionally untouched'
    kind='Native UI layout' if validation.get('deployment_supported',True) else 'Native UI structural review'
    files=[('Client/resdata.inc',raw,out),('Source/resource/resdata.inc',raw,out)]
    if validation.get('missing_ids'):
        proposed,ids=ui_edit.header_proposal(root,validation['missing_ids'])
        files.extend(proposed);validation['proposed_control_ids']=ids
    return export_bundle(files,kind,validation)
def list_drafts():
    if not DRAFTS.is_dir():return []
    rows=[]
    for p in sorted(DRAFTS.iterdir(),key=lambda p:p.stat().st_mtime,reverse=True):
        if re.fullmatch(r'[a-f0-9]{16}',p.name) and p.is_dir():
            try:rows.append(json.loads((p/'manifest.json').read_text(encoding='utf-8')))
            except (OSError,ValueError):continue
    return rows[:200]
def review_draft(uid):
    if not re.fullmatch(r'[a-f0-9]{16}',uid):raise ValueError('Unknown draft')
    folder=DRAFTS/uid;doc=json.loads((folder/'manifest.json').read_text(encoding='utf-8'));out=[]
    if doc['kind']=='Native new model package':
        import native_model_create as create,promotion as pm
        folder=pm.check_chain(DRAFTS,uid,directory=True)
        doc=json.loads(pm.safe(folder,'manifest.json').read_bytes())
        return create.review(ROOT,folder,doc)
    if doc['kind']=='Native new effect package':
        import native_sfx_create as create,promotion as pm
        folder=pm.check_chain(DRAFTS,uid,directory=True)
        doc=json.loads(pm.safe(folder,'manifest.json').read_bytes())
        return create.review(ROOT,folder,doc)
    if doc['kind']=='Native new world package':
        import native_world_create as create,promotion as pm
        folder=pm.check_chain(DRAFTS,uid,directory=True)
        doc=json.loads(pm.safe(folder,'manifest.json').read_bytes())
        return create.review(ROOT,folder,doc)
    if doc['kind']=='Native multi-tile terrain draft':
        import native_multitile
        native_multitile.verify_review(ROOT,folder,doc)
    elif doc['kind']=='Native cross-tile scenery draft':
        import native_scenery_transfer
        native_scenery_transfer.verify_review(ROOT,folder,doc)
    elif doc['kind']=='Native asset compatibility recovery draft':
        import native_asset_recovery
        native_asset_recovery.verify(ROOT,folder,doc)
    for row in doc['files']:
        rel=row['path'];p=(ROOT/rel).resolve();q=(folder/'files'/rel).resolve()
        if not p.is_relative_to(ROOT) or not q.is_relative_to(folder) or restricted(rel):raise ValueError('Protected or invalid draft path')
        original=p.read_bytes();new=q.read_bytes()
        if sha(new)!=row['after']:raise ValueError('Draft bytes changed')
        stale=sha(original)!=row['before']
        if doc['kind'] in ('Native asset replacement','Native terrain height draft','Native terrain surface draft','Native cross-tile scenery draft','Native multi-tile terrain draft','Native animation draft','Native effect draft','Native effect composition draft','Native model material draft','Native static geometry draft','Native world placement draft','Native skeleton attachment draft','Native landscape object draft'):
            out.append({**row,'stale':stale,'diff':f'Binary replacement: {len(original)} -> {len(new)} bytes. Review source and replacement hashes and format validation. No live asset modified.','truncated':False})
        else:
            a,_,_=decode_text(original);b,_,_=decode_text(new)
            lines=list(difflib.unified_diff(a.splitlines(),b.splitlines(),fromfile='Current',tofile='Draft',n=3))
            out.append({**row,'stale':stale,'diff':'\n'.join(lines[:350]),'truncated':len(lines)>350})
    return {**doc,'files':out}
