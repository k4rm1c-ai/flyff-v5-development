"""Test the exact staged cooldown SQL in a disposable local database only."""
from pathlib import Path
import sys,subprocess,shutil,re,uuid
ROOT=Path(__file__).resolve().parent.parent
MIG=ROOT/'Database/PendingMigrations'
if not MIG.is_dir():MIG=ROOT/'GameDatabase/Original/PendingMigrations'
def main():
    sys.path.insert(0,str(ROOT/'ResourceStudio'))
    from database_health import local_dsn
    server=local_dsn()
    assert re.fullmatch(r'(?i)(?:lpc:)?(?:localhost|\.|127\.0\.0\.1)\\CIFRAPORTDEV',server)
    exe=shutil.which('sqlcmd')
    assert exe
    db='FV5_QA_GUILD_REJOIN_'+uuid.uuid4().hex[:12].upper()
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
        sql('master',f'ALTER DATABASE [{db}] SET COMPATIBILITY_LEVEL = 100;')
        assert sql(db,'SET NOCOUNT ON; SELECT compatibility_level FROM sys.databases WHERE name=DB_NAME();')=='100'
        print('Testing Original SQL compatibility level 100',flush=True)
        sql(db,"CREATE TABLE dbo.CHARACTER_TBL(m_idPlayer char(6),serverindex char(2),m_tGuildMember char(14),scroll_count int,PRIMARY KEY(m_idPlayer,serverindex)); CREATE TABLE dbo.GUILD_MEMBER_TBL(m_idPlayer char(7),serverindex char(2),m_idGuild char(6)); CREATE TABLE dbo.EXP_BOX_STATE_V1(owner_player_id int PRIMARY KEY,revision bigint NOT NULL);")
        print(sql(db,file=MIG/'GUILD_REJOIN_RESET_V1.sql',extra=('-v',f'TargetDatabase={db}')))
        print(sql(db,file=MIG/'GUILD_REJOIN_DECIDE_V2.sql',extra=('-v',f'TargetDatabase={db}')),flush=True)
        fixture=r"""
SET NOCOUNT ON; SET XACT_ABORT ON;
IF DB_NAME() NOT LIKE 'FV5[_]QA[_]GUILD[_]REJOIN[_]%' THROW 51900,'Wrong test database',1;
DECLARE @now datetime=GETDATE();
DECLARE @future char(14)=CONVERT(char(8),DATEADD(day,2,@now),112)+REPLACE(CONVERT(char(8),DATEADD(day,2,@now),108),':','');
DECLARE @later char(14)=CONVERT(char(8),DATEADD(day,3,@now),112)+REPLACE(CONVERT(char(8),DATEADD(day,3,@now),108),':','');
DECLARE @minute char(12)=LEFT(@future,12);
INSERT dbo.CHARACTER_TBL VALUES('000123','01',@future,2),('000123','02',@future,9),('000124','01',@future,1),('000125','01','20000101000000',1),('000126','01',@later,2);
INSERT dbo.EXP_BOX_STATE_V1 VALUES(123,7),(124,7),(125,7),(126,7);
INSERT dbo.GUILD_MEMBER_TBL VALUES('000124 ','01','000001');
-- The test uses a synthetic inventory column rather than the real U1 blob.
EXEC dbo.GUILD_REJOIN_DECIDE_V2 123,1,7,@minute,'01000000000000000000000000000000',17,777,2;
IF EXISTS(SELECT 1 FROM dbo.GUILD_REJOIN_RECEIPT_V2) THROW 51901,'Outside transaction admitted',1;
BEGIN TRAN;
EXEC dbo.GUILD_REJOIN_DECIDE_V2 123,1,7,@minute,'01000000000000000000000000000000',17,777,2;
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_REJOIN_RECEIPT_V2 WHERE owner_id=123 AND revision=7 AND outcome=1 AND item_count=2) THROW 51902,'No accepted decision',1;
UPDATE dbo.CHARACTER_TBL SET scroll_count=scroll_count-1 WHERE m_idPlayer='000123' AND serverindex='01';
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=8 WHERE owner_player_id=123;
ROLLBACK;
IF EXISTS(SELECT 1 FROM dbo.GUILD_REJOIN_RECEIPT_V2) OR NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='01' AND m_tGuildMember=@future AND scroll_count=2) OR NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=123 AND revision=7) THROW 51903,'Rollback incomplete',1;
BEGIN TRAN;
EXEC dbo.GUILD_REJOIN_DECIDE_V2 123,1,7,@minute,'01000000000000000000000000000000',17,777,2;
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_REJOIN_RECEIPT_V2 WHERE owner_id=123 AND revision=7 AND outcome=1) THROW 51904,'Retry after rollback failed',1;
UPDATE dbo.CHARACTER_TBL SET scroll_count=scroll_count-1 WHERE m_idPlayer='000123' AND serverindex='01';
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=8 WHERE owner_player_id=123;
COMMIT;
BEGIN TRAN;
UPDATE dbo.CHARACTER_TBL SET m_tGuildMember=@later WHERE m_idPlayer='000123' AND serverindex='01';
EXEC dbo.GUILD_REJOIN_DECIDE_V2 123,1,7,@minute,'01000000000000000000000000000000',17,777,2;
IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='01' AND m_tGuildMember=@later AND scroll_count=1) THROW 51905,'Replay cleared new penalty',1;
EXEC dbo.GUILD_REJOIN_DECIDE_V2 123,1,8,@minute,'02000000000000000000000000000000',17,777,1;
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_REJOIN_RECEIPT_V2 WHERE owner_id=123 AND revision=8 AND outcome=3) THROW 51906,'Changed cooldown not rejected',1;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=9 WHERE owner_player_id=123;
COMMIT;
BEGIN TRAN;
EXEC dbo.GUILD_REJOIN_DECIDE_V2 124,1,7,@minute,'03000000000000000000000000000000',17,778,1;
EXEC dbo.GUILD_REJOIN_DECIDE_V2 125,1,7,'200001010000','04000000000000000000000000000000',17,779,1;
IF (SELECT COUNT(*) FROM dbo.GUILD_REJOIN_RECEIPT_V2 WHERE owner_id IN(124,125) AND outcome=3)<>2 THROW 51907,'Member/expired rejection missing',1;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=8 WHERE owner_player_id IN(124,125);
COMMIT;
IF (SELECT COUNT(*) FROM dbo.GUILD_REJOIN_RECEIPT_V2)<>4 THROW 51908,'Receipt count mismatch',1;
IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='01' AND m_tGuildMember=@later AND scroll_count=1)
 OR NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='02' AND m_tGuildMember=@future AND scroll_count=9)
 OR NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000124' AND serverindex='01' AND m_tGuildMember=@future AND scroll_count=1)
 OR NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000125' AND serverindex='01' AND scroll_count=1)
 OR NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=123 AND revision=9)
 THROW 51909,'Rejected operation changed inventory or newer cooldown',1;
SELECT 'PASS isolated V2 decision: commit, rollback, durable rejection, duplicate, newer cooldown, membership, expiry, server isolation';
"""
        output=sql(db,fixture)
        print(output,flush=True)
        assert 'PASS isolated V2 decision:' in output,output
    finally:
        if created:sql('master',f'DROP DATABASE [{db}];')
if __name__=='__main__':main()
