:ON ERROR EXIT
-- Apply with sqlcmd -v TargetDatabase=... after a verified backup.
-- Adds two BANK_TBL columns already expected by DbManagerFun::GetBank.
SET XACT_ABORT ON;
IF DB_NAME() <> N'$(TargetDatabase)' THROW 51110, 'Unexpected database target', 1;
IF CONVERT(nvarchar(128), SERVERPROPERTY('InstanceName')) <> N'CIFRAPORTDEV'
    THROW 51117, 'Unexpected SQL instance', 1;
IF OBJECT_ID(N'dbo.CHARACTER_STR', N'P') IS NULL THROW 51111, 'CHARACTER_STR is missing', 1;

DECLARE @definition nvarchar(max) = OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR'));
DECLARE @s8 int = CHARINDEX(N'IF @iGu = ''S8''', @definition);
DECLARE @selectEnd int = CHARINDEX(N'FROM CHARACTER_TBL C', @definition, @s8);
DECLARE @needle nvarchar(100) = N'B.m_apIndex_Bank,';
DECLARE @columnAt int = CHARINDEX(@needle, @definition, @s8);
IF @s8 = 0 OR @selectEnd <= @s8 OR @columnAt <= @s8 OR @columnAt >= @selectEnd
    THROW 51112, 'S8 select shape differs from reviewed source', 1;
IF CHARINDEX(N'B.m_dwObjIndex_Bank,', SUBSTRING(@definition, @s8, @selectEnd - @s8)) > 0
    THROW 51113, 'S8 bank object column is already present', 1;
IF CHARINDEX(N'B.m_dwGoldBank,', SUBSTRING(@definition, @s8, @selectEnd - @s8)) > 0
    THROW 51114, 'S8 bank gold column is already present', 1;
IF CHARINDEX(N'CREATE   PROCEDURE [dbo].[CHARACTER_STR]', @definition) = 0
    THROW 51115, 'Procedure header differs from reviewed source', 1;

DECLARE @addition nvarchar(150) = NCHAR(13) + NCHAR(10) + REPLICATE(NCHAR(9), 8)
    + N'B.m_dwObjIndex_Bank,' + NCHAR(13) + NCHAR(10) + REPLICATE(NCHAR(9), 8)
    + N'B.m_dwGoldBank,';
SET @definition = STUFF(@definition, @columnAt + LEN(@needle), 0, @addition);
SET @definition = REPLACE(@definition,
    N'CREATE   PROCEDURE [dbo].[CHARACTER_STR]',
    N'ALTER PROCEDURE [dbo].[CHARACTER_STR]');

BEGIN TRY
    BEGIN TRANSACTION;
    EXEC sys.sp_executesql @definition;
    DECLARE @installed nvarchar(max) = OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR'));
    DECLARE @installedS8 int = CHARINDEX(N'IF @iGu = ''S8''', @installed);
    DECLARE @installedEnd int = CHARINDEX(N'FROM CHARACTER_TBL C', @installed, @installedS8);
    IF @installedS8 = 0 OR @installedEnd <= @installedS8 OR
       CHARINDEX(N'B.m_dwObjIndex_Bank,', SUBSTRING(@installed, @installedS8, @installedEnd - @installedS8)) = 0 OR
       CHARINDEX(N'B.m_dwGoldBank,', SUBSTRING(@installed, @installedS8, @installedEnd - @installedS8)) = 0
        THROW 51116, 'S8 postcheck failed', 1;
    COMMIT TRANSACTION;
END TRY
BEGIN CATCH
    IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION;
    THROW;
END CATCH;

SELECT DB_NAME() AS database_name, N'S8 bank fields present' AS result;
