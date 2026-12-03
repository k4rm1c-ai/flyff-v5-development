"""Build one project or the main solution with explicit status and a log.

Examples: py -3 Tools/build.py --project CacheServer --target ClCompile
          py -3 Tools/build.py --configuration Release --timeout 1200
"""
import argparse,json,os,pathlib,shutil,subprocess,sys,time
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--project');p.add_argument('--configuration',choices=['Release','Debug'],default='Release');p.add_argument('--target',default='Build');p.add_argument('--timeout',type=int,default=1200);args=p.parse_args()
pf=pathlib.Path(os.environ.get('ProgramFiles(x86)',r'C:\Program Files (x86)'))
vswhere=pf/'Microsoft Visual Studio/Installer/vswhere.exe'
found=[]
if vswhere.is_file():
 query=subprocess.run([str(vswhere),'-latest','-products','*','-requires','Microsoft.Component.MSBuild','-find',r'MSBuild\**\Bin\MSBuild.exe'],capture_output=True)
 if query.returncode==0:found=query.stdout.decode(errors='replace').splitlines()
if not found and shutil.which('MSBuild.exe'):found=[shutil.which('MSBuild.exe')]
if not found:
 for key in ['ProgramW6432','ProgramFiles','ProgramFiles(x86)']:
  base=pathlib.Path(os.environ.get(key,str(pf)))/'Microsoft Visual Studio'
  found.extend(str(q) for q in sorted(base.glob('*/MSBuild/Current/Bin/MSBuild.exe')) if q.is_file())
  found.extend(str(q) for q in sorted(base.glob('*/*/MSBuild/Current/Bin/MSBuild.exe')) if q.is_file())
if not found:raise SystemExit('Visual Studio MSBuild with C++ support not found; use a local Visual Studio/Build Tools installation.')
project=root/'Source/Program'/args.project/(args.project+'.vcxproj') if args.project else root/'Source/Program/Neurospace.sln'
logs=root/'Build/Logs';logs.mkdir(parents=True,exist_ok=True)
label=(args.project or 'Neurospace')+'-'+args.configuration+'-'+args.target
log=logs/(label+'.log');meta=logs/(label+'.json')
cmd=[found[0],str(project),'/nologo','/m:1','/v:minimal','/t:'+args.target,'/p:Configuration='+args.configuration,'/p:Platform=Win32','/p:PreferredToolArchitecture=x64','/p:BuildProjectReferences=false','/flp:logfile='+str(log)+';verbosity=normal']
start=time.monotonic();r={'project':str(project),'command':cmd,'log':str(log)}
try:
 process=subprocess.Popen(cmd,cwd=root,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
 stdout,stderr=process.communicate(timeout=args.timeout)
 out=subprocess.CompletedProcess(cmd,process.returncode,stdout,stderr)
 r.update(exit_code=out.returncode,stdout=out.stdout.decode(errors='replace'),stderr=out.stderr.decode(errors='replace'))
except subprocess.TimeoutExpired as e:
 # Terminate descendants too: a surviving compiler must not modify inputs after
 # the validator records a timed-out project and begins its final hash pass.
 subprocess.run(['taskkill','/PID',str(process.pid),'/T','/F'],capture_output=True)
 stdout,stderr=process.communicate()
 r.update(exit_code=124,timeout_seconds=args.timeout,stdout=stdout.decode(errors='replace'),stderr=stderr.decode(errors='replace'))
r['elapsed_seconds']=round(time.monotonic()-start,3);meta.write_text(json.dumps(r,indent=2))
errors=[line for line in (r.get('stdout','')+'\n'+r.get('stderr','')).splitlines() if ': error ' in line or 'fatal error' in line]
print(json.dumps({'project':str(project),'exit_code':r['exit_code'],'elapsed_seconds':r['elapsed_seconds'],'log':str(log),'errors':errors[:30]},indent=2));sys.exit(r['exit_code'])
