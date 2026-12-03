-- READ ONLY. Run manually on the intended SQL instance; no game procedures run.
-- Use sqlcmd -b / stop on errors. VIEW DEFINITION is needed for procedure text.
USE [master]
GO
SELECT @@VERSION AS sql_server_version,
       SERVERPROPERTY('IsIntegratedSecurityOnly') AS windows_authentication_only;
SELECT name,state_desc,compatibility_level,collation_name,is_read_only
  FROM sys.databases
  WHERE name IN ('ACCOUNT_DBF','CHARACTER_01_DBF','LOGGING_01_DBF','RANKING_DBF');
SELECT name,is_disabled,type_desc,default_database_name
  FROM sys.server_principals WHERE name IN ('login','log01','character01');
GO
USE [CHARACTER_01_DBF]
GO
SELECT t.name,c.name column_name,TYPE_NAME(c.user_type_id) type_name,c.max_length,c.is_nullable
 FROM sys.tables t JOIN sys.columns c ON c.object_id=t.object_id
 WHERE t.name IN ('V5_PLAYER_ID_ALLOCATOR','V5_DELETED_PLAYER') AND SCHEMA_NAME(t.schema_id)='dbo'
 ORDER BY t.name,c.column_id;
SELECT serverindex,last_id FROM dbo.V5_PLAYER_ID_ALLOCATOR ORDER BY serverindex;
SELECT serverindex,COUNT_BIG(*) retired_player_count FROM dbo.V5_DELETED_PLAYER GROUP BY serverindex;
GO
-- Required save capacities are bytes. MAX is reported as -1 and passes.
;WITH expected(table_name,column_name,required_bytes) AS (
 SELECT * FROM (VALUES
 ('INVENTORY_TBL','m_Inventory',11999),
 ('INVENTORY_TBL','m_apIndex',499),('INVENTORY_TBL','m_adwEquipment',499),
 ('INVENTORY_TBL','m_dwObjIndex',511),('BANK_TBL','m_Bank',7499),
 ('BANK_TBL','m_apIndex_Bank',511),('BANK_TBL','m_dwObjIndex_Bank',511),
 ('CHARACTER_TBL','m_aJobSkill',1023),('CHARACTER_TBL','m_aLicenseSkill',1023),
 ('CHARACTER_TBL','m_lpQuestCntArray',3071),('CHARACTER_TBL','m_aCompleteQuest',1023),
 ('TASKBAR_TBL','m_aSlotApplet',3095),('TASKBAR_TBL','m_aSlotQueue',1023),
 ('TASKBAR_ITEM_TBL','m_aSlotItem',6191),('SKILLINFLUENCE_TBL','SkillInfluence',3071),
 ('BILING_ITEM_TBL','m_dwSMTime',3071),('BASE_VALUE_TBL','m_Inventory',11999),
 ('BASE_VALUE_TBL','m_Bank',7499)) v(table_name,column_name,required_bytes))
SELECT e.*,TYPE_NAME(c.user_type_id) actual_type,c.max_length actual_bytes,c.is_nullable,
 CASE WHEN c.column_id IS NULL THEN 'MISSING'
      WHEN TYPE_NAME(c.user_type_id)<>'varchar' THEN 'INCOMPATIBLE_TYPE'
      WHEN c.max_length<>-1 AND c.max_length<e.required_bytes THEN 'TOO_NARROW'
      ELSE 'CAPACITY_OK' END status
 FROM expected e LEFT JOIN sys.tables t ON t.name=e.table_name AND SCHEMA_NAME(t.schema_id)='dbo'
 LEFT JOIN sys.columns c ON c.object_id=t.object_id AND c.name=e.column_name
 ORDER BY e.table_name,e.column_name;
GO
SELECT p.name,COUNT(pr.parameter_id) parameter_count
 FROM sys.procedures p LEFT JOIN sys.parameters pr ON pr.object_id=p.object_id
 WHERE SCHEMA_NAME(p.schema_id)='dbo' AND p.name IN ('CHARACTER_STR','MESSENGER_STR','ADD_BANK_STR')
 GROUP BY p.name;
SELECT p.name procedure_name,pr.parameter_id,pr.name parameter_name,
       TYPE_NAME(pr.user_type_id) type_name,pr.max_length,pr.is_output
 FROM sys.procedures p JOIN sys.parameters pr ON pr.object_id=p.object_id
 WHERE SCHEMA_NAME(p.schema_id)='dbo' AND p.name IN ('CHARACTER_STR','MESSENGER_STR','ADD_BANK_STR')
 ORDER BY p.name,pr.parameter_id;
-- Full text is intentional: a marker/count alone cannot prove correct installation.
SELECT p.name,m.definition
 FROM sys.procedures p LEFT JOIN sys.sql_modules m ON m.object_id=p.object_id
 WHERE SCHEMA_NAME(p.schema_id)='dbo' AND p.name IN ('CHARACTER_STR','MESSENGER_STR','ADD_BANK_STR');
GO
SELECT g_nSex,COUNT_BIG(*) template_count,
 SUM(CASE WHEN m_Inventory IS NULL OR m_Bank IS NULL OR m_nLevel IS NULL
               OR m_nHitPoint IS NULL OR m_vScale_x IS NULL THEN 1 ELSE 0 END) incomplete_core_fields
 FROM dbo.BASE_VALUE_TBL GROUP BY g_nSex;
SELECT COUNT_BIG(*) total_templates FROM dbo.BASE_VALUE_TBL;
SELECT COUNT_BIG(*) character_rows,
 SUM(CASE WHEN ISNULL(i.row_count,0)<>1 THEN 1 ELSE 0 END) invalid_inventory_rows,
 SUM(CASE WHEN ISNULL(b.row_count,0)<>1 THEN 1 ELSE 0 END) invalid_bank_rows
 FROM dbo.CHARACTER_TBL c
 LEFT JOIN (SELECT m_idPlayer,serverindex,COUNT_BIG(*) row_count FROM dbo.INVENTORY_TBL
            GROUP BY m_idPlayer,serverindex) i ON i.m_idPlayer=c.m_idPlayer AND i.serverindex=c.serverindex
 LEFT JOIN (SELECT m_idPlayer,serverindex,COUNT_BIG(*) row_count FROM dbo.BANK_TBL
            GROUP BY m_idPlayer,serverindex) b ON b.m_idPlayer=c.m_idPlayer AND b.serverindex=c.serverindex;
SELECT COUNT_BIG(*) duplicate_character_keys FROM (
 SELECT m_idPlayer,serverindex FROM dbo.CHARACTER_TBL
 GROUP BY m_idPlayer,serverindex HAVING COUNT_BIG(*)>1) d;
SELECT COUNT_BIG(*) duplicate_friend_keys FROM (
 SELECT m_idPlayer,serverindex,f_idPlayer FROM dbo.MESSENGER_TBL
 GROUP BY m_idPlayer,serverindex,f_idPlayer HAVING COUNT_BIG(*)>1) d;
GO
