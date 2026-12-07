"""Actual SQL Server stage acceptance with exclusively synthetic rows.
Creates a uniquely named disposable FV5_PHASE03_QA_PK_TIME database.
Never reads, restores, changes or replays the Original character database or
any preserved journal. Tests exact new procedure bodies and filtered index.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse,re,subprocess,shutil,sys,uuid
ROOT=Path(__file__).resolve().parent.parent
MIGRATIONS=ROOT/'Database/PendingMigrations'
if not MIGRATIONS.is_dir():MIGRATIONS=ROOT/'GameDatabase/Original/PendingMigrations'
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--local-synthetic',action='store_true',required=True)
    ap.parse_args()
    sys.path.insert(0,str(ROOT/'ResourceStudio'))
    from database_health import local_dsn
    server=local_dsn()
    if not re.fullmatch(r'(?i)(?:lpc:)?(?:localhost|\.|127\.0\.0\.1)\\CIFRAPORTDEV',server):
        raise ValueError('Local Original SQL instance required')
    exe=shutil.which('sqlcmd') or r'C:\Program Files\Microsoft SQL Server\Client SDK\ODBC\170\Tools\Binn\SQLCMD.EXE'
    db='FV5_PHASE03_QA_PK_TIME_'+uuid.uuid4().hex[:12].upper()
    assert re.fullmatch(r'FV5_PHASE03_QA_PK_TIME_[0-9A-F]{12}',db)
    def sql(target,command=None,file=None):
        assert target in ('master',db)
        args=[exe,'-S',server,'-E','-C','-d',target,'-b','-W','-h','-1','-s','|','-l','5','-t','30','-I']
        args+=['-Q',command] if command is not None else ['-i',str(file)]
        x=subprocess.run(args,capture_output=True,text=True,timeout=45)
        if x.returncode:raise RuntimeError('Synthetic SQL test failed: '+(x.stdout+x.stderr)[-1000:])
        return x.stdout.strip()
    original=(MIGRATIONS/'PK_FVS2_BRIDGE_V1_ORIGINAL.sql').read_text(encoding='utf-8-sig')
    a=original.index('CREATE TABLE dbo.PK_GROUND_FVS2_V1(');b=original.index('\nGO',a)
    table=original[a:b]
    table=table.replace('card4 int NOT NULL,card5 int NOT NULL,card6 int NOT NULL,card7 int NOT NULL,','card4 int NOT NULL,card5 int NOT NULL,card6 int NOT NULL,card7 int NOT NULL,card8 int NOT NULL DEFAULT 0,card9 int NOT NULL DEFAULT 0,')
    table=table.replace('payload_version IN (1,2)','payload_version IN (1,2,3)').replace('CASE WHEN payload_version=2 THEN 8 ELSE 4 END','CASE WHEN payload_version=3 THEN 10 WHEN payload_version=2 THEN 8 ELSE 4 END')
    candidate=(MIGRATIONS/'PK_FVS2_ADMISSION_TIME_REPAIR_V1_ORIGINAL.sql').read_text(encoding='utf-8-sig')
    bodies=[]
    for name in ('DROP','CLAIM'):
        a=candidate.index("EXEC(N'ALTER PROCEDURE dbo.PK_FVS2_"+name+"_STAGE_V1")
        b=candidate.index("\nEND;');",a)+len("\nEND;');")
        bodies.append(candidate[a:b].replace('ALTER PROCEDURE','CREATE PROCEDURE',1))
    options="""SET ANSI_NULLS ON;SET QUOTED_IDENTIFIER ON;SET ANSI_WARNINGS ON;
SET ANSI_PADDING ON;SET ARITHABORT ON;SET CONCAT_NULL_YIELDS_NULL ON;
SET NUMERIC_ROUNDABORT OFF;SET XACT_ABORT ON;SET NOCOUNT ON;"""
    fixture=r"""
