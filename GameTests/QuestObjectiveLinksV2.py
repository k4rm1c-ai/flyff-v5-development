"""Native source selection and quest content quarantine tests."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse,subprocess
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
FIXTURE=r"""
#include <cstdio>
#include <cmath>
#include "QuestContentPolicyV2.h"
#include "QuestObjectiveSourcesV2.h"
using namespace QuestObjectiveSourcesV2;
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 for(unsigned id=0;id<65536;++id)CHECK(QuestContentPolicyV2::Disabled(id)==(id>=500&&id<=502));
 auto jeff=FindItem(22,6031,1,7000,3300);auto tommy=FindItem(22,6032,1,7000,3300);
 CHECK(jeff.location&&jeff.kind==Npc&&QuestNpcNavigationV1::SameKey(jeff.location->key,"MaFl_Jeff"));
 CHECK(tommy.location&&tommy.kind==Npc&&QuestNpcNavigationV1::SameKey(tommy.location->key,"MaFl_Tommy"));
 CHECK(!FindItem(19,6031,1,7000,3300).location);
 CHECK(sizeof(kNpcGrants)/sizeof(kNpcGrants[0])==41);
 for(const auto& grant:kNpcGrants){
  auto loc=FindItem(grant.quest,grant.item,1,7000,3300);
  CHECK(loc.location&&loc.kind==Npc);
  CHECK(QuestNpcNavigationV1::SameKey(loc.location->key,grant.key));
 }
 // The native source for six traces is Ancimys, not Radion's
 // one-voucher completion reward. Source selection follows nearest spawn.
 unsigned traces=0,histories=0,signs=0;
 for(const auto& grant:kNpcGrants){
  if(grant.quest==42){
   ++traces;CHECK(QuestNpcNavigationV1::SameKey(grant.key,"MaMa_Ancimys"));
   const auto placements=QuestNpcNavigationV1::Find(grant.key);CHECK(placements.size()==3);
   for(const auto* p:placements){auto c=FindItem(42,grant.item,p->world,p->x,p->z);CHECK(c.location==p);}
  }
  if(grant.quest==43){++histories;CHECK(QuestNpcNavigationV1::SameKey(grant.key,"MaSa_Kheymerhan"));}
  if(grant.quest==44)++signs;
 }
 CHECK(traces==6&&histories==6&&signs==3);
 auto book=FindItem(55,10387,1,6600,3800);CHECK(book.location&&book.kind==Ground);
 CHECK(FindKill(688,1,8779,2181).location&&FindKill(689,1,2959,2753).location&&FindKill(690,1,4544,3909).location);
 CHECK(CarryFrom(59,10390)==58&&CarryFrom(64,10392)==63&&CarryFrom(76,10416)==74);
 CHECK(!FindItem(59,10390,1,8779,2181).location&&!FindItem(64,10392,1,4544,3909).location&&!FindItem(76,10416,201,1850,740).location);
 CHECK(!CarryFrom(58,10390)&&!CarryFrom(63,10392)&&!CarryFrom(74,10416));
 CHECK(RewardFrom(56,10388)==55&&RewardFrom(75,10417)==76);
 auto pure=FindItem(75,10417,1,3947,2748);CHECK(pure.location&&pure.kind==Npc&&QuestNpcNavigationV1::SameKey(pure.location->key,"MaDa_Nein"));
 CHECK(sizeof(kControlSpawns)/sizeof(kControlSpawns[0])==14);
 const unsigned itemIds[]={10403,10404,10406,10407};const unsigned monsterIds[]={716,717,705,718};
 for(unsigned i=0;i<4;++i){
  const unsigned quest=i<2?71:72;
  auto loc=FindItem(quest,itemIds[i],201,1390,670);
  CHECK(loc.location&&loc.kind==Control&&loc.id==monsterIds[i]&&loc.location->world==201);
  auto other=FindItem(quest,itemIds[i],1,0,0);CHECK(other.location&&other.kind==Control&&other.location->world==201);
  CHECK(!FindItem(999,itemIds[i],201,1390,670).location);
 }
 unsigned requires=0;
 for(const auto& ctrl:kControlSpawns){
  auto loc=FindKill(ctrl.mover,ctrl.location.world,ctrl.location.x,ctrl.location.z);
  CHECK(loc.location==&ctrl.location&&loc.kind==Control&&loc.requiredItem==ctrl.requiredItem);
  CHECK(ctrl.requiredItem==0||ctrl.requiredItem==10405);
  requires+=ctrl.requiredItem?1:0;
 }
 CHECK(requires==5);


 bool estern=false;
 for(const auto& grant:kNpcGrants)if(grant.quest==40&&QuestNpcNavigationV1::SameKey(grant.key,"MaFl_DrEstern"))estern=true;
 CHECK(estern);
 auto rnamond=FindItem(2000,3008,1,4000,4400);CHECK(rnamond.location&&rnamond.kind==Monster);
 for(const auto& s:kSpawns){
  CHECK(s.location.world>0&&std::isfinite(s.location.x)&&std::isfinite(s.location.z));
  if(s.kind==Monster){auto m=FindKill(s.id,s.location.world,s.location.x,s.location.z);CHECK(m.location&&m.kind==Monster&&m.id==s.id&&m.location->world==s.location.world);CHECK(Distance(*m.location,s.location.x,s.location.z)==0);}
 }
 CHECK(!FindKill(0,1,0,0).location&&!FindItem(22,0,1,0,0).location);
 printf("PASS %u checks: actual NPC grants, native spawn selection, developer quest exclusion\n",checks);return 0;
}
"""
def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 a=ap.parse_args()
 def rd(n):return (SRC/n).read_text(encoding='latin1')
 q=rd('_Interface/WndQuest.cpp');p=rd('_Common/Project.cpp')
 assert 'QuestContentPolicyV2::Disabled(nQuestId)' in rd('_Common/ScriptLib.cpp')
 assert 'QuestContentPolicyV2::Disabled(questId)' in rd('_Common/MoverParam.cpp')
 assert 'QuestNpcNavigationV1::Find((LPCSTR)key).empty()' in q
 assert 'if(prop->m_bRepeat)label+=" (Repeatable)";' in q
 assert 'CarryFrom(quest.m_wId,item.m_nItemIdx)' in q and 'Hatch egg: ' in q
 assert 'QuestGuideLocateClicked(this,panel,true)' in q and 'id==WIDC_TEXT1||id==WIDC_TEXT2' in q
 assert 'QuestGuideAppendObjectiveLinks(strCond,*pQuestProp,g_pPlayer)' in q
 assert 'QuestGuideAppendObjectiveLinks(objectives,*pQuestProp,g_pPlayer)' in q
 assert 'szLinkChar[ i ] );' in p and 'm_anDstQuestItem.Add(startBindingItems[i])' in p
 def run(arch):
  with TemporaryDirectory(prefix='fv5-quest-source-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=120)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Quest objective source test failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
