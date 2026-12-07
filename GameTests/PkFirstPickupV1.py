"""Native soft pickup-intent state machine and exact World/DB integration anchors."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,argparse
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
FIXTURE=r"""
#include <cstdio>
#include "PkPickupIntentV1.h"
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 using namespace PkPickupIntentV1;
 unsigned char ev[16]={1},other[16]={2},cl[16]={3},cl2[16]={4},zero[16]={};
 Intent i;
 CHECK(!i.Queue(1,2,3,zero,false,100));
 CHECK(!i.Queue(0,2,3,ev,false,100));
 CHECK(i.Queue(1,2,3,ev,false,100)&&i.phase==NeedBaseline);
 CHECK(i.Queue(1,2,3,ev,false,200)&&i.start==100);
 CHECK(!i.Queue(2,2,3,other,false,200));
 CHECK(!i.Arm(4,280,200));
 CHECK(i.Arm(3,280,200)&&i.phase==Saving&&i.attempts==1);
 CHECK(!i.Arm(3,281,200));
 CHECK(!i.Finish(3,279,true,201)&&i.phase==Saving);
 CHECK(!i.Finish(4,280,true,201)&&i.phase==Saving);
 CHECK(i.Finish(3,280,true,202)&&i.phase==Ready&&i.revision==281);
 CHECK(!i.StartClaim(280,cl,203));
 CHECK(i.StartClaim(281,cl,203)&&i.phase==Claiming);
 CHECK(!i.RetryRejected(other,cl,281,204));
 CHECK(!i.RetryRejected(ev,cl2,281,204));
 CHECK(!i.RetryRejected(ev,cl,280,204));
 CHECK(i.RetryRejected(ev,cl,281,204)&&i.phase==NeedBaseline);
 CHECK(i.Arm(3,281,205)&&i.attempts==2);
 CHECK(i.Finish(3,281,true,206)&&i.revision==282);
 CHECK(i.StartClaim(282,cl2,207));
 CHECK(!i.RetryRejected(ev,cl2,282,208)&&!i.Active());
 CHECK(i.Queue(1,2,3,ev,true,1000));
 CHECK(!i.Queue(1,2,3,ev,false,1001));
 CHECK(!i.Expired(15999)&&i.Expired(16000));
 CHECK(!i.Arm(3,282,16000));
 i.Clear();CHECK(!i.Active());
 CHECK(i.Queue(2,2,3,other,false,0xfffffff0u));
 CHECK(!i.Expired(0x10u));CHECK(i.Expired(0xfffffff0u+LifetimeMs));
 i.Clear();CHECK(i.Queue(1,2,3,ev,false,1));
 CHECK(i.Arm(3,282,2));CHECK(!i.Finish(3,282,false,3)&&!i.Active());
 i.Clear();CHECK(i.Queue(1,2,3,ev,false,100,17)&&i.pet==17);
 CHECK(!i.Queue(1,2,3,ev,false,101,18));
 CHECK(!i.Queue(1,2,3,ev,false,101,0));
 CHECK(i.Queue(1,2,3,ev,false,101,17));
 CHECK(i.Arm(3,280,102)&&i.Finish(3,280,true,103)&&i.pet==17);
 CHECK(i.StartClaim(281,cl,104)&&i.RetryRejected(ev,cl,281,105)&&i.pet==17);
 i.Clear();CHECK(!i.Queue(1,2,3,ev,true,100,17));
 CHECK(!i.Queue(1,2,3,ev,false,100,UINT32_MAX));
 CHECK(i.Queue(1,2,3,ev,false,100)&&i.pet==0);
 for(unsigned n=0;n<5000;++n){
   Intent j;CHECK(j.Queue(123,1,10,ev,false,n));CHECK(j.Matches(123,1,10,ev));
   CHECK(!j.Matches(123,1,11,ev));CHECK(!j.Matches(123,2,10,ev));
   CHECK(j.Arm(10,n,n+1));CHECK(j.Finish(10,n,true,n+2));CHECK(j.StartClaim(n+1,cl,n+3));
   CHECK(j.RetryRejected(ev,cl,n+1,n+4));CHECK(j.Arm(10,n+1,n+5));
   CHECK(j.Finish(10,n+1,true,n+6));CHECK(j.StartClaim(n+2,cl2,n+7));
   CHECK(!j.RetryRejected(ev,cl2,n+2,n+8)&&!j.Active());
 }
 printf("PASS %u checks: bounded pickup intent, exact baseline/claim identity, expiry and retry\n",checks);
 return 0;
}
"""
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 a=p.parse_args()
 def rd(n):return (SRC/n).read_text(encoding='latin1')
 db=rd('WorldServer/DPDatabaseClient.cpp')
 assert 'm_pkPickupIntent.Arm(' in db and 'm_pkPickupIntent.Finish(' in db and 'if(bLogout)pUser->m_pkPickupIntent.Clear()' in db
 s=rd('_PendingPk/World/PkWorldStage179.inl')
 assert 'PkPickupEligible181(owner,ground,intent.pet)' in s and 'ground->IsRangeObj(owner,owner->IsFly()?20.0f:0.0f)' in s
 assert s.index('m_pkPickupIntent.StartClaim(')<s.index('PK_CLAIM_DISPATCH_V1')
 assert s.index('if(outcome==3&&!committed&&!retired)')<s.index('m_pkPickupIntent.RetryRejected(')
 assert 'g_dpDBClient.TickPkGroundPickup181(this,now)' in rd('WorldServer/User.cpp')
 assert 'g_dpDBClient.QueuePkGroundPickup181((CUser*)pMover,pItem,pLootPet)' in rd('_AIInterface/aihuman.cpp')
 def run(arch):
  with TemporaryDirectory(prefix='fv5-pk-pickup-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=90)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Pickup intent regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
