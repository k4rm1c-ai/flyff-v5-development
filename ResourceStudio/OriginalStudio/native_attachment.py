'''Translation-only CHR attachment edits, backed by Bone.cpp::LoadBone.
Do not edit skeleton hierarchy, inverse bind matrices, rotations or event points.
'''
from __future__ import annotations
import struct,math
from pathlib import Path
import native_rig_preview as nr
import workspace as ws
from native_world import pair
from native_ui import sha
KIND='Native skeleton attachment draft'
def records(raw):
    d=nr.rig(raw)
    return [{'name':a['name'],'bone':d['bones'][a['bone']]['name'],'bone_index':a['bone'],
             'translation':a['local'][3,:3].tolist(),'offset':a['offset']+48} for a in d['attachments']]
def inspect(catalog,rel):
    p,raw=nr.get_file(catalog,rel,'.chr')
    return {'id':rel,'sha256':sha(raw),'attachments':records(raw),'note':'Local attachment translation only. Rotation, inverse matrices and bone hierarchy are preserved.'}
def patch(raw,changes):
    if not isinstance(changes,list) or not 1<=len(changes)<=4:raise ValueError('Choose one to four native attachment translations')
    before=records(raw);by={a['name']:a for a in before};out=bytearray(raw);seen=set()
    for change in changes:
        if not isinstance(change,dict) or set(change)!={'name','translation'}:raise ValueError('Invalid attachment edit')
        name=change['name'];v=change['translation']
        if not isinstance(name,str) or name not in by or name in seen:raise ValueError('Unknown or repeated native attachment')
        if not isinstance(v,list) or len(v)!=3 or any(type(x) not in (int,float) or not math.isfinite(x) or abs(x)>100 for x in v):raise ValueError('Attachment offset must be finite and within +/-100 native units')
        seen.add(name);at=by[name]['offset'];struct.pack_into('<3f',out,at,*v)
    if out==raw:raise ValueError('No attachment changes')
    after=records(bytes(out))
    if [(x['name'],x['bone'],x['offset']) for x in before]!=[(x['name'],x['bone'],x['offset']) for x in after]:raise ValueError('Attachment identity changed')
    restored=bytearray(out)
    for name in seen:
        at=by[name]['offset'];restored[at:at+12]=raw[at:at+12]
    if restored!=raw:raise ValueError('Unrelated skeleton bytes changed')
    return bytes(out),{'attachment_count':len(seen),'hierarchy_and_inverse_bind_preserved':True,'event_data_preserved':True,'native_engine_verified':False}
def draft(catalog,data,*,drafts=None):
    rel=data.get('id');p,raw=nr.get_file(catalog,rel,'.chr')
    if sha(raw)!=data.get('sha256'):raise ValueError('Skeleton changed; reload')
    new,meta=patch(raw,data.get('changes'));paths=pair(catalog.root,rel,raw,required=False)
    return ws.export_bundle([(q,raw,new) for q in paths],KIND,{**meta,'replay_v1':{'id':rel,'sha256':sha(raw),'changes':data['changes']}},drafts=drafts)
