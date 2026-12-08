"""Isolated SQL fixture. Never executes against the actual character DB."""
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
    exe=shutil.which('sqlcmd');assert exe
    db='FV5_QA_GUILD_RENAME_'+uuid.uuid4().hex[:12].upper()
    def sql(target,command=None,file=None,extra=()):
        assert target in ('master',db)
        args=[exe,'-S',server,'-E','-C','-d',target,'-b','-W','-h','-1','-l','5','-t','45','-I',*extra]
        args+=['-Q',command] if command is not None else ['-i',str(file)]
        p=subprocess.run(args,capture_output=True,text=True,timeout=60)
        if p.returncode:raise RuntimeError((p.stdout+p.stderr)[-4000:])
        return p.stdout.strip()
    created=False
    try:
        sql('master',f'CREATE DATABASE [{db}];');created=True
        sql('master',f'ALTER DATABASE [{db}] SET COMPATIBILITY_LEVEL = 100;')
        assert sql(db,'SET NOCOUNT ON; SELECT compatibility_level FROM sys.databases WHERE name=DB_NAME();')=='100'
        print('Testing Original SQL compatibility level 100',flush=True)
        sql(db,"CREATE TABLE dbo.GUILD_TBL(m_idGuild char(6),serverindex char(2),m_szGuild varchar(48),isuse char(1)); CREATE TABLE dbo.GUILD_MEMBER_TBL(m_idPlayer char(7),serverindex char(2),m_idGuild char(6),m_nMemberLv int,isuse char(1)); CREATE TABLE dbo.EXP_BOX_STATE_V1(owner_player_id int PRIMARY KEY,revision bigint NOT NULL); CREATE TABLE dbo.TEST_SCROLL(owner_id int PRIMARY KEY,quantity int);")
        print(sql(db,file=MIG/'GUILD_RENAME_DECIDE_V1.sql',extra=('-v',f'TargetDatabase={db}')),flush=True)
        print(sql(db,file=MIG/'GUILD_INITIAL_NAME_V1.sql',extra=('-v',f'TargetDatabase={db}')),flush=True)
        fixture=r"""
SET NOCOUNT ON;SET XACT_ABORT ON;
IF DB_NAME() NOT LIKE 'FV5[_]QA[_]GUILD[_]RENAME[_]%' THROW 51923,'Wrong test DB',1;
INSERT dbo.GUILD_TBL VALUES('000001','01','OldName','T'),('000002','01','TakenName','T'),
 ('000003','02','7th Heaven','T'),('000004','01','Retired','D'),('000005','01','DoubleMaster','T');
INSERT dbo.GUILD_MEMBER_TBL VALUES('000123','01','000001',0,'T'),('000124','01','000001',1,'T'),
 ('000125','01','000002',0,'T'),('000126','01','000004',0,'T'),
 ('000127','01','000005',0,'T'),('000128','01','000005',0,'T');
INSERT dbo.EXP_BOX_STATE_V1 VALUES(123,7),(124,7),(125,7),(126,7),(127,7);
INSERT dbo.TEST_SCROLL VALUES(123,2),(124,1),(125,1),(126,1),(127,1);
EXEC dbo.GUILD_RENAME_DECIDE_V1 123,1,1,7,'01000000000000000000000000000000','OldName','7th Heaven',17,777,2;
IF EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1) THROW 51924,'Accepted outside transaction',1;
BEGIN TRAN;
EXEC dbo.GUILD_RENAME_DECIDE_V1 123,1,1,7,'01000000000000000000000000000000','OldName','7th Heaven',17,777,2;
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE owner_id=123 AND outcome=1)
 OR NOT EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000001' AND serverindex='01' AND m_szGuild='7th Heaven')
 THROW 51925,'Valid rename rejected',1;
UPDATE dbo.TEST_SCROLL SET quantity=quantity-1 WHERE owner_id=123;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=8 WHERE owner_player_id=123;
ROLLBACK;
IF EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1) OR NOT EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000001' AND serverindex='01' AND m_szGuild='OldName')
 OR NOT EXISTS(SELECT 1 FROM dbo.TEST_SCROLL WHERE owner_id=123 AND quantity=2) THROW 51926,'Rollback incomplete',1;
BEGIN TRAN;
EXEC dbo.GUILD_RENAME_DECIDE_V1 123,1,1,7,'01000000000000000000000000000000','OldName','7th Heaven',17,777,2;
UPDATE dbo.TEST_SCROLL SET quantity=quantity-1 WHERE owner_id=123;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=8 WHERE owner_player_id=123;
COMMIT;
BEGIN TRAN;
EXEC dbo.GUILD_RENAME_DECIDE_V1 123,1,1,7,'01000000000000000000000000000000','OldName','7th Heaven',17,777,2;
EXEC dbo.GUILD_RENAME_DECIDE_V1 123,1,1,8,'02000000000000000000000000000000','7th Heaven','takenname',17,777,1;
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE owner_id=123 AND revision=8 AND outcome=3) THROW 51927,'Case-insensitive duplicate accepted',1;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=9 WHERE owner_player_id=123;
EXEC dbo.GUILD_RENAME_DECIDE_V1 123,1,1,9,'03000000000000000000000000000000','OldName','LaterName',17,777,1;
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE owner_id=123 AND revision=9 AND outcome=3) THROW 51928,'Stale old name accepted',1;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=10 WHERE owner_player_id=123;
EXEC dbo.GUILD_RENAME_DECIDE_V1 123,1,1,10,'04000000000000000000000000000000','7th Heaven','7th heaven',17,777,1;
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE owner_id=123 AND revision=10 AND outcome=3) THROW 51929,'No-op rename accepted',1;
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=11 WHERE owner_player_id=123;
EXEC dbo.GUILD_RENAME_DECIDE_V1 124,1,1,7,'05000000000000000000000000000000','7th Heaven','OtherName',18,778,1;
EXEC dbo.GUILD_RENAME_DECIDE_V1 126,1,4,7,'06000000000000000000000000000000','Retired','OtherName',18,779,1;
EXEC dbo.GUILD_RENAME_DECIDE_V1 127,1,5,7,'07000000000000000000000000000000','DoubleMaster','OtherName',18,780,1;
IF (SELECT COUNT(*) FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE owner_id IN (124,126,127) AND outcome=3)<>3 THROW 51930,'Authorization rejection missing',1;
EXEC dbo.GUILD_RENAME_DECIDE_V1 125,1,2,7,'08000000000000000000000000000000','TakenName','Bad  Name',18,781,1;
EXEC dbo.GUILD_RENAME_DECIDE_V1 125,1,2,7,'09000000000000000000000000000000','TakenName',' Bad Name',18,781,1;
IF EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE owner_id=125) THROW 51931,'Invalid name accepted',1;
COMMIT;
IF (SELECT COUNT(*) FROM dbo.GUILD_RENAME_RECEIPT_V1)<>7 OR (SELECT COUNT(*) FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE outcome=1)<>1
 OR NOT EXISTS(SELECT 1 FROM dbo.TEST_SCROLL WHERE owner_id=123 AND quantity=1)
 OR NOT EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000001' AND serverindex='01' AND m_szGuild='7th Heaven')
 OR NOT EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000003' AND serverindex='02' AND m_szGuild='7th Heaven')
 THROW 51932,'Unexpected name, receipt or scroll count',1;
-- Initial naming competes with paid renaming but never changes a named guild.
INSERT dbo.GUILD_TBL VALUES('000006','01','','T'),('000007','01','','T');
INSERT dbo.GUILD_MEMBER_TBL VALUES('000130','01','000006',0,'T'),('000131','01','000007',0,'T');
EXEC dbo.GUILD_INITIAL_NAME_V1 130,1,6,'7TH HEAVEN';
IF EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000006' AND m_szGuild<>'') THROW 51938,'Initial duplicate accepted',1;
EXEC dbo.GUILD_INITIAL_NAME_V1 131,1,6,'2 New Guild';
IF EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000006' AND m_szGuild<>'') THROW 51939,'Initial nonmaster accepted',1;
EXEC dbo.GUILD_INITIAL_NAME_V1 130,1,6,'2 New Guild';
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000006' AND m_szGuild='2 New Guild') THROW 51940,'Initial valid name rejected',1;
EXEC dbo.GUILD_INITIAL_NAME_V1 130,1,6,'Another Guild';
EXEC dbo.GUILD_INITIAL_NAME_V1 131,1,7,'2 NEW GUILD';
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000006' AND m_szGuild='2 New Guild') OR
   EXISTS(SELECT 1 FROM dbo.GUILD_TBL WHERE m_idGuild='000007' AND m_szGuild<>'') THROW 51941,'Initial rename or duplicate accepted',1;
BEGIN TRAN;
EXEC dbo.GUILD_RENAME_DECIDE_V1 123,1,1,11,'0a000000000000000000000000000000','7th Heaven','2 New Guild',17,777,1;
IF NOT EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1 WHERE owner_id=123 AND revision=11 AND outcome=3) THROW 51942,'Paid rename collided with initial name',1;
ROLLBACK;
SELECT 'PASS Guild Rename decision: master only, duplicate/no-op/stale name, invalid name, inactive guild, rollback and realm isolation; initial name durable and unique';
"""
        out=sql(db,fixture);print(out,flush=True)
        assert 'PASS Guild Rename decision:' in out
    finally:
        if created:sql('master',f'DROP DATABASE [{db}];')
if __name__=='__main__':main()
