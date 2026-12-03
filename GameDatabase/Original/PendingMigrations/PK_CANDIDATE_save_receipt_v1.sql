-- Disposable-database migration candidate. Must be applied with the PK revision table.
CREATE TABLE dbo.PK_SAVE_RECEIPT_V1 (
 save_id UNIQUEIDENTIFIER NOT NULL PRIMARY KEY,
 player_id BIGINT NOT NULL,
 expected_revision BIGINT NOT NULL,
 committed_revision BIGINT NOT NULL,
 snapshot_sha256 BINARY(32) NOT NULL,
 committed_utc DATETIME2(3) NOT NULL CONSTRAINT DF_PK_SAVE_RECEIPT_UTC DEFAULT SYSUTCDATETIME(),
 CONSTRAINT CK_PK_SAVE_RECEIPT_REV CHECK (expected_revision>=0 AND committed_revision=expected_revision+1)
);
GO
CREATE INDEX IX_PK_SAVE_RECEIPT_PLAYER ON dbo.PK_SAVE_RECEIPT_V1(player_id,committed_revision);
GO
CREATE PROCEDURE dbo.PK_SAVE_BEGIN_V1
 @save UNIQUEIDENTIFIER,@player BIGINT,@expected BIGINT,@hash BINARY(32)
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @save IS NULL OR @player<=0 OR @expected<0 OR @hash IS NULL
 BEGIN SELECT 0 AS outcome,CAST(NULL AS BIGINT) AS revision; RETURN; END;
 DECLARE @actual BIGINT,@oldPlayer BIGINT,@oldExpected BIGINT,@oldRevision BIGINT,@oldHash BINARY(32);
 SELECT @oldPlayer=player_id,@oldExpected=expected_revision,@oldRevision=committed_revision,@oldHash=snapshot_sha256
 FROM dbo.PK_SAVE_RECEIPT_V1 WITH (UPDLOCK,HOLDLOCK) WHERE save_id=@save;
 IF @oldPlayer IS NOT NULL
 BEGIN
  SELECT CASE WHEN @oldPlayer=@player AND @oldExpected=@expected AND @oldHash=@hash THEN 2 ELSE 3 END AS outcome,
         @oldRevision AS revision;
  RETURN;
 END;
 SELECT @actual=revision FROM dbo.PK_PLAYER_REVISION_V1 WITH (UPDLOCK,HOLDLOCK) WHERE player_id=@player;
 IF @actual IS NULL AND @expected=0
 BEGIN INSERT dbo.PK_PLAYER_REVISION_V1(player_id,revision) VALUES(@player,0); SET @actual=0; END;
 SELECT CASE WHEN @actual=@expected THEN 1 ELSE 3 END AS outcome,@actual AS revision;
END;
GO
CREATE PROCEDURE dbo.PK_SAVE_COMPLETE_V1
 @save UNIQUEIDENTIFIER,@player BIGINT,@expected BIGINT,@hash BINARY(32)
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @save IS NULL OR @player<=0 OR @expected<0 OR @hash IS NULL
 BEGIN SELECT 0 AS outcome; RETURN; END;
 UPDATE dbo.PK_PLAYER_REVISION_V1 SET revision=revision+1 WHERE player_id=@player AND revision=@expected;
 IF @@ROWCOUNT<>1 BEGIN SELECT 3 AS outcome; RETURN; END;
 INSERT dbo.PK_SAVE_RECEIPT_V1(save_id,player_id,expected_revision,committed_revision,snapshot_sha256)
 VALUES(@save,@player,@expected,@expected+1,@hash);
 SELECT 1 AS outcome;
END;
GO
