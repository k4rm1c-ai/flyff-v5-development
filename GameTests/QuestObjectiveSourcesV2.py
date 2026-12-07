"""Reproducible, read-only audit of native quest content and item-source locations."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse,collections,hashlib,json,math,re,shlex
import QuestNpcNavigationV1 as nav
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
CLIENT=ROOT/'Client'
SERVER=ROOT/'Server/Resource'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program';CLIENT=ROOT/'FinalRuntime/Client';SERVER=ROOT/'FinalRuntime/Server/Resource'
QUESTS=('propQuest.inc','propQuest-RequestBox.inc','propQuest-Scenario.inc','propQuest-RequestBox2.inc','PropQuest-DungeonandPK.inc')
def mask(s):
 return re.sub(r'"(?:\\.|[^"\\])*"|//[^\r\n]*|/\*.*?\*/',lambda m:m.group() if m.group().startswith('"') else re.sub(r'[^\r\n]',' ',m.group()),s,flags=re.S)
def blocks(s):
 s=mask(s)
 hits=list(re.finditer(r'(?m)^([A-Za-z_]\w*|\d+)\s*\n\s*\{',s))
 return [(m.group(1),s[m.end():hits[i+1].start() if i+1<len(hits) else len(s)]) for i,m in enumerate(hits)]
def english(s,fn):
 m=re.search(r'\b'+fn+r'\s*\(.*?\bLANG_ENG\s*,\s*"((?:\\.|[^"\\])*)"',s,re.S)
 return m.group(1).strip() if m else ''
def derive(client=CLIENT,server=SERVER):
 npc,provenance=nav.catalog(client,server);placed={x[0].lower() for x in npc}
 def pair(n):
  a=(client/n).read_bytes();assert a==(server/n).read_bytes(),n
  provenance[n]=hashlib.sha256(a).hexdigest();return a
 def tx(n):return nav.native_text(pair(n))
 definitions={k:int(v) for k,v in re.findall(r'(?m)^\s*#define\s+(\w+)\s+(\d+)\b',mask(tx('defineQuest.h')))}
 def resolve(k):return int(k) if k.isdigit() else definitions[k]
 items={x['symbol']:x['properties']['dwID'] for x in json.loads(pair('CoreJson/propItem.txt.runtime.json'))['rows']}
 movers={x['symbol']:x['properties']['dwID'] for x in json.loads(pair('CoreJson/propMover.txt.runtime.json'))['rows']}
 itemnames={x['properties']['dwID']:x['names'][1] for x in json.loads(pair('CoreJson/propItem.txt.runtime.json'))['rows']}
 movern={x['properties']['dwID']:x['names'][1] for x in json.loads(pair('CoreJson/propMover.txt.runtime.json'))['rows']}
 # These are the loaded IDs, not ambiguous conditional definitions.
 assert len(set(items.values()))==len(items) and len(set(movers.values()))==len(movers)
 chars={};dialogs={}
 for f in ('character.inc','character-etc.inc','character-school.inc'):
  for key,body in blocks(tx(f)):
   chars[key.lower()]=key
   dialog=re.search(r'm_szDialog\s*=\s*"([^"]+)"',body)
   if dialog:dialogs[key.lower()]=dialog.group(1)
 raw={f:tx(f) for f in QUESTS}
 def inspect(fn):
  result=[];drops=set();targets=set();kill=set()
  for symbol,body in blocks(raw[fn]):
   q=resolve(symbol);title=english(body,'SetTitle');state0=bool(re.search(r'\bstate\s+0\b',body))
   start=[];finish=[]
   for fun,args in re.findall(r'\b(SetCharacter|SetMultiCharacter|SetEndCondCharacter|SetEndCondMultiCharacter)\s*\(([^)]*)\)',body):
    keys=re.findall(r'"([^"]*)"',args)
    if not keys and fun in ('SetCharacter','SetEndCondCharacter'):
     key=args.strip()
     if re.fullmatch(r'[A-Za-z_]\w*',key):keys=[key]
    (finish if 'End' in fun else start).extend(keys)
   if not finish or finish==['']:finish=start
   errors=[];warnings=[];required=[];kills=[]
   repeat=bool(re.search(r'\bSetRepeat\s*\(\s*1\s*\)',body))
   if state0:
    if not title:errors.append('missing English title')
    for label,keys in [('start',start),('finish',finish)]:
     if not keys:warnings.append('no explicit '+label+' NPC')
     for key in keys:
      if key.lower() not in chars:errors.append(label+' NPC undefined: '+key)
      elif key.lower() not in placed:warnings.append(label+' NPC not statically placed: '+key)
    for fun,args in re.findall(r'\b(SetEndCondItem|SetEndRewardItem|SetBeginCondItem|QuestItem|SetEndCondKillNPC)\s*\(([^)]*)\)',body):
     syms=re.findall(r'\b(?:II_|MI_)\w+',args)
     for sym in syms:
      if sym.startswith('II_') and sym not in items:errors.append(fun+' undefined item '+sym)
      if sym.startswith('MI_') and sym not in movers:errors.append(fun+' undefined monster '+sym)
     if fun=='SetEndCondItem':
      fields=[x.strip() for x in args.split(',')]
      # Native __V050524_QUEST: sex, condition type, job-or-item,
      # required item, count. Only the required-item field is an objective.
      assert len(fields)==5,(fn,symbol,args)
      sym=fields[3]
      if sym in items:required.append(items[sym]);targets.add(items[sym])
     elif fun=='SetEndCondKillNPC':
      for sym in syms:
       if sym in movers:kills.append(movers[sym]);kill.add(movers[sym])
     elif fun=='QuestItem' and len(syms)==2 and syms[0] in movers and syms[1] in items:
      drops.add((q,items[syms[1]],movers[syms[0]]))
   result.append(dict(id=q,symbol=symbol,file=fn,title=title,has_state0=state0,start=start,finish=finish,repeat=repeat,errors=sorted(set(errors)),warnings=sorted(set(warnings)),required=sorted(set(required)),kills=sorted(set(kills))))
  return result,drops,targets,kill
 with ThreadPoolExecutor(max_workers=16) as pool:parts=list(pool.map(inspect,QUESTS))
 quests=sum([x[0] for x in parts],[]);drops=set().union(*(x[1] for x in parts));targets=set().union(*(x[2] for x in parts));kills=set().union(*(x[3] for x in parts))
 for symbol,body in blocks(tx('propMoverEx.inc')):
  if symbol not in movers:continue
  for args in re.findall(r'\bDropItem\s*\(([^)]*)\)',body):
   a=[x.strip() for x in args.split(',')]
   if len(a)>=2 and a[0] in items and items[a[0]] in targets and a[1].isdigit() and int(a[1])>0:
    drops.add((0,items[a[0]],movers[symbol]))
 # Explicit, reviewed quest/producer associations, including side chains.
 # Never infer an NPC from a dialog filename; use the loaded character key.
 # The producer may be a subordinate quest of the consuming objective.
 grants=(
  ('QUEST_15','MAPPIECE1','MaFl_Jeff','QUEST_15'),
  ('QUEST_15','MAPPIECE2','MaFl_Tommy','QUEST_15'),
  ('QUEST_CHANGEJOB1','BLADEBRAVERY','MaFl_Boboko','QUEST_CHANGEJOB1'),
  ('QUEST_CHANGEJOB4','WANDBOOK','MaFl_Marche','QUEST_CHANGEJOB4'),
  ('QUEST_9','CREASTBULROX','MaSa_Bill','QUEST_9'),
  ('QUEST_11','LETTERTINA','MaSa_Tina','QUEST_11'),
  ('QUEST_20','MARCHEID','MaFl_Marche','QUEST_20'),
  ('QUEST_22','MAGBROOM','MaFl_Dior','QUEST_22'),
  ('QUEST_25','ROLIPANG','MaSa_Maki','QUEST_25'),
  ('QUEST_26','HERTHCARGO','MaFl_Ismeralda','QUEST_26'),
  ('QUEST_28','SAINTHOLY','MaSa_Herth','QUEST_28'),
  ('QUEST_30','BONEBOWL','MaSa_Kimberley','QUEST_30'),
  ('QUEST_31','LIVETEA','MaFl_Marche','QUEST_31'),
  ('QUEST_WARMON_LV1ID','MONBOOK1','MaDa_DrEst','QUEST_WARMON_LV1ID'),
  ('QUEST_WARMON_LV1ID','MONBOOK2','MaFl_DrEstern','QUEST_WARMON_LV1ID'),
  ('QUEST_WARMON_LV1ID','MONBOOK3','MaFl_DrEstly','QUEST_WARMON_LV1ID'),
  ('QUEST_SCENARIO1','TESTIMONY','MaFl_Macus','QUEST_SCENARIO1_3'),
  ('QUEST_SCENARIO1','MOONPAPER','MaFl_Noier','QUEST_SCENARIO1_1'),
  ('QUEST_SCENARIO1','SNAKEBONE','MaFl_Zaikun','QUEST_SCENARIO1_2'),
  ('QUEST_SCENARIO1_1','ASTROPAPER','MaFl_Valin','QUEST_SCENARIO1_1'),
  ('QUEST_SCENARIO1_3','SPRINGPIECE','MaFl_Benku','QUEST_SCENARIO1_3'),
  ('QUEST_SCENARIO2','NERBALSWORD','MaFl_Stin','QUEST_SCENARIO2'),
  ('70','DRIANCARGO','DuDk_Drian','QUEST_DUDK_VOL3'),
  ('67','LETTERRANKASHU','MaDa_Rankashu','QUEST_DUDK_VOL1'),
 )
 npc_sources=[];grant_evidence=[]
 for q,short,key,producer in grants:
  item='II_SYS_SYS_QUE_'+short;quest=resolve(q)
  dialog='Dialog/English/'+dialogs[key.lower()]
  b=(server/dialog).read_bytes();provenance[dialog]=hashlib.sha256(b).hexdigest()
  script=mask(nav.native_text(b))
  matches=list(re.finditer(r'\bCreateItem\s*\(\s*'+item+r'\s*,\s*1\s*\)',script));assert matches,dialog
  assert re.search(r'\b'+producer+r'\b',script),dialog
  assert any(x['id']==quest and items[item] in x['required'] for x in quests),(q,item)
  assert key.lower() in placed,(key,dialog)
  npc_sources.append((quest,items[item],key))
  grant_evidence.append(dict(quest=quest,item=item,npc=key,dialog=dialog,producer=producer))
 # Native CScriptDialog::LoadScript loads base and name-* companion
 # scripts. Use an explicit grant list, check source/finish distinction
 # and verify the base dialog dispatches into the companion.
 companions=[
  *[('QUEST2_ACHIVEMENT1',f'HEROTRACE{i:02d}','MaMa_Ancimys','SQ1','DropQuestItem',1001) for i in range(1,7)],
  *[('QUEST2_ACHIVEMENT2',f'HEROLIFE{i:02d}','MaSa_Kheymerhan','SQ1','CreateItem',1) for i in range(1,7)],
  ('QUEST2_HEROWAY','OLISIGN','MaDa_Ollien','SQ1','CreateItem',1),
  ('QUEST2_HEROWAY','BULSIGN','MaSa_Bulrox','SQ02','CreateItem',1),
  ('QUEST2_HEROWAY','LOSIGN','MaFl_Losha','SQ1','CreateItem',1),
 ]
 for q,short,key,suffix,method,count in companions:
  item='II_SYS_SYS_QUE_'+short;quest=resolve(q)
  base='Dialog/English/'+dialogs[key.lower()]
  file=Path(base);dialog=file.with_name(file.stem+'-'+suffix+file.suffix).as_posix()
  bb=(server/base).read_bytes();b=(server/dialog).read_bytes()
  provenance[base]=hashlib.sha256(bb).hexdigest();provenance[dialog]=hashlib.sha256(b).hexdigest()
  script=mask(nav.native_text(b));dispatch=mask(nav.native_text(bb))
  assert re.search(r'\b'+q+r'\b',dispatch),base
  assert re.search(r'\bRun\s*\(\s*"KEYQUEST2_QUESTINIT"',dispatch),base
  assert re.search(r'(?m)^\s*"KEYQUEST2_QUESTINIT"\s*\{',script),dialog
  assert re.search(r'\b'+method+r'\s*\(\s*'+item+r'\s*,\s*'+str(count)+r'\s*\)',script),dialog
  assert any(x['id']==quest and items[item] in x['required'] for x in quests),(q,item)
  assert key.lower() in placed,(key,dialog)
  npc_sources.append((quest,items[item],key))
  grant_evidence.append(dict(quest=quest,item=item,npc=key,dialog=dialog,base_dialog=base,producer=q,method=method,argument=count))
 # Label of Technique is the native reward for quest 55, consumed
 # by quest 56. Its exact grant NPC is the previous quest's finish.
 book_quest=next(x for x in quests if x['id']==55)
 assert book_quest['finish']==['MaFl_Tucani'] and 'mafl_tucani' in placed
 body=next(b for k,b in blocks(raw[book_quest['file']]) if resolve(k)==55)
 assert re.search(r'\bSetEndRewardItem\s*\(\s*-1\s*,\s*0\s*,\s*-1\s*,\s*II_SYS_SYS_QUE_NTSKILL\s*,\s*1\s*\)',body)
 next_quest=next(x for x in quests if x['id']==56)
 next_body=next(b for k,b in blocks(raw[next_quest['file']]) if resolve(k)==56)
 assert re.search(r'\bSetBeginCondPreviousQuest\s*\(\s*1\s*,\s*QUEST_VOCACR_TRN2\s*\)',next_body)
 npc_sources.append((56,items['II_SYS_SYS_QUE_NTSKILL'],'MaFl_Tucani'))
 grant_evidence.append(dict(quest=56,item='II_SYS_SYS_QUE_NTSKILL',npc='MaFl_Tucani',producer=55,method='SetEndRewardItem',argument=1))
 # Exact exchange chain: quest 75 remains active while quest 76
 # is completed, and 76 grants the ten Pure Ribenuum required by 75.
 byid={q['id']:q for q in quests if q['has_state0']}
 def quest_body(id):
  q=byid[id]
  return next(b for k,b in blocks(raw[q['file']]) if resolve(k)==id)
 def preceding(id,source,kind):
  b=quest_body(id)
  for mode,key in re.findall(r'\bSetBeginCondPreviousQuest\s*\(\s*(\d+)\s*,\s*(\w+)\s*\)',b):
   if int(mode)==kind and resolve(key)==source:return True
  return False
 def retained(source,item):
  b=quest_body(source)
  assert not re.search(r'\bSetEndRemoveItem\s*\([^)]*\b'+item+r'\b',b)
  assert items[item] in byid[source]['required']
  assert any(q==source and i==items[item] for q,i,m in drops)
 carry=[]
 for consumer,producer,item in ((59,58,'II_SYS_SYS_QUE_RENSRING'),(64,63,'II_SYS_SYS_QUE_LTHYNAN'),(76,74,'II_SYS_SYS_QUE_FAKERIBENUUM')):
  retained(producer,item)
  assert items[item] in byid[consumer]['required']
  if consumer==76:
   assert preceding(75,74,1) and preceding(76,75,2)
  else:assert preceding(consumer,producer,1)
  carry.append((consumer,items[item],producer))
 assert preceding(76,75,2)
 assert byid[76]['finish']==['MaDa_Nein'] and 'mada_nein' in placed
 assert re.search(r'\bSetEndRewardItem\s*\(\s*-1\s*,\s*0\s*,\s*-1\s*,\s*II_SYS_SYS_QUE_PURERIBENUUM\s*,\s*10\s*\)',quest_body(76))
 assert items['II_SYS_SYS_QUE_PURERIBENUUM'] in byid[75]['required']
 npc_sources.append((75,items['II_SYS_SYS_QUE_PURERIBENUUM'],'MaDa_Nein'))
 grant_evidence.append(dict(quest=75,item='II_SYS_SYS_QUE_PURERIBENUUM',npc='MaDa_Nein',producer=76,method='SetEndRewardItem',argument=10))
 reward_sources=sorted((g['quest'],items[g['item']],g['producer']) for g in grant_evidence if g.get('method')=='SetEndRewardItem')
 # Do not use Radion's one-voucher turn-in reward as the source of six
 # required traces. Ancimys is the original repeatable source.
 assert len({(x[0],x[1]) for x in npc_sources})==len(npc_sources)
 masa='Dialog/English/'+dialogs['mafl_masa']
 b=(server/masa).read_bytes();provenance[masa]=hashlib.sha256(b).hexdigest()
 script=mask(nav.native_text(b));assert 'QUEST_15' in script and 'CreateItem( II_SYS_SYS_MAP_FLARIS, 1)' in script
 wanted_movers=kills|{x[2] for x in drops}
 mover_symbols={v:k for k,v in movers.items()};item_symbols={v:k for k,v in items.items()}
 spawns=set();control_spawns=set()
 # Native respawn3 control version 2: 11 condition fields, 16 jobs,
 # durability, min/max item count, four item IDs and four chances,
 # then 3 monster kinds, 3 counts and 3 active-attack counts.
 # Only the actual Dekanes egg records are indexed.
 egg_map={35:('CI_DUDKROEGG1',movers['MI_DU_DKROACHFL3']),
          36:('CI_DUDKROEGG2',movers['MI_DU_DKROACHFL5']),
          37:('CI_DUDKROEGG3',movers['MI_DU_DKROACHFL4']),
          38:('CI_DUDKROEGG4',movers['MI_DU_DKROACHFL6'])}
 for world,folder,name in nav.WORLDS:
  text=tx('World/'+folder+'/'+folder+'.rgn')
  wld=tx('World/'+folder+'/'+folder+'.wld')
  size=re.search(r'(?m)^size\s+(\d+)\s*,\s*(\d+)',wld);assert size
  width,height=(int(x)*128*4 for x in size.groups())
  anchors={}
  for l in text.splitlines():
   if l.startswith(('region ','region2 ','region3 ')):
    t=shlex.split(l)
    if t[2]=='13' and t[19] in nav.TOWNS and t[20]=='0':anchors[t[19]]=(float(t[3]),float(t[5]))
  for l in text.splitlines():
   if not l.startswith(('respawn ','respawn2 ','respawn3 ')):continue
   t=l.split();kind,id=int(t[1]),int(t[2]);x,y,z=map(float,t[3:6])
   if world==201 and kind==2 and id in egg_map:
    assert t[0]=='respawn3' and len(t)==80 and t[19]=='2',(folder,id)
    key,mover=egg_map[id]
    kinds,counts,attack=([int(v) for v in t[a:a+3]] for a in (58,61,64))
    assert all(0<=a<=c for a,c in zip(attack,counts))
    if mover in kinds and counts[kinds.index(mover)]>0 and int(t[6])>0:
     assert all(math.isfinite(v) for v in (x,y,z)) and 0<=x<width and 0<=z<height
     assert int(t[20]) in (0,1) and int(t[21]) in (0,items['II_SYS_SYS_QUE_WAKEROACHWATER'])
     required_item=int(t[21]) if int(t[20])==1 else 0
     control_spawns.add((mover,required_item,key,world,x,y,z,name))
    continue
   if kind==5 and id in wanted_movers:key=mover_symbols[id]
   elif kind==4 and id in targets:key=item_symbols[id]
   else:continue
   if int(t[6])<=0:continue
   assert all(math.isfinite(v) for v in (x,y,z)) and 0<=x<width and 0<=z<height,(folder,key,x,z)
   label=name
   if world==1 and anchors:
    nearest=min(anchors,key=lambda k:(x-anchors[k][0])**2+(z-anchors[k][1])**2)
    label='Near '+nav.TOWNS[nearest]
   spawns.add((kind,id,key,world,x,y,z,label))
 spawns=sorted(spawns);drops=sorted(drops);npc_sources=sorted(npc_sources);control_spawns=sorted(control_spawns);carry=sorted(carry)
 live_mobs={s[1] for s in spawns if s[0]==5}|{s[0] for s in control_spawns};live_items={s[1] for s in spawns if s[0]==4}
 gaps=[]
 for q in quests:
  if not q['has_state0']:continue
  for item in q['required']:
   special=[m for qi,i,m in drops if qi==q['id'] and i==item]
   ordinary=[m for qi,i,m in drops if qi==0 and i==item]
   has=any(qi==q['id'] and i==item for qi,i,k in npc_sources) or any(qi==q['id'] and i==item for qi,i,p in carry) or item in live_items or bool(set(special or ordinary)&live_mobs)
   if not has:gaps.append({'quest':q['id'],'title':q['title'],'item':itemnames.get(item,str(item)),'reason':'no verified static direct-drop, ground spawn or audited scripted NPC source'})
 assert [q['id'] for q in quests if q['errors']]==[500,501,502],[(q['id'],q['errors']) for q in quests if q['errors']]
 duplicates={str(id):n for id,n in collections.Counter(q['id'] for q in quests).items() if n>1}
 assert duplicates=={'1995':2},duplicates
 assert len(npc)==166
 return dict(quests=quests,spawns=spawns,control_spawns=control_spawns,carry=carry,reward_sources=reward_sources,drops=drops,npc_sources=npc_sources,grant_evidence=grant_evidence,unverified_sources=gaps,duplicates=duplicates,provenance=provenance,npc_placements=len(npc))
def render(data):
 def fl(v):
  s=format(v,'.9g');return s+('' if '.' in s or 'e' in s else '.0')+'f'
 out=['// Generated by Tests/QuestObjectiveSourcesV2.py from verified paired native resources.']
 out.extend('// '+name+' sha256 '+h for name,h in sorted(data['provenance'].items()))
 out.append('static const Spawn kSpawns[] = {')
 for kind,id,key,world,x,y,z,town in data['spawns']:
  out.append('    {%du,%du,{"%s",%du,%s,%s,%s,"%s"}},'%(kind,id,key,world,fl(x),fl(y),fl(z),town))
 out.extend(['};','static const Drop kDrops[] = {'])
 out.extend('    {%du,%du,%du},'%tuple(x) for x in data['drops'])
 out.extend(['};','static const ControlSpawn kControlSpawns[] = {'])
 for mover,req,key,world,x,y,z,town in data['control_spawns']:
  out.append('    {%du,%du,{"%s",%du,%s,%s,%s,"%s"}},'%(mover,req,key,world,fl(x),fl(y),fl(z),town))
 out.extend(['};','static const CarryOver kCarryOver[] = {'])
 out.extend('    {%du,%du,%du},'%tuple(x) for x in data['carry'])
 out.extend(['};','static const CarryOver kRewardSources[] = {'])
 out.extend('    {%du,%du,%du},'%tuple(x) for x in data['reward_sources'])
 out.extend(['};','static const NpcGrant kNpcGrants[] = {'])
 out.extend('    {%du,%du,"%s"},'%tuple(x) for x in data['npc_sources'])
 out.extend(['};',''])
 return '\n'.join(out)
def main():
 ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--report',type=Path);a=ap.parse_args()
 loader=(SRC/'_Common/scriptdialog.cpp').read_text(encoding='latin1')
 assert 'string.Format( "%s%s-*%s", dir, name, ext );' in loader
 assert '_findfirst( string, &c_file )' in loader and '_findnext( hFile, &c_file )' in loader
 ctrl=(SRC/'_Common/worldfile.cpp').read_text(encoding='latin1')
 assert 'm_dwMonResKind[ i ] = s.GetNumber()' in ctrl and 'm_dwMonResNum[ i ] = s.GetNumber()' in ctrl
 data=derive()
 assert len(data['control_spawns'])==14 and len(data['carry'])==3 and len(data['reward_sources'])==2
 assert not data['unverified_sources'],data['unverified_sources']
 assert (SRC/'_Common/QuestObjectiveSourceDataV2.inl').read_text(encoding='ascii')==render(data)
 if a.report:a.report.write_text(json.dumps(data,indent=2,ensure_ascii=True),encoding='utf-8')
 q=data['quests'];print('PASS native quest objective sources:',sum(x['has_state0'] for x in q),'quests;',len(data['spawns']),'spawn rows;',len(data['drops']),'drop relationships;',len(data['npc_sources']),'verified NPC grants;',len(data['unverified_sources']),'unverified item requirements.')
 print('Confirmed developer test quests:',[x['id'] for x in q if x['errors']])
if __name__=='__main__':main()
