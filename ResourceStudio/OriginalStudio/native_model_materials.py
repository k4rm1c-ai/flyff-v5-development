"""Explicit opaque or alpha-tested cutout PNG-to-DDS review assets.

No external MTL or image path is followed. Native D3D9 normal mesh material
blocks use a 16-entry material array. All new files remain review-only.
"""
from __future__ import annotations
import base64,binascii,io,re,struct
from pathlib import Path
import numpy as np
from PIL import Image
import workspace as ws,promotion as pm
from native_ui import sha

NAME=re.compile(r'[A-Za-z0-9_ .()-]{1,80}',re.ASCII)
NEW_TEXTURE=re.compile(r'tex_[A-Za-z][A-Za-z0-9_]{1,39}\.dds',re.ASCII)
DIRS=('Texture','TextureMid','TextureLow')
MAX_PNG=512*1024
MAX_TOTAL_PNG=1536*1024
MAX_NEW=4
CUTOUT_ALPHA_REF=176  # native SetState / XE_OPACITY, amount 255
CUTOUT_EFFECT=2
CUTOUT_AMOUNT=255

def need(ok,msg):
    if not ok:raise ValueError(msg)

def names(rows):
    need(isinstance(rows,list) and 1<=len(rows)<=16,'Choose one to 16 explicit material mappings')
    result=[]
    for row in rows:
        fields={'name','texture','png'}
        need(isinstance(row,dict) and fields<=set(row)<=fields|{'mipmaps','alpha_mode'},'Invalid material mapping')
        if 'mipmaps' in row:
            need(type(row['mipmaps']) is bool and bool(row['png']),'Mip chains are optional only for a new PNG')
        if 'alpha_mode' in row:
            need(row['alpha_mode'] in ('opaque','cutout') and bool(row['png']),'Alpha mode is only for new PNGs; use opaque or cutout')
        n=row['name']
        need(isinstance(n,str) and NAME.fullmatch(n) is not None and n==n.strip(),'Invalid OBJ material name')
        need(n not in result,'Duplicate OBJ material mapping')
        need(isinstance(row['texture'],str) and isinstance(row['png'],str),'Invalid material texture')
        result.append(n)
    return result

