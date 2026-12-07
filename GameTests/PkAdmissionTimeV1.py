"""Compile the actual journal-time helper and World mirror expiry rules.
All timestamps, IDs, paths and packet bytes in this fixture are synthetic.
"""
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
#include <cstdint>
#include <cstring>
#include "PkJournalTimeV1.h"
#include "PkGroundRegistry178.h"
#include "PkClaimTerminalV1.h"
#include "PkItemReservation161.h"
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static std::string PathAt(uint64_t ms){
 char out[128];
 sprintf_s(out,sizeof(out),"PendingSavesV2\\%016llx-01000000000000000000000000000000.fvs2",(unsigned long long)ms*10000ULL);
 return out;
}
int main(){
 using namespace PkJournalTimeV1;
 const uint64_t admitted=UnixEpochMs+1700000000000ULL;
 const int64_t expiry=(int64_t)(admitted-UnixEpochMs+300000);
 CHECK(Active(expiry,admitted)&&Active(expiry,admitted+299999));
 CHECK(!Active(expiry,admitted+300000)&&!Active(expiry,admitted+300001));
 CHECK(!Active(0,admitted)&&!Active(-1,admitted)&&!Active(expiry,UnixEpochMs-1));
 CHECK(ValidAdmission(expiry,admitted,admitted+3600000));
 CHECK(!ValidAdmission(expiry,admitted+300000,admitted+3600000));
 CHECK(!ValidAdmission(expiry,admitted+1,admitted));
 CHECK(!ValidAdmission(expiry,admitted-300001,admitted));
 for(uint64_t i=0;i<=MaxLifetimeMs+1;++i){
  int64_t deadline=(int64_t)(admitted-UnixEpochMs+i);
  CHECK(ValidAdmission(deadline,admitted,admitted+1000000)==(i>0&&i<=MaxLifetimeMs));
 }
 const std::string original="EXEC dbo.PK_FVS2_DROP_STAGE_V1 synthetic";
 std::string sql;
 CHECK(Stage(original,PathAt(admitted),admitted+3600000,sql));
 CHECK(sql==original+",@admitted_filetime_ms="+std::to_string(admitted));
 CHECK(!Stage(original,PathAt(admitted+1),admitted,sql)&&sql.empty());
 CHECK(!Stage(original,"PendingSavesV2\\bad.fvs2",admitted,sql));
 CHECK(!Stage(original+",@admitted_filetime_ms=1",PathAt(admitted),admitted,sql));
 CHECK(!Stage("EXEC dbo.PK_FVS2_OTHER synthetic",PathAt(admitted),admitted,sql));
 CHECK(!Stage(original,PathAt(UnixEpochMs-1),admitted,sql));
 CHECK(Stage("EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 synthetic",PathAt(admitted),admitted+3600000,sql));
 unsigned char ev1[16]={1},ev2[16]={2},ev3[16]={3},claim[16]={4};
 PkGroundRegistry178::Book registry;
 PkGroundRegistry178::Entry entry;
 CHECK(registry.ReservePublication(ev1,1,false,expiry));
 CHECK(registry.ReservePublication(ev2,1,false,expiry));
 CHECK(registry.ReservePublication(ev3,1,false,expiry+1000));
 CHECK(registry.Published(ev1,11)&&registry.Published(ev2,12)&&registry.Published(ev3,13));
 CHECK(registry.BeginClaim(ev2,12,2,claim,123));
 CHECK(registry.PruneExpired(expiry-1)==0);
 CHECK(registry.PruneExpired(expiry)==1&&!registry.Find(ev1,entry));
 CHECK(registry.Find(ev2,entry)&&entry.phase==PkGroundRegistry178::CLAIMING);
 CHECK(registry.PruneExpired(expiry+1000)==1&&!registry.Find(ev3,entry));
 CHECK(registry.RetryClaim(ev2,claim,2)&&registry.RejectClaim(ev2,claim));
 CHECK(registry.PruneExpired(expiry+1000)==1&&!registry.Find(ev2,entry));
 // A failed pickup may release a logout only after exact negative evidence.
 PkClaimTerminalV1::Book denials(2);
 const PkClaimTerminalV1::Evidence proof={true,true,true,true,true};
 for(unsigned mask=0;mask<32;++mask) {
  const PkClaimTerminalV1::Evidence evidence={(mask&1)!=0,(mask&2)!=0,(mask&4)!=0,(mask&8)!=0,(mask&16)!=0};
  PkClaimTerminalV1::Book probe;
  CHECK(probe.Remember(claim,2,280,evidence)==(mask==31));
  CHECK(probe.Denied(claim)==(mask==31));
 }
 unsigned char claim2[16]={5},claim3[16]={6},zero[16]={0};
 CHECK(!denials.Remember(zero,2,280,proof));
 CHECK(!denials.Remember(claim,0,280,proof));
 CHECK(denials.Remember(claim,2,280,proof)&&denials.Denied(claim));
 CHECK(denials.Remember(claim,2,280,proof)&&denials.Size()==1);
 CHECK(denials.Remember(claim2,3,280,proof)&&denials.Size()==2);
 CHECK(!denials.Remember(claim3,2,280,proof)&&!denials.Denied(claim3));
 CHECK(denials.Remember(claim3,2,281,proof)&&!denials.Denied(claim)&&denials.Denied(claim2));
 PkGroundRegistry178::Book pendingLogout;
 CHECK(pendingLogout.ReservePublication(ev1,1,false,expiry)&&pendingLogout.Published(ev1,12));
 CHECK(pendingLogout.BeginClaim(ev1,12,2,claim3,123)&&pendingLogout.HasClaimant(2));
 CHECK(denials.Denied(claim3)&&pendingLogout.RejectClaim(ev1,claim3)&&!pendingLogout.HasClaimant(2));
 CHECK(!pendingLogout.RetryClaim(ev1,claim3,2));
 CHECK(pendingLogout.PruneExpired(expiry)==1);
 PkItemReservation161::Book reservations;
 PkItemReservation161::Entry r;r.owner=1;r.itemId=2;r.slot=3;r.serial=4;r.session=9;r.generation=1;
 r.itemPayload={1};r.projectedOwnerSnapshot={2};memcpy(r.eventId,ev1,16);
 CHECK(reservations.Reserve(r)&&reservations.Dispatch(ev1,1,3,4));
 unsigned char bytes[2]={1,2};
 CHECK(reservations.SetPacket(ev1,bytes,2,100,99,expiry));
 CHECK(reservations.FindCopy(ev1,r)&&r.expiresUnixMs==expiry&&r.dispatchedExpAfter==99);
 printf("PASS %u checks: durable admission, absolute expiry, unclaimed pruning and retained claim reservation\n",checks);return 0;
}
"""
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    a=p.parse_args()
    def run(arch):
        with TemporaryDirectory(prefix='fv5-pk-time-') as td:
            w=Path(td);(w/'fixture.cpp').write_text(FIXTURE,encoding='ascii')
            cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" /I"{SRC/"_PendingPk/World"}" /I"{SRC/"_PendingPk/Database"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
            (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=90)
            print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
            if x.returncode:raise RuntimeError('PK time regression failed')
    with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
