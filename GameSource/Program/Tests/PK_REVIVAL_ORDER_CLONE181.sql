:ON ERROR EXIT
SET XACT_ABORT ON;
SET NOCOUNT ON;
IF DB_NAME()<>'FV5ORIG_MIGRATION_QA' OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName'))<>'CIFRAPORTDEV'
 THROW 51996,'PK revival fixture requires disposable clone',1;
IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1
              WHERE owner_player_id=1 AND revision=0 AND exp_value=0) OR
   NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL
              WHERE m_idPlayer=1 AND m_nExp1=0)
 THROW 51997,'PK revival fixture baseline changed',1;
DECLARE @result table(outcome int);
DECLARE @event uniqueidentifier='20000000-0000-0000-0000-000000000001',
        @expires datetime2(3)=DATEADD(MINUTE,5,SYSUTCDATETIME());
BEGIN TRANSACTION;
-- The net change from original baseline 0 to post-death 90 is positive.
-- A death tag alone cannot represent this; two ordered saves do.
UPDATE dbo.CHARACTER_TBL SET m_nExp1=100 WHERE m_idPlayer=1;
INSERT @result EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 1,0,0,100;
IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 51998,'Gain stage failed',1;
DELETE @result;
UPDATE dbo.CHARACTER_TBL SET m_nExp1=90 WHERE m_idPlayer=1;
INSERT @result EXEC dbo.EXP_BOX_APPLY_V2 1,2,1,1,100,90,3,1,0,1.0,2.0,3.0;
IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 51999,'Death stage failed',1;
DELETE @result;
-- Any EXP earned after revival is included in the later item transaction.
UPDATE dbo.CHARACTER_TBL SET m_nExp1=95 WHERE m_idPlayer=1;
INSERT @result EXEC dbo.PK_FVS2_DROP_STAGE_V1 @event,1,2,90001,12345,2,0x010203,
 0x0101010101010101010101010101010101010101010101010101010101010101,
 8,1,2,3,4,5,6,7,8,1,0,1.0,2.0,3.0,@expires;
IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 52000,'Item drop stage failed',1;
DELETE @result;
INSERT @result EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 1,2,90,95;
IF (SELECT TOP 1 outcome FROM @result)<>1 THROW 52001,'Item drop revision failed',1;
IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1
              WHERE owner_player_id=1 AND event_id=2 AND amount=3) OR
   NOT EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1
              WHERE owner_player_id=1 AND event_id=@event AND state=1) OR
   NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1
              WHERE owner_player_id=1 AND revision=3 AND exp_value=95)
 THROW 52002,'Combined final state mismatch',1;
ROLLBACK TRANSACTION;
IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1
              WHERE owner_player_id=1 AND revision=0 AND exp_value=0) OR
   EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WHERE event_id=@event)
 THROW 52003,'Fixture rollback failed',1;
PRINT 'PK_REVIVAL_ORDER_CLONE181 PASS';
