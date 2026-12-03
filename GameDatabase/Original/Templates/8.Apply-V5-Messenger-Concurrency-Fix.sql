:ON ERROR EXIT
-- Explicitly select CHARACTER_01_DBF with sqlcmd -d. Back up and stop game writes first.
SET NOCOUNT ON;
SET XACT_ABORT ON;
IF DB_NAME()<>N'CHARACTER_01_DBF' THROW 51000,'Wrong target database for messenger migration',1;
IF OBJECT_ID(N'dbo.MESSENGER_TBL',N'U') IS NULL THROW 51001,'Missing V5 messenger table',1;
BEGIN TRY
 BEGIN TRANSACTION;
 IF EXISTS(SELECT 1 FROM dbo.MESSENGER_TBL WITH (TABLOCKX,HOLDLOCK) GROUP BY serverindex,m_idPlayer,f_idPlayer HAVING COUNT_BIG(*)>1)
  THROW 51002,'Duplicate legacy messenger pairs: review data before migration; no rows changed',1;
 DECLARE @ix int;
 SELECT @ix=index_id FROM sys.indexes WHERE object_id=OBJECT_ID(N'dbo.MESSENGER_TBL') AND name=N'UX_V5_MessengerPair';
 IF @ix IS NULL
  CREATE UNIQUE NONCLUSTERED INDEX UX_V5_MessengerPair ON dbo.MESSENGER_TBL(serverindex,m_idPlayer,f_idPlayer);
 ELSE
 BEGIN
  IF NOT EXISTS(SELECT 1 FROM sys.indexes WHERE object_id=OBJECT_ID(N'dbo.MESSENGER_TBL') AND index_id=@ix AND is_unique=1 AND type=2 AND is_disabled=0 AND has_filter=0 AND ignore_dup_key=0)
   THROW 51003,'Existing messenger index has incompatible properties',1;
  IF (SELECT COUNT(*) FROM sys.index_columns WHERE object_id=OBJECT_ID(N'dbo.MESSENGER_TBL') AND index_id=@ix AND key_ordinal>0)<>3
   OR NOT EXISTS(SELECT 1 FROM sys.index_columns ic JOIN sys.columns c ON ic.object_id=c.object_id AND ic.column_id=c.column_id WHERE ic.object_id=OBJECT_ID(N'dbo.MESSENGER_TBL') AND ic.index_id=@ix AND ic.key_ordinal=1 AND c.name=N'serverindex')
   OR NOT EXISTS(SELECT 1 FROM sys.index_columns ic JOIN sys.columns c ON ic.object_id=c.object_id AND ic.column_id=c.column_id WHERE ic.object_id=OBJECT_ID(N'dbo.MESSENGER_TBL') AND ic.index_id=@ix AND ic.key_ordinal=2 AND c.name=N'm_idPlayer')
   OR NOT EXISTS(SELECT 1 FROM sys.index_columns ic JOIN sys.columns c ON ic.object_id=c.object_id AND ic.column_id=c.column_id WHERE ic.object_id=OBJECT_ID(N'dbo.MESSENGER_TBL') AND ic.index_id=@ix AND ic.key_ordinal=3 AND c.name=N'f_idPlayer')
   THROW 51004,'Existing messenger index has incompatible key order',1;
 END;
 COMMIT;
 SELECT 'PASS: exact unique messenger-pair index' AS result;
END TRY
BEGIN CATCH
 IF XACT_STATE()<>0 ROLLBACK;
 THROW;
END CATCH;
GO
