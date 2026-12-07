-- Source candidate only: supersedes the unapplied PK SET-options-only repair.
-- Preserve original durable admission/expiry, never extend a drop's lifetime.
-- Requires separate SQL acceptance before production/Alpha deployment.
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
SET ANSI_WARNINGS ON;
SET ANSI_PADDING ON;
SET ARITHABORT ON;
SET CONCAT_NULL_YIELDS_NULL ON;
SET NUMERIC_ROUNDABORT OFF;
SET XACT_ABORT ON;
IF DB_NAME()<>'CHARACTER_01_DBF' OR CONVERT(varchar(128),SERVERPROPERTY('InstanceName'))<>'CIFRAPORTDEV'
 THROW 51976,'PK admission-time repair requires Original database',1;
IF COL_LENGTH('dbo.PK_GROUND_FVS2_V1','card9') IS NULL
 OR (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'))<>25
 OR (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1'))<>6
 THROW 51977,'PK V3 stage signatures required',1;
-- Exact installed procedure preimages were inspected read-only before authoring.
IF NOT EXISTS(SELECT 1 FROM sys.sql_modules WHERE object_id=OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1')
 AND HASHBYTES('SHA2_256',definition)=0x321A8CEB6D1A314119E624E673CC403670220840AAACA3A784340C73E5537675)
 OR NOT EXISTS(SELECT 1 FROM sys.sql_modules WHERE object_id=OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1')
 AND HASHBYTES('SHA2_256',definition)=0xE51EEBB236A4E1C1C89BC9E18916019BD11DE66711FB509686E99C0AA1D1C310)
 THROW 51978,'Unexpected PK stage procedure definition; review before alteration',1;
BEGIN TRANSACTION;
EXEC(N'ALTER PROCEDURE dbo.PK_FVS2_DROP_STAGE_V1
 @event uniqueidentifier,@owner int,@revision bigint,@item int,@serial bigint,
 @payload_version tinyint,@payload varbinary(max),@snapshot_hash binary(32),
 @sockets tinyint,@card0 int,@card1 int,@card2 int,@card3 int,
 @card4 int,@card5 int,@card6 int,@card7 int,
 @world int,@layer int,@x real,@y real,@z real,@expires datetime2(3),
 @card8 int=0,@card9 int=0,@admitted_filetime_ms bigint=NULL
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @now_ms bigint=DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),''16010101'',112),SYSUTCDATETIME());
 DECLARE @admitted bigint=ISNULL(@admitted_filetime_ms,@now_ms);
 DECLARE @expiry_ms bigint=DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),''16010101'',112),@expires);
 IF @admitted<11644473600000 OR @admitted>@now_ms
 BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 IF @@TRANCOUNT=0 OR @expiry_ms IS NULL OR @event IS NULL OR @owner IS NULL OR @owner<=0 OR @revision IS NULL OR @revision<0 OR @revision>=9223372036854775807 OR
    @item<=0 OR @serial<0 OR @payload IS NULL OR DATALENGTH(@payload) NOT BETWEEN 1 AND 16384 OR
    @payload_version NOT IN (1,2,3) OR @sockets>CASE WHEN @payload_version=3 THEN 10 WHEN @payload_version=2 THEN 8 ELSE 4 END OR
    @world<=0 OR @layer<0 OR @expiry_ms<=@admitted OR
    @expiry_ms>@admitted+600000 OR @snapshot_hash IS NULL OR
    @card0 NOT BETWEEN 0 AND 65535 OR @card1 NOT BETWEEN 0 AND 65535 OR
    @card2 NOT BETWEEN 0 AND 65535 OR @card3 NOT BETWEEN 0 AND 65535 OR
    @card4 NOT BETWEEN 0 AND 65535 OR @card5 NOT BETWEEN 0 AND 65535 OR
    @card6 NOT BETWEEN 0 AND 65535 OR @card7 NOT BETWEEN 0 AND 65535 OR
    @card8 IS NULL OR @card9 IS NULL OR @card8 NOT BETWEEN 0 AND 65535 OR @card9 NOT BETWEEN 0 AND 65535 OR
    (@sockets<1 AND @card0<>0) OR (@sockets<2 AND @card1<>0) OR (@sockets<3 AND @card2<>0) OR
    (@sockets<4 AND @card3<>0) OR (@sockets<5 AND @card4<>0) OR (@sockets<6 AND @card5<>0) OR
    (@sockets<7 AND @card6<>0) OR (@sockets<8 AND @card7<>0) OR (@sockets<9 AND @card8<>0) OR (@sockets<10 AND @card9<>0)
 BEGIN SELECT 3 AS PkOutcome; RETURN; END;
 DECLARE @hash binary(32)=HASHBYTES(''SHA2_256'',@payload),@actual bigint;
 SELECT @actual=revision FROM dbo.EXP_BOX_STATE_V1 WITH(UPDLOCK,HOLDLOCK) WHERE owner_player_id=@owner;
 IF EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WITH(UPDLOCK,HOLDLOCK) WHERE event_id=@event)
 BEGIN
  SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1
   WHERE event_id=@event AND owner_player_id=@owner AND owner_revision_before=@revision
    AND item_id=@item AND item_serial=@serial AND payload_version=@payload_version
    AND payload_sha256=@hash AND item_payload=@payload AND owner_snapshot_sha256=@snapshot_hash
    AND socket_count=@sockets AND card0=@card0 AND card1=@card1 AND card2=@card2 AND card3=@card3
    AND card4=@card4 AND card5=@card5 AND card6=@card6 AND card7=@card7
    AND card8=@card8 AND card9=@card9
    AND world_id=@world AND world_layer=@layer AND pos_x=@x AND pos_y=@y AND pos_z=@z
    AND expires_utc=@expires AND state IN(1,2)) AND @actual>=@revision+1
   THEN 2 ELSE 3 END AS PkOutcome;RETURN;
 END;
 IF @actual IS NULL OR @actual<>@revision BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 INSERT dbo.PK_GROUND_FVS2_V1
 (event_id,owner_player_id,owner_revision_before,item_id,item_serial,payload_version,item_payload,payload_sha256,owner_snapshot_sha256,
  socket_count,card0,card1,card2,card3,card4,card5,card6,card7,card8,card9,world_id,world_layer,pos_x,pos_y,pos_z,expires_utc,state)
 VALUES(@event,@owner,@revision,@item,@serial,@payload_version,@payload,@hash,@snapshot_hash,
  @sockets,@card0,@card1,@card2,@card3,@card4,@card5,@card6,@card7,@card8,@card9,
  @world,@layer,@x,@y,@z,@expires,1);
 SELECT 1 AS PkOutcome;
