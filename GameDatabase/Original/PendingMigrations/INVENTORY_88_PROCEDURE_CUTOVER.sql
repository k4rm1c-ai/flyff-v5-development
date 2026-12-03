-- Run after the versioned inventory row migration, first on a restored QA DB.
-- SQLCMD: -v TargetDatabase=<exact restored database name>
:on error exit
SET XACT_ABORT ON;
IF DB_NAME() <> N'$(TargetDatabase)' THROW 53100,'Wrong inventory cutover database',1;
IF COL_LENGTH(N'dbo.INVENTORY_TBL',N'inventory_format_version') IS NULL
    THROW 53101,'Inventory row migration has not run',1;
IF EXISTS (SELECT 1 FROM dbo.INVENTORY_TBL WHERE inventory_format_version<>2)
    THROW 53102,'Mixed inventory versions remain',1;
IF OBJECT_ID(N'dbo.INVENTORY_88_PROC_BACKUP',N'U') IS NOT NULL
    THROW 53103,'Procedure backup already exists',1;
BEGIN TRANSACTION;
SELECT definition AS original_definition INTO dbo.INVENTORY_88_PROC_BACKUP
FROM sys.sql_modules WHERE object_id=OBJECT_ID(N'dbo.CHARACTER_STR');
IF (SELECT COUNT(*) FROM dbo.INVENTORY_88_PROC_BACKUP)<>1
    THROW 53104,'CHARACTER_STR source unavailable',1;
DECLARE @definition nvarchar(max)=(SELECT original_definition FROM dbo.INVENTORY_88_PROC_BACKUP);
-- The current Original procedure has a single space after CREATE. Older
-- restored QA snapshots used three spaces; accept only those two known forms.
DECLARE @create nvarchar(80)=CASE
    WHEN CHARINDEX(N'CREATE PROCEDURE [dbo].[CHARACTER_STR]', @definition) > 0
        THEN N'CREATE PROCEDURE [dbo].[CHARACTER_STR]'
    ELSE N'CREATE   PROCEDURE [dbo].[CHARACTER_STR]' END;
DECLARE @guard nvarchar(80)=N'DATALENGTH(@im_Inventory) > 11999';
DECLARE @marker nvarchar(120)=N'-- Reject oversized serialized arguments before SQL can truncate or change state.';
IF (LEN(@definition)-LEN(REPLACE(@definition,@create,N'')))/LEN(@create)<>1 OR
   (LEN(@definition)-LEN(REPLACE(@definition,@guard,N'')))/LEN(@guard)<>1 OR
   (LEN(@definition)-LEN(REPLACE(@definition,@marker,N'')))/LEN(@marker)<>1
    THROW 53105,'CHARACTER_STR source drifted; manual review required',1;
SET @definition=REPLACE(@definition,@create,N'ALTER PROCEDURE [dbo].[CHARACTER_STR]');
SET @definition=REPLACE(@definition,@guard,N'DATALENGTH(@im_Inventory) > 32767');
SET @definition=REPLACE(@definition,@marker,
    N'IF @iGu=''U1'' AND NOT EXISTS (SELECT 1 FROM dbo.INVENTORY_TBL WHERE serverindex=@iserverindex AND m_idPlayer=@im_idPlayer AND inventory_format_version=2) THROW 53106,''Inventory 88 row version required'',1;' + CHAR(13)+CHAR(10)+@marker);
EXEC sys.sp_executesql @definition;
ALTER TABLE dbo.INVENTORY_TBL DROP CONSTRAINT DF_INVENTORY_FORMAT_VERSION;
ALTER TABLE dbo.INVENTORY_TBL ADD CONSTRAINT DF_INVENTORY_FORMAT_VERSION DEFAULT (2) FOR inventory_format_version;
IF NOT EXISTS(SELECT 1 FROM sys.sql_modules WHERE object_id=OBJECT_ID(N'dbo.CHARACTER_STR')
    AND definition LIKE N'%DATALENGTH(@im_Inventory) > 32767%'
    AND definition LIKE N'%Inventory 88 row version required%')
    THROW 53107,'CHARACTER_STR cutover did not persist',1;
COMMIT TRANSACTION;
