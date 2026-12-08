'''Canonical asset counterpart inventory and bounded native reference lookup.
Same relative path copies are paired, not different texture-quality variants.
'''
from __future__ import annotations
import base64,concurrent.futures,re,struct,wave
from pathlib import Path
import workspace as ws,promotion as pm,asset_editor as ae,native_model as nm,native_motion_fx as mf,native_world_scene as ns
from native_ui import Layout,sha
ROOTS={'Theme','Icon','Item','Model','World','SFX','Sound','Music','Weather','Char'}
MEDIA=ae.SUPPORTED|{'.mp3','.ogg'}
def need(ok,msg):
    if not ok:raise ValueError(msg)
def asset(catalog,rel):
    need(isinstance(rel,str) and rel.startswith('Client/'),'Select a canonical Client asset')
    parts=pm.relative(rel)
    need(len(parts)>=3 and parts[1] in ROOTS and Path(rel).suffix.lower() in MEDIA,'Not a supported asset library path')
    p,row=catalog.resolve(rel)
    need(not row['protected'] and p.stat().st_size<=16*1024*1024,'Asset unavailable')
    return p
def copies(catalog,rel):
    p=asset(catalog,rel);raw=p.read_bytes();suffix=rel[len('Client/'):]
    rows=[{'path':rel,'sha256':sha(raw),'bytes':len(raw),'matches':True}]
    for root in ('Server/Resource','Source/resource'):
        target=root+'/'+suffix;q=pm.check_chain(catalog.root,target,must_exist=False)
        if q.exists():
            need(q.is_file() and q.stat().st_size<=16*1024*1024,'Counterpart unavailable or oversized')
            b=q.read_bytes();rows.append({'path':target,'sha256':sha(b),'bytes':len(b),'matches':b==raw})
    variants=[]
    parts=rel.split('/')
    if len(parts)==4 and parts[1] in ('Model','World') and parts[2] in ('Texture','TextureMid','TextureLow'):
        for tier in ('Texture','TextureMid','TextureLow'):
            other='/'.join(parts[:2]+[tier,parts[-1]])
            if other==rel:continue
            q=pm.check_chain(catalog.root,other,must_exist=False)
            if q.is_file():variants.append({'path':other,'bytes':q.stat().st_size})
    return {'id':rel,'sha256':sha(raw),'copies':rows,'matched':all(x['matches'] for x in rows),'quality_variants':variants,'replacement_supported':p.suffix.lower() in ae.SUPPORTED and len(raw)<=ae.MAX}
