"""Source-backed climate and Moon timing review drafts; no live commands."""
from pathlib import Path
import re
import workspace as ws,promotion as pm
from native_ui import sha

CLIMATE='Source/Program/_Common/WeatherClimateV1.h'
MOON='Source/Program/_Common/MoonGameplayV1.h'
MANUAL='Source/Program/WorldServer/BlueMoonEvent.cpp'
PATHS=(CLIMATE,MOON,MANUAL)
KINDS=('Sunny','Cloudy','Windy','Rainy','Stormy','Foggy','Snowy')
PROFILE=('Sunlight','Ambient','Cloud','Wind','Visibility','Rain','Snow','Dust','Sky red','Sky green','Sky blue')

def need(ok,message):
    if not ok:raise ValueError(message)
def unique(raw,pattern):
    m=list(re.finditer(pattern,raw,re.M));need(len(m)==1,'Source contract missing or ambiguous');return m[0]
def numbers(raw,pattern,count):
    m=unique(raw,pattern);a,b=m.span(1)
    tokens=list(re.finditer(rb'\d+',m[1]))
    need(len(tokens)==count and re.fullmatch(rb'\s*\d+(?:\s*,\s*\d+)*\s*',m[1]),'Unexpected integer array layout')
    return [(int(x[0]),(a+x.start(),a+x.end())) for x in tokens]
def read(root):
    return {p:pm.safe(root,p).read_bytes() for p in PATHS}
def parse(files):
    c,h,m=(files[p] for p in PATHS)
    need(b'enum Kind { Sunny=0,Cloudy,Windy,Rainy,Stormy,Foggy,Snowy,Count };' in c and b's.until-now>10800' in c,'Climate enum or persistence ceiling changed')
    lo=numbers(c,rb'static const int minM\[Count\]=\{([^}]+)\};',7)
    hi=numbers(c,rb'static const int maxM\[Count\]=\{([^}]+)\};',7)
    d=unique(h,rb'const int duration=(\d+)\+\(int\)\(Mix\(day\^0x85ebca6bu\)%(\d+)u\);')
    manual=unique(m,rb'const unsigned minutes=(\d+)u\+Mix\(\(unsigned\)DayKey\(now\)\^GetTickCount\(\)\)%(\d+)u;')
    minimum,spread=int(d[1]),int(d[2]);maximum=minimum+spread-1
    need(minimum==int(manual[1]) and spread==int(manual[2]),'Daily and manual Moon duration contracts disagree')
    need(b'if(slot!=0)return {0,0,0};' in h and b'1441u-(unsigned)duration' in h,'Daily Moon scheduling contract changed')
    need(b'kind==1?75:kind==2?50:100' in h and b'kind==1?2:kind==2?3:1' in h and b'kind==BlueMoonEvent::Super?3.0f:2.0f' in m,'Moon gameplay factors changed')
    need(1<=minimum<=maximum<=180,'Moon duration outside characterized limits')
    rows=[]
    for i,kind in enumerate(KINDS):
        a,b=lo[i][0],hi[i][0];need(1<=a<=b<=180,'Weather duration outside persistence ceiling')
        rows.append({'key':kind,'min':a,'max':b})
    matrix=unique(c,rb'static const unsigned weights\[Count\]\[Count\]=\{([\s\S]*?)\};')[1]
    weights=[[int(x) for x in r.split(b',')] for r in re.findall(rb'\{([\d,\s]+)\}',matrix)]
    need(len(weights)==7 and all(len(r)==7 and sum(r)>0 for r in weights),'Weather transition matrix changed')
    prof=unique(c,rb'static const Profile p\[Count\]=\{([\s\S]*?)\};')[1]
    profiles=[[float(x.strip().rstrip(b'f')) for x in r.split(b',')] for r in re.findall(rb'\{([\d.f,\s]+)\}',prof)]
    need(len(profiles)==7 and all(len(r)==11 for r in profiles),'Weather profile structure changed')
    return {'weather':rows,'moon':{'min':minimum,'max':maximum},'weights':weights,'profile_labels':list(PROFILE),'profiles':profiles,
            'hashes':{p:sha(files[p]) for p in PATHS},'note':'Compiled source settings only. No live weather control, player state, or automatic deployment.'},(lo,hi,d,manual)
def info(root=ws.ROOT):
    return parse(read(root))[0]
def patch(files,changes):
    old,spans=parse(files);lo,hi,d,manual=spans
    need(isinstance(changes,dict) and 1<=len(changes)<=16,'Choose 1 to 16 duration settings')
    allowed={f'{k}.{bound}' for k in (*KINDS,'Moon') for bound in ('min','max')}
    need(set(changes)<=allowed and all(type(v) is int and 1<=v<=180 for v in changes.values()),'Unknown duration field or invalid whole minutes')
    wanted={f'{r["key"]}.{bound}':r[bound] for r in old['weather'] for bound in ('min','max')}
    wanted.update({f'Moon.{bound}':old['moon'][bound] for bound in ('min','max')})
    previous=dict(wanted);wanted.update(changes)
    need(all(wanted[f'{k}.min']<=wanted[f'{k}.max'] for k in (*KINDS,'Moon')),'Minimum duration exceeds maximum')
    report=[{'field':k,'before':previous[k],'after':v} for k,v in wanted.items() if v!=previous[k]]
    need(report,'No changed durations')
    replacements={p:[] for p in PATHS}
    for i,k in enumerate(KINDS):
        for bound,arr in (('min',lo),('max',hi)):
            v=wanted[f'{k}.{bound}']
            if v!=arr[i][0]:replacements[CLIMATE].append((*arr[i][1],str(v).encode('ascii')))
    mn,mx=wanted['Moon.min'],wanted['Moon.max']
    if (mn,mx)!=(old['moon']['min'],old['moon']['max']):
        for p,match in ((MOON,d),(MANUAL,manual)):
            for group,value in ((1,mn),(2,mx-mn+1)):
                replacements[p].append((*match.span(group),str(value).encode('ascii')))
    result=dict(files)
    for p,edits in replacements.items():
        for a,b,value in sorted(edits,reverse=True):result[p]=result[p][:a]+value+result[p][b:]
    actual,_=parse(result)
    need(actual['weather']==[{'key':k,'min':wanted[f'{k}.min'],'max':wanted[f'{k}.max']} for k in KINDS] and actual['moon']=={'min':mn,'max':mx},'Duration replay mismatch')
    need(all(actual[k]==old[k] for k in ('weights','profiles','profile_labels')),'Unexpected climate profile change')
    return result,report
def draft(data,root=ws.ROOT,*,drafts=None):
    need(isinstance(data,dict) and set(data)=={'hashes','changes'},'Invalid climate draft request')
    files=read(root);need(data['hashes']=={p:sha(files[p]) for p in PATHS},'Climate source changed; reload')
    result,report=patch(files,data['changes'])
    need(read(root)==files,'Climate source changed during review')
    return ws.export_bundle([(p,files[p],result[p]) for p in PATHS if files[p]!=result[p]],'Native weather and Moon timing source draft',{'changes':report,'source_only':True,'native_engine_verified':False,'dependency_sha256':data['hashes'],'note':'Review only. Coordinated native rebuild, schedule and in-game validation required.'},drafts=drafts)