IF DB_NAME() NOT LIKE 'FV5[_]PHASE03[_]QA[_]PK[_]TIME[_]%' THROW 51000,'Not synthetic test DB',1;
DECLARE @now datetime2(3)=SYSUTCDATETIME(),@epoch datetime2(3)=CONVERT(datetime2(3),'16010101',112);
DECLARE @past datetime2(3)=DATEADD(MINUTE,-1,@now),@future datetime2(3)=DATEADD(MINUTE,5,@now);
DECLARE @admitted bigint=DATEDIFF_BIG(MILLISECOND,@epoch,DATEADD(MINUTE,-6,@now));
DECLARE @futurems bigint=DATEDIFF_BIG(MILLISECOND,@epoch,DATEADD(MINUTE,1,@now));
DECLARE @late bigint=DATEDIFF_BIG(MILLISECOND,@epoch,@past);
DECLARE @payload varbinary(4)=0x01020304,@snapshot binary(32)=HASHBYTES('SHA2_256',0xAABB);
DECLARE @payloadhash binary(32)=HASHBYTES('SHA2_256',@payload);
DECLARE @r TABLE(PkOutcome int);
DECLARE @tests int=0;
DECLARE @drop uniqueidentifier='11111111-1111-1111-1111-111111111111',@other uniqueidentifier='22222222-2222-2222-2222-222222222222',
 @claim uniqueidentifier='33333333-3333-3333-3333-333333333333';
INSERT dbo.EXP_BOX_STATE_V1(owner_player_id,revision) VALUES(101,7),(102,8);
BEGIN TRANSACTION;
-- A previously admitted drop whose unclaimed ground lifetime is already over.
INSERT @r EXEC dbo.PK_FVS2_DROP_STAGE_V1 @drop,101,7,999,555,3,@payload,@snapshot,0,0,0,0,0,0,0,0,0,1,0,10,20,30,@past,0,0,@admitted;
IF (SELECT PkOutcome FROM @r)<>1 THROW 51001,'Delayed drop rejected',1;
SET @tests+=1;DELETE @r;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=8 WHERE owner_player_id=101;
IF NOT EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE event_id=@drop AND expires_utc=@past AND state=1)
 THROW 51002,'Original deadline changed',1;
SET @tests+=1;
IF EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE event_id=@drop AND state=1 AND expires_utc>SYSUTCDATETIME())
 THROW 51003,'Expired drop appears active',1;
SET @tests+=1;
INSERT @r EXEC dbo.PK_FVS2_DROP_STAGE_V1 @drop,101,7,999,555,3,@payload,@snapshot,0,0,0,0,0,0,0,0,0,1,0,10,20,30,@past,0,0,@admitted;
IF (SELECT PkOutcome FROM @r)<>2 THROW 51004,'Exact duplicate not recognized',1;
SET @tests+=1;DELETE @r;
-- Fresh expired request, late admission, future admission, and extreme bigint.
INSERT @r EXEC dbo.PK_FVS2_DROP_STAGE_V1 @other,101,8,999,556,3,@payload,@snapshot,0,0,0,0,0,0,0,0,0,1,0,10,20,30,@past,0,0;
IF (SELECT PkOutcome FROM @r)<>3 THROW 51005,'Fresh expired drop accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.PK_FVS2_DROP_STAGE_V1 @other,101,8,999,556,3,@payload,@snapshot,0,0,0,0,0,0,0,0,0,1,0,10,20,30,@past,0,0,@late;
IF (SELECT PkOutcome FROM @r)<>3 THROW 51006,'Deadline admission accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.PK_FVS2_DROP_STAGE_V1 @other,101,8,999,556,3,@payload,@snapshot,0,0,0,0,0,0,0,0,0,1,0,10,20,30,@future,0,0,@futurems;
IF (SELECT PkOutcome FROM @r)<>3 THROW 51007,'Future admission accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.PK_FVS2_DROP_STAGE_V1 @other,101,8,999,556,3,@payload,@snapshot,0,0,0,0,0,0,0,0,0,1,0,10,20,30,@future,0,0,9223372036854775807;
IF (SELECT PkOutcome FROM @r)<>3 THROW 51008,'Overflow admission accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.PK_FVS2_DROP_STAGE_V1 @other,103,8,999,556,3,@payload,@snapshot,0,0,0,0,0,0,0,0,0,1,0,10,20,30,@future,0,0;
IF (SELECT PkOutcome FROM @r)<>3 THROW 51009,'Missing owner accepted',1;
SET @tests+=1;DELETE @r;
IF EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE event_id=@other)
 THROW 51010,'Rejected drop inserted',1;
