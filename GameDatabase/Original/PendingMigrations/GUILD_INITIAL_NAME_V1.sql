:ON ERROR EXIT
SET NOCOUNT ON;
IF DB_NAME() <> '$(TargetDatabase)' OR
   (DB_NAME() <> 'CHARACTER_01_DBF' AND DB_NAME() NOT LIKE 'FV5[_]QA[_]GUILD[_]RENAME[_]%') OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) <> 'CIFRAPORTDEV'
 THROW 51934,'Guild initial-name migration target mismatch',1;
GO
CREATE OR ALTER PROCEDURE dbo.GUILD_INITIAL_NAME_V1
 @owner int,@server int,@guild int,@desired varchar(48)
AS
BEGIN
 SET NOCOUNT ON;
 SET XACT_ABORT ON;
 IF @@TRANCOUNT<>0 OR @owner IS NULL OR @owner NOT BETWEEN 1 AND 999999 OR
    @server IS NULL OR @server NOT BETWEEN 1 AND 99 OR @guild IS NULL OR @guild NOT BETWEEN 1 AND 999999 OR
    @desired IS NULL OR DATALENGTH(@desired) NOT BETWEEN 3 AND 16 OR
    LEFT(@desired,1)=' ' OR RIGHT(@desired,1)=' ' OR CHARINDEX('  ',@desired)>0 OR
    @desired COLLATE Latin1_General_100_BIN2 LIKE '%[^A-Za-z0-9 ]%'
 BEGIN SELECT 3 AS GuildInitialNameOutcome; RETURN; END;
 DECLARE @server_key char(2)=RIGHT('00'+CONVERT(varchar(2),@server),2);
 DECLARE @owner_key char(6)=RIGHT('000000'+CONVERT(varchar(6),@owner),6);
 DECLARE @guild_key char(6)=RIGHT('000000'+CONVERT(varchar(6),@guild),6);
 DECLARE @lock_name nvarchar(255)=N'FV5_GUILD_NAME_REALM_'+CONVERT(nvarchar(2),@server_key);
 DECLARE @lock_result int,@decision int=3,@current varchar(48),@rows int;
 BEGIN TRY
  BEGIN TRAN;
  EXEC @lock_result=sys.sp_getapplock @Resource=@lock_name,@LockMode='Exclusive',@LockOwner='Transaction',@LockTimeout=10000;
  IF @lock_result<0 THROW 51935,'Guild name transaction lock unavailable',1;
  SELECT @current=m_szGuild FROM dbo.GUILD_TBL WITH(UPDLOCK,HOLDLOCK)
    WHERE serverindex=@server_key AND m_idGuild=@guild_key AND isuse='T';
  SET @rows=@@ROWCOUNT;
  IF @rows=1 AND @current IS NOT NULL
    AND (SELECT COUNT_BIG(*) FROM dbo.GUILD_MEMBER_TBL WITH(UPDLOCK,HOLDLOCK)
         WHERE serverindex=@server_key AND m_idGuild=@guild_key AND isuse='T' AND m_nMemberLv=0)=1
    AND (SELECT COUNT_BIG(*) FROM dbo.GUILD_MEMBER_TBL WITH(UPDLOCK,HOLDLOCK)
         WHERE serverindex=@server_key AND m_idPlayer=@owner_key AND isuse='T')=1
    AND EXISTS(SELECT 1 FROM dbo.GUILD_MEMBER_TBL WITH(UPDLOCK,HOLDLOCK)
         WHERE serverindex=@server_key AND m_idGuild=@guild_key AND m_idPlayer=@owner_key AND isuse='T' AND m_nMemberLv=0)
    AND NOT EXISTS(SELECT 1 FROM dbo.GUILD_TBL WITH(UPDLOCK,HOLDLOCK)
         WHERE serverindex=@server_key AND isuse='T' AND m_idGuild<>@guild_key
           AND m_szGuild COLLATE Latin1_General_100_CI_AS=@desired COLLATE Latin1_General_100_CI_AS)
  BEGIN
   IF DATALENGTH(@current)=0
   BEGIN
    UPDATE dbo.GUILD_TBL SET m_szGuild=@desired
      WHERE serverindex=@server_key AND m_idGuild=@guild_key AND isuse='T' AND DATALENGTH(m_szGuild)=0;
    IF @@ROWCOUNT<>1 THROW 51936,'Guild initial-name row changed',1;
    SET @decision=1;
   END
   ELSE IF DATALENGTH(@current)=DATALENGTH(@desired) AND
      @current COLLATE Latin1_General_100_BIN2=@desired COLLATE Latin1_General_100_BIN2 SET @decision=1;
  END
  COMMIT;
 END TRY
 BEGIN CATCH
  IF XACT_STATE()<>0 ROLLBACK;
  THROW;
 END CATCH;
 SELECT @decision AS GuildInitialNameOutcome;
END;
GO
IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.GUILD_INITIAL_NAME_V1','P'))<>4
 THROW 51937,'Guild initial name signature mismatch',1;
SELECT DB_NAME() AS database_name,'PASS guild initial-name transaction installed' AS result;
