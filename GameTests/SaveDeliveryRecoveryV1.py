"""Native save-delivery retry tests using disposable FVS2 journal files.

Compiles actual SaveDeliveryV1, SavePair179File and SaveRetry187 headers.
No game binary or SQL procedure is executed. Completion is simulated.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import subprocess
from concurrent.futures import ThreadPoolExecutor

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
SOURCE=ROOT/'Source/Program'
if not SOURCE.is_dir():
    SOURCE=ROOT/'GameSource/Program'

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=parser.parse_args()
    def run(arch):
        with TemporaryDirectory(prefix='fv5-save-recovery-') as tmp:
            work=Path(tmp)
            command=(f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 '
                     f'/I"{SOURCE/"_Common"}" /I"{SOURCE/"_Database"}" "{HERE/"SaveDeliveryRecoveryV1.cpp"}" '
                     f'/Fo"fixture.obj" /Fe"fixture.exe" && fixture.exe --isolated-fixture')
            (work/'run.cmd').write_text('@echo off\n'+command+'\nexit /b %errorlevel%\n',encoding='ascii')
            result=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True)
            return arch,result
    with ThreadPoolExecutor(max_workers=16) as pool:
        for arch,result in pool.map(run,('x86','x64')):
            print(arch,result.stdout.strip(),flush=True)
            if result.returncode:
                print(result.stderr,flush=True)
                raise SystemExit(result.returncode)
if __name__=='__main__':
    main()
