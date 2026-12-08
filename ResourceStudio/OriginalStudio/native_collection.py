"""Source-backed collection and looter pet catalog. No live writes or player state access."""
from __future__ import annotations
import json,re
from functools import lru_cache
from pathlib import Path
import workspace as ws,promotion as pm
from native_ui import sha

COMMON='Source/Program/_Common/'
ROSTER=COMMON+'MonsterCollectionRosterV1.h'
STATE=COMMON+'MonsterCollectionStateV1.h'
SUMMON=COMMON+'MonsterCollectionSummonV1.h'
PETS=COMMON+'OriginalLooterPetCatalog129.h'
BEHAVIOR='Source/Program/_AIInterface/LooterPetBehaviorV1.h'
GUIDES={'ScanInterval':('Initial scan interval (ms)',500,1000),'LootTimeout':('Loot attempt timeout (ms)',4000,12000),'RetryCooldown':('Failed target retry cooldown (ms)',10000,30000)}
RANKS=('Catcher','Small','Normal','Captain','Giant')
SPAWNS={1:'Natural region',2:'Dungeon control',3:'Placed map'}
def need(ok,msg):
    if not ok:raise ValueError(msg)
def read(root,rel):return pm.safe(root,rel).read_bytes()
def same(root,paths):
    b=read(root,paths[0]);need(all(read(root,p)==b for p in paths[1:]),'Canonical copies differ: '+paths[0]);return b
def unique(pattern,text):
    found=list(re.finditer(pattern,text,re.M));need(len(found)==1,'Source contract missing or ambiguous');return found[0]
def block(text,name):
    return unique(r'^static const [A-Za-z]+ '+name+r'\[\]=\{\r?\n([\s\S]*?)^\};',text)[1]
def rows(body,pattern):
    lines=[x.strip() for x in body.splitlines() if x.strip()]
    found=[re.fullmatch(pattern,x) for x in lines];need(all(found),'Unsupported native catalog row');return [x.groups() for x in found]
@lru_cache(maxsize=2)
def parse_roster(raw):
    t=raw.decode('ascii')
    total,nonboss=map(int,unique(r'^static const unsigned TotalStages=(\d+), NonBossStages=(\d+);',t).groups())
    families=[dict(stage=int(s),cage_id=int(c),mover_id=int(m),level=int(l),symbol=k,encounter=e=='true') for s,c,m,l,k,e in rows(block(t,'Families'),r'\{(\d+),(\d+),(\d+),(\d+),"(MI_[A-Z0-9_]+)",(true|false)\},')]
    variants=[dict(mover_id=int(m),stage=int(s),rank=int(r),world=int(w),spawn=int(k)) for m,s,r,w,k in rows(block(t,'Variants'),r'\{(\d+),(\d+),(\d+),(\d+),(\d+)\},')]
    need(0<nonboss<=total<=500 and [x['stage'] for x in families]==list(range(1,total+1)) and sum(x['encounter'] for x in families)==nonboss,'Unexpected stage roster')
    for k in ('cage_id','mover_id','symbol'):need(len({x[k] for x in families})==total,'Duplicate family identity')
    need(len(variants)<=10000 and len({(x['mover_id'],x['world'],x['spawn']) for x in variants})==len(variants),'Duplicate or excessive spawn variants')
    need(all(1<=x['stage']<=nonboss and 0<=x['rank']<len(RANKS) and x['spawn'] in SPAWNS for x in variants),'Unexpected spawn variant')
    return families,variants
@lru_cache(maxsize=2)
def parse_pets(raw):
    t=raw.decode('ascii')
    body=unique(r'^\s*switch\(cageItemId\)\s*\{\r?\n([\s\S]*?)^\s*default: return FALSE;',t)[1]
    pairs=rows(body,r'case (II_[A-Z0-9_]+): \*moverId=(MI_[A-Z0-9_]+); return TRUE;')
    need(0<len(pairs)<=1000 and len(set(x[0] for x in pairs))==len(pairs) and len(set(x[1] for x in pairs))==len(pairs),'Duplicate pet mapping')
    return pairs
