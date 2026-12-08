"""Source-backed English resource-layout preview; no Neuz or active resource writes.

Contracts: WndStyle.h, CWndBase::SetWndRect/PaintChild/AdditionalSkinTexture,
CWndNeuz::OnSize/AdditionalSkinTexture, CTheme::RenderWndButton_4Texture /
_6Texture, and vutil.cpp::PaintTexture. Dynamic applet code is not emulated.
"""
from __future__ import annotations
import base64,copy,io,re
from pathlib import Path
from functools import lru_cache
from PIL import Image
import numpy as np
import native_ui as ui,workspace as ws,promotion as pm

MAX_PIXELS=8_000_000
STYLE={'WBS_NOFRAME':0x00200000,'WBS_NODRAWFRAME':0x00040000,'WBS_CAPTION':0x02000000,
       'WBS_DOCKING':0x04000000,'WBS_VSCROLL':0x20000000,'WBS_TEXT':1,'WBS_RADIO':4,
       'WBS_CHECK':8,'WBS_MENUITEM':0x100,'WBS_NOCENTER':0x80,'WSS_GROUPBOX':1}
WINDOW_FAMILIES={'WndTile','WndTile2','WndTile3'}
PANEL_FAMILIES={'WndEditTile','WndEditTile2'}
DEFAULT_PANEL='WndEditTile00.tga'
ASSET=re.compile(r'[A-Za-z0-9_ .()-]{1,128}\.(?:tga|dds|bmp|png|jpg)',re.I)

def need(ok,msg):
    if not ok:raise ValueError(msg)
def verify_styles(root):
    raw=pm.safe(root,'Client/WndStyle.h').read_bytes()
    source=pm.safe(root,'Source/resource/WndStyle.h').read_bytes()
    def values(b):
        return {n.decode():int(v,16) for n,v in re.findall(rb'(?m)^\s*#define\s+([A-Z][A-Z0-9_]+)\s+(0x[0-9a-fA-F]+)L?\b',b) if n.decode() in STYLE}
    need(values(raw)==values(source)==STYLE,'Native window style definitions differ from preview contract')
def numeric_ids(root):
    raw=pm.safe(root,'Client/resdata.h').read_bytes()
    pairs=re.findall(rb'(?m)^\s*#define\s+(APP_\w+)\s+(\d+)\b',raw)
    return {k.decode():int(v) for k,v in pairs}
def dimensions(a):
    w,h=a['width'],a['height']
    need(type(w) is int and type(h) is int and 1<=w<=4096 and 1<=h<=4096,'Unsupported native preview dimensions')
    if a['tile']==1:w,h=(w+15)//16*16,(h+15)//16*16
    need(w*h<=MAX_PIXELS,'Native UI preview exceeds pixel budget')
    return w,h
def insets(style):
    if style&STYLE['WBS_NOFRAME']:return [0,0,0,0]
    return [4,22 if style&STYLE['WBS_CAPTION'] else 4,8,10]
def family(name,allowed):
    m=re.fullmatch(r'(.+)\d{2}\.tga',name,re.I)
    f=next((f for f in allowed if m and f.casefold()==m[1].casefold()),None)
    need(f is not None,'Uncharacterized native tile family: '+name)
    return f
def asset(root,name):
    need(isinstance(name,str) and ASSET.fullmatch(name) is not None,'Invalid native theme asset')
    p=pm.safe(root,'Client/Theme/Default/'+name)
    need(p.stat().st_size<=8_000_000,'Native theme asset too large')
    with Image.open(p) as im:
        need(0<im.width*im.height<=MAX_PIXELS,'Native theme asset dimensions exceed limit')
        rgb=im.mode=='RGB';out=im.convert('RGBA')
    return out,rgb
def asset_info(root,name):
    try:
        im,_=asset(root,name)
        return {'name':name,'width':im.width,'height':im.height}
    except (ValueError,OSError):return None
def pixels(root,name,fmt=None):
    im,rgb=asset(root,name);a=np.array(im,dtype=np.uint8)
    # Native 24-bit texture color key. 32-bit images retain authored alpha.
    if rgb:
        key=np.all((a[:,:,:3]>>4)==[15,0,15],axis=2) if fmt==26 else np.all(a[:,:,:3]==[255,0,255],axis=2)
        a[:,:,3][key]=0
        if fmt==21:a[:,:,3]=0 # vutil.cpp A8R8G8B8 24-bit branch stores no alpha
    if fmt==26:a=(a>>4)*17
    return Image.fromarray(a,'RGBA')
