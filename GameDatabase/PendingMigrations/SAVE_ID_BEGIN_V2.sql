-- Apply only to an isolated character database after reviewing the target.
-- The caller owns one transaction spanning this guard and every save SQL statement.
IF OBJECT_ID(N'dbo.SAVE_IDEMPOTENCY_V2',N'U') IS NULL
BEGIN
    CREATE TABLE dbo.SAVE_IDEMPOTENCY_V2
    (
        save_id binary(16) NOT NULL CONSTRAINT PK_SAVE_IDEMPOTENCY_V2 PRIMARY KEY,
        owner_player_id int NOT NULL,
        revision bigint NOT NULL,
        payload_sha256 binary(32) NOT NULL,
        committed_utc datetime2(3) NOT NULL CONSTRAINT DF_SAVE_IDEMPOTENCY_V2_UTC DEFAULT SYSUTCDATETIME(),
        CONSTRAINT UQ_SAVE_IDEMPOTENCY_V2_OWNER_REV UNIQUE(owner_player_id,revision)
    );
END;
GO
CREATE OR ALTER PROCEDURE dbo.SAVE_ID_BEGIN_V2
    @save_id binary(16),
    @owner_player_id int,
    @revision bigint,
    @payload_sha256 binary(32)
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT=0 THROW 51001,'SAVE_ID_BEGIN_V2 requires caller transaction',1;
    IF @owner_player_id<=0 OR @revision<0 OR @save_id=0x00000000000000000000000000000000
        THROW 51002,'Invalid save identity',1;

    DECLARE @known_owner int,@known_revision bigint,@known_hash binary(32);
    SELECT @known_owner=owner_player_id,@known_revision=revision,@known_hash=payload_sha256
      FROM dbo.SAVE_IDEMPOTENCY_V2 WITH (UPDLOCK,HOLDLOCK) WHERE save_id=@save_id;
    IF @known_owner IS NOT NULL
    BEGIN
        SELECT CASE WHEN @known_owner=@owner_player_id AND @known_revision=@revision
                     AND @known_hash=@payload_sha256 THEN 2 ELSE 3 END AS SaveIdOutcome;
        RETURN;
    END;

    IF EXISTS(SELECT 1 FROM dbo.SAVE_IDEMPOTENCY_V2 WITH (UPDLOCK,HOLDLOCK)
              WHERE owner_player_id=@owner_player_id AND revision=@revision)
    BEGIN
        SELECT 3 AS SaveIdOutcome;
        RETURN;
    END;
    INSERT dbo.SAVE_IDEMPOTENCY_V2(save_id,owner_player_id,revision,payload_sha256)
        VALUES(@save_id,@owner_player_id,@revision,@payload_sha256);
    SELECT 1 AS SaveIdOutcome;
END;
GO
