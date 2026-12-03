-- Isolated design candidate. Execute only in a disposable/restored character database.
-- Procedures require the caller's transaction; the DB save worker must keep U1,
-- socket side-row rewrite and PK_REVISION_ADVANCE_V1 in that same transaction.
CREATE TABLE dbo.PK_PLAYER_REVISION_V1 (
 player_id BIGINT NOT NULL PRIMARY KEY,
 revision BIGINT NOT NULL CONSTRAINT CK_PK_PLAYER_REV_NONNEG CHECK (revision>=0)
);
GO
CREATE TABLE dbo.PK_GROUND_EVENT_V1 (
 event_id UNIQUEIDENTIFIER NOT NULL PRIMARY KEY,
 owner_player_id BIGINT NOT NULL,
 source_revision BIGINT NOT NULL,
 item_id BIGINT NOT NULL,
 item_serial BIGINT NOT NULL,
 payload_version TINYINT NOT NULL,
 item_payload VARBINARY(MAX) NOT NULL,
 payload_sha256 BINARY(32) NOT NULL,
 owner_snapshot_sha256 BINARY(32) NOT NULL,
 socket_count TINYINT NOT NULL,
 card0 INT NOT NULL, card1 INT NOT NULL, card2 INT NOT NULL, card3 INT NOT NULL,
 card4 INT NOT NULL, card5 INT NOT NULL, card6 INT NOT NULL, card7 INT NOT NULL,
 world_id BIGINT NOT NULL,
 world_layer INT NOT NULL,
 pos_x REAL NOT NULL, pos_y REAL NOT NULL, pos_z REAL NOT NULL,
 rights_kind TINYINT NOT NULL, -- 0 = public PK drop
 created_utc DATETIME2(3) NOT NULL,
 expires_utc DATETIME2(3) NOT NULL,
 state TINYINT NOT NULL, -- 1 active, 2 claimed, 3 expired
 claim_id UNIQUEIDENTIFIER NULL,
 claim_snapshot_sha256 BINARY(32) NULL,
 claimant_player_id BIGINT NULL,
 claim_revision BIGINT NULL,
 claimed_utc DATETIME2(3) NULL,
 CONSTRAINT CK_PK_GROUND_STATE CHECK (state IN (1,2,3)),
 CONSTRAINT CK_PK_GROUND_PAYLOAD CHECK (payload_version IN (1,2) AND DATALENGTH(item_payload) BETWEEN 1 AND 16384),
 CONSTRAINT CK_PK_GROUND_SOCKET CHECK (socket_count BETWEEN 0 AND 8 AND (payload_version=2 OR socket_count<=4) AND card0 BETWEEN 0 AND 65535 AND card1 BETWEEN 0 AND 65535 AND card2 BETWEEN 0 AND 65535 AND card3 BETWEEN 0 AND 65535 AND card4 BETWEEN 0 AND 65535 AND card5 BETWEEN 0 AND 65535 AND card6 BETWEEN 0 AND 65535 AND card7 BETWEEN 0 AND 65535),
 CONSTRAINT CK_PK_GROUND_TIME CHECK (expires_utc>created_utc),
 CONSTRAINT CK_PK_GROUND_CLAIM CHECK ((state=2 AND claim_snapshot_sha256 IS NOT NULL AND claim_id IS NOT NULL AND claimant_player_id IS NOT NULL AND claim_revision IS NOT NULL AND claimed_utc IS NOT NULL) OR (state IN (1,3) AND claim_snapshot_sha256 IS NULL AND claim_id IS NULL AND claimant_player_id IS NULL AND claim_revision IS NULL AND claimed_utc IS NULL))
);
GO
CREATE UNIQUE INDEX UX_PK_GROUND_CLAIM_ID ON dbo.PK_GROUND_EVENT_V1(claim_id) WHERE claim_id IS NOT NULL;
CREATE INDEX IX_PK_GROUND_RECOVERY ON dbo.PK_GROUND_EVENT_V1(state,expires_utc);
GO
CREATE PROCEDURE dbo.PK_SAVE_GUARD_V1 @player BIGINT,@expected BIGINT AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @player<=0 OR @expected<0 BEGIN SELECT 0 AS outcome; RETURN; END;
 DECLARE @actual BIGINT;
 SELECT @actual=revision FROM dbo.PK_PLAYER_REVISION_V1 WITH (UPDLOCK,HOLDLOCK) WHERE player_id=@player;
 IF @actual IS NULL AND @expected=0
 BEGIN
  INSERT dbo.PK_PLAYER_REVISION_V1(player_id,revision) VALUES(@player,0);
  SET @actual=0;
 END;
 SELECT CASE WHEN @actual=@expected THEN 1 ELSE 3 END AS outcome;
