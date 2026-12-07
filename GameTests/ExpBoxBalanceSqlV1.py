"""Execute the exact revised EXP Box procedure on isolated synthetic SQL data."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess,sys,re,shutil,uuid
ROOT=Path(__file__).resolve().parent.parent
MIG=ROOT/'Database/PendingMigrations'
if not MIG.is_dir():MIG=ROOT/'GameDatabase/Original/PendingMigrations'
def main():
 sys.path.insert(0,str(ROOT/'ResourceStudio'))
 from database_health import local_dsn
 server=local_dsn()
 assert re.fullmatch(r'(?i)(?:lpc:)?(?:localhost|\.|127\.0\.0\.1)\\CIFRAPORTDEV',server)
 exe=shutil.which('sqlcmd') or r'C:\Program Files\Microsoft SQL Server\Client SDK\ODBC\170\Tools\Binn\SQLCMD.EXE'
 db='FV5_QA_EXP_BALANCE_'+uuid.uuid4().hex[:12].upper()
 assert re.fullmatch(r'FV5_QA_EXP_BALANCE_[A-F0-9]{12}',db)
 def sql(target,command=None,file=None,extra=()):
  assert target in ('master',db)
  args=[exe,'-S',server,'-E','-C','-d',target,'-b','-W','-h','-1','-l','5','-t','45','-I',*extra]
  args+=['-Q',command] if command is not None else ['-i',str(file)]
  p=subprocess.run(args,capture_output=True,text=True,timeout=60)
  if p.returncode:raise RuntimeError((p.stdout+p.stderr)[-2500:])
  return p.stdout.strip()
 created=False
 try:
  sql('master',f'CREATE DATABASE [{db}];');created=True
  tables=(MIG/'EXP_BOX_STATE_TABLES.sql').read_text(encoding='utf-8-sig')
  ddl="CREATE TABLE dbo.CHARACTER_TBL(m_idPlayer int PRIMARY KEY,m_nExp1 bigint NOT NULL,m_nLevel int NOT NULL);\n"+tables+"\nALTER TABLE dbo.EXP_BOX_EVENT_V1 ADD origin_channel_key int NOT NULL DEFAULT 1;\n"
  ddl+="CREATE TABLE dbo.SAVE_IDEMPOTENCY_V2(owner_player_id int NOT NULL,revision bigint NOT NULL,committed_utc datetime2(3) NOT NULL,PRIMARY KEY(owner_player_id,revision));"
  sql(db,ddl)
  sql(db,file=MIG/'EXP_BOX_APPLY_V2.sql',extra=('-v',f'TargetDatabase={db}'))
  fixture=r"""
SET NOCOUNT ON; SET XACT_ABORT ON;
IF DB_NAME() NOT LIKE 'FV5[_]QA[_]EXP[_]BALANCE[_]%' THROW 51000,'Wrong synthetic database',1;
DECLARE @r TABLE(ExpBoxOutcome int);
DECLARE @tests int=0,@now datetime2(3)=SYSUTCDATETIME(),@epoch datetime2(3)=CONVERT(datetime2(3),'16010101',112);
DECLARE @death datetime2(3)=DATEADD(MINUTE,-16,@now),@late bigint,@timely bigint;
SET @late=DATEDIFF_BIG(MILLISECOND,@epoch,DATEADD(MINUTE,15,@death));
SET @timely=@late-1;
BEGIN TRANSACTION;
INSERT dbo.CHARACTER_TBL VALUES(101,900,100),(102,970,109);
INSERT dbo.EXP_BOX_STATE_V1 VALUES(101,1000,7),(102,0,7);
INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 101,8,1,7,1000,900,30,1,0,2,3,4,100,100,0,100,NULL,1;
IF (SELECT ExpBoxOutcome FROM @r)<>3 THROW 51001,'Old 30 percent accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 101,8,1,7,1000,900,50,1,0,2,3,4,100,100,0,100,NULL,1;
IF (SELECT ExpBoxOutcome FROM @r)<>1 THROW 51002,'50 percent death rejected',1;
IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=101 AND amount=50 AND claimed=0) THROW 51003,'Wrong box amount',1;
SET @tests+=2;DELETE @r;
INSERT dbo.SAVE_IDEMPOTENCY_V2 VALUES(101,7,@death);
UPDATE dbo.CHARACTER_TBL SET m_nExp1=950 WHERE m_idPlayer=101;
INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 101,8,2,8,900,950,50,1,0,2,3,4,100,100,0,0,@late,1;
IF (SELECT ExpBoxOutcome FROM @r)<>3 THROW 51004,'Deadline accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 101,8,2,8,900,950,50,1,0,2,3,4,100,100,0,0,@timely,2;
IF (SELECT ExpBoxOutcome FROM @r)<>3 THROW 51005,'Wrong channel accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 101,8,2,8,900,950,50,1,0,2,3,4,100,100,0,0,@timely,1;
IF (SELECT ExpBoxOutcome FROM @r)<>1 THROW 51006,'Timely admitted claim rejected',1;
IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=101 AND exp_value=950 AND revision=9) THROW 51007,'Wrong credited EXP',1;
SET @tests+=2;DELETE @r;
INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 101,8,2,8,900,950,50,1,0,2,3,4,100,100,0,0,@late,1;
IF (SELECT ExpBoxOutcome FROM @r)<>2 THROW 51008,'Duplicate not recognized',1;
IF (SELECT revision FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=101)<>9 THROW 51009,'Duplicate credit',1;
SET @tests+=2;DELETE @r;
INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 102,8,1,7,0,970,15,1,0,2,3,4,110,109,1000,30,NULL,1;
IF (SELECT ExpBoxOutcome FROM @r)<>1 THROW 51010,'Cross-level loss rejected',1;
IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=102 AND amount=15 AND claimed=0) THROW 51011,'Cross-level box amount incorrect',1;
SET @tests+=2;DELETE @r;
ROLLBACK TRANSACTION;
SELECT CONCAT('PASS ',@tests,' actual SQL checks: 50% loss, 15-minute admission, channel, exact credit, duplicate and cross-level loss');
"""
  print(sql(db,fixture),flush=True)
 finally:
  if created:
   # Delete only the unique, disposable database created by this test.
   sql('master',f'DROP DATABASE [{db}];')
if __name__=='__main__':main()
