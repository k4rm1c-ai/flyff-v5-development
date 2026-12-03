-- Original-only schema migration; apply after verified backup and clone replay.
:ON ERROR EXIT
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
SET NOCOUNT ON;
IF DB_NAME()<>'CHARACTER_01_DBF' OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName'))<>'CIFRAPORTDEV'
 THROW 51900,'PK FVS2 Original migration requires CHARACTER_01_DBF',1;
IF OBJECT_ID('dbo.EXP_BOX_STATE_V1','U') IS NULL OR
   OBJECT_ID('dbo.CHARACTER_TBL','U') IS NULL OR
   OBJECT_ID('dbo.ITEM_SOCKET_V2_TBL','U') IS NULL
 THROW 51901,'PK FVS2 candidate prerequisites missing',1;
GO
-- One revision authority: EXP_BOX_STATE_V1. This table only records the
-- durable ground item and exact claim identities. U1, socket rewrite and
-- EXP revision advance must occur in the caller's same SQL transaction.
IF OBJECT_ID('dbo.PK_GROUND_FVS2_V1','U') IS NULL
CREATE TABLE dbo.PK_GROUND_FVS2_V1(
 event_id uniqueidentifier NOT NULL PRIMARY KEY,
 owner_player_id int NOT NULL,
 owner_revision_before bigint NOT NULL,
 item_id int NOT NULL,
 item_serial bigint NOT NULL,
 payload_version tinyint NOT NULL,
 item_payload varbinary(max) NOT NULL,
 payload_sha256 binary(32) NOT NULL,
 owner_snapshot_sha256 binary(32) NOT NULL,
 socket_count tinyint NOT NULL,
 card0 int NOT NULL,card1 int NOT NULL,card2 int NOT NULL,card3 int NOT NULL,
 card4 int NOT NULL,card5 int NOT NULL,card6 int NOT NULL,card7 int NOT NULL,
 world_id int NOT NULL,world_layer int NOT NULL,
 pos_x real NOT NULL,pos_y real NOT NULL,pos_z real NOT NULL,
 expires_utc datetime2(3) NOT NULL,
 state tinyint NOT NULL CONSTRAINT CK_PK_FVS2_STATE CHECK(state IN (1,2)),
 claim_id uniqueidentifier NULL,claimant_player_id int NULL,
 claimant_revision_before bigint NULL,claim_snapshot_sha256 binary(32) NULL,
 claimed_utc datetime2(3) NULL,
 CONSTRAINT CK_PK_FVS2_PAYLOAD CHECK(payload_version IN (1,2) AND DATALENGTH(item_payload) BETWEEN 1 AND 16384),
 CONSTRAINT CK_PK_FVS2_SOCKETS CHECK(socket_count<=CASE WHEN payload_version=2 THEN 8 ELSE 4 END),
 CONSTRAINT CK_PK_FVS2_CLAIM CHECK(
  (state=1 AND claim_id IS NULL AND claimant_player_id IS NULL AND claimant_revision_before IS NULL AND claim_snapshot_sha256 IS NULL AND claimed_utc IS NULL) OR
  (state=2 AND claim_id IS NOT NULL AND claimant_player_id IS NOT NULL AND claimant_revision_before IS NOT NULL AND claim_snapshot_sha256 IS NOT NULL AND claimed_utc IS NOT NULL))
);
GO
IF NOT EXISTS(SELECT 1 FROM sys.indexes WHERE object_id=OBJECT_ID('dbo.PK_GROUND_FVS2_V1') AND name='UX_PK_FVS2_CLAIM_ID')
 CREATE UNIQUE INDEX UX_PK_FVS2_CLAIM_ID ON dbo.PK_GROUND_FVS2_V1(claim_id) WHERE claim_id IS NOT NULL;