END;');
EXEC(N'ALTER PROCEDURE dbo.PK_FVS2_CLAIM_STAGE_V1
 @event uniqueidentifier,@claim uniqueidentifier,@claimant int,@revision bigint,
 @payload_hash binary(32),@snapshot_hash binary(32),@admitted_filetime_ms bigint=NULL
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @now_ms bigint=DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),''16010101'',112),SYSUTCDATETIME());
 DECLARE @admitted bigint=ISNULL(@admitted_filetime_ms,@now_ms);
 IF @admitted<11644473600000 OR @admitted>@now_ms
 BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 IF @@TRANCOUNT=0 OR @event IS NULL OR @claim IS NULL OR @claimant IS NULL OR @claimant<=0 OR
    @revision IS NULL OR @revision<0 OR @revision>=9223372036854775807 OR @payload_hash IS NULL OR @snapshot_hash IS NULL
 BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 DECLARE @actual bigint,@state tinyint,@owner int;
 SELECT @actual=revision FROM dbo.EXP_BOX_STATE_V1 WITH(UPDLOCK,HOLDLOCK) WHERE owner_player_id=@claimant;
 SELECT @state=state,@owner=owner_player_id FROM dbo.PK_GROUND_FVS2_V1 WITH(UPDLOCK,HOLDLOCK) WHERE event_id=@event;
 IF @owner IS NULL OR @actual IS NULL
 BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 IF @state=2
 BEGIN
  SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE event_id=@event
    AND claim_id=@claim AND claimant_player_id=@claimant AND claimant_revision_before=@revision
    AND payload_sha256=@payload_hash AND claim_snapshot_sha256=@snapshot_hash)
    AND @actual>=@revision+1 THEN 2 ELSE 3 END AS PkOutcome;RETURN;
 END;
 IF @state<>1 OR @actual<>@revision OR EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE claim_id=@claim)
 BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 UPDATE dbo.PK_GROUND_FVS2_V1 SET state=2,claim_id=@claim,claimant_player_id=@claimant,
  claimant_revision_before=@revision,claim_snapshot_sha256=@snapshot_hash,
  claimed_utc=SYSUTCDATETIME() WHERE event_id=@event AND state=1
   AND payload_sha256=@payload_hash
   AND DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),''16010101'',112),expires_utc)>@admitted
   AND DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),''16010101'',112),expires_utc)<=@admitted+600000;
 SELECT CASE WHEN @@ROWCOUNT=1 THEN 1 ELSE 3 END AS PkOutcome;
END;');
IF (SELECT COUNT(*) FROM sys.sql_modules WHERE object_id IN(
 OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'),OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1'))
 AND uses_quoted_identifier=1 AND uses_ansi_nulls=1)<>2
 OR (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'))<>26
 OR (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1'))<>7
 THROW 51979,'PK admission-time schema verification failed',1;
COMMIT TRANSACTION;
