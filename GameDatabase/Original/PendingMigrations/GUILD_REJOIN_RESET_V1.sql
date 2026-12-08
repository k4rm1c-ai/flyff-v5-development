:ON ERROR EXIT
SET NOCOUNT ON;
-- Staged only. Deployment is gated on coordinated World/DB/Core integration.
IF DB_NAME() <> '$(TargetDatabase)' OR
   (DB_NAME() <> 'CHARACTER_01_DBF' AND DB_NAME() NOT LIKE 'FV5[_]QA[_]GUILD[_]REJOIN[_]%') OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) <> 'CIFRAPORTDEV'
 THROW 51861,'Guild Rejoin migration target mismatch',1;
GO
CREATE OR ALTER PROCEDURE dbo.GUILD_REJOIN_RESET_V1
 @owner int,@server int,@expected_revision bigint,@expected_expiry_minute char(12)
AS
BEGIN
 SET NOCOUNT ON;
 -- Must be called inside the same FVS2 transaction as the exact inventory
 -- decrement and revision advance. This procedure does not consume items,
 -- open a transaction, commit, or publish a World/Core notification.
 IF @@TRANCOUNT=0 OR XACT_STATE()<>1 OR @owner IS NULL OR @owner NOT BETWEEN 1 AND 999999 OR
    @server IS NULL OR @server NOT BETWEEN 1 AND 99 OR
    @expected_revision IS NULL OR @expected_revision NOT BETWEEN 0 AND 9223372036854775805 OR
    @expected_expiry_minute IS NULL OR LEN(@expected_expiry_minute)<>12 OR
    @expected_expiry_minute COLLATE Latin1_General_100_BIN2 LIKE '%[^0-9]%'
 BEGIN SELECT 3 AS GuildRejoinOutcome; RETURN; END;
 DECLARE @server_key char(2)=RIGHT('00'+CONVERT(varchar(2),@server),2);
 DECLARE @owner_key char(6)=RIGHT('000000'+CONVERT(varchar(6),@owner),6);
 DECLARE @revision bigint,@expiry char(14),@rows int;
 SELECT @revision=revision FROM dbo.EXP_BOX_STATE_V1 WITH (UPDLOCK,HOLDLOCK)
  WHERE owner_player_id=@owner;
 IF @@ROWCOUNT<>1 OR @revision IS NULL OR @revision<>@expected_revision
 BEGIN SELECT 3 AS GuildRejoinOutcome; RETURN; END;
 SELECT @expiry=m_tGuildMember FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
  WHERE serverindex=@server_key AND m_idPlayer=@owner_key;
 SET @rows=@@ROWCOUNT;
 IF @rows<>1 OR @expiry IS NULL OR LEN(@expiry)<>14 OR
    @expiry COLLATE Latin1_General_100_BIN2 LIKE '%[^0-9]%' OR
    LEFT(@expiry,12)<>@expected_expiry_minute
 BEGIN SELECT 3 AS GuildRejoinOutcome; RETURN; END;
 -- Original uses compatibility level 100. Validate the canonical
 -- ISO date before comparing it with the SQL server's local clock.
 DECLARE @iso varchar(19)=SUBSTRING(@expiry,1,4)+'-'+SUBSTRING(@expiry,5,2)+'-'+SUBSTRING(@expiry,7,2)+'T'+
         SUBSTRING(@expiry,9,2)+':'+SUBSTRING(@expiry,11,2)+':'+SUBSTRING(@expiry,13,2);
 IF ISDATE(@iso)<>1
 BEGIN SELECT 3 AS GuildRejoinOutcome; RETURN; END;
 DECLARE @expiry_date datetime=CONVERT(datetime,@iso,126);
 IF @expiry_date<=GETDATE() OR EXISTS(
    SELECT 1 FROM dbo.GUILD_MEMBER_TBL WITH (UPDLOCK,HOLDLOCK)
     WHERE serverindex=@server_key AND m_idPlayer=@owner_key)
 BEGIN SELECT 3 AS GuildRejoinOutcome; RETURN; END;
 UPDATE dbo.CHARACTER_TBL SET m_tGuildMember='20000101000000'
  WHERE serverindex=@server_key AND m_idPlayer=@owner_key AND m_tGuildMember=@expiry;
 IF @@ROWCOUNT<>1
 BEGIN SELECT 3 AS GuildRejoinOutcome; RETURN; END;
 SELECT 1 AS GuildRejoinOutcome;
END;
GO
IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.GUILD_REJOIN_RESET_V1',N'P'))<>4
 THROW 51862,'Guild Rejoin reset signature mismatch',1;
SELECT DB_NAME() AS database_name,'PASS staged guild cooldown reset installed' AS result;
