:ON ERROR EXIT
SET NOCOUNT ON;
IF DB_NAME() NOT IN ('FV5ORIG_MIGRATION_QA','CHARACTER_01_DBF') OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) <> 'CIFRAPORTDEV'
 THROW 51820,'Exp Box guard migration target mismatch',1;
GO
-- Exact B145 replay contract required by Original DbManager::BuildFencedSave.
CREATE OR ALTER PROCEDURE dbo.EXP_BOX_SAVE_GUARD_V1
 @owner int, @expected_revision bigint, @exp_before bigint, @exp_after bigint
AS
BEGIN
 SET NOCOUNT ON;
 IF @owner<=0 OR @expected_revision<0 OR @exp_before<0 OR @exp_after<0
 BEGIN SELECT 3 AS SaveFenceOutcome; RETURN; END;
 DECLARE @revision bigint,@stored_exp bigint,@character_exp bigint;
 SELECT @revision=revision,@stored_exp=exp_value FROM dbo.EXP_BOX_STATE_V1 WITH (UPDLOCK,HOLDLOCK)
  WHERE owner_player_id=@owner;
 SELECT @character_exp=m_nExp1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
  WHERE m_idPlayer=@owner;
 IF @revision=@expected_revision AND @stored_exp=@exp_before AND @character_exp=@exp_before
  SELECT 1 AS SaveFenceOutcome;
 ELSE IF @revision=@expected_revision+1 AND @stored_exp=@exp_after AND @character_exp=@exp_after
  SELECT 2 AS SaveFenceOutcome;
 ELSE SELECT 3 AS SaveFenceOutcome;
END;
GO
IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.EXP_BOX_SAVE_GUARD_V1',N'P'))<>4
 THROW 51821,'Exp Box guard signature postcheck failed',1;
SELECT DB_NAME() AS database_name,'PASS four-argument replay guard installed' AS result;
