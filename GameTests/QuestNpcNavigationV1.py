"""Verify native NPC placements, town labels, link identity and map projection."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse,subprocess
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
import hashlib,math,re,shlex,struct
from pathlib import Path
WORLDS=((1,'WdMadrigal','Madrigal'),(2,'WdKebaras','Kebaras'),(120,'WdEvent01','Event map'),(200,'DuFlMas','Mars Mine'),(201,'DuDaDk','Dekanes Mines'))
TOWNS={'flaris':'Flaris','saintmorning':'Saint Morning','darkon':'Darkon','dokdo':'Dokdo'}
def native_text(raw):
 return raw.decode('utf-16' if raw[:2] in (b'\xff\xfe',b'\xfe\xff') else 'cp949')
def catalog(client,server):
 rows=[];provenance={}
 def read(folder,ext):
  p=Path('World')/folder/(folder+'.'+ext);a=(client/p).read_bytes();b=(server/p).read_bytes()
  assert a==b,(p,'client/server placement mismatch')
  provenance[p.as_posix()]=hashlib.sha256(a).hexdigest();return a
 for world,folder,name in WORLDS:
  b=read(folder,'dyo');region=native_text(read(folder,'rgn'));wld=native_text(read(folder,'wld'))
  size=re.search(r'(?m)^size\s+(\d+)\s*,\s*(\d+)',wld);assert size
  width,height=(int(x)*128*4 for x in size.groups())
  anchors={};regions=[];townrects=[]
  for line in region.splitlines():
   if not line.startswith(('region ','region2 ','region3 ')):continue
   t=shlex.split(line);assert len(t)>=21
   rect=tuple(int(x) for x in t[15:19])
   if t[2]=='13' and t[19] in TOWNS:
    if t[20]=='0':anchors[t[19]]=(float(t[3]),float(t[5]))
    elif t[20]=='1':regions.append((t[19],rect))
   if t[2]=='10' and int(t[6],0)==0x410:townrects.append(rect)
  if world==1:assert set(anchors)==set(TOWNS)
  def contains(rect,x,z):return rect[0]<=x<rect[2] and rect[1]<=z<rect[3]
  def place(x,z):
   if world!=1:return name
   near=min(anchors,key=lambda key:(x-anchors[key][0])**2+(z-anchors[key][1])**2)
   if any(contains(rect,x,z) for rect in townrects):return TOWNS[near]
   matches=[(key,(rect[2]-rect[0])*(rect[3]-rect[1])) for key,rect in regions if contains(rect,x,z)]
   if matches:near=min(matches,key=lambda v:v[1])[0]
   return 'Near '+TOWNS[near]
  i=0
  assert b[-4:]==b'\xff'*4
  while i<len(b)-4:
   assert i+64<=len(b)-4
   t=struct.unpack_from('<I',b,i)[0];assert t==struct.unpack_from('<I',b,i+44)[0]
   if t==5:
    assert i+200<=len(b)-4
    raw=b[i+160:i+192];assert b'\0' in raw
    key=raw.split(b'\0',1)[0].decode('ascii');assert re.fullmatch(r'[A-Za-z0-9_]+',key),key
    x,y,z=struct.unpack_from('<fff',b,i+20);x*=4;z*=4
    assert all(math.isfinite(v) for v in (x,y,z)) and 0<=x<width-4 and 0<=z<height-4,(key,x,z)
    rows.append((key,world,x,y,z,place(x,z)));i+=200
   elif t==2:
    i+=436 if struct.unpack_from('<I',b,i+64)[0]==0x90000000 else 396
   else:raise AssertionError((folder,i,t))
  assert i==len(b)-4
 assert len(rows)==len(set(rows))
 rows.sort(key=lambda row:(row[0].lower(),row[1],row[2],row[4]))
 return rows,provenance
def data_text(rows,provenance):
 out=['// Generated from native V5 DYO/RGN/WLD by Tests/QuestNpcNavigationV1.py.','// Do not edit NPC coordinates by hand.']
 out.extend('// '+path+' sha256 '+digest for path,digest in sorted(provenance.items()))
 out.append('static const Location kLocations[] = {')
 def fl(v):
  s=format(v,'.9g')
  if '.' not in s and 'e' not in s:s+='.0'
  return s+'f'
 for k,w,x,y,z,label in rows:
  out.append('    {"%s",%du,%s,%s,%s,"%s"},'%(k,w,fl(x),fl(y),fl(z),label))
 out.extend(['};',''])
 return '\n'.join(out)

FIXTURE=r"""
#include <cstdio>
#include <limits>
#include "QuestNpcNavigationV1.h"
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 using namespace QuestNpcNavigationV1;
 CHECK(sizeof(kLocations)/sizeof(kLocations[0])==166);
 const auto lurif=Find("MaDa_Lurif");CHECK(lurif.size()==1);
 CHECK(lurif[0]->world==1&&std::string(lurif[0]->town)=="Darkon");
 CHECK(lurif[0]->x>3841&&lurif[0]->x<3842&&lurif[0]->z>4422&&lurif[0]->z<4424);
 CHECK(Find("mada_lurif").size()==1&&Find("no-such-npc").empty());
 CHECK(Find("MaMa_Ancimys").size()==3&&Find("MaFl_IspimEve1").size()==7);
 CHECK(Find("DuDk_Drian").size()==1&&Find("DuDk_Drian")[0]->world==201);
 CHECK(Find("KePe_Heron").size()==1&&Find("KePe_Heron")[0]->world==2);
 CHECK(Find("MaDa_Rankashu").size()==1&&Find("MaDa_Hent").size()==1);
 CHECK(Find("MaDa_Heingard").empty()&&Find("MaDa_Lorein").empty());
 CHECK(Find("MaFl_DrEstern").size()==1&&std::string(Find("MaFl_DrEstern")[0]->town)=="Near Saint Morning");
 CHECK(Find("MaFl_Mikyel").size()==1&&std::string(Find("MaFl_Mikyel")[0]->town)=="Flaris");
 CHECK(Find("MaSa_Karin").size()==1&&std::string(Find("MaSa_Karin")[0]->town)=="Saint Morning");
 Marker m;CHECK(m.Toggle(4,lurif[0],"Lurif")&&m.For(4)&&!m.For(3));
 CHECK(!m.Toggle(4,lurif[0],"Lurif")&&!m.For(4));
 CHECK(m.Toggle(4,lurif[0],"Lurif"));m.Clear();CHECK(!m.For(4));
 CHECK(HitSpan(10,10,5)&&HitSpan(14,10,5)&&!HitSpan(15,10,5)&&!HitSpan(9,10,5)&&!HitSpan(-1,0,2));
 CHECK(MarkerVisible(0)&&MarkerVisible(499)&&!MarkerVisible(500)&&!MarkerVisible(749)&&MarkerVisible(750));
 ScreenPoint p={};CHECK(Project(5,5,1,1,50,50,10,10,90,90,p)&&p.onMap&&p.x==55&&p.y==45);
 CHECK(Project(500,1000,1,1,50,50,10,10,90,90,p)&&!p.onMap&&p.x==70&&p.y==10);
 CHECK(Project(-100,0,1,1,50,50,10,10,90,90,p)&&!p.onMap&&p.x==10&&p.y==50);
 CHECK(!Project(std::numeric_limits<double>::infinity(),0,1,1,50,50,10,10,90,90,p));
 CHECK(!Project(0,0,0,1,50,50,10,10,90,90,p));
 for(int x=-250;x<=250;++x)for(int z=-250;z<=250;++z){
    CHECK(Project(x,z,0.5,0.5,100,100,18,8,190,165,p));
    CHECK(p.x>=18-1e-8&&p.x<=190+1e-8&&p.y>=8-1e-8&&p.y<=165+1e-8);
    CHECK(p.onMap==(x*.5>=-82&&x*.5<=90&&-z*.5>=-92&&-z*.5<=65));
 }
 printf("PASS %u checks: actual NPC catalog, town mapping, marker identity, click ranges and minimap projection\n",checks);return 0;
}
"""
def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 a=ap.parse_args()
 if (ROOT/'Client/World').is_dir():
  rows,provenance=catalog(ROOT/'Client',ROOT/'Server/Resource')
  assert (SRC/'_Common/QuestNpcLocationDataV1.inl').read_text(encoding='ascii')==data_text(rows,provenance)
  print('Verified native placement data:',len(rows),'NPC records,',len(provenance),'identical client/server files')
 q=(SRC/'_Interface/WndQuest.cpp').read_text(encoding='latin1')
 assert 'QuestGuideNpcSummary(*pQuestProp)' in q and 'QuestGuideLocationRows(*quest,finish)' in q
 assert 'QuestNpcNavigationV1::HitSpan(offset,begin,length)' in q
 assert 'nID==WIDC_TEXT1&&message==STN_CLICKED' in q
 f=(SRC/'_Interface/WndField.cpp').read_text(encoding='latin1')
 assert 'QuestNpcNavigationV1::Project(' in f and 'world->GetID()==target.world' in f
 assert 'g_DPlay.m_expBoxMarkerActive' in f and 'Quest: other map' in f
 assert f.count('QuestNpcNavigationV1::MarkerVisible(GetTickCount())')==2
 def run(arch):
  with TemporaryDirectory(prefix='fv5-quest-npc-navigation-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=90)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('NPC navigation regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
