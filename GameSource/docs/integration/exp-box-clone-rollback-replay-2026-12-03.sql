:ON ERROR EXIT
SET NOCOUNT ON;
IF DB_NAME() <> 'FV5ORIG_MIGRATION_QA' OR CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) <> 'CIFRAPORTDEV'
 THROW 51800,'wrong disposable clone target',1;
IF EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1) OR
   EXISTS(SELECT 1 FROM dbo.EXP_BOX_APPLIED_V1 WHERE owner_player_id=1) OR
   NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=1 AND revision=0 AND exp_value=0) OR
   NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000001' AND m_nExp1=0)
 THROW 51801,'clone baseline is not the expected pristine state',1;
DECLARE @r TABLE(outcome int);
BEGIN TRAN;
 UPDATE dbo.CHARACTER_TBL SET m_nExp1=1000 WHERE m_idPlayer='000001';
 UPDATE dbo.EXP_BOX_STATE_V1 SET revision=10,exp_value=1000 WHERE owner_player_id=1;
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,10,1000,900;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51802,'death guard rejected',1;
 DELETE FROM @r;
 UPDATE dbo.CHARACTER_TBL SET m_nExp1=900 WHERE m_idPlayer='000001';
 INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 1,11,1,10,1000,900,30,1,0,10,20,30;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51803,'death event not committed',1;
 IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1 AND event_id=11 AND amount=30 AND claimed=0)
  THROW 51804,'death box row absent',1;
 DELETE FROM @r;
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,10,1000,900;
 IF (SELECT TOP 1 outcome FROM @r)<>2 THROW 51805,'death replay guard not duplicate',1;
 IF (SELECT COUNT(*) FROM dbo.EXP_BOX_APPLIED_V1 WHERE owner_player_id=1 AND event_id=11 AND operation=1 AND revision_after=11)<>1
  THROW 51806,'death replay identity missing',1;
 DELETE FROM @r;
 SAVE TRAN wrong_claim;
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,11,900,930;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51807,'claim guard rejected',1;
 DELETE FROM @r;
 UPDATE dbo.CHARACTER_TBL SET m_nExp1=930 WHERE m_idPlayer='000001';
 INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 1,12,2,11,900,930,30,1,0,10,20,30;
 IF (SELECT TOP 1 outcome FROM @r)<>3 THROW 51808,'wrong event claim accepted',1;
 ROLLBACK TRAN wrong_claim;
 IF (SELECT m_nExp1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000001')<>900 OR
    (SELECT claimed FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1)<>0
  THROW 51809,'wrong claim did not roll back',1;
 DELETE FROM @r;
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,11,900,930;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51810,'claim guard failed after rollback',1;
 DELETE FROM @r;
 UPDATE dbo.CHARACTER_TBL SET m_nExp1=930 WHERE m_idPlayer='000001';
 INSERT @r EXEC dbo.EXP_BOX_APPLY_V2 1,11,2,11,900,930,30,1,0,10,20,30;
 IF (SELECT TOP 1 outcome FROM @r)<>1 THROW 51811,'matching claim not committed',1;
 IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1 AND event_id=11 AND claimed=1)
  THROW 51812,'claim not marked',1;
 IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=1 AND revision=12 AND exp_value=930)
  THROW 51813,'claim state incorrect',1;
 DELETE FROM @r;
 INSERT @r EXEC dbo.EXP_BOX_SAVE_GUARD_V1 1,11,900,930;
 IF (SELECT TOP 1 outcome FROM @r)<>2 THROW 51814,'claim replay guard not duplicate',1;
 IF (SELECT COUNT(*) FROM dbo.EXP_BOX_APPLIED_V1 WHERE owner_player_id=1 AND event_id=11 AND operation=2 AND revision_after=12)<>1
  THROW 51815,'claim replay identity missing',1;
ROLLBACK TRAN;
IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer='000001' AND m_nExp1=0) OR
   NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WHERE owner_player_id=1 AND revision=0 AND exp_value=0) OR
   EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=1) OR
   EXISTS(SELECT 1 FROM dbo.EXP_BOX_APPLIED_V1 WHERE owner_player_id=1)
 THROW 51816,'clone was not restored by rollback',1;
SELECT 'PASS Original Exp Box death, exact replay, rejected wrong claim, committed claim, rollback and baseline' AS result;