@lru_cache(maxsize=2)
def typed(raw):
    j=json.loads(raw);r=j['rows'];need(isinstance(r,list),'Invalid runtime table')
    bysymbol={x['symbol']:x for x in r};byid={x['properties']['dwID']:x for x in r}
    need(len(bysymbol)==len(r) and len(byid)==len(r),'Runtime identities ambiguous')
    return j,bysymbol,byid
def table(root,name,manifest):
    p='CoreJson/'+name+'.runtime.json'
    b=same(root,('Client/'+p,'Server/Resource/'+p));j,sy,ids=typed(b);entry=manifest['tables'][name]
    native=same(root,tuple(d+'/'+name for d in ('Client','Server/Resource','Source/resource')))
    need(j['table']==name and sha(native)==j['source_sha256'] and sha(b)==entry['sha256'] and len(b)==entry['bytes'] and len(ids)==entry['records'],'Runtime projection provenance mismatch: '+name)
    return sy,ids
def defines(raw,prefix):
    # Historical block-commented definitions are not native active macros.
    raw=re.sub(rb'/\*[\s\S]*?\*/',b'\n',raw)
    pairs=re.findall(rb'^\s*#define[ \t]+('+prefix.encode()+rb'[A-Z0-9_]+)[ \t]+(\d+)[ \t]*(?://[^\r\n]*)?\r?$',raw,re.M)
    need(len(dict(pairs))==len(pairs),'Ambiguous numeric definitions')
    return {k.decode():int(v) for k,v in pairs}
def projected(r):
    return {'symbol':r['symbol'],'id':r['properties']['dwID'],'name':r['names'][1]}
def icon(root,r):
    name=r.get('icon','')
    if not isinstance(name,str) or not re.fullmatch(r'[A-Za-z0-9_. -]{1,128}\.(?:dds|tga|bmp|png|jpg)',name,re.I):return None
    rel='Client/Item/'+name
    return rel if pm.check_chain(root,rel,must_exist=False).is_file() else None
def catalog(root=ws.ROOT):
    root=Path(root)
    roster_raw=read(root,ROSTER);pets_raw=read(root,PETS);state=read(root,STATE);summon=read(root,SUMMON)
    families,variants=parse_roster(roster_raw);pairs=parse_pets(pets_raw)
    manifest=json.loads(same(root,('Client/CoreJson/manifest.json','Server/Resource/CoreJson/manifest.json')))
    its,iti=table(root,'propItem.txt',manifest);mos,moi=table(root,'propMover.txt',manifest)
    def getdefs(name,prefix):return defines(same(root,tuple(d+'/'+name for d in ('Client','Server/Resource','Source/resource'))),prefix)
    idef=getdefs('defineItem.h','II_');mdef=getdefs('defineObj.h','MI_');wdef=getdefs('defineWorld.h','WI_');worlds={v:k for k,v in wdef.items()}
    # Stage requirements remain inspection-only: coordinated native and SQL contract.
    st=state.decode('ascii');su=summon.decode('ascii')
    quota=list(map(int,unique(r'^static const Rule Aibatt=\{(\d+),(\d+),(\d+),(\d+)\};',st).groups()))
    need(all(quota) and 's.stage==1' in st and 'GetFamily(1)' in su,'Collection rule/entitlement contract changed')
    bonus=int(unique(r'^ return ClampPetAllStatBonus\((\d+)\);',su)[1])
    cap=int(unique(r'^static const unsigned MaxPetAllStatBonus=(\d+);',su)[1])
    need(0<bonus<=cap,'Unexpected active collection bonus')
    petrows=[];lookup={}
    for a,b in pairs:
        i=its[a];m=mos[b];need(idef.get(a)==i['properties']['dwID'] and mdef.get(b)==m['properties']['dwID'],'Pet definition mismatch')
        pet={'cage':projected(i),'mover':projected(m),'icon':icon(root,i),'price':i['properties']['dwCost'],'stack':i['properties']['dwPackMax'],'mover_level':m['properties']['dwLevel']}
        petrows.append(pet);lookup[(pet['cage']['id'],pet['mover']['id'])]=pet
    out=[]
    for f in families:
        need((f['cage_id'],f['mover_id']) in lookup,'Collection family missing native pet mapping')
        pet=lookup[f['cage_id'],f['mover_id']]
        vv=[]
        for x in variants:
            if x['stage']!=f['stage']:continue
            m=moi[x['mover_id']];need(mdef.get(m['symbol'])==x['mover_id'] and x['world'] in worlds,'Spawn definition mismatch')
            vv.append({**x,'rank_label':RANKS[x['rank']],'spawn_label':SPAWNS[x['spawn']],'world_symbol':worlds[x['world']],'mover':projected(m)})
        out.append({**f,**pet,'variants':vv,'rule':'Approved Aibatt rule' if f['stage']==1 else 'Rule pending' if f['encounter'] else 'Encounter pending','quota':quota if f['stage']==1 else None,'bonus':bonus if f['stage']==1 else None})
    stage_by_pair={(r['cage_id'],r['mover_id']):r['stage'] for r in out}
    petrows=[{**p,'stage':stage_by_pair.get((p['cage']['id'],p['mover']['id']))} for p in petrows]
    return {'families':out,'pets':petrows,'summary':{'stages':len(out),'variants':len(variants),'pets':len(petrows),'approved_rules':1,'icons_available':sum(bool(x['icon']) for x in petrows),'max_bonus_cap':cap},'source_hashes':{ROSTER:sha(roster_raw),PETS:sha(pets_raw),STATE:sha(state),SUMMON:sha(summon)},'note':'Source catalog and verified runtime projection, not live player progress or proof of installed executable behavior.'}
