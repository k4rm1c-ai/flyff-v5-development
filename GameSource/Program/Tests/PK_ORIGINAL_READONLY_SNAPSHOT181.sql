:ON ERROR EXIT
SET NOCOUNT ON;
IF DB_NAME()<>'CHARACTER_01_DBF' OR
   CONVERT(varchar(128),SERVERPROPERTY('InstanceName'))<>'CIFRAPORTDEV'
 THROW 52010,'PK snapshot requires Original CHARACTER_01_DBF',1;
IF OBJECT_ID('dbo.PK_GROUND_FVS2_V1','U') IS NULL OR
   OBJECT_ID('dbo.EXP_BOX_STATE_V1','U') IS NULL OR
   OBJECT_ID('dbo.SAVE_IDEMPOTENCY_V2','U') IS NULL
 THROW 52011,'PK snapshot requires the installed schema',1;
SELECT SYSUTCDATETIME() AS captured_utc,
       DB_NAME() AS database_name,
       CONVERT(varchar(128),SERVERPROPERTY('InstanceName')) AS instance_name;
SELECT c.m_idPlayer,c.m_szName,c.m_nLevel,c.m_nExp1,
       s.revision,s.exp_value,
       e.event_id AS exp_box_event,e.amount AS exp_box_amount,e.claimed AS exp_box_claimed
 FROM dbo.CHARACTER_TBL AS c
 LEFT JOIN dbo.EXP_BOX_STATE_V1 AS s ON s.owner_player_id=c.m_idPlayer
 LEFT JOIN dbo.EXP_BOX_EVENT_V1 AS e ON e.owner_player_id=c.m_idPlayer
 ORDER BY c.m_idPlayer;
SELECT event_id,owner_player_id,owner_revision_before,item_id,item_serial,
       payload_version,socket_count,card0,card1,card2,card3,
       card4,card5,card6,card7,world_id,world_layer,
       pos_x,pos_y,pos_z,expires_utc,state,claim_id,claimant_player_id,
       claimant_revision_before,claimed_utc
 FROM dbo.PK_GROUND_FVS2_V1
 ORDER BY owner_player_id,owner_revision_before,event_id;
SELECT TOP (24) owner_player_id,revision,CONVERT(varchar(32),save_id,2) AS save_id_hex,
       committed_utc
 FROM dbo.SAVE_IDEMPOTENCY_V2
 ORDER BY committed_utc DESC;
