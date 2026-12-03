-- Isolated migration candidate. The roster is intentionally empty until an
-- operator supplies every WorldServer ID on a restored/test database.
CREATE TABLE dbo.PK_CUTOVER_WORLD_V1(
 world_server_id INT NOT NULL PRIMARY KEY,
 enabled BIT NOT NULL CONSTRAINT DF_PK_CUTOVER_WORLD_ENABLED DEFAULT 1,
 CONSTRAINT CK_PK_CUTOVER_WORLD_ID CHECK(world_server_id>0)
);
GO
CREATE TABLE dbo.PK_CUTOVER_EPOCH_V1(
 singleton TINYINT NOT NULL PRIMARY KEY CONSTRAINT CK_PK_CUTOVER_SINGLETON CHECK(singleton=1),
 epoch BIGINT NOT NULL CONSTRAINT CK_PK_CUTOVER_EPOCH_POS CHECK(epoch>0),
 world_count INT NOT NULL CONSTRAINT CK_PK_CUTOVER_COUNT CHECK(world_count BETWEEN 1 AND 8),
 committed_utc DATETIME2(3) NOT NULL CONSTRAINT DF_PK_CUTOVER_TIME DEFAULT SYSUTCDATETIME()
);
GO
CREATE TABLE dbo.PK_CUTOVER_MEMBER_V1(
 singleton TINYINT NOT NULL CONSTRAINT CK_PK_CUTOVER_MEMBER_SINGLETON CHECK(singleton=1),
 world_server_id INT NOT NULL,
 CONSTRAINT PK_PK_CUTOVER_MEMBER PRIMARY KEY(singleton,world_server_id),
 CONSTRAINT FK_PK_CUTOVER_MEMBER_EPOCH FOREIGN KEY(singleton) REFERENCES dbo.PK_CUTOVER_EPOCH_V1(singleton)
);
GO
CREATE PROCEDURE dbo.PK_CUTOVER_COMMIT_V1 @epoch BIGINT,@world_count INT AS
BEGIN
 SET NOCOUNT ON;
 IF @epoch<=0 OR @world_count NOT BETWEEN 1 AND 8 BEGIN SELECT 0 AS outcome;RETURN;END;
 SET TRANSACTION ISOLATION LEVEL SERIALIZABLE;
 BEGIN TRAN;
 DECLARE @configured INT=(SELECT COUNT(*) FROM dbo.PK_CUTOVER_WORLD_V1 WITH(HOLDLOCK) WHERE enabled=1);
 IF @configured<>@world_count BEGIN COMMIT;SELECT 3 AS outcome;RETURN;END;
 DECLARE @old BIGINT,@old_count INT;
 SELECT @old=epoch,@old_count=world_count FROM dbo.PK_CUTOVER_EPOCH_V1 WITH(UPDLOCK,HOLDLOCK) WHERE singleton=1;
 IF @old IS NOT NULL
 BEGIN
  DECLARE @same BIT=0;
  IF @old=@epoch AND @old_count=@world_count
     AND NOT EXISTS(SELECT world_server_id FROM dbo.PK_CUTOVER_WORLD_V1 WHERE enabled=1
                    EXCEPT SELECT world_server_id FROM dbo.PK_CUTOVER_MEMBER_V1 WHERE singleton=1)
     AND NOT EXISTS(SELECT world_server_id FROM dbo.PK_CUTOVER_MEMBER_V1 WHERE singleton=1
                    EXCEPT SELECT world_server_id FROM dbo.PK_CUTOVER_WORLD_V1 WHERE enabled=1)
      SET @same=1;
  COMMIT;
  SELECT CASE WHEN @same=1 THEN 2 ELSE 3 END AS outcome;
  RETURN;
 END;
 INSERT dbo.PK_CUTOVER_EPOCH_V1(singleton,epoch,world_count) VALUES(1,@epoch,@world_count);
 INSERT dbo.PK_CUTOVER_MEMBER_V1(singleton,world_server_id)
 SELECT 1,world_server_id FROM dbo.PK_CUTOVER_WORLD_V1 WHERE enabled=1;
 COMMIT;
 SELECT 1 AS outcome;
END;
GO

