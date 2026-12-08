"""Fixed-scope compatibility recovery draft for known missing UI/WAV references.

Original, V15 and V21 donor evidence was compared by SHA-256. This is an
explicit review-only proposal, not a recovered original or installed fix.
"""
from __future__ import annotations
import copy,json,re,wave
from pathlib import Path
import native_ui as ui,workspace as ws,promotion as pm
from PIL import Image

KIND='Native asset compatibility recovery draft'
UI_FILES=('Client/resdata.inc','Source/resource/resdata.inc')
SOUND='Client/Client/sound.inc'
BUTTONS={'wndButtClose.BMP':'ButtClose.tga','wndButtOk.BMP':'ButtOk.tga','wndButtCancel.BMP':'ButtCancel.tga'}
FALLBACK_APPS={'APP_GAUGE':'WndCharacter.bmp','APP_QUICKLIST':'WndQuickList.bmp'}
FALLBACK_PICTURES={'APP_TEXT_BOOK':'subBook.tga','APP_TEXT_SCROLL':'subScroll.tga','APP_TEXT_LETTER':'subLetter.tga'}
AUDIO={'SND_ITEM_GNEATFOOD':('ItemGnEatFood.wav','ItemGnFood.wav','8ce3534b442cedd3c8e3f8a53c0036d09278569ac64150eb7e2fedb4fdc0bd25'),
       'SND_NPC_SYLIACAIDLE1':('NpcSyliacaidle1.wav','NpcSyliacaIdle.wav','e4aa8ce70f3555dd24fe7cd5665a8eb00ad8fb67684dcbfd2ae4e0e95c68311b')}
def need(ok,msg):
    if not ok:raise ValueError(msg)
def present(root,rel):
    return pm.check_chain(root,rel,must_exist=False).is_file()
def prepare(root=ws.ROOT):
    raw=pm.safe(root,UI_FILES[0]).read_bytes()
    need(pm.safe(root,UI_FILES[1]).read_bytes()==raw,'UI counterparts differ')
    doc=ui.Layout(raw);expected=copy.deepcopy(doc.apps);patches=[];report=[];assets={}
    for name in (*BUTTONS,*FALLBACK_APPS.values(),*FALLBACK_PICTURES.values()):
        need(not present(root,'Client/Theme/Default/'+name),'Previously missing UI asset now exists: '+name)
    for name in BUTTONS.values():
        p=pm.safe(root,'Client/Theme/Default/'+name)
        with Image.open(p) as im:need(im.size==(288,20) and im.mode=='RGBA','Button strip geometry changed')
        assets[p.relative_to(root).as_posix()]=ui.sha(p.read_bytes())
    paper=pm.safe(root,'Client/Theme/Default/WindField.bmp')
    assets[paper.relative_to(root).as_posix()]=ui.sha(paper.read_bytes())
    matches=list(ui.APP.finditer(doc.text))
    for i,(a,m) in enumerate(zip(expected,matches)):
        end=matches[i+1].start() if i+1<len(matches) else len(doc.text)
        controls=list(ui.CTRL.finditer(doc.text,m.end(),end))
        if a['id'] in FALLBACK_APPS:
            need(a['texture']==FALLBACK_APPS[a['id']] and a['tile']==0,'Unexpected legacy applet frame')
            report.append({'record':a['key'],'before':a['texture'],'after':'','reason':'Use existing CWndBase::PaintFrame native theme fallback; dimensions unchanged'})
            patches.append((m.span(2),''));a['texture']=''
        for c,cm in zip(a['controls'],controls):
            name=c['texture']
            if name in BUTTONS:
                need(c['type']=='WTYPE_BUTTON' and int(c['style'],0)&15==0,'Unexpected button rendering contract')
                x,y,r,b=c['rect'];need(r-x>=72 and b-y>=20,'Replacement button exceeds original hit rectangle')
                after=BUTTONS[name];reason='Existing Original four-frame TGA artwork; same bytes in V15 and V21'
            elif a['id'] in FALLBACK_PICTURES and name==FALLBACK_PICTURES[a['id']]:
                need(c['type']=='WTYPE_STATIC' and int(c['style'],0)&2 and c['tile']==0,'Unexpected decorative picture contract')
                after='';reason='Remove unavailable decorative picture reference; preserve text, controls and native picture border'
            else:continue
            report.append({'record':c['key'],'before':name,'after':after,'reason':reason});patches.append((cm.span(3),after));c['texture']=after
    need(len(patches)==10,'Unexpected legacy UI reference count')
    text=doc.text
    for (x,y),v in sorted(patches,reverse=True):text=text[:x]+v+text[y:]
    out=doc.bom+text.encode(doc.enc,'strict')
    need(ui.Layout(out).apps==expected,'Recovery changed unrelated UI structure')
    sound_raw=pm.safe(root,SOUND).read_bytes()
    text,enc,bom=ws.decode_text(sound_raw)
    for sym,(old,new,hash) in AUDIO.items():
        need(not present(root,'Client/Sound/'+old),'Previously missing WAV now exists: '+old)
        rel='Client/Sound/'+new;p=pm.safe(root,rel);need(ui.sha(p.read_bytes())==hash,'Alternate native WAV differs from donor evidence')
        with wave.open(str(p),'rb') as f:need(f.getnchannels()==1 and f.getsampwidth()==2 and f.getframerate()==44100 and f.getnframes()>0,'Alternate WAV format mismatch')
        pat=re.compile(r'(?m)^([ \t]*'+re.escape(sym)+r'[ \t]+")'+re.escape(old)+r'(")')
        text,count=pat.subn(lambda m:m[1]+new+m[2],text)
        need(count==1,'Missing or duplicate sound mapping: '+sym)
        assets[rel]=hash
        report.append({'record':sym,'before':old,'after':new,'reason':'Same semantic filename candidate, PCM audio byte-identical across Original, V15 and V21; in-game audio acceptance required'})
    new_sound=bom+text.encode(enc,'strict')
    files=[(p,raw,out) for p in UI_FILES]+[(SOUND,sound_raw,new_sound)]
    return files,{'changes':report,'dependencies':assets,'native_engine_verified':False,'runtime_modified':False,
                  'note':'Compatibility proposal, not original asset recovery. Missing decorative art is not restored. Two linked sounds still have no matching recording. Native acceptance required; Server UI copy intentionally unchanged.',
                  'unresolved':['SND_NPC_POPCRANKIDLE1','SND_NPC_SCOPICONIDLE1']}
def draft(root=ws.ROOT,*,drafts=None):
    files,meta=prepare(root)
    return ws.export_bundle(files,KIND,meta,drafts=drafts)
def verify(root,folder,manifest):
    files,meta=prepare(root)
    need(manifest['validation']==meta,'Compatibility evidence changed')
    need(manifest['files']==[{'path':p,'before':ui.sha(a),'after':ui.sha(b),'bytes':len(b)} for p,a,b in files],'Compatibility plan changed')
    for p,_,b in files:need(pm.safe(folder,'files/'+p).read_bytes()==b,'Compatibility draft tampered')
    return files,meta
