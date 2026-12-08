:ON ERROR EXIT
SET NOCOUNT ON;
-- Staged only: requires the integrated FVS2 conditional inventory save and
-- ordered Core/World publication before the item route may be enabled.
IF DB_NAME() <> '$(TargetDatabase)' OR
   (DB_NAME() <> 'CHARACTER_01_DBF' AND DB_NAME() NOT LIKE 'FV5[_]QA[_]GUILD[_]RENAME[_]%') OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) <> 'CIFRAPORTDEV'
 THROW 51920,'Guild rename migration target mismatch',1;
IF OBJECT_ID('dbo.GUILD_RENAME_RECEIPT_V1','U') IS NULL
 CREATE TABLE dbo.GUILD_RENAME_RECEIPT_V1(
 publication_id bigint IDENTITY(1,1) NOT NULL UNIQUE,
 owner_id int NOT NULL,server_id int NOT NULL,guild_id int NOT NULL,revision bigint NOT NULL,
 save_id char(32) COLLATE Latin1_General_100_BIN2 NOT NULL,
 previous_name varchar(48) COLLATE Latin1_General_100_BIN2 NOT NULL,
 desired_name varchar(48) COLLATE Latin1_General_100_BIN2 NOT NULL,
 item_slot int NOT NULL,item_serial bigint NOT NULL,item_count int NOT NULL,
 outcome int NOT NULL CHECK(outcome IN(1,3)),
 PRIMARY KEY(owner_id,server_id,revision),UNIQUE(save_id));
