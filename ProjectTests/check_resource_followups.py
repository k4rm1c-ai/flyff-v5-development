"""Check synchronized repaired content and the shipped evidence supporting each correction."""
from pathlib import Path
import re,sys,json,struct
root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[1]
server=root/'Run/Server/Resource';client=root/'Run/Client'
def read(p):
 b=p.read_bytes();return b.decode('utf-16') if b[:2] in (b'\xff\xfe',b'\xfe\xff') else b.decode('cp949')
def clean(s):return re.sub(r'/\*.*?\*/|//[^\n]*',lambda m:'\n'*m[0].count('\n'),s,flags=re.S)
for name in ['defineObj.h','propQuest.inc','propItem.txt','jobItem.inc']:
 assert (server/name).read_bytes()==(client/name).read_bytes(),name
defines=clean(read(server/'defineObj.h'))
assert re.findall(r'^#define[ \t]+MI_DU_DKROACHFL4[ \t]+(\d+)',defines,re.M)==['718']
controllers=[line.split() for line in read(server/'World/DuDaDk/DuDaDk.rgn').splitlines() if line.startswith('respawn3 2 37 ')]
# ReadRespawn's version-2 controller layout places m_dwMonResKind[0..2] at 58..60.
assert sum(a[58:61]==['718','0','0'] for a in controllers)==3
characters=clean(read(server/'character.inc'))
assert len(re.findall(r'^MaFL_Paul\s*\{',characters,re.M))==1
assert not re.search(r'^MaFl_Paul\s*\{',characters,re.M)
assert b'MaFL_Paul\0' in (server/'World/WdMadrigal/WdMadrigal.dyo').read_bytes()
assert 'QUEST_12' in read(server/'Dialog/English/MaFl_Paul.txt')
assert 'SetCharacter( "MaFL_Paul" )' in clean(read(server/'propQuest.inc'))
items=[l.split('\t') for l in clean(read(server/'propItem.txt')).splitlines() if l.startswith('II_')]
accelerators=[a for a in items if a[11]=='IK3_ACCEL' and a[34]=='1' and a[35]!='=']
assert [a[0] for a in accelerators]==['II_RID_AFU_ACC_SPEED']
shops=re.findall(r'AddVendorItem\(\s*2,\s*IK3_ACCEL,\s*-1,\s*1,\s*1,\s*100\s*\)',characters)
assert len(shops)==3
job=clean(read(server/'jobItem.inc'))
assert re.findall(r'\bjob\s+(\w+)',job)==['JOB_VAGRANT']
liveitems=re.findall(r'\bII_\w+',job)
assert len(liveitems)==10 and len(set(liveitems))==9
assert liveitems.count('II_WEA_SWO_PRACTICE')==2
assert 'II_GEN_FOO_INS_LOLLIPOP' in liveitems and 'II_GEN_FOO_INS_BISCUIT' in liveitems
assert 'PRACTICEWOODEN' not in job
print(json.dumps({'status':'passed','synchronized_files':4,'dungeon_controller_targets':3,'paul_quest_restored':True,'station_shops_with_accelerator_stock':3,'live_starting_equipment_and_consumable_entries':len(liveitems)},indent=2))
