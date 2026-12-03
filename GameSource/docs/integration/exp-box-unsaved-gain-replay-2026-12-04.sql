:ON ERROR EXIT
SET NOCOUNT ON;
IF DB_NAME() <> 'FV5ORIG_MIGRATION_QA' OR CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) <> 'CIFRAPORTDEV'
 THROW 51830,'wrong disposable clone target',1;
IF EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1) OR
   EXISTS(SELECT 1 FROM dbo.EXP_BOX_APPLIED_V1 WHERE owner_player_id=1) OR
   NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=1 AND revision=0 AND exp_value=0) OR
   NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000001' AND m_nExp1=0)
 THROW 51831,'clone baseline is not pristine',1;
DECLARE @r TABLE(outcome int);
BEGIN TRAN;
 UPDATE dbo.CHARACTER_TBL SET m_nExp1=1000 WHERE m_idPlayer='000001';
 UPDATE dbo.EXP_BOX_STATE_V1 SET revision=10,exp_value=1000 WHERE owner_player_id=1;
 -- The player earned 50 EXP since the last SQL receipt. The first ordinary
 -- immutable save stores the pre-death value, without a death box event.
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,10,1000,1050;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51832,'pre-death fence rejected',1;
 DELETE FROM @r;
 UPDATE dbo.CHARACTER_TBL SET m_nExp1=1050 WHERE m_idPlayer='000001';
 INSERT @r EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 1,10,1000,1050;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51833,'pre-death advance rejected',1;
 IF EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1)
  THROW 51834,'ordinary save created a box',1;
 DELETE FROM @r;
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,10,1000,1050;
 IF (SELECT TOP 1 outcome FROM @r)<>2 THROW 51835,'pre-death replay not duplicate',1;
 -- Revival lost 20 EXP. Only 30 percent of that loss goes into the box.
 DELETE FROM @r;
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,11,1050,1030;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51836,'death guard rejected',1;
 DELETE FROM @r;
 UPDATE dbo.CHARACTER_TBL SET m_nExp1=1030 WHERE m_idPlayer='000001';
 INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 1,12,1,11,1050,1030,6,1,0,10,20,30;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51837,'death event rejected',1;
 IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1 AND event_id=12 AND amount=6 AND claimed=0)
  THROW 51838,'wrong box amount',1;
 DELETE FROM @r;
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,11,1050,1030;
 IF (SELECT TOP 1 outcome FROM @r)<>2 THROW 51839,'death replay not duplicate',1;
ROLLBACK TRAN;
IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000001' AND m_nExp1=0) OR
   NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=1 AND revision=0 AND exp_value=0) OR
   EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1) OR
   EXISTS(SELECT 1 FROM dbo.EXP_BOX_APPLIED_V1 WHERE owner_player_id=1)
 THROW 51840,'rollback did not restore clone baseline',1;
SELECT 'PASS pre-death earned EXP save, exact loss box, both replays, rollback' AS result;
