-- Coordinated Original cutover from 88 bag + 26 equipment slots to
-- 88 bag + 31 equipment slots. Run only after normal client/server shutdown,
-- a COPY_ONLY CHECKSUM backup, and a matching 31-slot binary build.
-- SQLCMD: -S lpc:localhost\CIFRAPORTDEV -E -d CHARACTER_01_DBF
--         -v TargetDatabase=CHARACTER_01_DBF -i this-file.sql -b
:on error exit
SET XACT_ABORT ON;
IF DB_NAME() <> N'$(TargetDatabase)'
    THROW 53200, 'Wrong fashion-slot cutover database', 1;
IF COL_LENGTH(N'dbo.INVENTORY_TBL', N'inventory_format_version') IS NULL
    THROW 53201, 'Versioned 88-slot inventory is missing', 1;

-- A rerun is safe only when every row, the save procedure, and the default
-- already agree on version 3. Partial or mixed states need manual review.
IF NOT EXISTS (SELECT 1 FROM dbo.INVENTORY_TBL WHERE inventory_format_version <> 3)
BEGIN
    IF EXISTS (
        SELECT 1 FROM dbo.INVENTORY_TBL
        WHERE RIGHT(m_apIndex, 1) <> '$' OR RIGHT(m_dwObjIndex, 1) <> '$'
           OR RIGHT(m_adwEquipment, 1) <> '$'
           OR LEN(m_apIndex) - LEN(REPLACE(m_apIndex, '/', '')) <> 119
           OR LEN(m_dwObjIndex) - LEN(REPLACE(m_dwObjIndex, '/', '')) <> 119
           OR LEN(m_adwEquipment) - LEN(REPLACE(m_adwEquipment, '/', '')) <> 31
    ) OR OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P')) NOT LIKE N'%inventory_format_version=3%'
      OR OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P')) NOT LIKE N'%Inventory 88+31 row version required%'
      OR NOT EXISTS (
          SELECT 1 FROM sys.default_constraints AS d
          JOIN sys.columns AS c ON c.default_object_id = d.object_id
          WHERE d.parent_object_id = OBJECT_ID(N'dbo.INVENTORY_TBL')
            AND c.name = N'inventory_format_version' AND d.name = N'DF_INVENTORY_FORMAT_VERSION'
            AND REPLACE(REPLACE(d.definition, '(', ''), ')', '') = '3'
      )
        THROW 53202, 'Version 3 is incomplete; review before rerun', 1;
    PRINT 'Inventory 88+31 is already active; no changes made.';
    RETURN;
END;

IF EXISTS (SELECT 1 FROM dbo.INVENTORY_TBL WHERE inventory_format_version <> 2)
    THROW 53203, 'Mixed inventory versions; no migration performed', 1;
IF OBJECT_ID(N'dbo.INVENTORY_FASHION31_BACKUP', N'U') IS NOT NULL
   OR OBJECT_ID(N'dbo.INVENTORY_FASHION31_PROC_BACKUP', N'U') IS NOT NULL
    THROW 53204, 'Fashion-slot backup tables already exist', 1;
IF EXISTS (
    SELECT 1 FROM dbo.INVENTORY_TBL
    WHERE RIGHT(m_apIndex, 1) <> '$' OR RIGHT(m_dwObjIndex, 1) <> '$'
       OR RIGHT(m_adwEquipment, 1) <> '$'
       OR LEN(m_apIndex) - LEN(REPLACE(m_apIndex, '/', '')) <> 114
       OR LEN(m_dwObjIndex) - LEN(REPLACE(m_dwObjIndex, '/', '')) <> 114
       OR LEN(m_adwEquipment) - LEN(REPLACE(m_adwEquipment, '/', '')) <> 26
       OR LEN(m_apIndex) + 15 > 500 OR LEN(m_dwObjIndex) + 15 > 500
       OR LEN(m_adwEquipment) + 15 > 500
)
    THROW 53205, 'A version 2 row has unexpected slot counts or size', 1;

