:ON ERROR EXIT
SET XACT_ABORT ON;
SET NOCOUNT ON;
IF DB_NAME()<>'FV5ORIG_MIGRATION_QA' OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName'))<>'CIFRAPORTDEV'
 THROW 51980,'PK replay fixture requires disposable clone',1;
IF OBJECT_ID('dbo.PK_GROUND_FVS2_V1','U') IS NULL OR
   OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1','P') IS NULL OR
   OBJECT_ID('dbo.PK_FVS2_CLAIM_STAGE_V1','P') IS NULL OR
   OBJECT_ID('dbo.ITEM_SOCKET_V2_TBL','U') IS NULL
 THROW 51981,'PK replay fixture schema missing',1;
IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=1 AND revision=0 AND exp_value=0) OR
   NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer=1 AND m_nExp1=0)
 THROW 51982,'PK replay fixture owner baseline changed',1;
DECLARE @event uniqueidentifier='11111111-2222-3333-4444-555555555555',
        @claim uniqueidentifier='aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee',
        @expires datetime2(3)=DATEADD(MINUTE,5,SYSUTCDATETIME()),
        @hash binary(32)=HASHBYTES('SHA2_256',0x010203);
DECLARE @result table(outcome int);
BEGIN TRANSACTION;
INSERT @result EXEC dbo.PK_FVS2_DROP_STAGE_V1 @event,1,0,90001,12345,2,0x010203,
 0x0101010101010101010101010101010101010101010101010101010101010101,
 8,1,2,3,4,5,6,7,8,1,0,1.0,2.0,3.0,@expires;
IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 51983,'Drop stage failed',1;
DELETE @result;
INSERT @result EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 1,0,0,0;
IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 51984,'Drop revision advance failed',1;
DELETE @result;
INSERT @result EXEC dbo.PK_FVS2_DROP_STAGE_V1 @event,1,0,90001,12345,2,0x010203,
 0x0101010101010101010101010101010101010101010101010101010101010101,
 8,1,2,3,4,5,6,7,8,1,0,1.0,2.0,3.0,@expires;
IF (SELECT TOP 1 outcome FROM @result)<>2 THROW 51985,'Duplicate drop not idempotent',1;
DELETE @result;
INSERT @result EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 @event,@claim,2,0,@hash,
 0x0202020202020202020202020202020202020202020202020202020202020202;
IF (SELECT TOP 1 outcome FROM @result)<>3 THROW 51986,'Nonowner claim accepted',1;
DELETE @result;
INSERT @result EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 @event,@claim,1,1,@hash,
 0x0202020202020202020202020202020202020202020202020202020202020202;
IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 51987,'Owner claim stage failed',1;
DELETE @result;
INSERT @result EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 1,1,0,0;
IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 51988,'Claim revision advance failed',1;
DELETE @result;
INSERT @result EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 @event,@claim,1,1,@hash,
 0x0202020202020202020202020202020202020202020202020202020202020202;
IF (SELECT TOP 1 outcome FROM @result)<>2 THROW 51989,'Duplicate claim not idempotent',1;
IF NOT EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE event_id=@event
    AND owner_player_id=1 AND socket_count=8 AND card7=8 AND state=2 AND claim_id=@claim)
 THROW 51991,'Claim/socket state mismatch',1;
-- More than one recovery packet: eight ordered rows followed by a ninth.
DECLARE @i int=1,@pageCursor uniqueidentifier,@pageOne int,@pageTwo int,@ev uniqueidentifier,
        @nextRevision bigint;
WHILE @i<=9
BEGIN
 SET @nextRevision=@i+1;
 SET @ev=CONVERT(uniqueidentifier,
    '10000000-0000-0000-0000-'+RIGHT('000000000000'+CONVERT(varchar(12),@i),12));
 DELETE @result;
 INSERT @result EXEC dbo.PK_FVS2_DROP_STAGE_V1 @ev,1,@nextRevision,90001,12345,2,0x010203,
  0x0101010101010101010101010101010101010101010101010101010101010101,
  8,1,2,3,4,5,6,7,8,1,0,1.0,2.0,3.0,@expires;
 IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 51993,'Paged drop stage failed',1;
 DELETE @result;
 INSERT @result EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 1,@nextRevision,0,0;
 IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 51994,'Paged drop advance failed',1;
 SET @i+=1;
END;
SELECT @pageOne=COUNT(*),@pageCursor=MAX(event_id) FROM
 (SELECT TOP (8) event_id FROM dbo.PK_GROUND_FVS2_V1
  WHERE owner_player_id=1 AND state=1 ORDER BY event_id) AS first_page;
SELECT @pageTwo=COUNT(*) FROM
 (SELECT TOP (8) event_id FROM dbo.PK_GROUND_FVS2_V1
  WHERE owner_player_id=1 AND state=1 AND event_id>@pageCursor
  ORDER BY event_id) AS second_page;
IF @pageOne<>8 OR @pageTwo<>1 THROW 51995,'Recovery pagination failed',1;
ROLLBACK TRANSACTION;
IF EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE event_id=@event) OR
   EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=1 AND revision<>0)
 THROW 51992,'Fixture rollback failed',1;
PRINT 'PK_FVS2_CLONE_REPLAY180 PASS';
