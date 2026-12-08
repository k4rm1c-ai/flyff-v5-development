:ON ERROR EXIT
SET NOCOUNT ON;
IF DB_NAME() <> '$(TargetDatabase)' OR
   (DB_NAME() <> 'CHARACTER_01_DBF' AND DB_NAME() NOT LIKE 'FV5[_]QA[_]GUILD[_]REJOIN[_]%') OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) <> 'CIFRAPORTDEV'
 THROW 51880,'Guild Rejoin V2 target mismatch',1;
IF OBJECT_ID('dbo.GUILD_REJOIN_RESET_V1','P') IS NULL
 THROW 51881,'Install staged V1 reset first',1;
IF OBJECT_ID('dbo.GUILD_REJOIN_RECEIPT_V2','U') IS NULL
 CREATE TABLE dbo.GUILD_REJOIN_RECEIPT_V2(
 owner_id int NOT NULL,server_id int NOT NULL,revision bigint NOT NULL,
 save_id char(32) COLLATE Latin1_General_100_BIN2 NOT NULL,
 expiry_minute char(12) NOT NULL,item_slot int NOT NULL,item_serial bigint NOT NULL,item_count int NOT NULL,
 outcome int NOT NULL CHECK(outcome IN(1,3)),
 PRIMARY KEY(owner_id,server_id,revision),UNIQUE(save_id));
GO
CREATE OR ALTER PROCEDURE dbo.GUILD_REJOIN_DECIDE_V2
 @owner int,@server int,@revision bigint,@expiry_minute char(12),@save_id char(32),
 @item_slot int,@item_serial bigint,@item_count int
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR XACT_STATE()<>1 OR @owner IS NULL OR @owner NOT BETWEEN 1 AND 999999 OR
    @server IS NULL OR @server NOT BETWEEN 1 AND 99 OR @revision IS NULL OR @revision NOT BETWEEN 0 AND 9223372036854775805 OR
    @save_id IS NULL OR LEN(@save_id)<>32 OR @save_id COLLATE Latin1_General_100_BIN2 LIKE '%[^0-9a-f]%' OR
    @save_id=REPLICATE('0',32) OR @expiry_minute IS NULL OR LEN(@expiry_minute)<>12 OR
    @expiry_minute COLLATE Latin1_General_100_BIN2 LIKE '%[^0-9]%' OR
    @item_slot IS NULL OR @item_slot NOT BETWEEN 0 AND 118 OR
    @item_serial IS NULL OR @item_serial NOT BETWEEN 1 AND 4294967295 OR
    @item_count IS NULL OR @item_count NOT BETWEEN 1 AND 99
 BEGIN SELECT 0 AS GuildRejoinOutcome; RETURN; END;
 -- An exact FVS2 replay is resolved by the existing save UUID guard before
 -- this procedure runs. Re-use under a fresh save is an invariant conflict.
 IF EXISTS(SELECT 1 FROM dbo.GUILD_REJOIN_RECEIPT_V2 WITH(UPDLOCK,HOLDLOCK)
    WHERE save_id=@save_id OR (owner_id=@owner AND server_id=@server AND revision=@revision))
 BEGIN SELECT 0 AS GuildRejoinOutcome; RETURN; END;
 DECLARE @result TABLE(GuildRejoinOutcome int);
 INSERT @result EXEC dbo.GUILD_REJOIN_RESET_V1 @owner,@server,@revision,@expiry_minute;
 DECLARE @decision int=(SELECT GuildRejoinOutcome FROM @result);
 IF @decision NOT IN(1,3) OR @decision IS NULL
 BEGIN SELECT 0 AS GuildRejoinOutcome; RETURN; END;
 -- Both accepted and rejected outcomes commit with the selected native U1
 -- and revision advance. SQL failure rolls back receipt, reset and inventory.
 INSERT dbo.GUILD_REJOIN_RECEIPT_V2 VALUES(@owner,@server,@revision,@save_id,@expiry_minute,@item_slot,@item_serial,@item_count,@decision);
 SELECT @decision AS GuildRejoinOutcome;
END;
GO
IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.GUILD_REJOIN_DECIDE_V2','P'))<>8
 THROW 51882,'Guild Rejoin V2 signature mismatch',1;
SELECT DB_NAME() AS database_name,'PASS Guild Rejoin conditional decision installed' AS result;
