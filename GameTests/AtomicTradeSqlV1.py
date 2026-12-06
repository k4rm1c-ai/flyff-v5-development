"""Actual ODBC transaction and process-interruption acceptance for paired saves.

Creates uniquely named synthetic SQL databases on the local approved instance,
uses the current production CQuery methods and save-execution methods,
and drops only the databases it created. No live player data is copied.
The CHARACTER_STR fixture implements a deliberately minimal synthetic projection.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse, os, re, shutil, subprocess, sys, uuid

HERE=Path(__file__).resolve().parent
ROOT=HERE.parent
SOURCE=ROOT/'Source/Program'
MIGRATIONS=ROOT/'Database/PendingMigrations'
if not SOURCE.is_dir():
    SOURCE=ROOT/'GameSource/Program'
    MIGRATIONS=ROOT/'GameDatabase/Original/PendingMigrations'
METHODS=(
    'CQuery::CQuery()', 'CQuery::~CQuery()', 'void CQuery::DisConnect()',
    'BOOL CQuery::EnsureConnected()', 'BOOL CQuery::FailOperation()',
    'BOOL CQuery::DrainResults()', 'BOOL CQuery::BeginTransaction()',
    'BOOL CQuery::CommitTransaction()', 'void CQuery::RollbackTransaction()',
    'BOOL CQuery::Exec(LPCTSTR szSQL)', 'BOOL CQuery::Fetch()',
    'void CQuery::Clear()', 'int CQuery::FindCol(', 'int CQuery::GetInt(int nCol)',
    'int CQuery::GetInt(char *sCol)', 'void CQuery::GetStr(int nCol',
    'void CQuery::GetStr(char *sCol',
)
def extract(source,marker):
    i=source.index(marker);a=source.index('{',i);depth=0
    for j in range(a,len(source)):
        depth+=(source[j]=='{')-(source[j]=='}')
        if not depth:return source[i:j+1]
    raise ValueError(marker)

DDL="""SET NOCOUNT ON;
CREATE TABLE dbo.CHARACTER_TBL(m_idPlayer int PRIMARY KEY,m_nExp1 bigint NOT NULL,m_dwGold int NOT NULL CHECK(m_dwGold>=0));
CREATE TABLE dbo.EXP_BOX_STATE_V1(owner_player_id int PRIMARY KEY,revision bigint NOT NULL,exp_value bigint NOT NULL);
CREATE TABLE dbo.PHASE03_TEST_INVENTORY(owner_player_id int PRIMARY KEY,item_id int NOT NULL);
INSERT dbo.CHARACTER_TBL VALUES(4,100,100),(5,100,200);
INSERT dbo.EXP_BOX_STATE_V1 VALUES(4,0,100),(5,0,100);
INSERT dbo.PHASE03_TEST_INVENTORY VALUES(4,101),(5,202);
GO
CREATE PROCEDURE dbo.CHARACTER_STR @mode char(2),@owner int,@gold int,@item int
AS
BEGIN
 SET NOCOUNT ON;
 IF @mode<>'U1' OR @gold<0 THROW 51912,'Synthetic projection failure',1;
 UPDATE dbo.CHARACTER_TBL SET m_dwGold=@gold WHERE m_idPlayer=@owner;
 IF @@ROWCOUNT<>1 THROW 51913,'Synthetic owner missing',1;
 UPDATE dbo.PHASE03_TEST_INVENTORY SET item_id=@item WHERE owner_player_id=@owner;
 IF @@ROWCOUNT<>1 THROW 51914,'Synthetic inventory missing',1;
 SELECT 1 AS fError;