GO
CREATE OR ALTER PROCEDURE dbo.GUILD_RENAME_DECIDE_V1
 @owner int,@server int,@guild int,@revision bigint,@save_id char(32),
 @previous varchar(48),@desired varchar(48),@item_slot int,@item_serial bigint,@item_count int
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR XACT_STATE()<>1 OR @owner IS NULL OR @owner NOT BETWEEN 1 AND 999999 OR
    @server IS NULL OR @server NOT BETWEEN 1 AND 99 OR @guild IS NULL OR @guild NOT BETWEEN 1 AND 999999 OR
    @revision IS NULL OR @revision NOT BETWEEN 0 AND 9223372036854775805 OR
    @save_id IS NULL OR LEN(@save_id)<>32 OR @save_id COLLATE Latin1_General_100_BIN2 LIKE '%[^0-9a-f]%' OR
    @save_id=REPLICATE('0',32) OR @previous IS NULL OR DATALENGTH(@previous) NOT BETWEEN 1 AND 47 OR
    @desired IS NULL OR DATALENGTH(@desired) NOT BETWEEN 3 AND 16 OR
    LEFT(@desired,1)=' ' OR RIGHT(@desired,1)=' ' OR
    CHARINDEX('  ',@desired)>0 OR
    @desired COLLATE Latin1_General_100_BIN2 LIKE '%[^A-Za-z0-9 ]%' OR
    @item_slot IS NULL OR @item_slot NOT BETWEEN 0 AND 118 OR
    @item_serial IS NULL OR @item_serial NOT BETWEEN 1 AND 4294967295 OR
    @item_count IS NULL OR @item_count NOT BETWEEN 1 AND 99
 BEGIN SELECT 0 AS GuildRenameOutcome; RETURN; END;
 -- Exact duplicates are handled by the caller's immutable save-ID guard.
 IF EXISTS(SELECT 1 FROM dbo.GUILD_RENAME_RECEIPT_V1 WITH(UPDLOCK,HOLDLOCK)
    WHERE save_id=@save_id OR (owner_id=@owner AND server_id=@server AND revision=@revision))
 BEGIN SELECT 0 AS GuildRenameOutcome; RETURN; END;
 DECLARE @server_key char(2)=RIGHT('00'+CONVERT(varchar(2),@server),2);
 DECLARE @owner_key char(6)=RIGHT('000000'+CONVERT(varchar(6),@owner),6);
 DECLARE @lock_name nvarchar(255)=N'FV5_GUILD_NAME_REALM_'+CONVERT(nvarchar(2),@server_key);
 DECLARE @lock_result int;
 EXEC @lock_result=sys.sp_getapplock @Resource=@lock_name,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=10000;
 IF @lock_result<0 THROW 51933,'Guild name transaction lock unavailable',1;
 DECLARE @guild_key char(6)=RIGHT('000000'+CONVERT(varchar(6),@guild),6);
 DECLARE @rev bigint,@current varchar(48),@rows int,@decision int=3;
 SELECT @rev=revision FROM dbo.EXP_BOX_STATE_V1 WITH(UPDLOCK,HOLDLOCK) WHERE owner_player_id=@owner;
 IF @@ROWCOUNT<>1 OR @rev IS NULL OR @rev<>@revision
 BEGIN SELECT 0 AS GuildRenameOutcome; RETURN; END;
 -- GUD_MASTER is 0 in Original defineJob.h. Exactly one current active
 -- master and exactly one matching membership must exist.
 SELECT @current=m_szGuild FROM dbo.GUILD_TBL WITH(UPDLOCK,HOLDLOCK)
   WHERE serverindex=@server_key AND m_idGuild=@guild_key AND isuse='T';
 SET @rows=@@ROWCOUNT;
 IF @rows=1 AND @current IS NOT NULL AND DATALENGTH(@current)=DATALENGTH(@previous)
    AND @current COLLATE Latin1_General_100_BIN2=@previous COLLATE Latin1_General_100_BIN2
    AND @current COLLATE Latin1_General_100_CI_AS<>@desired COLLATE Latin1_General_100_CI_AS
    AND (SELECT COUNT_BIG(*) FROM dbo.GUILD_MEMBER_TBL WITH(UPDLOCK,HOLDLOCK)
       WHERE serverindex=@server_key AND m_idGuild=@guild_key AND isuse='T' AND m_nMemberLv=0)=1
    AND (SELECT COUNT_BIG(*) FROM dbo.GUILD_MEMBER_TBL WITH(UPDLOCK,HOLDLOCK)
       WHERE serverindex=@server_key AND m_idPlayer=@owner_key AND isuse='T')=1
    AND EXISTS(SELECT 1 FROM dbo.GUILD_MEMBER_TBL WITH(UPDLOCK,HOLDLOCK)
       WHERE serverindex=@server_key AND m_idGuild=@guild_key AND m_idPlayer=@owner_key
        AND isuse='T' AND m_nMemberLv=0)
    AND NOT EXISTS(SELECT 1 FROM dbo.GUILD_TBL WITH(UPDLOCK,HOLDLOCK)
       WHERE serverindex=@server_key AND isuse='T' AND m_idGuild<>@guild_key
        AND m_szGuild COLLATE Latin1_General_100_CI_AS=@desired COLLATE Latin1_General_100_CI_AS)
 BEGIN
   UPDATE dbo.GUILD_TBL SET m_szGuild=@desired
     WHERE serverindex=@server_key AND m_idGuild=@guild_key AND isuse='T'
      AND DATALENGTH(m_szGuild)=DATALENGTH(@previous)
      AND m_szGuild COLLATE Latin1_General_100_BIN2=@previous COLLATE Latin1_General_100_BIN2;
   IF @@ROWCOUNT<>1 THROW 51921,'Guild rename row changed unexpectedly',1;
   SET @decision=1;
 END;
 -- The caller must execute exactly one pre/post native U1 and the revision
 -- advance in THIS transaction. This routine does not consume an item.
 INSERT dbo.GUILD_RENAME_RECEIPT_V1(owner_id,server_id,guild_id,revision,save_id,previous_name,desired_name,item_slot,item_serial,item_count,outcome)
 VALUES(@owner,@server,@guild,@revision,@save_id,
    @previous,@desired,@item_slot,@item_serial,@item_count,@decision);
 SELECT @decision AS GuildRenameOutcome;
END;
GO
IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.GUILD_RENAME_DECIDE_V1','P'))<>10
 THROW 51922,'Guild rename signature mismatch',1;
SELECT DB_NAME() AS database_name,'PASS staged Guild Name Change decision installed' AS result;
