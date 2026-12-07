"""Exercise actual V5 pet AI state and landscape destructor in isolated fixtures."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,argparse
ROOT=Path(__file__).resolve().parent.parent
SOURCE=ROOT/'Source/Program'
if not SOURCE.is_dir():SOURCE=ROOT/'GameSource/Program'
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=parser.parse_args()
    pet=(SOURCE/'_AIInterface/PetAibatt122.cpp').read_text(encoding='latin1')
    start=pet.index('#ifdef __POSTAIMSG1008\nBOOL CAIPet122::StateIdle')
    end=pet.index('BOOL ToggleOriginalLooterPet129(',start)
    lod=(SOURCE/'_Common/lod.cpp').read_text(encoding='latin1')
    start2=lod.index('CLandscape::~CLandscape()')
    end2=lod.index('HRESULT CLandscape::InitDeviceObjects(',start2)
    human=(SOURCE/'_AIInterface/aihuman.cpp').read_text(encoding='latin1')
    assert 'if(!pLootPet)g_UserMng.AddMotion( pMover, OBJMSG_PICKUP );' in human
    assert 'IsOwnedOriginalLooterPet129(pLootPet,pMover->GetId())' in human
    assert 'ProcessGroundItemPickup121( pMover, (CItem*)pObj, _i );' in human
    harness=Path(__file__).with_suffix('.cpp.in').read_text(encoding='utf-8')
    cap_start=human.index('bool CanLooterPetReceive129(')
    cap_end=human.index('#endif',cap_start)
    gold=(SOURCE/'_Common/MoverEquip.cpp').read_text(encoding='latin1')
    gold_start=gold.index('BOOL CMover::PickupGold(')
    gold_end=gold.index('void CMover::PickupGoldCore(',gold_start)
    resume=pet[pet.index('BOOL DismissOwnedLooterPet129('):]
    harness=harness.replace('// @PET_STATE@',pet[start:end]).replace('// @LANDSCAPE_DESTRUCTOR@',lod[start2:end2])
    harness=harness.replace('// @CAPACITY_FUNCTIONS@',human[cap_start:cap_end])
    harness=harness.replace('// @GOLD_FUNCTION@',gold[gold_start:gold_end]).replace('// @RESUME_FUNCTIONS@',resume)
    assert 'if(credited)*credited=true;' in human
    assert 'if(!pLootPet)g_UserMng.AddMotion( pMover, OBJMSG_PICKUP );' in human
    assert 'LooterPetSettingsV1::Allowed' in human
    harness=harness.encode('ascii','backslashreplace').decode('ascii')
    def run(arch):
        with TemporaryDirectory(prefix='fv5-looter-landscape-') as tmp:
            work=Path(tmp);(work/'fixture.cpp').write_text(harness,encoding='ascii')
            cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SOURCE/"_AIInterface"}" /I"{SOURCE/"_Common"}" /I"{SOURCE.parent/"resource"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
            (work/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            result=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True,timeout=90)
            print(arch,result.stdout.strip(),result.stderr.strip(),flush=True)
            if result.returncode:raise RuntimeError('Native fixture failed: '+arch)
    with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