DECLARE @definition nvarchar(max) = OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P'));
DECLARE @create nvarchar(80) = N'CREATE PROCEDURE [dbo].[CHARACTER_STR]';
DECLARE @oldGuard nvarchar(80) = N'inventory_format_version=2';
DECLARE @oldMessage nvarchar(80) = N'Inventory 88 row version required';
IF @definition IS NULL
   OR (LEN(@definition)-LEN(REPLACE(@definition,@create,N'')))/LEN(@create) <> 1
   OR (LEN(@definition)-LEN(REPLACE(@definition,@oldGuard,N'')))/LEN(@oldGuard) <> 1
   OR (LEN(@definition)-LEN(REPLACE(@definition,@oldMessage,N'')))/LEN(@oldMessage) <> 1
    THROW 53206, 'CHARACTER_STR source drifted; manual review required', 1;
IF NOT EXISTS (
    SELECT 1 FROM sys.default_constraints AS d
    JOIN sys.columns AS c ON c.default_object_id = d.object_id
    WHERE d.parent_object_id = OBJECT_ID(N'dbo.INVENTORY_TBL')
      AND c.name = N'inventory_format_version' AND d.name = N'DF_INVENTORY_FORMAT_VERSION'
      AND REPLACE(REPLACE(d.definition, '(', ''), ')', '') = '2'
)
    THROW 53207, 'Inventory version default drifted', 1;

BEGIN TRANSACTION;
SELECT m_idPlayer, serverindex, m_apIndex, m_dwObjIndex, m_adwEquipment,
       inventory_format_version
INTO dbo.INVENTORY_FASHION31_BACKUP
FROM dbo.INVENTORY_TBL WITH (TABLOCKX, HOLDLOCK);
SELECT @definition AS original_definition INTO dbo.INVENTORY_FASHION31_PROC_BACKUP;

-- Clear() already initializes the five new container entries to NULL_ID.
-- Persist the equivalent -1 entries so a later save has a canonical row.
UPDATE dbo.INVENTORY_TBL
SET m_apIndex = LEFT(m_apIndex, LEN(m_apIndex)-1) + '-1/-1/-1/-1/-1/$',
    m_dwObjIndex = LEFT(m_dwObjIndex, LEN(m_dwObjIndex)-1) + '-1/-1/-1/-1/-1/$',
    m_adwEquipment = LEFT(m_adwEquipment, LEN(m_adwEquipment)-1) + '-1/-1/-1/-1/-1/$',
    inventory_format_version = 3
WHERE inventory_format_version = 2;

SET @definition = REPLACE(@definition, @create, N'ALTER PROCEDURE [dbo].[CHARACTER_STR]');
SET @definition = REPLACE(@definition, @oldGuard, N'inventory_format_version=3');
SET @definition = REPLACE(@definition, @oldMessage, N'Inventory 88+31 row version required');
EXEC sys.sp_executesql @definition;
ALTER TABLE dbo.INVENTORY_TBL DROP CONSTRAINT DF_INVENTORY_FORMAT_VERSION;
ALTER TABLE dbo.INVENTORY_TBL ADD CONSTRAINT DF_INVENTORY_FORMAT_VERSION
    DEFAULT (3) FOR inventory_format_version;

IF EXISTS (
    SELECT 1 FROM dbo.INVENTORY_TBL
    WHERE inventory_format_version <> 3
       OR LEN(m_apIndex) - LEN(REPLACE(m_apIndex, '/', '')) <> 119
       OR LEN(m_dwObjIndex) - LEN(REPLACE(m_dwObjIndex, '/', '')) <> 119
       OR LEN(m_adwEquipment) - LEN(REPLACE(m_adwEquipment, '/', '')) <> 31
) OR OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P')) NOT LIKE N'%inventory_format_version=3%'
    THROW 53208, 'Fashion-slot cutover verification failed', 1;
COMMIT TRANSACTION;
PRINT 'Inventory 88+31 migration completed and verified.';
