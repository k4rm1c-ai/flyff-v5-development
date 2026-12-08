"""Lossless, bounded edits of the native Original V5 resdata.inc format."""
from __future__ import annotations
import re, hashlib
from pathlib import Path
APP=re.compile(r'(?m)^[ \t]*(APP_\w+)[ \t]+"([^"\r\n]*)"[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]+(0x[\da-fA-F]+|\d+)[ \t]+(-?\d+)[ \t]*\r?$')
CTRL=re.compile(r'(?m)^[ \t]*(WTYPE_\w+)[ \t]+(WIDC_\w+)[ \t]+"([^"\r\n]*)"[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]+(-?\d+)[ \t]+(0x[\da-fA-F]+|\d+)')
# The loader reads the first brace-delimited language block, not its
# optional legacy comment. Stop at the first closing brace to exclude the
# following Help Key/ToolTip block.
TITLE_OPEN=re.compile(r'(?m)^[ \t]*\{[ \t]*\r?$')
TITLE_CLOSE=re.compile(r'(?m)^[ \t]*\}[ \t]*\r?$')
TITLE=re.compile(r'(?m)^[ \t]*LANG_ENG[ \t]+([^\r\n]*)')
def title_match(text,start,end):
    opening=TITLE_OPEN.search(text,start,end)
    if opening is None:return None
    closing=TITLE_CLOSE.search(text,opening.end(),end)
    if closing is None:return None
    matches=list(TITLE.finditer(text,opening.end(),closing.start()))
    return matches[0] if len(matches)==1 else None
MAX_PATCHES=500
def sha(raw):return hashlib.sha256(raw).hexdigest()
def decode(raw):
    if raw.startswith(b'\xff\xfe'):enc,bom='utf-16le',b'\xff\xfe'
    elif raw.startswith(b'\xfe\xff'):enc,bom='utf-16be',b'\xfe\xff'
    elif raw.startswith(b'\xef\xbb\xbf'):enc,bom='utf-8',b'\xef\xbb\xbf'
    else:enc,bom='utf-8',b''
    return raw[len(bom):].decode(enc,'strict'),enc,bom
class Layout:
    def __init__(self,raw):
        self.raw=raw;self.text,self.enc,self.bom=decode(raw);self.apps=[];self.spans={}
        matches=list(APP.finditer(self.text))
        if not matches:raise ValueError('No native applet records')
        for index,m in enumerate(matches):
            end=matches[index+1].start() if index+1<len(matches) else len(self.text)
            cs=list(CTRL.finditer(self.text,m.end(),end))
            key=f'{m[1]}:{index}';title=title_match(self.text,m.end(),cs[0].start() if cs else end)
            row={'key':key,'id':m[1],'texture':m[2],'tile':int(m[3]),'width':int(m[4]),'height':int(m[5]),'style':m[6],'title':title[1] if title else '', 'controls':[]}
            self.spans[key]={'width':m.span(4),'height':m.span(5)}
            if title:self.spans[key]['title']=title.span(1)
            for k,c in enumerate(cs):
                ct=title_match(self.text,c.end(),cs[k+1].start() if k+1<len(cs) else end)
                ck=f'{key}:{k}'
                control={'key':ck,'id':c[2],'type':c[1],'texture':c[3],'tile':int(c[4]),'rect':[int(c[i]) for i in range(5,9)],'style':c[9],'title':ct[1] if ct else ''}
                row['controls'].append(control)
                self.spans[ck]={'rect':[c.span(i) for i in range(5,9)]}
                if ct:self.spans[ck]['title']=ct.span(1)
            self.apps.append(row)
        self.bykey={a['key']:a for a in self.apps}
    def index(self):return [{**{k:v for k,v in a.items() if k!='controls'},'count':len(a['controls'])} for a in self.apps]
    @staticmethod
    def rect_ok(rect,w,h):
        x,y,r,b=rect;return 0<=x<r<=w and 0<=y<b<=h
    def patch(self,patches):
        if not isinstance(patches,list) or not 1<=len(patches)<=MAX_PATCHES:raise ValueError('Select 1 to 500 changed records')
        import copy
        apps=copy.deepcopy(self.apps);by={a['key']:a for a in apps}
        controls={c['key']:(a,c) for a in apps for c in a['controls']}
        changes=[];seen=set()
        for patch in patches:
            if not isinstance(patch,dict):raise ValueError('Invalid patch')
            key=patch.get('key')
            if key in seen or key not in self.spans:raise ValueError('Unknown or repeated record')
            seen.add(key);spans=self.spans[key];a=by.get(key)
            obj=a if a is not None else controls[key][1]
            allowed={'key','title','width','height'} if a is not None else {'key','title','rect'}
            if set(patch)-allowed:raise ValueError('Unsupported native field')
            for field,value in patch.items():
                if field=='key':continue
                if field not in spans:raise ValueError('Field absent from original resource')
                if field=='title':
                    if not isinstance(value,str) or len(value)>240 or any(ord(c)<32 or c in '\r\n' for c in value):raise ValueError('Title must be a single line of at most 240 characters')
                    value.encode(self.enc,'strict')
                elif field in ('width','height'):
                    if type(value) is not int or not 16<=value<=4096:raise ValueError('Window dimensions must be 16 to 4096')
                elif field=='rect':
                    if not isinstance(value,list) or len(value)!=4 or any(type(v) is not int or abs(v)>8192 for v in value):raise ValueError('Invalid rectangle')
                if obj[field]==value:continue
                obj[field]=value
                if field=='rect':changes.extend((span,str(v)) for span,v in zip(spans[field],value))
                else:changes.append((spans[field],str(value)))
        if not changes:raise ValueError('No changed fields')
        for old,new in zip(self.apps,apps):
            resized=(old['width'],old['height'])!=(new['width'],new['height'])
            for oc,nc in zip(old['controls'],new['controls']):
                changed=oc['rect']!=nc['rect']
                if changed or (resized and self.rect_ok(oc['rect'],old['width'],old['height'])):
                    if not self.rect_ok(nc['rect'],new['width'],new['height']):
                        raise ValueError(f"{new['id']} / {nc['id']}: changed rectangle is outside window bounds")
        text=self.text
        for (start,end),value in sorted(changes,reverse=True):text=text[:start]+value+text[end:]
        output=self.bom+text.encode(self.enc,'strict')
        verify=Layout(output)
        if [(a['id'],[c['id'] for c in a['controls']]) for a in verify.apps]!=[(a['id'],[c['id'] for c in a['controls']]) for a in self.apps]:raise ValueError('Structure changed unexpectedly')
        if verify.apps!=apps:raise ValueError('Round-trip mismatch')
        return output,{'applet_count':len(apps),'control_count':sum(len(a['controls']) for a in apps),'changed_fields':len(changes),'runtime_modified':False}
def from_file(root):return Layout((Path(root)/'Client/resdata.inc').read_bytes())
