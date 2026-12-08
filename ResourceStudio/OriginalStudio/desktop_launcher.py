'''Launch Original Studio in a dedicated local Edge application window.
No browser account, existing profile, game process or server state is modified.
'''
from __future__ import annotations
import os,sys,subprocess,urllib.request,json,time,argparse,webbrowser,ctypes
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
URL='http://127.0.0.1:8767/'
def probe():
    try:
        with urllib.request.urlopen(URL+'v2/stats',timeout=1.5) as f:doc=json.load(f)
        if Path(doc.get('root','')).resolve()!=ROOT or not doc.get('count'):raise RuntimeError('Port 8767 is not the expected Original Studio project.')
        with urllib.request.urlopen(URL,timeout=2) as f:html=f.read(100000)
        if b'<title>Original Studio</title>' not in html:raise RuntimeError('Unexpected application on Studio port.')
        return True
    except (OSError,ValueError,urllib.error.URLError):return False
def ensure_server():
    if probe():return
    logs=ROOT/'Build/Checks/OriginalStudioDesktop';logs.mkdir(parents=True,exist_ok=True)
    env={**os.environ,'FLYFF_ORIGINAL_STUDIO_PORT':'8767'}
    with (logs/'stdout.log').open('ab') as out,(logs/'stderr.log').open('ab') as err:
        p=subprocess.Popen([sys.executable,'-B','-u',str(Path(__file__).with_name('app.py'))],cwd=ROOT,env=env,stdout=out,stderr=err,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    for _ in range(120):
        if probe():return
        if p.poll() is not None:raise RuntimeError('Original Studio failed to start. Review Build/Checks/OriginalStudioDesktop/stderr.log.')
        time.sleep(.5)
    raise RuntimeError('Original Studio readiness was not verified. Check its local startup log.')
def edge_path():
    dirs=[os.environ.get('ProgramFiles(x86)'),os.environ.get('ProgramFiles'),os.environ.get('LOCALAPPDATA')]
    for d in dirs:
        if d:
            p=Path(d)/'Microsoft/Edge/Application/msedge.exe'
            if p.is_file():return p
    raise RuntimeError('Microsoft Edge is not installed. Use Open Original Studio.bat --browser for the standard web workspace.')
def command(profile):
    return [str(edge_path()),'--app='+URL,'--user-data-dir='+str(profile),'--no-first-run','--no-default-browser-check','--window-size=1440,960']
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--browser',action='store_true');args=ap.parse_args()
    ensure_server()
    if args.browser:webbrowser.open(URL);return
    profile=Path(os.environ['LOCALAPPDATA'])/'FlyFF Original Studio'/'DesktopProfile'
    profile.mkdir(parents=True,exist_ok=True)
    subprocess.Popen(command(profile),cwd=ROOT,creationflags=getattr(subprocess,'CREATE_NEW_PROCESS_GROUP',0))
if __name__=='__main__':
    try:main()
    except Exception as exc:
        print(str(exc),file=sys.stderr)
        if os.name=='nt':ctypes.windll.user32.MessageBoxW(None,str(exc),'Original Studio',0x10)
        sys.exit(1)