def references(catalog,rel):
    p=asset(catalog,rel);name=p.name.casefold();parts=rel.split('/');refs=[];scanned=failed=0
    def add(path,record,kind):refs.append({'path':path,'record':record,'kind':kind})
    # Native parsed references, not arbitrary filename similarity.
    if parts[1]=='Theme':
        path='Client/resdata.inc';q,_=catalog.resolve(path);doc=Layout(q.read_bytes());scanned+=1
        for a in doc.apps:
            if a['texture'].casefold()==name:add(path,a['key'],'Window texture')
            for c in a['controls']:
                if c['texture'].casefold()==name:add(path,c['key'],'Control texture')
    elif parts[1]=='World' and parts[2] in ('Texture','TextureMid','TextureLow'):
        m=ns.terrainmap(catalog);scanned+=1
        for id,n in m.items():
            if n.casefold()==name:add('Client/Terrain.inc','Texture ID '+str(id),'Terrain layer')
    elif parts[1] in ('Model','SFX') and parts[2].startswith('Texture'):
        family='Model' if parts[1]=='Model' else 'SFX';ext='.o3d' if family=='Model' else '.sfx'
        with catalog.lock:files=sorted(x for x in catalog.byid if x.startswith('Client/'+family+'/') and x.lower().endswith(ext))
        need(len(files)<=4000,'Native asset scan exceeds file limit')
        def read(path):
            try:
                q,row=catalog.resolve(path)
                if row['protected'] or q.stat().st_size>16*1024*1024:return [],True
                raw=q.read_bytes();out=[]
                if ext=='.o3d':
                    d=nm.parse(raw,q.name)
                    for o in d['objects']:
                        for m in o['materials']:
                            if m['texture'].casefold()==name:out.append({'path':path,'record':'LOD '+str(o['group'])+' / object '+str(o['id'])+' / material '+str(m['index']),'kind':'Model material'})
                else:
                    d=mf.sfx(raw)
                    for o in d['parts']:
                        if o['texture'].casefold()==name:out.append({'path':path,'record':'Part '+str(o['index'])+' / '+o['name'],'kind':'Effect texture'})
                return out,False
            except (ValueError,OSError,KeyError,UnicodeError,struct.error):return [],True
        with concurrent.futures.ThreadPoolExecutor(max_workers=16) as pool:
            for rows,bad in pool.map(read,files):refs.extend(rows);scanned+=1;failed+=bad
    else:
        # Literal mentions in an explicit bounded set of native game scripts.
        # Audio numeric IDs and dynamic filename construction are not resolved.
        paths=('Client/mdlObj.inc','Client/mdlDyna.inc','Client/propItem.txt','Client/propMover.txt','Client/propSkill.txt','Client/propSkillAdd.csv','Client/propMotion.txt','Client/propTroupeSkill.txt','Client/Terrain.inc','Client/resdata.inc','Client/defineSound.h','Client/defineMusic.h')
        pattern=re.compile(r'(?<![\w.])'+re.escape(p.name)+r'(?![\w.])',re.I)
        for path in paths:
            try:
                q,row=catalog.resolve(path)
                if row['protected'] or q.stat().st_size>8*1024*1024:continue
                t=ws.decode_text(q.read_bytes())[0];scanned+=1
                for n,line in enumerate(t.splitlines(),1):
                    if pattern.search(line):add(path,'Line '+str(n),'Literal filename mention')
            except (ValueError,OSError,UnicodeError):failed+=1
    return {'id':rel,'references':refs[:200],'total':len(refs),'scanned':scanned,'unreadable':failed,'truncated':len(refs)>200,'note':'Bounded native/material or literal filename references only. Dynamic filenames, numeric audio IDs, variant selection and unsupported files can contain additional uses.'}
def draft(catalog,data,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'id','sha256','base64'},'Invalid paired asset request')
    rel=data['id'];p=asset(catalog,rel);raw=p.read_bytes()
    info=copies(catalog,rel);need(info['replacement_supported'] and info['matched'] and info['sha256']==data['sha256']==sha(raw),'Asset changed, counterpart differs or format is unsupported')
    ext=p.suffix.lower();encoded=data['base64']
    need(isinstance(encoded,str) and len(encoded)<=ae.MAX*4//3+8,'Replacement exceeds size limit')
    try:
        new=base64.b64decode(encoded,validate=True);a,b=ae.describe(raw,ext),ae.describe(new,ext)
    except (OSError,ValueError,EOFError,wave.Error,struct.error) as e:raise ValueError('Asset could not be decoded: '+str(e)[:120]) from e
    need(new!=raw,'Replacement is unchanged')
    need(all(a[k]==b.get(k) for k in set(a)-({'frames'} if ext=='.wav' else set())),'Replacement must preserve native format, dimensions, mode and codec settings')
    paths=[x['path'] for x in info['copies']]
    need(all(pm.safe(catalog.root,x).read_bytes()==raw for x in paths),'Asset counterpart changed during review')
    return ws.export_bundle([(x,raw,new) for x in paths],'Native asset replacement',{'before':a,'after':b,'format_checked':True,'canonical_counterparts':paths,'quality_variants_unchanged':True,'native_engine_verified':False,'note':'Review only. Native Direct3D/audio loading still requires validation.'},drafts=drafts)
