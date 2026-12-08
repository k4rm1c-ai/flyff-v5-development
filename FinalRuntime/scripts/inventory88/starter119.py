"""Lossless starter repair: old V5 42+26 -> current Original 88+31.
Pure converter. SQL is handled by the guarded offline repair script.
"""
from dataclasses import dataclass
import json,re,sys
from pathlib import Path
from migrate_inventory88 import InventoryFields,convert_legacy,_tokens,_encode,NULL_ID

FIELDS=('inventory','index','object_index','equipment')
def require(ok,msg):
    if not ok:raise ValueError(msg)
def verify(row,total,parts):
    f=_tokens(row['index'],total);r=_tokens(row['object_index'],total)
    e=_tokens(row['equipment'],parts)
    require(all(x==NULL_ID or 0<=x<total for x in f+r),'Map out of bounds')
    require(len([x for x in f if x!=NULL_ID])==len(set(x for x in f if x!=NULL_ID)),'Duplicate forward index')
    require(all(x==NULL_ID or r[x]==i for i,x in enumerate(f)),'Forward/inverse mismatch')
    require(all(x==NULL_ID or f[x]==i for i,x in enumerate(r)),'Inverse/forward mismatch')
    raw=row['inventory'];require(raw.endswith('$'),'Missing item terminator')
    payload=raw[:-1]
    require(not payload or payload.endswith('/'),'Missing item delimiter')
    items={}
    for value in payload.rstrip('/').split('/') if payload else []:
        slot,sep,rest=value.partition(',')
        require(sep and re.fullmatch(r'\d+',slot) and re.fullmatch(r'\d+',rest.split(',')[0]),'Invalid item record')
        i=int(slot);require(i<total and i not in items and r[i]!=NULL_ID,'Unmapped/duplicate item')
        items[i]=rest
    bag=total-parts
    for i,item in enumerate(e):
        if item not in (0,NULL_ID):
            require(f[bag+i] in items and int(items[f[bag+i]].split(',')[0])==item,'Equipped item mismatch')
    return items,f,r,e
def convert(row):
    n=row['index'].count('/');require(n in (68,119),'Only complete legacy or current layout accepted')
    if n==119:
        verify(row,119,31);return dict(row)
    old,_,_,equip=verify(row,68,26)
    m=convert_legacy(InventoryFields(row['inventory'],row['index'],row['object_index']))
    out={**row,'inventory':m.inventory,'index':m.index[:-1]+'-1/'*5+'$','object_index':m.object_index[:-1]+'-1/'*5+'$','equipment':_encode(equip+[NULL_ID]*5)}
    new,f,r,e=verify(out,119,31)
    require(new=={(i if i<42 else i+46):v for i,v in old.items()},'Item payload drift')
    require(e[:26]==equip and all(x==NULL_ID for x in e[26:]),'Equipment drift')
    require(all(f[i]==r[i]==i and i not in new for i in range(42,88)),'New bag slots not empty')
    require(all(len(out[k].encode('ascii'))<=limit for k,limit in zip(FIELDS,(11999,499,511,499))),'SQL/native buffer overflow')
    return out
def main():
    if len(sys.argv)!=3:raise SystemExit('usage: starter119.py snapshot.json plan.json')
    src,dst=map(Path,sys.argv[1:]);require(not dst.exists(),'Plan already exists')
    rows=json.loads(src.read_text(encoding='utf-8-sig'))
    require(isinstance(rows,list) and len(rows) in (2,3),'Expected two templates and at most one explicitly selected affected row')
    require({(r['kind'],r['key']) for r in rows if r['kind']=='template'}=={('template','0'),('template','1')},'Template identity mismatch')
    require(sum(r['kind']=='player' for r in rows)==len(rows)-2,'Unexpected character repair scope')
    plan=[{'before':r,'after':convert(r)} for r in rows]
    dst.write_text(json.dumps(plan,indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)}/{len(rows)} rows validated; all item payloads, serials, equipment and original mappings preserved')
if __name__=='__main__':main()
