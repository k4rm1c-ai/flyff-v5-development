"""Pinned, read-only Duration confirmation and shared message-box source reviews."""
import difflib
import io
import json
import re
import stat
import zipfile
from pathlib import Path

from runtime_ui_review import sha

DURATION = 'Source/Program/_Interface/wndcommitem.cpp'
MESSAGE = 'Source/Program/_Interface/WndMessageBox.cpp'
RESOURCES = ('Client/resdata.inc','Source/resource/resdata.inc')
RESOURCE_SHA = '07951a5fb7570125739e22c4a3f1f8978038f8ea8366a3153721253c99600554'
PINS = {
    DURATION: {
        '1b129c31562f82a9ac88103663d55a408884866403ce798998e285b84e87a36c': 'runtime duration revision',
        'bf16f2ff73166dc51a11175c3c06eab00208109dd51ff98fa5b8243350814bee': 'checkout duration revision',
    },
    MESSAGE: {
        '71566e39dd3dcafc43006b058b7d0f331da8ffccb810d903960a4ff4550c00bd': 'runtime dynamic sizing',
        '6d2bc48c1b93dbe2c2505536def8ff68bffa2229c9900925f152cb430504ca92': 'checkout minimum outer size 304x160',
    },
}
WINDOWS = {'duration':DURATION,'message':MESSAGE}
TITLE = 'Remove duration'
PROMPT = 'Remove %s? The remaining duration will be lost.'
INSETS = [10,10,10,35]
WARNING = 'The remaining duration will be lost.'
NOTE = 'Source proposal only. No source or resource writes, native build, deployment or engine acceptance. Reconcile source revisions before applying.'
MODES = [
    {'mode':'MB_OK / MB_CANCEL','buttons':['OK or Cancel'],'positions':1,'texture_fit':True},
    {'mode':'MB_OKCANCEL','buttons':['OK','Cancel'],'positions':2,'texture_fit':True},
    {'mode':'MB_RETRYCANCEL','buttons':['Retry','Cancel'],'positions':2,'texture_fit':False},
    {'mode':'MB_YESNO (Duration uses this)','buttons':['Yes','No'],'positions':2,'texture_fit':False},
    {'mode':'MB_YESNOCANCEL','buttons':['Yes','No','Cancel'],'positions':3,'texture_fit':False},
    {'mode':'MB_ABORTRETRYIGNORE','buttons':['Abort','Retry','Ignore'],'positions':3,'texture_fit':False,'legacy_overlap':True},
]


def need(ok,message):
    if not ok:
        raise ValueError(message)


def read(root,rel):
    root=Path(root).resolve(strict=True)
    p=root/rel
    need(p.resolve(strict=True)==p,'Linked source or resource path')
    for part in (p,*p.parents):
        if not part.is_relative_to(root):break
        need(not part.is_symlink() and not getattr(part.lstat(),'st_file_attributes',0)&getattr(stat,'FILE_ATTRIBUTE_REPARSE_POINT',1024),'Linked source or resource path')
    need(p.is_file() and 0<p.stat().st_size<=4*1024*1024,'Source/resource size unsupported')
    return p.read_bytes()


def revision(raw,rel):
    digest=sha(raw.replace(b'\r\n',b'\n'))
    need(digest in PINS[rel],'Unsupported source revision; manual review required')
    return PINS[rel][digest]


def span(raw,rel):
    if rel==DURATION:
        a=b'class CWndDurationCancelConfirmV1'
        z=b'\n};'
    else:
        a=b'void CWndMessageBox::OnInitialUpdate()'
        z=b'\n#ifdef __X1109'
    need(raw.count(a)==1,'Ambiguous native source anchor')
    start=raw.index(a);end=raw.index(z,start)
    return start,end


def splice(raw,rel,edits):
    start,end=span(raw,rel)
    block=raw[start:end]
    for before,after in edits:
        need(block.count(before)==1,'Native source anchor is not unique')
        block=block.replace(before,after,1)
    return raw[:start]+block+raw[end:]


def source_diff(raw,candidate,rel):
    # Diff display only; non-ASCII native bytes are never decoded/reencoded for edits.
    return '\n'.join(difflib.unified_diff(raw.decode('cp1252',errors='replace').splitlines(),
        candidate.decode('cp1252',errors='replace').splitlines(),fromfile='a/'+rel,tofile='b/'+rel,n=1,lineterm=''))+'\n'


def snapshots(root,window):
    need(isinstance(window,str) and window in WINDOWS,'Unknown runtime modal')
    rel=WINDOWS[window]
    raw=read(root,rel);rev=revision(raw,rel)
    dependency={}
    # Duration uses MB_YESNO and inherits the shared message-box geometry.
    if window=='duration':
        dep=read(root,MESSAGE)
        dependency[MESSAGE]=sha(dep)
        shared_rev=revision(dep,MESSAGE)
    else:
        shared_rev=rev
    for p in RESOURCES:
        b=read(root,p)
        need(sha(b)==RESOURCE_SHA,'APP_MESSAGEBOX resource snapshot changed; manual review required')
        dependency[p]=sha(b)
    # Native APP_MESSAGEBOX 256x144, 4/22/8/10 frame insets.
    # Checkout base additionally enforces at least 304x160 outer dimensions.
    width,height=(292,128) if shared_rev.startswith('checkout') else (244,112)
    return raw,rel,rev,dependency,shared_rev,[width,height]