END;
GO
CREATE PROCEDURE dbo.PK_REVISION_ADVANCE_V1 @player BIGINT,@expected BIGINT AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 BEGIN SELECT 0 AS outcome; RETURN; END;
 UPDATE dbo.PK_PLAYER_REVISION_V1 SET revision=revision+1 WHERE player_id=@player AND revision=@expected;
 SELECT CASE WHEN @@ROWCOUNT=1 THEN 1 ELSE 3 END AS outcome;
END;
GO
CREATE PROCEDURE dbo.PK_DROP_STAGE_V1
 @event UNIQUEIDENTIFIER,@owner BIGINT,@expected BIGINT,@item_id BIGINT,@item_serial BIGINT,
 @payload_version TINYINT,@payload VARBINARY(MAX),@socket_count TINYINT,@card0 INT,@card1 INT,@card2 INT,@card3 INT,@card4 INT,@card5 INT,@card6 INT,@card7 INT,
 @world BIGINT,@layer INT,@x REAL,@y REAL,@z REAL,@created DATETIME2(3),@expires DATETIME2(3),@owner_snapshot_hash BINARY(32)
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @event IS NULL OR @owner<=0 OR @expected<0 OR @item_id<=0 OR @item_serial<0 OR
    @owner_snapshot_hash IS NULL OR @payload IS NULL OR DATALENGTH(@payload) NOT BETWEEN 1 AND 16384 OR @payload_version NOT IN (1,2) OR @socket_count>8 OR (@payload_version=1 AND @socket_count>4) OR
    @card0 NOT BETWEEN 0 AND 65535 OR @card1 NOT BETWEEN 0 AND 65535 OR
    @card2 NOT BETWEEN 0 AND 65535 OR @card3 NOT BETWEEN 0 AND 65535 OR
    @card4 NOT BETWEEN 0 AND 65535 OR @card5 NOT BETWEEN 0 AND 65535 OR @card6 NOT BETWEEN 0 AND 65535 OR @card7 NOT BETWEEN 0 AND 65535 OR
    @expires<=@created OR @expires<=SYSUTCDATETIME() OR @created>DATEADD(SECOND,30,SYSUTCDATETIME()) OR DATEDIFF(SECOND,@created,@expires)>600 BEGIN SELECT 0 AS outcome; RETURN; END;
 DECLARE @hash BINARY(32)=HASHBYTES('SHA2_256',@payload);
 DECLARE @old_state TINYINT;
 SELECT @old_state=state FROM dbo.PK_GROUND_EVENT_V1 WITH (UPDLOCK,HOLDLOCK) WHERE event_id=@event;
 IF @old_state IS NOT NULL
 BEGIN
  SELECT CASE WHEN EXISTS (
   SELECT 1 FROM dbo.PK_GROUND_EVENT_V1 WHERE event_id=@event AND owner_player_id=@owner AND source_revision=@expected
    AND item_id=@item_id AND item_serial=@item_serial AND payload_version=@payload_version AND payload_sha256=@hash
    AND item_payload=@payload AND owner_snapshot_sha256=@owner_snapshot_hash AND socket_count=@socket_count AND card0=@card0 AND card1=@card1 AND card2=@card2 AND card3=@card3
    AND card4=@card4 AND card5=@card5 AND card6=@card6 AND card7=@card7 AND world_id=@world AND world_layer=@layer
    AND pos_x=@x AND pos_y=@y AND pos_z=@z AND created_utc=@created AND expires_utc=@expires
  ) THEN CASE WHEN @old_state=1 THEN 2 ELSE 4 END ELSE 3 END AS outcome;
  RETURN;
 END;
 DECLARE @revision BIGINT;
 SELECT @revision=revision FROM dbo.PK_PLAYER_REVISION_V1 WITH (UPDLOCK,HOLDLOCK) WHERE player_id=@owner;
 IF @revision IS NULL AND @expected=0
 BEGIN INSERT dbo.PK_PLAYER_REVISION_V1(player_id,revision) VALUES(@owner,0); SET @revision=0; END;
 IF @revision IS NULL OR @revision<>@expected BEGIN SELECT 3 AS outcome; RETURN; END;
 INSERT dbo.PK_GROUND_EVENT_V1(event_id,owner_player_id,source_revision,item_id,item_serial,payload_version,item_payload,payload_sha256,owner_snapshot_sha256,
 socket_count,card0,card1,card2,card3,card4,card5,card6,card7,world_id,world_layer,pos_x,pos_y,pos_z,rights_kind,created_utc,expires_utc,state)
 VALUES(@event,@owner,@expected,@item_id,@item_serial,@payload_version,@payload,@hash,@owner_snapshot_hash,@socket_count,@card0,@card1,@card2,@card3,@card4,@card5,@card6,@card7,
 @world,@layer,@x,@y,@z,0,@created,@expires,1);
 SELECT 1 AS outcome;
