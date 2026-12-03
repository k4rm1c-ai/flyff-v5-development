-- Disposable restored database only. Call both procedures inside one ordered
-- ODBC PLAYER_SAVE_JOB transaction, with CHARACTER_STR U1 between them.
CREATE OR ALTER PROCEDURE dbo.EXP_BOX_SAVE_GUARD_V1
 @owner int, @expected_revision bigint, @exp_before bigint
AS
BEGIN
 SET NOCOUNT ON;
 IF EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WITH (UPDLOCK,HOLDLOCK)
    WHERE owner_player_id=@owner AND revision=@expected_revision AND exp_value=@exp_before)
    AND EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
    WHERE m_idPlayer=@owner AND m_nExp1=@exp_before)
  SELECT 1 AS SaveFenceOutcome;
 ELSE SELECT 3 AS SaveFenceOutcome;
END;
GO
CREATE OR ALTER PROCEDURE dbo.EXP_BOX_SAVE_ADVANCE_V1
 @owner int, @expected_revision bigint, @exp_before bigint, @exp_after bigint
AS
BEGIN
 SET NOCOUNT ON;
 IF @exp_after<0 OR NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
    WHERE m_idPlayer=@owner AND m_nExp1=@exp_after)
 BEGIN SELECT 3 AS SaveFenceOutcome; RETURN; END;
 UPDATE dbo.EXP_BOX_STATE_V1 SET exp_value=@exp_after,revision=revision+1
  WHERE owner_player_id=@owner AND revision=@expected_revision AND exp_value=@exp_before;
 IF @@ROWCOUNT=1 SELECT 1 AS SaveFenceOutcome;
 ELSE SELECT 3 AS SaveFenceOutcome;
END;