def description(root,window):
    raw,rel,rev,deps,shared_rev,size=snapshots(root,window)
    base={'window':window,'source':rel,'source_revision':rev,'source_sha256':sha(raw),
          'dependency_hashes':deps,'shared_layout_revision':shared_rev,'client_size':size,
          'deployment_supported':False,'native_engine_verified':False,'note':NOTE}
    if window=='duration':
        base.update({'title':TITLE,'prompt':PROMPT,'warning':WARNING,'default_button':'No',
                     'layout_note':'Duration inherits MB_YESNO geometry from the shared message box. Shared text insets are reviewed separately; no independent fixed rectangles are invented.'})
    else:
        base.update({'insets':INSETS,'modes':MODES,
                     'layout_note':'Shared CWndMessageBox text rectangle only. Button creation, IDs, focus, size, fitting and dispatch remain unchanged. MB_ABORTRETRYIGNORE has an existing shared-rectangle overlap in the pinned source. Upper message-box class is not edited. Native text wrapping and texture fitting require acceptance.'})
    return base


def plan(root,data):
    need(isinstance(data,dict),'Invalid modal review request')
    window=data.get('window')
    need(isinstance(window,str) and window in WINDOWS,'Unknown runtime modal')
    allowed={'window','sha256','dependency_hashes'}|({'title','prompt'} if window=='duration' else {'insets'})
    need(set(data)==allowed,'Invalid modal review request')
    raw,rel,rev,deps,shared_rev,size=snapshots(root,window)
    need(data['sha256']==sha(raw) and data['dependency_hashes']==deps,'Modal source or dependencies changed; reload')
    result=description(root,window)
    if window=='duration':
        title,prompt=data['title'],data['prompt']
        need(isinstance(title,str) and re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 .,!?'()-]{0,47}",title) and 'remove' in title.lower(),'Title must clearly describe removal (1-48 safe ASCII characters)')
        need(isinstance(prompt,str) and len(prompt)<=180 and prompt.startswith('Remove %s') and prompt.endswith(WARNING) and prompt.count('%')==1 and prompt.count('%s')==1 and re.fullmatch(r"[A-Za-z0-9 %.,!?()'-]+",prompt),'Prompt must retain one %s item placeholder, removal wording and the exact duration-loss warning')
        need((title,prompt)!=(TITLE,PROMPT),'No changed fields')
        edits=[(b'SetTitle("'+TITLE.encode()+b'");',b'SetTitle("'+title.encode()+b'");'),
               (b'm_message.Format("'+PROMPT.encode()+b'",name);',b'm_message.Format("'+prompt.encode()+b'",name);')]
        result.update({'old_title':TITLE,'old_prompt':PROMPT,'new_title':title,'new_prompt':prompt})
    else:
        vals=data['insets']
        need(isinstance(vals,list) and len(vals)==4 and all(type(v) is int for v in vals),'Enter four integer text insets')
        l,t,r,b=vals
        need(10<=l<=30 and 10<=t<=24 and 10<=r<=30 and 35<=b<=48,'Insets must be left/right 10-30, top 10-24, bottom 35-48')
        # Conservative bounds also tested against smaller runtime revision.
        need(244-l-r>=100 and 112-t-b>=40 and b>=35,'Text area too small or overlaps button row')
        need(vals!=INSETS,'No changed fields')
        old=b'rect.DeflateRect( 10, 10, 10, 35 );'
        new=('rect.DeflateRect( '+', '.join(map(str,vals))+' );').encode('ascii')
        edits=[(old,new)]
        w,h=size
        result.update({'old_insets':INSETS,'new_insets':vals,
                       'old_rect':[10,10,w-10,h-35],'new_rect':[l,t,w-r,h-b]})
    candidate=splice(raw,rel,edits)
    need(candidate!=raw,'No changed fields')
    result.update({'kind':'Runtime modal source review','candidate_sha256':sha(candidate),'runtime_modified':False,
                   'diff':source_diff(raw,candidate,rel),'request':dict(data)})
    result['review_sha256']=sha(json.dumps(result,sort_keys=True,separators=(',',':'),allow_nan=False).encode())
    need(snapshots(root,window)==(raw,rel,rev,deps,shared_rev,size),'Source or dependencies changed during review')
    return candidate,result


def preview(root,data):
    return plan(root,data)[1]


def archive(root,data):
    need(isinstance(data,dict) and set(data)=={'request','review_sha256'},'Invalid modal archive request')
    candidate,m=plan(root,data['request'])
    need(data['review_sha256']==m['review_sha256'],'Modal review changed; preview again')
    out=io.BytesIO()
    with zipfile.ZipFile(out,'w',compression=zipfile.ZIP_DEFLATED) as z:
        z.writestr('manifest.json',json.dumps(m,indent=2)+'\n')
        z.writestr('source-review.diff',m['diff'])
        z.writestr('candidate/'+m['source'],candidate)
        z.writestr('REVIEW-ONLY.txt',NOTE+'\n'+m['layout_note']+'\n')
    return out.getvalue()
