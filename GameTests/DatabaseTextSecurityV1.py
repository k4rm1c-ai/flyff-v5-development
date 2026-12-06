"""Focused native tests for bounded DB text framing and parameter lifetime.

The actual current production CQuery and CAr methods are extracted at runtime.
--local-sql additionally runs read-only constant SELECTs against the configured
Original local Windows SQL instance; no game procedures or player data are used.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse
import os
import re
import subprocess
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
SOURCE=ROOT/'Source/Program'
if not SOURCE.is_dir():
    SOURCE=ROOT/'GameSource/Program'
METHODS=(
    'CQuery::CQuery()', 'CQuery::~CQuery()', 'void CQuery::DisConnect()',
    'BOOL CQuery::EnsureConnected()', 'BOOL CQuery::FailOperation()',
    'BOOL CQuery::DrainResults()', 'BOOL CQuery::BeginTransaction()',
    'BOOL CQuery::CommitTransaction()', 'void CQuery::RollbackTransaction()',
    'BOOL CQuery::BindParameter(', 'BOOL CQuery::ExecTextParams(',
    'BOOL CQuery::Exec(LPCTSTR szSQL)', 'BOOL CQuery::Fetch()',
    'void CQuery::Clear()', 'int CQuery::FindCol(', 'int CQuery::GetInt(int nCol)',
    '__int64 CQuery::GetInt64(int nCol)', 'float CQuery::GetFloat(int nCol)',
    'char CQuery::GetChar(int nCol)', 'BOOL CQuery::GetBoundedStr(',
)
def extract(source, marker):
    start=source.index(marker)
    opening=source.index('{',start)
    depth=0
    for i in range(opening,len(source)):
        depth+=(source[i]=='{')-(source[i]=='}')
        if depth==0:return source[start:i+1]
    raise ValueError('Unterminated function: '+marker)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--local-sql',action='store_true')
    parser.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=parser.parse_args()
    env=dict(os.environ)
    env.pop('FV5_SQL_TEST_SERVER',None)
    if args.local_sql:
        sys.path.insert(0,str(ROOT/'ResourceStudio'))
        from database_health import local_dsn
        server=local_dsn()
        if not re.fullmatch(r'(?i)(?:lpc:)?(?:localhost|\.|127\.0\.0\.1)\\[A-Za-z0-9_]+',server):
            raise ValueError('SQL instance is not the authorized local profile')
        env['FV5_SQL_TEST_SERVER']=server
    query=(SOURCE/'_Database/Query.cpp').read_bytes().decode('latin1').replace('\r\n','\n')
    archive=(SOURCE/'_Network/Misc/Src/ar.cpp').read_bytes().decode('latin1').replace('\r\n','\n')
    harness=(HERE/'DatabaseTextSecurityV1.cpp.in').read_text(encoding='utf-8')
    for placeholder,actual in (
        ('// @ACTUAL_QUERY_METHODS@','\n\n'.join(extract(query,m) for m in METHODS)),
        ('// @ACTUAL_ARCHIVE_READ@',extract(archive,'LPTSTR CAr::ReadString(')),
    ):
        assert harness.count(placeholder)==1
        # Native source comments can contain original codepage bytes. Escape
        # non-ASCII for the standalone compiler fixture; executable code is unchanged.
        harness=harness.replace(placeholder,actual.encode('ascii','backslashreplace').decode('ascii'))
    with TemporaryDirectory(prefix='fv5-dbtext-security-') as tmp:
        work=Path(tmp);(work/'fixture.cpp').write_text(harness,encoding='utf-8')
        for arch in ('x86','x64'):
            command=(f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 '
                     f'/D_CRT_SECURE_NO_WARNINGS /I"{SOURCE/"_Database"}" fixture.cpp '
                     f'/Fo"{arch}.obj" /Fe"{arch}.exe" /link odbc32.lib && {arch}.exe')
            (work/'run.cmd').write_text('@echo off\n'+command+'\nexit /b %errorlevel%\n',encoding='ascii')
            result=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,env=env,capture_output=True,text=True)
            print(arch,result.stdout.strip(),flush=True)
            if result.returncode:
                print(result.stderr,flush=True)
                raise SystemExit(result.returncode)
            if args.local_sql and 'READ_ONLY_ODBC_PASS' not in result.stdout:
                raise RuntimeError('Local read-only ODBC tests did not run')
if __name__=='__main__':
    main()
