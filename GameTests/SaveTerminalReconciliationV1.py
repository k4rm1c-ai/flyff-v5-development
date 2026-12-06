"""Compile the actual current ExecutePlayerSave function and FVS2 helpers.

Uses deterministic simulated SQL results and real disposable journal files.
Never contacts the game database or uses a live server working directory.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse
import subprocess

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
SOURCE=ROOT/'Source/Program'
if not SOURCE.is_dir():
    SOURCE=ROOT/'GameSource/Program'

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=parser.parse_args()
    db=(SOURCE/'_Database/DbManager.cpp').read_bytes().decode('latin1').replace('\r\n','\n')
    start=db.index('CDbManager::SAVE_RESULT CDbManager::ExecutePlayerSave(')
    end=db.index('BOOL CDbManager::PublishSaveWithReservedSlot(',start)
    actual=db[start:end].strip()
    # Assert actual worker wiring: stale recovery must stop before retirement,
    # the initial readiness marker is the only transition out of startup replay.
    worker=db[db.index('void CDbManager::UpdateThread(void)'):db.index('void CDbManager::SPThread(void)')]
    assert 'bool startupReplay=true;' in worker
    assert 'startupReplay=false; SetEvent(m_hSaveReady);' in worker
    hold=worker.index('if(SavePair179::HoldStartupReplay(')
    assert worker.index('ExitProcess(ERROR_INVALID_DATA)',hold)<worker.index('SavePair179File::PreserveRejected',hold)
    assert 'CMclAutoLock publicationLock(m_csJournalPublish);' in worker
    harness=(HERE/'SaveTerminalReconciliationV1.cpp.in').read_text(encoding='utf-8')
    assert harness.count('// @ACTUAL_EXECUTE_PLAYER_SAVE@')==1
    harness=harness.replace('// @ACTUAL_EXECUTE_PLAYER_SAVE@',actual.encode('ascii','backslashreplace').decode('ascii'))
    def run(arch):
        with TemporaryDirectory(prefix='fv5-terminal-recovery-') as tmp:
            work=Path(tmp)
            (work/'fixture.cpp').write_text(harness,encoding='utf-8')
            cmd=(f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 '
                 f'/I"{SOURCE/"_Common"}" /I"{SOURCE/"_Database"}" fixture.cpp '
                 f'/Fo"fixture.obj" /Fe"fixture.exe" && fixture.exe --isolated-fixture')
            (work/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            return arch,subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True)
    with ThreadPoolExecutor(max_workers=16) as pool:
        for arch,result in pool.map(run,('x86','x64')):
            print(arch,result.stdout.strip(),flush=True)
            if result.returncode:
                print(result.stderr,flush=True)
                raise SystemExit(result.returncode)
if __name__=='__main__':
    main()