SET @tests+=1;
-- A fresh claim is expired; an exact formerly admitted claim is not.
INSERT @r EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 @drop,@claim,102,8,@payloadhash,@snapshot;
IF (SELECT PkOutcome FROM @r)<>3 THROW 51011,'Fresh expired claim accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 @drop,@claim,102,8,@payloadhash,@snapshot,@admitted;
IF (SELECT PkOutcome FROM @r)<>1 THROW 51012,'Delayed admitted claim rejected',1;
SET @tests+=1;DELETE @r;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=9 WHERE owner_player_id=102;
INSERT @r EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 @drop,@claim,102,8,@payloadhash,@snapshot,@admitted;
IF (SELECT PkOutcome FROM @r)<>2 THROW 51013,'Exact claim replay rejected',1;
SET @tests+=1;DELETE @r;
IF NOT EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE event_id=@drop AND state=2 AND claim_id=@claim AND expires_utc=@past)
 THROW 51014,'Claim changed expiry',1;
SET @tests+=1;
INSERT @r EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 @drop,@other,102,8,@payloadhash,@snapshot,@admitted;
IF (SELECT PkOutcome FROM @r)<>3 THROW 51015,'Different claim accepted',1;
SET @tests+=1;DELETE @r;
INSERT @r EXEC dbo.PK_FVS2_DROP_STAGE_V1 @other,101,8,999,556,3,@payload,@snapshot,0,0,0,0,0,0,0,0,0,1,0,10,20,30,@future,0,0;
IF (SELECT PkOutcome FROM @r)<>1 THROW 51016,'Valid fresh drop rejected',1;
SET @tests+=1;DELETE @r;
ROLLBACK TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1) OR
 EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE (owner_player_id=101 AND revision<>7) OR (owner_player_id=102 AND revision<>8))
 THROW 51017,'Stage escaped caller transaction',1;
SET @tests+=1;
IF (SELECT COUNT(*) FROM sys.sql_modules WHERE object_id IN(OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'),OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1')) AND uses_quoted_identifier=1 AND uses_ansi_nulls=1)<>2
 THROW 51018,'Incorrect stored procedure SET metadata',1;
SET @tests+=1;
SELECT 'PASS',@tests;
"""
    with TemporaryDirectory(prefix='fv5-pk-admission-synthetic-') as td:
        p=Path(td)/'fixture.sql'
        p.write_text(options+"\nCREATE TABLE dbo.EXP_BOX_STATE_V1(owner_player_id int PRIMARY KEY,revision bigint NOT NULL);\n"+table+"\nCREATE UNIQUE INDEX UX_PK_FVS2_CLAIM_ID ON dbo.PK_GROUND_FVS2_V1(claim_id) WHERE claim_id IS NOT NULL;\n"+'\n'.join(bodies)+'\n'+fixture,encoding='utf-8')
        created=False
        try:
            assert not sql('master',f"SET NOCOUNT ON;SELECT name FROM sys.databases WHERE name=N'{db}';")
            sql('master',f'CREATE DATABASE [{db}];');created=True
            result=sql(db,file=p)
            assert 'PASS|18' in result,result
            print('Actual SQL synthetic fixture:',result,flush=True)
        finally:
            if created:
                sql('master',f'DROP DATABASE [{db}];')
                assert not sql('master',f"SET NOCOUNT ON;SELECT name FROM sys.databases WHERE name=N'{db}';")
                print('Removed only this invocation synthetic database.',flush=True)
if __name__=='__main__':main()
