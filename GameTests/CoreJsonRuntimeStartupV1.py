"""Compile the actual native CoreJson staging bridge and validate current bundles.

Tests normal English runtime locales (World CP949 and Client CP1252)
with and without the English alias table. No game process is started and no startup receipt is written.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse
import subprocess
import json

ROOT=Path(__file__).resolve().parent.parent
SOURCE=ROOT/'Source/Program/_Common'
RUNTIMES=[ROOT/'Client',ROOT/'Server/Resource']
if not SOURCE.is_dir():
    SOURCE=ROOT/'GameSource/Program/_Common'
    RUNTIMES=[ROOT/'FinalRuntime/Client',ROOT/'FinalRuntime/Server/Resource']
PROBE=r"""
#include <cstdio>
#include <cstdlib>
#include "CoreJsonBridge.h"
int main(int argc,char** argv){
 if(argc!=2)return 3;
 const unsigned cp=(unsigned)std::strtoul(argv[1],nullptr,10);
 if(cp!=949&&cp!=1252)return 3;
 for(int english=0;english<2;++english){
   char error[512]={0};CoreJsonSession* session=nullptr;
   const int code=CoreJsonOpen("Masquerade.prj",1,cp,english,&session,error,sizeof(error));
   if(code!=1){std::printf("FAIL english=%d code=%d error=%s\n",english,code,error);CoreJsonClose(session);return 1;}
   std::printf("PASS english=%d",english);
   for(unsigned t=0;t<4;++t){size_t n=0;if(!CoreJsonRows(session,t,&n)||!n){CoreJsonClose(session);return 2;}std::printf(" %zu",n);}
   CoreJsonClose(session);std::puts("");
 }
 return 0;
}
"""
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=p.parse_args()
    def run(arch):
        with TemporaryDirectory(prefix='fv5-native-json-startup-check-') as td:
            work=Path(td)
            (work/'probe.cpp').write_text(PROBE,encoding='ascii')
            cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /MT /I"{SOURCE}" /I"{SOURCE/"CoreJsonVendor"}" probe.cpp "{SOURCE/"CoreJsonBridge.cpp"}" /Fe:probe.exe'
            (work/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            result=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True,timeout=120)
            if result.returncode:raise RuntimeError(arch+' compile failed: '+result.stdout[-2000:])
            for base in RUNTIMES:
                tables=json.loads((base/'CoreJson/manifest.json').read_text(encoding='utf-8'))['tables']
                counts=' '.join(str(tables[k]['records']) for k in ('propMover.txt','propItem.txt','propSkill.txt','propSkillAdd.csv'))
                for cp in (949,1252):
                    result=subprocess.run([str(work/'probe.exe'),str(cp)],cwd=base,capture_output=True,text=True,timeout=60)
                    print(arch,base.relative_to(ROOT),'CP',cp,result.stdout.strip(),flush=True)
                    if result.returncode or result.stdout.splitlines()!=['PASS english=0 '+counts,'PASS english=1 '+counts]:
                        raise RuntimeError('Native loader staging mismatch')
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(run,('x86','x64')))
if __name__=='__main__':
    main()
