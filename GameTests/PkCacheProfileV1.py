"""Test actual PK cached-owner lookup under all three native cache profiles."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,argparse
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=parser.parse_args()
    s=(SRC/'_PendingPk/Database/PkDropAdmission179.inl').read_text(encoding='latin1')
    lookup=s[s.index('static CMover* FindPkOwner179('):s.index('static BOOL SamePkInventory179(')]
    assert s.count('m_saveDelivery.CanUsePkRoute(binding,request.expectedRevision)')==2
    assert 'm_saveDelivery.HasLivePkRoute(owner,{dpid,dpidCache,dpidUser})' in (SRC/'_PendingPk/Database/PkRecoveryAdmission180.inl').read_text(encoding='latin1')
    fixture=r"""
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <cstdint>
using namespace std;
using DWORD=uint32_t;
struct CMover{DWORD m_idPlayer;};
struct ACCOUNT_CACHE{CMover* pMover[3]{};};
using ULONG2STRING=map<DWORD,string>;
struct CMoverBucket{CMover* m_value=nullptr;CMoverBucket* pNext=nullptr;};
struct C2Mover{CMoverBucket* head=nullptr;CMoverBucket* GetFirstActive(){return head;}};
struct Manager{
 set<DWORD> m_retiredPlayerIds;
 ULONG2STRING m_2AccountPtr;
 map<string,ACCOUNT_CACHE*> m_2Account;
#ifdef __MEM_RELEASE1209
 map<string,CMover*> m_2Mover;
#else
 C2Mover m_2Mover;
#endif
}g_DbManager;
""" + lookup + r"""
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(){
 CMover a{3},b{4},dup{3};ACCOUNT_CACHE account{};
 CMoverBucket second{&b,nullptr},first{&a,&second},extra{&dup,nullptr};
 CHECK(!FindPkOwner179(0)&&!FindPkOwner179(3));
#ifdef __S0105_ACCOUNT_CACHE
 g_DbManager.m_2AccountPtr[3]="a";g_DbManager.m_2AccountPtr[4]="a";
 account.pMover[0]=&a;account.pMover[1]=&b;g_DbManager.m_2Account["a"]=&account;
#elif defined(__MEM_RELEASE1209)
 g_DbManager.m_2Mover["a"]=&a;g_DbManager.m_2Mover["b"]=&b;
#else
 g_DbManager.m_2Mover.head=&first;
#endif
 CHECK(FindPkOwner179(3)==&a&&FindPkOwner179(4)==&b);
 CHECK(!FindPkOwner179(5));
 g_DbManager.m_retiredPlayerIds.insert(3);
 CHECK(!FindPkOwner179(3)&&FindPkOwner179(4)==&b);
 g_DbManager.m_retiredPlayerIds.clear();
#ifdef __S0105_ACCOUNT_CACHE
 account.pMover[2]=&dup;
#elif defined(__MEM_RELEASE1209)
 g_DbManager.m_2Mover["dup"]=&dup;
#else
 second.pNext=&extra;
#endif
 CHECK(!FindPkOwner179(3)&&FindPkOwner179(4)==&b);
 printf("PASS %u checks: actual PK owner lookup, isolated cache actors\n",checks);
 return 0;
}
"""
    def run(job):
        arch,profile=job
        with TemporaryDirectory(prefix='fv5-pk-cache-') as td:
            work=Path(td);(work/'fixture.cpp').write_text(fixture,encoding='ascii')
            define={'account':'/D__S0105_ACCOUNT_CACHE','map':'/D__MEM_RELEASE1209','bucket':''}[profile]
            cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 {define} fixture.cpp /Fe:fixture.exe && fixture.exe'
            (work/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True,timeout=90)
            print(arch,profile,x.stdout.strip(),x.stderr.strip(),flush=True)
            if x.returncode:raise RuntimeError('PK cache fixture failed')
    with ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(run,[(a,p) for a in ('x86','x64') for p in ('account','map','bucket')]))
if __name__=='__main__':main()