def behavior(raw):
    t=raw.decode('ascii');m=unique(r'^constexpr uint32_t ScanInterval=(\d+),LootTimeout=(\d+),RetryCooldown=(\d+);',t)
    f=[]
    for index,(key,(label,lo,hi)) in enumerate(GUIDES.items(),1):
        value=int(m[index]);need(lo<=value<=hi,'Timing baseline outside characterized range')
        f.append({'key':key,'label':label,'value':value,'min':lo,'max':hi,'span':m.span(index)})
    need(f[2]['value']>=f[1]['value'],'Retry cooldown must cover loot timeout')
    return f
def behavior_info(root=ws.ROOT):
    raw=read(root,BEHAVIOR)
    return {'path':BEHAVIOR,'sha256':sha(raw),'fields':[{k:v for k,v in x.items() if k!='span'} for x in behavior(raw)],'note':'Source-only review draft. Native compile, behavioral QA and coordinated deployment required. Search radius, loot eligibility, ownership, player settings and collection rules are locked.'}
def patch(raw,changes):
    f=behavior(raw);by={x['key']:x for x in f}
    need(isinstance(changes,dict) and 1<=len(changes)<=len(f),'Choose supported timing fields')
    edits=[];report=[];values={x['key']:x['value'] for x in f}
    for key,v in changes.items():
        x=by.get(key);need(x is not None and type(v) is int and x['min']<=v<=x['max'],'Unknown or out-of-range timing value')
        values[key]=v
        if v!=x['value']:
            edits.append((*x['span'],str(v).encode('ascii')));report.append({'field':key,'before':x['value'],'after':v})
    need(edits and values['RetryCooldown']>=values['LootTimeout'],'No changes or retry cooldown shorter than timeout')
    out=raw
    for a,b,v in sorted(edits,reverse=True):out=out[:a]+v+out[b:]
    need({x['key']:x['value'] for x in behavior(out)}==values,'Timing replay mismatch')
    return out,report
def draft(data,root=ws.ROOT,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'sha256','changes'},'Invalid pet timing request')
    raw=read(root,BEHAVIOR);need(sha(raw)==data['sha256'],'Source timing header changed; reload')
    out,report=patch(raw,data['changes'])
    need(read(root,BEHAVIOR)==raw,'Source changed during review')
    return ws.export_bundle([(BEHAVIOR,raw,out)],'Native looter pet timing source draft',{'changes':report,'native_engine_verified':False,'source_only':True,'note':'Review only. No changes to player state or collection entitlement. Requires coordinated compile and in-game testing.'},drafts=drafts)
