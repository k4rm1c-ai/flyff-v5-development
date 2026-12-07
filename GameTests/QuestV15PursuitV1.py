"""V15-compatible V5 quest filtering/tracking and monster pursuit source invariants."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse,subprocess,hashlib
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
FIXTURE=r"""
#include <cstdio>
#include "QuestV15CompatV1.h"
#include "MonsterHomeLeashV1.h"
#include <limits>
using namespace QuestV15CompatV1;
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 for(int g=0;g<4;++g)for(int a=0;a<2;++a)for(int c=0;c<2;++c)for(int v=0;v<2;++v)
  CHECK(Include(g,a!=0,c!=0,v!=0)==(g==0?(a||c||v):g==1?a:g==2?c:v&&!a&&!c));
 CHECK(Number(580601840)=="580,601,840"&&Number(0)=="0");
 CHECK(Reward("Penya",297000,297000)=="Penya: 297,000\n");
 CHECK(Reward("Penya",100,200)=="Penya: 100 - 200\n");
 CHECK(UsableExp(500,40,100)==440&&UsableExp(60,40,100)==0);
 CHECK(ExpReward(500,500,20,1000,40,100,false).find("+44.00%")!=std::string::npos);
 CHECK(ExpReward(500,1000,21,2000,100,100,false).find("+25.00% to +50.00%")!=std::string::npos);
 CHECK(ExpReward(500,500,15,1000,0,0,true).find("capped")!=std::string::npos);
 CHECK(Percent(1,1000000)=="<0.01%"&&Percent(1500,1000)=="150.00%");
 for(int x=-100;x<=100;++x)for(int z=-100;z<=100;++z)
  CHECK(MonsterHomeLeashV1::Within(x,z,0,0,60)==(x*x+z*z<=3600));
 CHECK(!MonsterHomeLeashV1::Within(std::numeric_limits<double>::quiet_NaN(),0,0,0,60));
 CHECK(!MonsterHomeLeashV1::Within(0,0,0,0,-1));
 for(unsigned id=1;id<65535;++id){
  CHECK(CategoryFor(id,995)==Scenario);
  CHECK(CategoryFor(id,1999)==Request||CategoryFor(id,1999)==Scenario);
  CHECK(CategoryFor(id,505)==Request||CategoryFor(id,505)==Scenario);
  CHECK(CategoryFor(id,1997)>=Scenario&&CategoryFor(id,1997)<=Event);
 }
 Track t;CHECK(!t.Toggle(1,true));t.SetOwner(4);
 for(unsigned id=1;id<=5;++id)CHECK(t.Toggle(id,true));
 CHECK(t.ids.size()==5&&!t.Toggle(6,true)&&!t.Toggle(9,false));
 CHECK(t.Toggle(2,true)&&!t.Has(2)&&t.Toggle(6,true));
 t.Prune([](unsigned id){return id%2==1;});CHECK(t.ids.size()==3);
 t.SetOwner(4);CHECK(t.ids.size()==3);t.SetOwner(3);CHECK(t.ids.empty());
 CHECK(!t.Toggle(1,false)&&t.Toggle(1,true));t.SetOwner(0);CHECK(t.ids.empty());
 printf("PASS %u checks: V15 category/filter policy and five-quest session tracking\n",checks);return 0;
}
"""
def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 a=ap.parse_args()
 def rd(p):return (SRC/p).read_text(encoding='latin1')
 ai=rd('_AIInterface/aimonster.cpp')
 rage=ai[ai.index('BOOL CAIMonster::StateRage('):ai.index('BOOL CAIMonster::MoveProcessRunaway()')]
 for first,last in [('AIMSG_COLLISION','AIMSG_DIE'),('AIMSG_NOMOVE','AIMSG_BEGINMOVE')]:
  p=rage[rage.index('OnMessage( '+first+' )'):rage.index('OnMessage( '+last+' )')]
  assert 'MoveToDst(m_dwIdTarget)' in p and 'MoveToRandom' not in p and 'STATE_RUNAWAY' not in p
  assert 'attacker->GetWorld()==pWorld' in p and '!attacker->IsDie()' in p
 process=ai[ai.index('BOOL CAIMonster::MoveProcessRage('):ai.index('BOOL CAIMonster::StateRage(')]
 assert 'pTarget->GetWorld()!=pWorld' in process and 'RANGE_CANCEL' in process
 assert 'pMover->SetPos( vTarget )' not in process
 death=rage[rage.index('OnMessage( AIMSG_DSTDIE )'):rage.index('OnMessage( AIMSG_NOMOVE )')]
 assert death.index('{')<death.index('m_dwIdTarget = NULL_ID')<death.index('STATE_IDLE')<death.index('}')
 q=rd('_Interface/WndQuest.cpp')
 assert 'QuestAvailableIds(g_pPlayer)' in q and 'filter->AddString("Available quests")' in q
 assert 'InsideMonsterHome(pTarget->GetPos(),m_vPosBegin)' in process and 'DoReturnToBegin();' in process
 assert 'QuestGuideExpReward(*pQuestProp,g_pPlayer)' in q
 assert 'track.Prune(' in q and 'Track selected quest' not in q
 assert 'g_pPlayer->IsCompleteQuest(nId)' in q
 for path,digest in {
 '_AIInterface/ActionMoverCollision.cpp':'077c29b108bc94f78501ee0035b3edd99597fed3975da42bdcb04fea3de07f09',
 '_Common/Object3D.cpp':'119d04bcbbc6827a66c8ff1af2d4b4c6f91d30754b597892146f53ba6a4bf04d',
 '_Common/WorldIntersect.cpp':'9fb38d633bade506616cc894bda1c4b3de6f474a5807d2760f7b71b7629390d3'}.items():
  assert hashlib.sha256((SRC/path).read_bytes()).hexdigest()==digest
 def run(arch):
  with TemporaryDirectory(prefix='fv5-quest-v15-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=120)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('V15 pursuit regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
