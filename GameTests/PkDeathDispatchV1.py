"""Compile actual death-baseline and reservation helpers; verify native wiring."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,argparse
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
FIXTURE=r"""
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include "PkDeathDispatchV1.h"
#include "PkItemReservation161.h"
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 using namespace PkDeathDispatchV1;
 Baseline baseline;
 CHECK(!baseline.CanStage(1,true,false,true));
 baseline.MarkReady(1);
 CHECK(baseline.CanStage(1,true,false,true));
 CHECK(!baseline.CanStage(1,true,false,false));
 CHECK(!baseline.CanStage(1,false,true,true));
 CHECK(!baseline.CanStage(2,true,false,true));
 CHECK(baseline.Arm(1,705));
 CHECK(!baseline.Arm(1,706));CHECK(!baseline.Take(1,706));
 CHECK(baseline.Take(1,705));CHECK(!baseline.Take(1,705));
 CHECK(baseline.Arm(1,706));baseline.MarkReady(2);
 CHECK(!baseline.Take(2,706));CHECK(baseline.Arm(2,707));CHECK(baseline.Take(2,707));
 CHECK(DispatchAfterBaseline(true,true,true,false,true,false,true));
 CHECK(!DispatchAfterBaseline(true,true,false,true,false,false,true));
 CHECK(!DispatchAfterBaseline(true,true,true,false,true,true,true));
 for(unsigned mask=0;mask<128;++mask){
  bool a=(mask&1)!=0,b=(mask&2)!=0,c=(mask&4)!=0,d=(mask&8)!=0,e=(mask&16)!=0,f=(mask&32)!=0,g=(mask&64)!=0;
  CHECK(DispatchAfterBaseline(a,b,c,d,e,f,g)==(a&&b&&c&&!d&&e&&!f&&g));
  CHECK(DeathSaveAllowed(a,b,c,d)==(!d&&(a||(b&&!c))));
  CHECK(DeferForRevival(a,b,c,d,e)==(a||b||c||d||e));
 }
 PkItemReservation161::Book book;
 PkItemReservation161::Entry a;a.owner=4;a.slot=10;a.itemId=100;a.serial=101;a.session=20;a.generation=2;a.expectedRevision=705;a.eventId[0]=1;a.itemPayload={1};a.projectedOwnerSnapshot={2};
 auto b=a;b.slot=11;b.serial=102;b.itemId=200;b.eventId[0]=2;
 CHECK(book.Reserve(a)&&book.Reserve(b));
 CHECK(!book.AllowsSave(4,20,2,false));
 CHECK(book.AllowsSave(4,20,2,true));
 CHECK(!book.AllowsSave(4,21,2,true));
 CHECK(book.RebasePending(4,706));
 CHECK(book.Dispatch(a.eventId,4,10,101));
 CHECK(!book.AllowsSave(4,20,2,true));
 CHECK(!book.RebasePending(4,707));
 CHECK(book.Commit(a.eventId,4,10,101,707)&&book.MarkApplied(a.eventId,4,707));
 // Revival races the first drop. The next reservation survives and permits
 // the normal death-tagged save, then rebases to its committed revision.
 CHECK(DeferForRevival(true,false,false,false,false));
 CHECK(book.HasOwner(4)&&book.AllowsSave(4,20,2,true));
 CHECK(book.RebasePending(4,708));
 CHECK(book.Dispatch(b.eventId,4,11,102));
 CHECK(book.Commit(b.eventId,4,11,102,709)&&book.MarkApplied(b.eventId,4,709));
 CHECK(!book.HasOwner(4)&&book.AllowsSave(4,20,2,false));
 printf("PASS %u checks: exact death baseline, revival/logout race and serialized PK reservations\n",checks);
 return 0;
}
"""
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 args=p.parse_args()
 def read(n):return (SRC/n).read_text(encoding='latin1')
 a=read('WorldServer/AttackArbiter.cpp')
 assert a.index('m_pDefender->m_nHitPoint = nHP;')<a.index('m_pkDeathBaseline.MarkReady(')
 db=read('WorldServer/DPDatabaseClient.cpp')
 assert 'm_pkDeathBaseline.Arm(' in db and 'm_pkDeathBaseline.Take(' in db
 assert db.count('PkDeathDispatchV1::DeathSaveAllowed(')==2
 assert 'PkDeathDispatchV1::DispatchAfterBaseline(' in db
 s=read('_PendingPk/World/PkWorldStage179.inl')
 assert s.index('PkDeathDispatchV1::DeferForRevival(')<s.index('m_pkReservations.CancelUnsent(owner->m_idPlayer)')
 assert 'drop.worldId=entry.worldId' in s and 'outcome==3' in s
 def run(arch):
  with TemporaryDirectory(prefix='fv5-pk-death-dispatch-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
   cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" /I"{SRC/"_PendingPk/World"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=90)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Death dispatch regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
