:ON ERROR EXIT
-- Apply after CHARACTER_S8_BANK_JOIN_V1.sql and a verified backup.
-- The strict GetSkill reader needs the existing CHARACTER_TBL license skill text.
SET XACT_ABORT ON;
IF DB_NAME() <> N'$(TargetDatabase)' THROW 51120, 'Unexpected database target', 1;
IF CONVERT(nvarchar(128), SERVERPROPERTY('InstanceName')) <> N'CIFRAPORTDEV'
    THROW 51126, 'Unexpected SQL instance', 1;
IF OBJECT_ID(N'dbo.CHARACTER_STR', N'P') IS NULL THROW 51121, 'CHARACTER_STR is missing', 1;

DECLARE @definition nvarchar(max) = OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR'));
DECLARE @s8 int = CHARINDEX(N'IF @iGu = ''S8''', @definition);
DECLARE @selectEnd int = CHARINDEX(N'FROM CHARACTER_TBL C', @definition, @s8);
DECLARE @needle nvarchar(100) = N'C.m_aJobSkill,';
DECLARE @columnAt int = CHARINDEX(@needle, @definition, @s8);
IF @s8 = 0 OR @selectEnd <= @s8 OR @columnAt <= @s8 OR @columnAt >= @selectEnd
    THROW 51122, 'S8 skill select shape differs from reviewed source', 1;
IF CHARINDEX(N'C.m_aLicenseSkill,', SUBSTRING(@definition, @s8, @selectEnd - @s8)) > 0
    THROW 51123, 'S8 license skill column is already present', 1;
IF CHARINDEX(N'CREATE PROCEDURE [dbo].[CHARACTER_STR]', @definition) = 0
    THROW 51124, 'Procedure header differs from reviewed bank migration', 1;
IF CHARINDEX(N'CREATE PROCEDURE [dbo].[CHARACTER_STR]', @definition,
             CHARINDEX(N'CREATE PROCEDURE [dbo].[CHARACTER_STR]', @definition) + 1) > 0
    THROW 51127, 'Procedure header is ambiguous', 1;

DECLARE @addition nvarchar(100) = NCHAR(13) + NCHAR(10) + REPLICATE(NCHAR(9), 8)
    + N'C.m_aLicenseSkill,';
SET @definition = STUFF(@definition, @columnAt + LEN(@needle), 0, @addition);
SET @definition = REPLACE(@definition,
    N'CREATE PROCEDURE [dbo].[CHARACTER_STR]',
    N'ALTER PROCEDURE [dbo].[CHARACTER_STR]');

BEGIN TRY
    BEGIN TRANSACTION;
    EXEC sys.sp_executesql @definition;
    DECLARE @installed nvarchar(max) = OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR'));
    DECLARE @installedS8 int = CHARINDEX(N'IF @iGu = ''S8''', @installed);
    DECLARE @installedEnd int = CHARINDEX(N'FROM CHARACTER_TBL C', @installed, @installedS8);
    IF @installedS8 = 0 OR @installedEnd <= @installedS8 OR
       CHARINDEX(N'C.m_aLicenseSkill,', SUBSTRING(@installed, @installedS8, @installedEnd - @installedS8)) = 0
        THROW 51125, 'S8 license skill postcheck failed', 1;
    COMMIT TRANSACTION;
END TRY
BEGIN CATCH
    IF @@TRANCOUNT > 0 ROLLBACK TRANSACTION;
    THROW;
END CATCH;

SELECT DB_NAME() AS database_name, N'S8 license skill present' AS result;
