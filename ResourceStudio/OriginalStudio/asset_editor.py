'''Bounded format-preserving texture and WAV replacement drafts.'''
import base64,io,struct,wave
from pathlib import Path
from PIL import Image
import workspace as ws
from native_ui import sha
SUPPORTED={'.dds','.tga','.bmp','.png','.jpg','.jpeg','.gif','.webp','.wav'}
MAX=4_000_000
def describe(raw,ext):
    if not raw or len(raw)>MAX:raise ValueError('Asset exceeds the 4 MB draft limit')
    if ext=='.wav':
        with wave.open(io.BytesIO(raw),'rb') as a:
            if a.getcomptype()!='NONE' or a.getframerate()<=0:raise ValueError('Only native PCM WAV is supported')
            n=a.getnframes()
            if len(a.readframes(n))!=n*a.getsampwidth()*a.getnchannels():raise ValueError('Incomplete WAV payload')
            return {'format':'WAV PCM','channels':a.getnchannels(),'sample_rate':a.getframerate(),'sample_width':a.getsampwidth(),'frames':n}
    fmt={'.dds':'DDS','.tga':'TGA','.bmp':'BMP','.png':'PNG','.jpg':'JPEG','.jpeg':'JPEG','.gif':'GIF','.webp':'WEBP'}[ext]
    with Image.open(io.BytesIO(raw)) as im:
        if im.format!=fmt or not 0<im.width*im.height<=16_000_000:raise ValueError('Wrong native image format or dimensions')
        im.load()
        d={'format':im.format,'width':im.width,'height':im.height,'mode':im.mode,'frames':getattr(im,'n_frames',1)}
    if ext=='.dds':
        if raw[:4]!=b'DDS ' or len(raw)<128 or struct.unpack_from('<I',raw,4)[0]!=124:raise ValueError('Invalid DDS header')
        d['dds_format']=raw[80:108].hex()
        d['mipmaps']=struct.unpack_from('<I',raw,28)[0]
        d['caps']=raw[108:124].hex()
        if raw[84:88]==b'DX10':
            if len(raw)<148:raise ValueError('Invalid DDS DX10 header')
            d['dx10']=raw[128:148].hex()
    return d
def draft(catalog,data,*,drafts=None):
    p,row=catalog.resolve(data['id']);ext=p.suffix.lower()
    if row['protected'] or ext not in SUPPORTED or p.stat().st_size>MAX:raise ValueError('This asset has no validated replacement-draft route')
    old=p.read_bytes()
    if sha(old)!=data.get('sha256'):raise ValueError('Source changed; reopen')
    encoded=data.get('base64')
    if not isinstance(encoded,str) or len(encoded)>MAX*4//3+8:raise ValueError('Replacement exceeds size limit')
    try:
        new=base64.b64decode(encoded,validate=True)
        a,b=describe(old,ext),describe(new,ext)
    except (OSError,ValueError,EOFError,wave.Error) as e:raise ValueError('Asset could not be decoded: '+str(e)[:150]) from e
    if new==old:raise ValueError('Replacement is unchanged')
    # Audio duration may differ, but its PCM layout must match.
    keys=set(a)-({'frames'} if ext=='.wav' else set())
    if any(a[k]!=b.get(k) for k in keys):raise ValueError('Replacement must preserve native format, dimensions, mode, and codec settings')
    return ws.export_bundle([(row['id'],old,new)],'Native asset replacement',{'before':a,'after':b,'format_checked':True,'native_engine_verified':False},drafts=drafts)
