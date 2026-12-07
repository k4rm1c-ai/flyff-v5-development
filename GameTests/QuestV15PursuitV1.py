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
using namespace QuestV15CompatV1;
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 for(int g=0;g<3;++g)for(int a=0;a<2;++a)for(int c=0;c<2;++c)
  CHECK(Include(g,a!=0,c!=0)==((a&&g!=2)||(c&&g!=1)));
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
 assert 'V15 lists actual accepted/completed quests' in q and 'Append the rest of the real quest catalog' not in q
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