GO
CREATE OR ALTER PROCEDURE dbo.PK_FVS2_DROP_STAGE_V1
 @event uniqueidentifier,@owner int,@revision bigint,@item int,@serial bigint,
 @payload_version tinyint,@payload varbinary(max),@snapshot_hash binary(32),
 @sockets tinyint,@card0 int,@card1 int,@card2 int,@card3 int,
 @card4 int,@card5 int,@card6 int,@card7 int,
 @world int,@layer int,@x real,@y real,@z real,@expires datetime2(3)
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @event IS NULL OR @owner<=0 OR @revision<0 OR
    @item<=0 OR @serial<0 OR @payload IS NULL OR DATALENGTH(@payload) NOT BETWEEN 1 AND 16384 OR
    @payload_version NOT IN (1,2) OR @sockets>CASE WHEN @payload_version=2 THEN 8 ELSE 4 END OR
    @world<=0 OR @layer<0 OR @expires<=SYSUTCDATETIME() OR
    @expires>DATEADD(MINUTE,10,SYSUTCDATETIME()) OR @snapshot_hash IS NULL OR
    @card0 NOT BETWEEN 0 AND 65535 OR @card1 NOT BETWEEN 0 AND 65535 OR
    @card2 NOT BETWEEN 0 AND 65535 OR @card3 NOT BETWEEN 0 AND 65535 OR
    @card4 NOT BETWEEN 0 AND 65535 OR @card5 NOT BETWEEN 0 AND 65535 OR
    @card6 NOT BETWEEN 0 AND 65535 OR @card7 NOT BETWEEN 0 AND 65535
 BEGIN SELECT 3 AS PkOutcome; RETURN; END;
 DECLARE @hash binary(32)=HASHBYTES('SHA2_256',@payload),@actual bigint;
 SELECT @actual=revision FROM dbo.EXP_BOX_STATE_V1 WITH(UPDLOCK,HOLDLOCK) WHERE owner_player_id=@owner;
 IF EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WITH(UPDLOCK,HOLDLOCK) WHERE event_id=@event)
 BEGIN
  SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1
   WHERE event_id=@event AND owner_player_id=@owner AND owner_revision_before=@revision
    AND item_id=@item AND item_serial=@serial AND payload_version=@payload_version
    AND payload_sha256=@hash AND item_payload=@payload AND owner_snapshot_sha256=@snapshot_hash
    AND socket_count=@sockets AND card0=@card0 AND card1=@card1 AND card2=@card2 AND card3=@card3
    AND card4=@card4 AND card5=@card5 AND card6=@card6 AND card7=@card7
    AND world_id=@world AND world_layer=@layer AND pos_x=@x AND pos_y=@y AND pos_z=@z
    AND expires_utc=@expires AND state IN(1,2)) AND @actual>=@revision+1
   THEN 2 ELSE 3 END AS PkOutcome;RETURN;
 END;
 IF @actual<>@revision BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 INSERT dbo.PK_GROUND_FVS2_V1 VALUES
 (@event,@owner,@revision,@item,@serial,@payload_version,@payload,@hash,@snapshot_hash,
  @sockets,@card0,@card1,@card2,@card3,@card4,@card5,@card6,@card7,
  @world,@layer,@x,@y,@z,@expires,1,NULL,NULL,NULL,NULL,NULL);
 SELECT 1 AS PkOutcome;
END;
GO
CREATE OR ALTER PROCEDURE dbo.PK_FVS2_CLAIM_STAGE_V1
 @event uniqueidentifier,@claim uniqueidentifier,@claimant int,@revision bigint,
 @payload_hash binary(32),@snapshot_hash binary(32)
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @event IS NULL OR @claim IS NULL OR @claimant<=0 OR
    @revision<0 OR @payload_hash IS NULL OR @snapshot_hash IS NULL
 BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 DECLARE @actual bigint,@state tinyint,@owner int;
 SELECT @actual=revision FROM dbo.EXP_BOX_STATE_V1 WITH(UPDLOCK,HOLDLOCK) WHERE owner_player_id=@claimant;
 SELECT @state=state,@owner=owner_player_id FROM dbo.PK_GROUND_FVS2_V1 WITH(UPDLOCK,HOLDLOCK) WHERE event_id=@event;
 IF @owner<>@claimant OR @owner IS NULL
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
   AND payload_sha256=@payload_hash AND expires_utc>SYSUTCDATETIME();
 SELECT CASE WHEN @@ROWCOUNT=1 THEN 1 ELSE 3 END AS PkOutcome;
END;
GO
IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'))<>23 OR
   (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1'))<>6
 THROW 51902,'PK FVS2 candidate procedure signature mismatch',1;
