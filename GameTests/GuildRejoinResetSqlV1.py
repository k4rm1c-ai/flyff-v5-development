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
        fixture=r"""
SET NOCOUNT ON; SET XACT_ABORT ON;
IF DB_NAME() NOT LIKE 'FV5[_]QA[_]GUILD[_]REJOIN[_]%' THROW 51863,'Wrong test database',1;
DECLARE @now datetime=GETDATE();
DECLARE @future char(14)=CONVERT(char(8),DATEADD(day,2,@now),112)+REPLACE(CONVERT(char(8),DATEADD(day,2,@now),108),':','');
DECLARE @later char(14)=CONVERT(char(8),DATEADD(day,3,@now),112)+REPLACE(CONVERT(char(8),DATEADD(day,3,@now),108),':','');
DECLARE @minute char(12)=LEFT(@future,12);
DECLARE @r TABLE(GuildRejoinOutcome int);
INSERT dbo.CHARACTER_TBL VALUES('000123','01',@future,2),('000123','02',@future,9),('000124','01',@future,1),('000125','01','20000101000000',1),('000126','01','20261301000000',1);
INSERT dbo.EXP_BOX_STATE_V1 VALUES(123,7),(124,7),(125,7),(126,7);
INSERT dbo.GUILD_MEMBER_TBL VALUES('000124 ','01','000001');
-- Reject without an outer transaction.
BEGIN TRAN;
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 123,1,6,@minute;
IF (SELECT GuildRejoinOutcome FROM @r)<>3 THROW 51865,'Stale revision accepted',1;
DELETE @r;
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 124,1,7,@minute;
IF (SELECT GuildRejoinOutcome FROM @r)<>3 THROW 51866,'Guild member accepted',1;
DELETE @r;
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 125,1,7,'200001010000';
IF (SELECT GuildRejoinOutcome FROM @r)<>3 THROW 51867,'Expired cooldown accepted',1;
DELETE @r;
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 126,1,7,'202613010000';
IF (SELECT GuildRejoinOutcome FROM @r)<>3 THROW 51868,'Invalid date accepted',1;
DELETE @r;
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 123,1,7,'200001010000';
IF (SELECT GuildRejoinOutcome FROM @r)<>3 THROW 51869,'Wrong prior cooldown accepted',1;
DELETE @r;
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 123,1,7,@minute;
IF (SELECT GuildRejoinOutcome FROM @r)<>1 THROW 51870,'Valid reset rejected',1;
-- Synthetic inventory column stands in for the real U1 write. This tests
-- outer-transaction rollback behavior, not integration with the game save.
UPDATE dbo.CHARACTER_TBL SET scroll_count=scroll_count-1 WHERE m_idPlayer='000123' AND serverindex='01';
IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='01' AND m_tGuildMember='20000101000000' AND scroll_count=1) THROW 51871,'Reset or paired write missing',1;
ROLLBACK TRAN;
DELETE @r;
IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='01' AND m_tGuildMember=@future AND scroll_count=2) THROW 51872,'Rollback not atomic',1;
BEGIN TRAN;
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 123,1,7,@minute;
IF (SELECT GuildRejoinOutcome FROM @r)<>1 THROW 51873,'Retry after rollback rejected',1;
UPDATE dbo.CHARACTER_TBL SET scroll_count=scroll_count-1 WHERE m_idPlayer='000123' AND serverindex='01';
UPDATE dbo.EXP_BOX_STATE_V1 SET revision=8 WHERE owner_player_id=123;
COMMIT;
DELETE @r;
BEGIN TRAN;
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 123,1,7,@minute;
IF (SELECT GuildRejoinOutcome FROM @r)<>3 THROW 51874,'Replay mutated state',1;
DELETE @r;
UPDATE dbo.CHARACTER_TBL SET m_tGuildMember=@later WHERE m_idPlayer='000123' AND serverindex='01';
INSERT @r EXEC dbo.GUILD_REJOIN_RESET_V1 123,1,8,@minute;
IF (SELECT GuildRejoinOutcome FROM @r)<>3 THROW 51875,'New leave penalty cleared by old request',1;
IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='02' AND m_tGuildMember=@future AND scroll_count=9) THROW 51876,'Wrong server mutated',1;
IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='01' AND m_tGuildMember=@later AND scroll_count=1) THROW 51877,'New penalty or count changed',1;
COMMIT;
SELECT 'PASS isolated SQL: active guildless reset, invalid/stale rejection, rollback, replay, newer cooldown, server isolation';
"""
        print(sql(db,fixture),flush=True)
        # Direct EXEC, not INSERT EXEC (which may supply a transaction).
        outside=sql(db,"SET NOCOUNT ON; DECLARE @before char(14)=(SELECT m_tGuildMember FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='01'); DECLARE @minute char(12)=LEFT(@before,12); EXEC dbo.GUILD_REJOIN_RESET_V1 123,1,8,@minute; IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000123' AND serverindex='01' AND m_tGuildMember=@before AND scroll_count=1) THROW 51878,'Outside-transaction mutation',1;")
        assert outside.strip()=='3',outside
        print('PASS direct execution without outer transaction rejected',flush=True)
    finally:
        if created:sql('master',f'DROP DATABASE [{db}];')
if __name__=='__main__':main()
