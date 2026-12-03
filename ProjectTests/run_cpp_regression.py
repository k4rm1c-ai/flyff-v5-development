"""Compile a standalone C++ fixture in Tests using the installed v143 x86 tools."""
import argparse,json,pathlib,subprocess,sys,time
from run_native_regressions import ROOT,toolchain
p=argparse.ArgumentParser();p.add_argument('source');p.add_argument('--timeout',type=int,default=60);a=p.parse_args()
src=pathlib.Path(a.source).resolve()
if not src.is_file():src=(ROOT/'Tests'/a.source).resolve()
if not src.is_relative_to((ROOT/'Tests').resolve()):raise SystemExit('Regression source must be within Tests')
out=ROOT/'Build'/src.stem;out.mkdir(parents=True,exist_ok=True)
cl,env=toolchain();exe=out/(src.stem+'.exe')
cmd=[str(cl),'/nologo','/std:c++14','/EHsc','/MT','/W3','/D_CRT_SECURE_NO_WARNINGS',str(src),'/Fe:'+str(exe),'/Fo'+str(out)+'\\']
r={'source':str(src),'command':cmd};t=time.monotonic()
c=subprocess.run(cmd,cwd=out,env=env,capture_output=True,timeout=a.timeout);r.update(compile_exit=c.returncode,compile_stdout=c.stdout.decode(errors='replace'),compile_stderr=c.stderr.decode(errors='replace'))
if not c.returncode:
    x=subprocess.run([str(exe)],cwd=out,env=env,capture_output=True,timeout=15)
    r.update(test_exit=x.returncode,test_stdout=x.stdout.decode(errors='replace'),test_stderr=x.stderr.decode(errors='replace'))
r['elapsed_seconds']=round(time.monotonic()-t,3);(out/'results.json').write_text(json.dumps(r,indent=2));print(json.dumps(r,indent=2));sys.exit(r.get('test_exit',c.returncode or 1))
