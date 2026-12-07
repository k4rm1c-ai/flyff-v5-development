"""Exercise the native client pet-identity predicates, resource coverage and UI routing."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import json,re,subprocess,argparse
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
CLIENT=ROOT/'Client'
if not SRC.is_dir():
    SRC=ROOT/'GameSource/Program'
    CLIENT=ROOT/'FinalRuntime/Client'
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=parser.parse_args()
    client=(SRC/'Neuz/DPClient.cpp').read_text(encoding='latin1')
    body=client[client.index('bool CDPClient::IsOwnLooterPet('):client.index('void CDPClient::SetLooterPetHidden(')]
    # Resource and UI wiring checks: all mapped movers must have pet properties.
    catalog=(SRC/'_Common/OriginalLooterPetCatalog129.h').read_text(encoding='latin1')
    symbols=re.findall(r'case\s+(II_\w+):\s*\*moverId=(MI_\w+);',catalog)
    assert symbols and len(symbols)==len(set(symbols))
    props={x['symbol']:x['properties'] for x in json.loads((CLIENT/'CoreJson/propMover.txt.runtime.json').read_text(encoding='utf-8'))['rows']}
    assert all(props[m]['dwAI']==5 for _,m in symbols)
    assert any(m=='MI_PET_LOOT_DUBANG' for _,m in symbols)
    wnd=(SRC/'_Interface/WndWorld.cpp').read_text(encoding='latin1')
    down=wnd[wnd.index('void CWndWorld::OnRButtonDown('):wnd.index('void CWndWorld::OnMButtonUp(')]
    up=wnd[wnd.index('void CWndWorld::OnRButtonUp('):wnd.index('void CWndWorld::OnRButtonDown(')]
    assert down.index('g_DPlay.IsOwnLooterPet(pet)')<down.index('m_dwNextSkill = NEXTSKILL_ACTIONSLOT')
    assert 'm_looterRightPet=pet->GetId()' in down
    assert 'ShowLooterPetMenu(pet,point)' in up and up.index('if(m_looterRightPet)')<up.index('ControlPlayer(')
    assert 'CMover* pet=prj.GetMover(m_looterMenuPet);' in wnd
    assert 'm_looterPendingPage' in wnd and 'void CWndWorld::OpenLooterPetSettings()' in wnd
    assert 'TextCmd_LooterPetSettings' in (SRC/'_Interface/FuncTextCmd.cpp').read_text(encoding='latin1')
    assert (SRC/'_Common/World3D.cpp').read_text(encoding='latin1').count('g_DPlay.IsHiddenLooterPet(static_cast<CMover*>(pObj))')>=3
    print('Mapped pet resource checks:',len(symbols),'UI route source checks passed',flush=True)
    fixture=r"""
#include <cstdio>
#include <cstdint>
#include "LooterPetSettingsV1.h"
static constexpr unsigned AII_PET=5;
struct World {};
struct MoverProp { unsigned dwAI=5; };
struct CMover {
 unsigned id=0,m_idPlayer=0,m_dwAIInterface=0;
 bool player=false,deleted=false;
 World* world=nullptr;MoverProp* prop=nullptr;
 unsigned GetId(){return id;}
 bool IsPlayer(){return player;}
 World* GetWorld(){return world;}
 MoverProp* GetProp(){return prop;}
};
static CMover* g_pPlayer=nullptr;
static bool IsValidObj(CMover* p){return p&&!p->deleted;}
struct CDPClient {
 LooterPetSettingsV1::Status m_looterStatus;
 bool m_looterHidden=false;
 bool IsOwnLooterPet(CMover*) const;
 bool IsHiddenLooterPet(CMover*) const;
};
""" + body + r"""
static unsigned checks=0;
#define CHECK(x) do { ++checks;if(!(x)){std::printf("FAIL %d %s\n",__LINE__,#x);return 1;} } while(0)
int main(){
 World here,elsewhere;MoverProp prop,bad;bad.dwAI=2;
 CMover owner,pet,other;
 owner.id=10;owner.m_idPlayer=100;owner.player=true;owner.world=&here;
 pet.id=22;pet.world=&here;pet.prop=&prop;
 other=pet;other.id=23;
 CDPClient dp;
 CHECK(!dp.IsOwnLooterPet(&pet));
 g_pPlayer=&owner;dp.m_looterStatus=LooterPetSettingsV1::MakeStatus(100,22,{},{});
 CHECK(pet.m_dwAIInterface==0&&dp.IsOwnLooterPet(&pet));
 CHECK(!dp.IsOwnLooterPet(&owner)&&!dp.IsOwnLooterPet(&other)&&!dp.IsOwnLooterPet(nullptr));
 CHECK(!dp.IsHiddenLooterPet(&pet));dp.m_looterHidden=true;CHECK(dp.IsHiddenLooterPet(&pet));
 CHECK(!dp.IsHiddenLooterPet(&other));
 pet.world=&elsewhere;CHECK(!dp.IsOwnLooterPet(&pet));pet.world=&here;
 pet.player=true;CHECK(!dp.IsOwnLooterPet(&pet));pet.player=false;
 pet.deleted=true;CHECK(!dp.IsOwnLooterPet(&pet));pet.deleted=false;
 pet.prop=&bad;CHECK(!dp.IsOwnLooterPet(&pet));pet.prop=nullptr;CHECK(!dp.IsOwnLooterPet(&pet));pet.prop=&prop;
 owner.deleted=true;CHECK(!dp.IsOwnLooterPet(&pet));owner.deleted=false;
 auto valid=dp.m_looterStatus;
 dp.m_looterStatus.owner=101;CHECK(!dp.IsOwnLooterPet(&pet));dp.m_looterStatus=valid;
 dp.m_looterStatus.pet=0;CHECK(!dp.IsOwnLooterPet(&pet));dp.m_looterStatus=valid;
 dp.m_looterStatus.reserved=1;CHECK(!dp.IsOwnLooterPet(&pet));dp.m_looterStatus=valid;
 dp.m_looterStatus.mask|=1u<<31;CHECK(!dp.IsOwnLooterPet(&pet));dp.m_looterStatus=valid;
 for(unsigned id=1;id<65536;++id){
  pet.id=id;dp.m_looterStatus.pet=id;
  CHECK(dp.IsOwnLooterPet(&pet)&&dp.IsHiddenLooterPet(&pet));
  dp.m_looterStatus.pet=id+1;CHECK(!dp.IsOwnLooterPet(&pet)&&!dp.IsHiddenLooterPet(&pet));
 }
 std::printf("PASS %u checks; actual client ownership and visibility predicates\n",checks);return 0;
}
"""
    def run(arch):
        with TemporaryDirectory(prefix='fv5-pet-menu-') as td:
            work=Path(td)
            (work/'fixture.cpp').write_text(fixture,encoding='ascii')
            cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" /I"{SRC.parent/"resource"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
            (work/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True,timeout=90)
            print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
            if x.returncode:raise RuntimeError('Native pet-menu regression failed: '+arch)
    with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