END;
GO
"""

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=parser.parse_args()
    sys.path.insert(0,str(ROOT/'ResourceStudio'))
    from database_health import local_dsn
    server=local_dsn()
    if not re.fullmatch(r'(?i)(?:lpc:)?(?:localhost|\.|127\.0\.0\.1)\\CIFRAPORTDEV',server):
        raise ValueError('Only the authorized local Original SQL instance is permitted')
    exe=shutil.which('sqlcmd') or r'C:\Program Files\Microsoft SQL Server\Client SDK\ODBC\170\Tools\Binn\SQLCMD.EXE'
    def sql(database,command=None,file=None):
        cmd=[exe,'-S',server,'-E','-C','-d',database,'-b','-W','-h','-1','-l','5','-t','30']
        cmd+=['-Q',command] if command is not None else ['-i',str(file)]
        x=subprocess.run(cmd,capture_output=True,text=True,timeout=45)
        if x.returncode:raise RuntimeError('Synthetic SQL setup/verification failed: '+x.stderr[:400]+' '+x.stdout[:400])
        return x.stdout.strip()
    query=(SOURCE/'_Database/Query.cpp').read_bytes().decode('latin1').replace('\r\n','\n')
    db=(SOURCE/'_Database/DbManager.cpp').read_bytes().decode('latin1').replace('\r\n','\n')
    start=db.index('CDbManager::SAVE_RESULT CDbManager::ExecutePlayerSave(')
    end=db.index('BOOL CDbManager::PublishSaveWithReservedSlot(',start)
    actual=db[start:end].strip()
    # One explicit test-only interruption hook, after first body's successful
    # update and before second body. The source tree remains unchanged.
    mark='    const SAVE_RESULT b=ExecutePlayerSaveBody(query,*high);'
    assert actual.count(mark)==1
    actual=actual.replace(mark,'    BeforeSecondSave();\n'+mark)
    # Only the single-save wrapper's first commit point is instrumented.
    single_mark='    return transaction.Commit()?SAVE_APPLIED:SAVE_RETRY;'
    assert actual.count(single_mark)==2
    actual=actual.replace(single_mark,'    BeforeSingleCommit();\n'+single_mark,1)

    lock=extract((SOURCE/'_Database/SocketPersistence129.h').read_bytes().decode('latin1'),'inline BOOL AcquireLock(')
    harness=(HERE/'AtomicTradeSqlV1.cpp.in').read_text(encoding='utf-8')
    for marker,value in [('// @QUERY_METHODS@','\n\n'.join(extract(query,m) for m in METHODS)),('// @SAVE_METHODS@',actual),('// @SNAPSHOT_LOCK@',lock)]:
        assert harness.count(marker)==1
        harness=harness.replace(marker,value.encode('ascii','backslashreplace').decode('ascii'))
    # Exact existing migration bodies; isolate the guard from its original
    # database-name gate and never run these scripts on a live database.
    receipt=(MIGRATIONS/'SAVE_ID_BEGIN_V2.sql').read_text(encoding='utf-8-sig')
    guard=(MIGRATIONS/'EXP_BOX_SAVE_GUARD_REPLAY_V2.sql').read_text(encoding='utf-8-sig')
    guard=guard[guard.index('CREATE OR ALTER PROCEDURE dbo.EXP_BOX_SAVE_GUARD_V1'):guard.index('IF (SELECT COUNT(*) FROM sys.parameters')]
    advance=(MIGRATIONS/'EXP_BOX_SAVE_PROCS.sql').read_text(encoding='utf-8-sig')
    advance=advance[advance.index('CREATE OR ALTER PROCEDURE dbo.EXP_BOX_SAVE_ADVANCE_V1'):]
    pair=(MIGRATIONS/'TRADE_SAVE_PAIR_V1_CANDIDATE.sql').read_text(encoding='utf-8-sig')
    def run(arch):
        name='FV5_PHASE03_QA_'+uuid.uuid4().hex[:12].upper()
        created=False
        with TemporaryDirectory(prefix='fv5-atomic-trade-sql-') as tmp:
            work=Path(tmp)
            (work/'fixture.cpp').write_text(harness,encoding='utf-8')
            (work/'setup.sql').write_text(DDL+'\n'+receipt+'\n'+guard+'\n'+advance+'\n'+pair,encoding='utf-8')
            command=(f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 '
                     f'/D__PIERCING_SM_TIME /D_CRT_SECURE_NO_WARNINGS /I"{SOURCE/"_Common"}" /I"{SOURCE/"_Database"}" '
                     'fixture.cpp /Fe"fixture.exe" /link odbc32.lib')
            (work/'run.cmd').write_text('@echo off\n'+command+'\nexit /b %errorlevel%\n',encoding='ascii')
            comp=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True,timeout=90)
            if comp.returncode:raise RuntimeError(arch+' compile: '+comp.stdout+' '+comp.stderr)
            try:
                assert not sql('master',f"SET NOCOUNT ON;SELECT name FROM sys.databases WHERE name='{name}'")
                sql('master',f'CREATE DATABASE [{name}];')
                created=True
                sql(name,file=work/'setup.sql')
                env=dict(os.environ,FV5_PHASE03_SQL_SERVER=server,FV5_PHASE03_SQL_DATABASE=name)
                first=subprocess.run([str(work/'fixture.exe'),'--crash'],cwd=work,env=env,capture_output=True,text=True,timeout=60)
                if first.returncode!=77 or 'ISOLATED_INTERRUPTION_AFTER_FIRST_OWNER' not in first.stdout:
                    raise RuntimeError(arch+' interruption fixture: '+first.stdout+' '+first.stderr)
                result=subprocess.run([str(work/'fixture.exe'),'--verify'],cwd=work,env=env,capture_output=True,text=True,timeout=90)
                if result.returncode:raise RuntimeError(arch+' recovery verification: '+result.stdout+' '+result.stderr)
                print(arch,first.stdout.strip(),result.stdout.strip(),flush=True)
                first=subprocess.run([str(work/'fixture.exe'),'--single-crash'],cwd=work,env=env,capture_output=True,text=True,timeout=60)
                if first.returncode!=78 or 'ISOLATED_INTERRUPTION_BEFORE_SINGLE_COMMIT' not in first.stdout:
                    raise RuntimeError(arch+' single interruption: '+first.stdout+' '+first.stderr)
                result=subprocess.run([str(work/'fixture.exe'),'--single-verify'],cwd=work,env=env,capture_output=True,text=True,timeout=90)
                if result.returncode:raise RuntimeError(arch+' single recovery: '+result.stdout+' '+result.stderr)
                print(arch,first.stdout.strip(),result.stdout.strip(),flush=True)
                return True
            finally:
                if created:
                    # Exact random name and ownership in this invocation only.
                    sql('master',f"IF DB_ID(N'{name}') IS NOT NULL BEGIN ALTER DATABASE [{name}] SET SINGLE_USER WITH ROLLBACK IMMEDIATE; DROP DATABASE [{name}]; END;")
                    assert not sql('master',f"SET NOCOUNT ON;SELECT name FROM sys.databases WHERE name='{name}'")
                    print(arch,'isolated database removed',flush=True)
    with ThreadPoolExecutor(max_workers=16) as pool:
        assert all(pool.map(run,('x86','x64')))
if __name__=='__main__':
    main()