def png_bytes(text):
    need(isinstance(text,str) and 0<len(text)<=4*((MAX_PNG+2)//3),'Imported PNG exceeds 512 KiB')
    try:raw=base64.b64decode(text,validate=True)
    except (ValueError,binascii.Error) as e:raise ValueError('Invalid imported PNG encoding') from e
    need(0<len(raw)<=MAX_PNG,'Imported PNG exceeds 512 KiB')
    return raw

def mip_sizes(size):
    # Full non-square power-of-two chain, clamping each dimension at one.
    w,h=size;out=[(w,h)]
    while (w,h)!=(1,1):
        w,h=max(1,w//2),max(1,h//2);out.append((w,h))
    return out

def append_mips(dds,image):
    # Pillow emits a legacy uncompressed A8R8G8B8 DDS top level.
    # DDS_HEADER offsets include the four-byte magic. Do not produce DX10,
    # volume/cube data, compressed levels or altered top-level bytes.
    w,h=image.size
    need(dds[:4]==b'DDS ' and len(dds)==128+w*h*4,'Unexpected base DDS')
    need(struct.unpack_from('<7I',dds,4)==(124,0x100f,h,w,w*4,0,0),'Unexpected base DDS header')
    need(struct.unpack_from('<8I',dds,76)==(32,0x41,0,32,0xff0000,0xff00,0xff,0xff000000),'Expected legacy A8R8G8B8 pixel format')
    need(struct.unpack_from('<5I',dds,108)==(0x1000,0,0,0,0),'Unexpected DDS surface caps')
    sizes=mip_sizes(image.size);levels=[image]
    for size in sizes[1:]:
        levels.append(levels[-1].resize(size,Image.Resampling.BOX))
    header=bytearray(dds[:128])
    struct.pack_into('<I',header,8,0x100f|0x20000)  # DDSD_MIPMAPCOUNT
    struct.pack_into('<I',header,28,len(sizes))
    struct.pack_into('<I',header,108,0x1000|0x8|0x400000)  # TEXTURE|COMPLEX|MIPMAP
    result=bytes(header)+dds[128:]+b''.join(im.tobytes('raw','BGRA') for im in levels[1:])
    # Read every level using the declared legacy channel masks and exact
    # row lengths, independently of Pillow's top-level-only DDS decoder.
    offset=128
    for level,size in zip(levels,sizes):
        end=offset+size[0]*size[1]*4
        decoded=Image.frombytes('RGBA',size,result[offset:end],'raw','BGRA')
        need(decoded.tobytes()==level.tobytes(),'DDS mip pixel round-trip failed')
        offset=end
    need(offset==len(result),'Unexpected DDS mip payload length')
    with Image.open(io.BytesIO(result)) as check:
        need(check.size==image.size and check.convert('RGBA').tobytes()==image.tobytes(),'DDS mip top-level round-trip failed')
    return result

def cutout_coverage(dds):
    # Inspect the alpha bytes of every stored A8R8G8B8 image level.
    h,w=struct.unpack_from('<2I',dds,12)
    n=struct.unpack_from('<I',dds,28)[0] or 1
    need(n<=len(mip_sizes((w,h))),'Invalid DDS mip count')
    offset=128;out=[]
    for size in mip_sizes((w,h))[:n]:
        pixels=size[0]*size[1];end=offset+pixels*4
        need(end<=len(dds),'Truncated DDS alpha level')
        visible=int(np.count_nonzero(np.frombuffer(dds[offset+3:end:4],dtype=np.uint8)>=CUTOUT_ALPHA_REF))
        out.append({'width':size[0],'height':size[1],'visible_pixels':visible,'total_pixels':pixels})
        offset=end
    need(offset==len(dds),'Unexpected DDS cutout payload length')
    return out

def convert_png(raw,*,mipmaps=False,alpha_mode='opaque'):
    need(type(mipmaps) is bool,'Mip chain option must be boolean')
    need(alpha_mode in ('opaque','cutout'),'Unsupported alpha mode')
    try:
        with Image.open(io.BytesIO(raw)) as im:
            need(im.format=='PNG' and not getattr(im,'is_animated',False),'Choose one static PNG image')
            w,h=im.size
            need(4<=w<=1024 and 4<=h<=1024 and w&(w-1)==0 and h&(h-1)==0,'PNG dimensions must be powers of two from 4 to 1024')
            rgba=im.convert('RGBA')
            alpha=rgba.getchannel('A')
            if alpha_mode=='cutout':
                counts=alpha.histogram()
                need(counts[0]>0 and counts[255]>0 and not any(counts[1:255]),'Cutout requires binary alpha (0 and 255); partial-alpha blending is unsupported')
            else:
                need(alpha.getextrema()==(255,255),'New opaque materials require an opaque PNG; select cutout explicitly for binary alpha')
            result={}
            for folder,divisor in zip(DIRS,(1,2,4)):
                size=(max(4,w//divisor),max(4,h//divisor))
                image=rgba if size==rgba.size else rgba.resize(size,Image.Resampling.BOX)
                out=io.BytesIO();image.save(out,format='DDS');dds=out.getvalue()
                # Verify legacy DDS RGB(A) header and exact pixel readback,
                # not a DX10 header or compressed format.
                need(dds[:4]==b'DDS ' and struct.unpack_from('<I',dds,4)[0]==124 and len(dds)==128+size[0]*size[1]*4,'Unexpected DDS encoding')
                need(struct.unpack_from('<I',dds,84)[0]==0 and struct.unpack_from('<I',dds,88)[0]==32,'Expected uncompressed legacy 32-bit DDS')
                with Image.open(io.BytesIO(dds)) as check:
                    need(check.format=='DDS' and check.size==size and check.convert('RGBA').tobytes()==image.tobytes(),'DDS pixel round-trip failed')
                result[folder]=append_mips(dds,image) if mipmaps else dds
                if alpha_mode=='cutout':
                    first=cutout_coverage(result[folder])[0]
                    need(first['visible_pixels']>0,'Cutout would disappear at '+folder+' base quality; revise the mask')
            return result
    except (OSError,Image.DecompressionBombError) as e:raise ValueError('Imported PNG cannot be decoded') from e

def absent(root,name):
    for prefix in ('Client','Server/Resource','Source/resource'):
        for folder in DIRS:
            rel=prefix+'/Model/'+folder
            p=pm.check_chain(root,rel,must_exist=False)
            if p.exists():
                need(p.is_dir(),'Invalid texture target folder')
                need(not any(f.name.casefold()==name.casefold() for f in p.iterdir()),'New texture filename already exists: '+rel+'/'+name)
            target=pm.check_chain(root,rel+'/'+name,must_exist=False)
            need(not target.exists() and not ws.restricted(rel+'/'+name),'New texture target is unavailable')

def resolve(root,rows,texture_pin):
    labels=names(rows);pins={};payloads={};imported={};total=0;meta=[]
    for i,row in enumerate(rows):
        name,tex,text=row['name'],row['texture'],row['png']
        if text:
            mipmaps=row.get('mipmaps',False);alpha_mode=row.get('alpha_mode','opaque')
            need(NEW_TEXTURE.fullmatch(tex) is not None,'New DDS name must be tex_ followed by ASCII letters/digits/underscores and .dds')
            raw=png_bytes(text);key=tex.casefold();digest=sha(raw)
            if key not in imported:
                need(len(imported)<MAX_NEW and total+len(raw)<=MAX_TOTAL_PNG,'At most four new PNGs, 1.5 MiB total')
                total+=len(raw);absent(root,tex)
                variants=convert_png(raw,mipmaps=mipmaps,alpha_mode=alpha_mode)
                for folder,dds in variants.items():payloads['Client/Model/'+folder+'/'+tex]=dds
                imported[key]=(tex,digest,mipmaps,alpha_mode)
            else:need(imported[key]==(tex,digest,mipmaps,alpha_mode),'Conflicting uploads or mip options or alpha modes use the same texture filename')
            row_meta={'index':i,'name':name,'texture':tex,'source':'new PNG','input_sha256':digest,
                      'quality_variants':[{'path':'Client/Model/'+folder+'/'+tex,'width':struct.unpack_from('<I',payloads['Client/Model/'+folder+'/'+tex],16)[0],
                                           'height':struct.unpack_from('<I',payloads['Client/Model/'+folder+'/'+tex],12)[0]} for folder in DIRS]}
            if mipmaps:
                row_meta['mipmaps']=True
                for variant in row_meta['quality_variants']:
                    variant['mip_levels']=struct.unpack_from('<I',payloads[variant['path']],28)[0]
            if alpha_mode=='cutout':
                row_meta.update({'alpha_mode':'cutout','native_effect':CUTOUT_EFFECT,'native_amount':CUTOUT_AMOUNT,'alpha_ref':CUTOUT_ALPHA_REF})
                for variant in row_meta['quality_variants']:
                    variant['alpha_coverage']=cutout_coverage(payloads[variant['path']])
            meta.append(row_meta)
        else:
            rel,digest=texture_pin(root,tex);pins[rel]=digest
            # Pin any existing quality variants. A missing variant is
            # reported, not silently filled or considered installed.
            missing=[]
            for folder in DIRS[1:]:
                q='Client/Model/'+folder+'/'+tex;p=pm.check_chain(root,q,must_exist=False)
                if not p.exists():missing.append(folder);continue
                p=pm.safe(root,q);need(0<p.stat().st_size<=16*1024*1024,'Texture variant size limit')
                variant=p.read_bytes()
                try:
                    with Image.open(io.BytesIO(variant)) as im:
                        need(0<im.width*im.height<=8_000_000,'Texture variant size limit');im.verify()
                except (OSError,Image.DecompressionBombError) as e:raise ValueError('Existing texture variant is unreadable: '+q) from e
                pins[q]=sha(variant)
            meta.append({'index':i,'name':name,'texture':tex,'source':'existing native texture','missing_quality_variants':missing})
    return labels,pins,payloads,meta

def blocks(g,count):
    mat=g['face_materials'];need(len(mat)==g['triangles'] and np.all((mat>=0)&(mat<count)),'Invalid native material assignments')
    # Reordering at import creates one contiguous block per material.
    # Generated LODs keep source face order and hence the same property.
    result=[];start=0
    while start<len(mat):
        k=int(mat[start]);end=start+1
        while end<len(mat) and int(mat[end])==k:end+=1
        result.append({'start':start*3,'triangles':end-start,'material':k});start=end
    need(len(result)<=16 and len({r['material'] for r in result})==len(result),'Material blocks are not contiguous')
    return result