END;
GO
CREATE PROCEDURE dbo.PK_CLAIM_STAGE_V1
 @event UNIQUEIDENTIFIER,@claim UNIQUEIDENTIFIER,@claimant BIGINT,@expected BIGINT,@payload_hash BINARY(32),@claim_snapshot_hash BINARY(32)
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @event IS NULL OR @claim IS NULL OR @claimant<=0 OR @expected<0 OR @payload_hash IS NULL OR @claim_snapshot_hash IS NULL
 BEGIN SELECT 0 AS outcome; RETURN; END;
 DECLARE @now DATETIME2(3)=SYSUTCDATETIME();
 DECLARE @state TINYINT,@expires DATETIME2(3),@old_claim UNIQUEIDENTIFIER,@old_claimant BIGINT,@old_revision BIGINT,@hash BINARY(32),@old_snapshot BINARY(32);
 SELECT @state=state,@expires=expires_utc,@old_claim=claim_id,@old_claimant=claimant_player_id,
        @old_revision=claim_revision,@hash=payload_sha256,@old_snapshot=claim_snapshot_sha256
 FROM dbo.PK_GROUND_EVENT_V1 WITH (UPDLOCK,HOLDLOCK) WHERE event_id=@event;
 IF @state=2
 BEGIN SELECT CASE WHEN @old_claim=@claim AND @old_claimant=@claimant AND @old_revision=@expected AND @hash=@payload_hash AND @old_snapshot=@claim_snapshot_hash THEN 2 ELSE 3 END AS outcome; RETURN; END;
 IF @state IS NULL OR @state<>1 OR @expires<=@now OR @hash<>@payload_hash BEGIN SELECT 3 AS outcome; RETURN; END;
 DECLARE @revision BIGINT;
 SELECT @revision=revision FROM dbo.PK_PLAYER_REVISION_V1 WITH (UPDLOCK,HOLDLOCK) WHERE player_id=@claimant;
 IF @revision IS NULL AND @expected=0
 BEGIN INSERT dbo.PK_PLAYER_REVISION_V1(player_id,revision) VALUES(@claimant,0); SET @revision=0; END;
 IF @revision IS NULL OR @revision<>@expected BEGIN SELECT 3 AS outcome; RETURN; END;
 UPDATE dbo.PK_GROUND_EVENT_V1 SET state=2,claim_id=@claim,claim_snapshot_sha256=@claim_snapshot_hash,claimant_player_id=@claimant,claim_revision=@expected,claimed_utc=@now WHERE event_id=@event AND state=1;
 SELECT CASE WHEN @@ROWCOUNT=1 THEN 1 ELSE 3 END AS outcome;
END;
GO
CREATE PROCEDURE dbo.PK_EXPIRE_V1 AS
BEGIN
 SET NOCOUNT ON;
 UPDATE dbo.PK_GROUND_EVENT_V1 SET state=3 WHERE state=1 AND expires_utc<=SYSUTCDATETIME();
 SELECT @@ROWCOUNT AS expired_count;
END;
GO
CREATE PROCEDURE dbo.PK_RECOVER_V1 AS
BEGIN
 SET NOCOUNT ON;
 -- Nine rows let the caller detect overflow without sending a partial world.
 -- Six 6000-character chunks avoid the legacy 12000-byte ODBC text limit.
 SELECT TOP (9)
  CONVERT(VARCHAR(36),event_id) AS event_id,
  owner_player_id,source_revision,item_id,item_serial,payload_version,
  DATALENGTH(item_payload) AS payload_len,
  SUBSTRING(CONVERT(VARCHAR(MAX),item_payload,2),1,6000) AS payload0,
  SUBSTRING(CONVERT(VARCHAR(MAX),item_payload,2),6001,6000) AS payload1,
  SUBSTRING(CONVERT(VARCHAR(MAX),item_payload,2),12001,6000) AS payload2,
  SUBSTRING(CONVERT(VARCHAR(MAX),item_payload,2),18001,6000) AS payload3,
  SUBSTRING(CONVERT(VARCHAR(MAX),item_payload,2),24001,6000) AS payload4,
  SUBSTRING(CONVERT(VARCHAR(MAX),item_payload,2),30001,6000) AS payload5,
  CONVERT(VARCHAR(64),payload_sha256,2) AS payload_hash,
  socket_count,card0,card1,card2,card3,card4,card5,card6,card7,
  world_id,world_layer,pos_x,pos_y,pos_z,rights_kind,
  DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'19700101',112),created_utc) AS created_ms,
  DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'19700101',112),expires_utc) AS expires_ms
 FROM dbo.PK_GROUND_EVENT_V1
 WHERE state=1 AND expires_utc>SYSUTCDATETIME()
 ORDER BY created_utc,event_id;
END;
GO









