"""Validate the actual repaired package's pack definitions and combined drop capacity."""
from pathlib import Path
import json,re,sys

root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[1]
res=root/'Run/Server/Resource';src=(Path(sys.argv[2]).resolve() if len(sys.argv)>2 else root/'Source')/'Program/_Common'
def read(p):
 b=p.read_bytes()
 return b.decode('utf-16') if b[:2] in (b'\xff\xfe',b'\xfe\xff') else b.decode('latin1')
def clean(s):return re.sub(r'/\*.*?\*/|//[^\n]*',lambda m:'\n'*m[0].count('\n'),s,flags=re.S)
defs={}
for p in res.glob('define*.h'):
 for m in re.finditer(r'^[ \t]*#define[ \t]+(\w+)[ \t]+([^\r\n/]+)',clean(read(p)),re.M):defs[m[1]]=m[2].strip()
def resolve(x,seen=None):
 x=x.strip().strip('()');seen=set() if seen is None else seen
 if x in seen:return None
 try:return int(x,0) if not re.fullmatch(r'0\d+',x) else int(x,10)
 except ValueError:pass
 return resolve(defs[x],seen|{x}) if x in defs else None
items={resolve(m[1]) for m in re.finditer(r'^\s*(II_\w+)\s',clean(read(res/'propItem.txt')),re.M)}-{None}
packs=clean(read(res/'propPackItem.inc'));packcount=0;packids=set();contentcount=0
for m in re.finditer(r'\bPackItem\s+([0-9]+)\s+(\d+)\s*\{([^}]*)\}',packs):
 assert 0<=int(m[2])<=2147483647//60,('Unsupported pack duration',m[1],m[2])
 packid=resolve(m[1]);assert packid in items and packid not in packids,m[1];packids.add(packid)
 rows=[l.split() for l in m[3].splitlines() if l.strip()]
 assert 1<=len(rows)<=16,(m[1],len(rows))
 for row in rows:
  assert len(row)==3,(m[1],row)
  assert resolve(row[0]) in items,(m[1],row)
  assert 0<=int(row[1])<=10 and 1<=int(row[2])<=32767,(m[1],row)
  contentcount+=1
 packcount+=1
assert packcount==len(re.findall(r'\bPackItem\b',packs))>0
cap=int(re.search(r'#define\s+MAX_DROPITEM\s+(\d+)',read(src/'ProjectCmn.h'))[1])
event=[]
for m in re.finditer(r'\bDropItem\s*\(([^)]+)\)',clean(read(res/'propDropEvent.inc'))):
 args=[x.strip() for x in m[1].split(',')]
 assert len(args)==6,args
 assert resolve(args[0]) in items,args[0]
 event.append((int(args[4]),int(args[5])))
levels={}
for l in clean(read(res/'propMover.txt')).splitlines():
 row=l.split('\t')
 if row and row[0].startswith('MI_') and len(row)>17:
  try:levels[row[0]]=int(row[17])
  except ValueError:pass
s=clean(read(res/'propMoverEx.inc'));combined=[]
for m in re.finditer(r'^\s*(MI_\w+)\s*\{',s,re.M):
 depth=1;j=m.end()
 while j<len(s) and depth:
  depth+=(s[j]=='{')-(s[j]=='}');j+=1
 body=s[m.end():j-1]
 base=len(re.findall(r'\bDrop(?:Item|Gold)\s*\(',body))
 if m[1] not in levels:continue
 added=sum(lo<=levels[m[1]]<=hi for lo,hi in event)
 total=base+added;assert total<=cap,(m[1],total,cap)
 combined.append({'mover':m[1],'entries':total})
assert combined
mandatory=['propMotion.txt','PropMoverEx.inc','jobItem.inc','etc.inc','propGuildQuest.inc','propDropEvent.inc','propPackItem.inc','propItemEtc.inc']
for name in mandatory:assert (res/name).is_file(),name
project=read(src/'Project.cpp')
assert 'if( !pProp->m_DropItemGenerator.AddTail( di ) )' in project
assert 'if( !pMoverProp->m_DropItemGenerator.AddTail( di ) )' in project
assert 'if( nAbilityOption < 1 || nAbilityOption > 10 )' in project
assert 'Optional giftboxes disabled' in project and 'Optional level-up event disabled' in project
print(json.dumps({'pack_definitions_validated':packcount,'pack_contents_validated':contentcount,'active_event_drop_rules':len(event),'monster_blocks_checked':len(combined),'supported_drop_capacity':cap,'highest_combined_drop_count':max(x['entries'] for x in combined),'mandatory_resource_files_present':len(mandatory),'status':'passed'},indent=2))
