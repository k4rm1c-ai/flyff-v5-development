"""Native amplification limits, exclusivity and legacy timer compatibility."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,argparse
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
FIXTURE=r"""
#include <cstdio>
#include <cstdint>
#include <limits>
#include "ScrollPortV1.h"
using namespace ScrollPortV1;
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 CHECK(AmpSlots==5&&AmpESLimit==3&&AmpEMLimit==1);
 for(unsigned esMask=0;esMask<32;++esMask)for(unsigned emMask=0;emMask<32;++emMask){
  unsigned es[5]={},em[5]={};
  int e=0,m=0;
  for(int i=0;i<5;++i){if(esMask&(1u<<i)){es[i]=3600;++e;}if(emMask&(1u<<i)){em[i]=1200;++m;}}
  CHECK(ActiveAmpSlots(es)==e&&ActiveAmpSlots(em)==m);
  CHECK((NextAmpSlot(es,em,false)>=0)==(e<3&&m==0));
  CHECK((NextAmpSlot(es,em,true)>=0)==(e==0&&m==0));
  int units=e?(e>3?3:e):m?2:0;
  CHECK(CombinedHalfUnits(e,m)==units);
  CHECK(CombinedExpFactor(e,m)==1.0+units*.5);
  CHECK(ScaleCombinedIntegerExp<int64_t>(101,e,m)==101+101*units/2);
  CHECK(ScaleCombinedIntegerExp<int64_t>(INT64_MAX,e,m)==INT64_MAX);
 }
 CHECK(CombinedExpFactor(1,0)==1.5&&CombinedExpFactor(2,0)==2.0&&CombinedExpFactor(3,0)==2.5);
 CHECK(CombinedExpFactor(0,1)==2.0&&CombinedExpFactor(0,5)==2.0);
 CHECK(CombinedExpFactor(5,5)==2.5);
 printf("PASS %u checks: ES 3, EM 1, exclusive, legacy timers, integer scaling\n",checks);return 0;
}
"""
def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 a=ap.parse_args()
 server=(SRC/'WorldServer/DPSrvr.cpp').read_text(encoding='latin1')
 start=server.index('const bool em=dwID==II_SYS_SYS_SCR_AMPEM;')
 end=server.index('WriteLog("AMPLIFICATION_STACK_V2',start)
 path=server[start:end]
 assert path.index('NextAmpSlot(')<path.index('if(free<0)')<path.index('pUser->Unlock(theLineFile);return;')<path.index('SetSMMode(')<path.index('UpdateItem(')
 assert 'EM and ES cannot be used together' in path
 assert 'CombinedExpFactor(esCount,emCount)' in path
 client=(SRC/'_Interface/WndWorld.cpp').read_text(encoding='latin1')
 assert 'EffectiveES(rawES),ScrollPortV1::EffectiveEM(rawES,rawEM)' in client
 assert 'Stacks: %d/%d (%.1fx EXP)' in client
 mover=(SRC/'_Common/Mover.cpp').read_text(encoding='latin1')
 assert 'ScrollPortV1::ScaleCombinedIntegerExp(' in mover and 'ScrollPortV1::CombinedExpFactor(ampStacks,emStacks)' in mover
 def run(arch):
  with TemporaryDirectory(prefix='fv5-amp-limits-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=120)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Amplification regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
