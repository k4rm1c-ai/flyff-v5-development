'''Native numeric skill drafts; active CoreJson and pin generation are separate.'''
from __future__ import annotations
import copy,json,re,sys
from functools import lru_cache
from pathlib import Path
import workspace as ws
from native_ui import sha
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'CoreJsonCodec'))
import legacy_resources as codec
TABLES={'skills':'propSkill.txt','skill-levels':'propSkillAdd.csv'}
GUIDES={
    'dwSkillTime':('Duration (milliseconds)',0,2147483647),
    'dwProbability':('Application probability (percent)',0,100),
    'dwComboSkillTime':('Combo time (milliseconds)',0,2147483647),
    'dwAbilityMin':('Minimum ability',0,2147483647),
    'dwAbilityMax':('Maximum ability',0,2147483647),
    'dwAtkAbilityMax':('Maximum attack ability',0,2147483647),
    'nAdjParamVal1':('Adjustment value 1',-2147483648,2147483647),
    'nAdjParamVal2':('Adjustment value 2',-2147483648,2147483647),
}
def paths(table):return tuple(f'{d}/{table}' for d in ('Client','Server/Resource','Source/resource'))
@lru_cache(maxsize=4)
def parsed(table,raw):return codec.parse(table,raw)
def load(table,root):
    name=TABLES.get(table)
    if not name:raise ValueError('Unknown skill table')
    ps=paths(name);raw=(root/ps[0]).read_bytes()
    if any((root/p).read_bytes()!=raw for p in ps[1:]):raise ValueError('Native skill copies differ; editing disabled')
    return name,raw,parsed(name,raw)
def entries(doc):
    return [r for r in doc['rows'] if r['kind']=='record']
def columns(doc):
    cols={}
    for col in doc['columns']:cols.setdefault(col['label'],[]).append(col['index'])
    return {k:v[0] for k,v in cols.items() if len(v)==1}
def name_of(r,cols):
    i=cols.get('szNameEn')
    if i is not None:return r['cells'][i].strip().strip('"')
    i=cols.get('dwName')
    return r['cells'][i].strip() if i is not None else r['id']
def list_rows(table,q='',page=1,root=ws.ROOT):
    name,raw,doc=load(table,root);cols=columns(doc)
    q=str(q).casefold()[:120];page=max(1,min(10000,int(page)))
    rows=[{'id':r['id'],'name':name_of(r,cols),'line':r['line']} for r in entries(doc)]
    rows=[r for r in rows if q in (r['id']+' '+r['name']).casefold()]
    return {'table':name,'sha256':sha(raw),'total':len(rows),'page':page,'rows':rows[(page-1)*50:page*50]}
def inspect(table,id,root=ws.ROOT):
    name,raw,doc=load(table,root);cols=columns(doc)
    row=next((r for r in entries(doc) if r['id']==id),None)
    if not row:raise ValueError('Unknown skill record')
    fields=[]
    for col in doc['columns']:
        i=col['index']
        if i>=len(row['cells']):continue
        label=col['label'];v=codec.token(row['cells'][i]);g=GUIDES.get(label)
        editable=bool(g and cols.get(label)==i and v['kind']=='integer' and g[1]<=v['value']<=g[2])
        fields.append({'key':col['key'],'label':label,'raw':row['cells'][i].strip(),'value':v['value'],'kind':v['kind'],'editable':editable,'guide':g[0] if g else 'Native field (read-only)','min':g[1] if g else None,'max':g[2] if g else None})
    return {'id':id,'name':name_of(row,cols),'table':name,'sha256':sha(raw),'fields':fields}
def draft(data,root=ws.ROOT,*,drafts=None):
    table=data.get('table');name,raw,original=load(table,root)
    if sha(raw)!=data.get('sha256'):raise ValueError('Skill table changed; reload')
    changes=data.get('changes')
    if not isinstance(changes,dict) or not 1<=len(changes)<=20:raise ValueError('Choose 1 to 20 numeric changes')
    old=inspect(table,data.get('id'),root);allowed={f['label']:f for f in old['fields'] if f['editable']}
    doc=copy.deepcopy(original);cols=columns(doc);row=next(r for r in entries(doc) if r['id']==data['id'])
    actual=[]
    for field,v in changes.items():
        f=allowed.get(field)
        if not f or type(v) is not int or not f['min']<=v<=f['max']:raise ValueError('Unsupported field or invalid value: '+str(field))
        if f['value']==v:continue
        i=cols[field];row['cells'][i]=re.sub(r'[+-]?\d+',str(v),row['cells'][i],count=1)
        if field in row['values']:row['values'][field]=codec.token(row['cells'][i])
        actual.append({'field':field,'before':f['value'],'after':v})
    if not actual:raise ValueError('No changes')
    # Only enforce min/max when this edit changes either boundary.
    upper='dwAbilityMax' if 'dwAbilityMax' in cols else 'dwAtkAbilityMax'
    if {'dwAbilityMin',upper}&changes.keys():
        low=codec.token(row['cells'][cols['dwAbilityMin']]);hi=codec.token(row['cells'][cols[upper]])
        if low['kind']==hi['kind']=='integer' and low['value']>hi['value']:raise ValueError('Minimum ability exceeds maximum')
    codec.validate(doc);codec.verify_reimport(doc);native=codec.export(doc)
    # Verify all four table identities and references through existing codec.
    docs={n:(doc if n==name else codec.parse(n,(root/'Client'/n).read_bytes())) for n in codec.TABLES}
    codec.validate_bundle(docs,codec.numeric_definitions(root/'Source/resource'))
    return ws.export_bundle([(p,raw,native) for p in paths(name)],'Native skill draft',{'record':data['id'],'table':name,'changes':actual,'native_roundtrip':True,'runtime_corejson':'Not promoted; requires typed CoreJson rebuild, validation and matching binary pins','semantic_validation':'Allowed numeric fields only; gameplay balance requires review'},drafts=drafts)
