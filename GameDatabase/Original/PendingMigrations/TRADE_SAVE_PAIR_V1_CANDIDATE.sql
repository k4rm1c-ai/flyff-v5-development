-- Candidate schema. Not authorized for production activation until paired
-- World admission, durable paired journal, cache publication and result recovery
-- are integrated and accepted. Apply only in the Phase 03 synthetic test DB.
:ON ERROR EXIT
IF DB_NAME() NOT LIKE 'FV5[_]PHASE03[_]QA[_]%' OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) <> 'CIFRAPORTDEV'
    THROW 51910,'Trade pair candidate requires isolated Phase 03 test database',1;
GO
IF OBJECT_ID(N'dbo.TRADE_SAVE_PAIR_V1',N'U') IS NULL
BEGIN
    CREATE TABLE dbo.TRADE_SAVE_PAIR_V1 (
      trade_id binary(16) NOT NULL PRIMARY KEY,
      payload_sha256 binary(32) NOT NULL,
      low_owner int NOT NULL, low_revision bigint NOT NULL, low_save_id binary(16) NOT NULL,
      high_owner int NOT NULL, high_revision bigint NOT NULL, high_save_id binary(16) NOT NULL,
      committed_utc datetime2(3) NOT NULL DEFAULT SYSUTCDATETIME(),
      CONSTRAINT CK_TRADE_SAVE_PAIR_V1 CHECK(low_owner>0 AND high_owner>low_owner
        AND low_revision>=0 AND high_revision>=0 AND low_save_id<>high_save_id
        AND trade_id<>low_save_id AND trade_id<>high_save_id)
    );
END;
GO
CREATE OR ALTER PROCEDURE dbo.TRADE_SAVE_PAIR_BEGIN_V1
    @trade_id binary(16),@hash binary(32),
    @lo int,@lo_rev bigint,@lo_id binary(16),
    @hi int,@hi_rev bigint,@hi_id binary(16)
AS
BEGIN
    SET NOCOUNT ON;
    IF @@TRANCOUNT=0 THROW 51911,'Trade pair requires caller transaction',1;
    IF @trade_id IS NULL OR @hash IS NULL OR @lo IS NULL OR @hi IS NULL
       OR @lo_rev IS NULL OR @hi_rev IS NULL OR @lo_id IS NULL OR @hi_id IS NULL
       OR @trade_id=0x00000000000000000000000000000000
       OR @lo_id=0x00000000000000000000000000000000
       OR @hi_id=0x00000000000000000000000000000000
       OR @lo<=0 OR @hi<=@lo OR @lo_rev<0 OR @hi_rev<0
       OR @lo_id=@hi_id OR @trade_id IN (@lo_id,@hi_id)
    BEGIN SELECT 3 AS TradePairOutcome; RETURN; END;
    IF EXISTS(SELECT 1 FROM dbo.TRADE_SAVE_PAIR_V1 WITH(UPDLOCK,HOLDLOCK) WHERE trade_id=@trade_id)
    BEGIN
      SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.TRADE_SAVE_PAIR_V1
         WHERE trade_id=@trade_id AND payload_sha256=@hash
          AND low_owner=@lo AND low_revision=@lo_rev AND low_save_id=@lo_id
          AND high_owner=@hi AND high_revision=@hi_rev AND high_save_id=@hi_id)
          THEN 2 ELSE 3 END AS TradePairOutcome;
      RETURN;
    END;
    INSERT dbo.TRADE_SAVE_PAIR_V1(trade_id,payload_sha256,low_owner,low_revision,low_save_id,
         high_owner,high_revision,high_save_id)
    VALUES(@trade_id,@hash,@lo,@lo_rev,@lo_id,@hi,@hi_rev,@hi_id);
    SELECT 1 AS TradePairOutcome;
END;
GO