def overwrite(dst,img,xy):
    # PaintTexture overwrites nonzero-alpha source pixels rather than blending.
    x,y=xy;left=max(0,x);top=max(0,y);right=min(dst.width,x+img.width);bottom=min(dst.height,y+img.height)
    if right<=left or bottom<=top:return
    part=img.crop((left-x,top-y,right-x,bottom-y))
    mask=part.getchannel('A').point(lambda a:255 if a else 0)
    dst.paste(part,(left,top),mask)
def tile_family(root,name,kind,fmt):
    fam=family(name,WINDOW_FAMILIES if kind=='window' else PANEL_FAMILIES)
    images=[pixels(root,f'{fam}{i:02}.tga',fmt) for i in range(12 if kind=='window' else 9)]
    expect=(16,16) if kind=='window' else (8,10)
    need(all(im.size==expect for im in images),'Unexpected native tile image dimensions')
    return images
def tile_index(x,y,nx,nz,kind):
    col=0 if x==0 else 2 if x==nx-1 else 1
    if kind=='window':
        row=0 if y==0 else 1 if y==1 else 2 if y<nz-1 else 3
    else:row=0 if y==0 else 2 if y==nz-1 else 1
    return row*3+col
def paint_tiles(dst,images,kind,x,z,w,h):
    step=16 if kind=='window' else 8
    nx,nz=((w+15)//16,(h+15)//16) if kind=='window' else (w//8,h//8)
    # Bound work to pixels that can intersect the actual output surface.
    iw,ih=images[0].size
    first_y=max(0,(-z-ih)//step+1);last_y=min(nz,(dst.height-z+step-1)//step)
    first_x=max(0,(-x-iw)//step+1);last_x=min(nx,(dst.width-x+step-1)//step)
    for y in range(first_y,last_y):
        for xx in range(first_x,last_x):
            overwrite(dst,images[tile_index(xx,y,nx,nz,kind)],(x+xx*step,z+y*step))
def sprite(root,name,frames,state):
    need(type(frames) is int and frames in (1,4,6),'Unsupported native sprite frame count')
    need(type(state) is int and 0<=state<frames,'Invalid native sprite frame')
    im=pixels(root,name)
    need(im.width>=frames,'Native sprite strip too narrow')
    width=im.width//frames
    return im.crop((state*width,0,(state+1)*width,im.height))
def png(im):
    b=io.BytesIO();im.save(b,format='PNG');return b.getvalue()
def raw_format(doc,key):
    ix=int(key.split(':')[-1])
    matches=list(ui.APP.finditer(doc.text))
    need(0<=ix<len(matches) and key in doc.bykey,'Unknown applet')
    return int(matches[ix][7])
def control_info(c,root):
    style=int(c['style'],0);typ=c['type'];name=c['texture'];tile=c['tile']
    info={'key':c['key'],'origin':'window' if style&STYLE['WBS_DOCKING'] else 'client',
          'skin':None,'sprite':None,'label':'none','no_frame':bool(style&STYLE['WBS_NODRAWFRAME']),
          'runtime':typ in ('WTYPE_CUSTOM','WTYPE_TABCTRL','WTYPE_LISTBOX','WTYPE_TREECTRL','WTYPE_LISTCTRL','WTYPE_COMBOBOX')}
    if typ=='WTYPE_BUTTON':
        if info['no_frame']:return info
        if style&(STYLE['WBS_RADIO']|STYLE['WBS_CHECK']):
            name=name or ('ButtRadio.bmp' if style&STYLE['WBS_RADIO'] else 'ButtCheck.bmp')
            frames=6;info['label']='choice'
        elif style&STYLE['WBS_TEXT']:
            info['label']='text-button';return info
        elif style&STYLE['WBS_MENUITEM']:
            info['runtime']=True;return info
        elif name:frames=4
        else:info['label']='fallback-button';return info
        a=asset_info(root,name)
        if a:info['sprite']={**a,'frames':frames,'frame_width':a['width']//frames,'idle':1}
        else:info['missing']=name
    elif typ=='WTYPE_STATIC':
        info['label']='group' if style&STYLE['WSS_GROUPBOX'] else 'static'
        if not name and info['label']=='group':name='WndEditTile200.tga'
    elif typ=='WTYPE_TEXT':
        info['label']='text';name=name or DEFAULT_PANEL
    elif typ in ('WTYPE_EDITCTRL','WTYPE_LISTBOX','WTYPE_LISTCTRL','WTYPE_TREECTRL','WTYPE_COMBOBOX'):
        name=name or DEFAULT_PANEL
    if typ!='WTYPE_BUTTON' and name and not info['no_frame']:
        if typ not in ('WTYPE_CUSTOM','WTYPE_TABCTRL'):
            if tile!=0:
                try:family(name,PANEL_FAMILIES);info['skin']={'name':name,'kind':'panel','vscroll':bool(style&STYLE['WBS_VSCROLL'])}
                except ValueError:info['missing']=name
            else:
                a=asset_info(root,name)
                if a:info['skin']={**a,'kind':'image'}
                else:info['missing']=name
    return info
def appearance(doc,key,root=ws.ROOT):
    need(key in doc.bykey,'Unknown applet')
    verify_styles(root);a=doc.bykey[key];fmt=raw_format(doc,key);style=int(a['style'],0)
    ids=numeric_ids(root);number=ids.get(a['id']);peers=[x['key'] for x in doc.apps if number is not None and ids.get(x['id'])==number]
    c=[control_info(x,root) for x in a['controls']];missing=[]
    if a['texture']:
        if a['tile']==1:
            try:
                fam=family(a['texture'],WINDOW_FAMILIES)
                missing.extend(f'{fam}{i:02}.tga' for i in range(12) if not asset_info(root,f'{fam}{i:02}.tga'))
            except ValueError:missing.append(a['texture'])
        elif not asset_info(root,a['texture']):missing.append(a['texture'])
    missing.extend(x['missing'] for x in c if 'missing' in x)
    chrome=[]
    if style&STYLE['WBS_CAPTION'] and not style&STYLE['WBS_NODRAWFRAME']:
        for bit,name in ((1,'ButtWndMin.tga'),(2,'ButtWndMax.tga'),(4,'ButtWndHelp.tga')):
            if style&bit:chrome.append(name)
        chrome.append('ButtWndExit.tga')
    return {'key':key,'numeric_id':number,'effective_record':peers[-1] if peers else None,'duplicate_records':peers,'insets':insets(style),
            'caption':bool(style&STYLE['WBS_CAPTION']) and not bool(style&STYLE['WBS_NODRAWFRAME']),
            'frame_hidden':bool(style&STYLE['WBS_NODRAWFRAME']),'tiled':a['tile']==1,'format':fmt,'chrome':chrome,
            'controls':c,'missing':sorted(set(missing)),'font':'Arial 9pt (browser approximation)','note':'Resource definition only. Runtime C++ control creation, custom drawing, theme alpha, font rasterization and saved placement can differ.'}
def geometry(doc,data):
    need(isinstance(data,dict) and set(data)=={'key','sha256','width','height','rects'},'Invalid native skin request')
    need(data['sha256']==ui.sha(doc.raw),'Native UI resource changed; reopen')
    a=doc.bykey.get(data['key']);need(a is not None,'Unknown applet')
    a=copy.deepcopy(a)
    for k in ('width','height'):
        v=data[k];need(type(v) is int and 16<=v<=4096,'Invalid preview window size');a[k]=v
    rects=data['rects'];need(isinstance(rects,dict) and len(rects)<=len(a['controls']),'Invalid preview rectangles')
    by={c['key']:c for c in a['controls']}
    for key,r in rects.items():
        need(key in by and isinstance(r,list) and len(r)==4 and all(type(v) is int and abs(v)<=8192 for v in r),'Invalid preview rectangle')
        need(r[0]<r[2] and r[1]<r[3],'Invalid preview rectangle size');by[key]['rect']=r
    return a
def render_skin(doc,data,root=ws.ROOT):
    a=geometry(doc,data);meta=appearance(doc,a['key'],root)
    w,h=dimensions(a);im=Image.new('RGBA',(w,h));warnings=list(meta['missing']);fmt=meta['format']
    need(fmt in (21,26),'Unsupported native UI surface format')
    if meta['frame_hidden']:pass
    elif a['texture'] and meta['tiled']:
        try:paint_tiles(im,tile_family(root,a['texture'],'window',fmt),'window',0,0,w,h)
        except (ValueError,OSError) as e:warnings.append(str(e))
        # CWndBase::AdjustWndBase bakes additional skin textures in resource order.
        for c,info in zip(a['controls'],meta['controls']):
            s=info['skin']
            if not s:continue
            x,z,r,b=c['rect'];cw,ch=r-x,b-z
            if info['origin']=='client':x+=meta['insets'][0];z+=meta['insets'][1]
            try:
                if s['kind']=='panel':
                    if s['vscroll']:cw-=16
                    if cw>0 and ch>0:paint_tiles(im,tile_family(root,s['name'],'panel',fmt),'panel',x,z,cw,ch)
                else:overwrite(im,pixels(root,s['name'],fmt),(x,z))
            except (ValueError,OSError) as e:warnings.append(str(e))
    elif a['texture']:
        try:overwrite(im,pixels(root,a['texture']),(0,0))
        except (ValueError,OSError) as e:warnings.append(str(e))
    else:warnings.append('No resource frame texture; native theme fallback is not reconstructed.')
    return {'width':w,'height':h,'image':'data:image/png;base64,'+base64.b64encode(png(im)).decode(),'warnings':sorted(set(warnings)),
            'native_engine_verified':False}
