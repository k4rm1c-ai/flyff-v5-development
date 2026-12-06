-- Candidate migration generated from the recorded Original CHARACTER_STR and existing save/EXP contracts.
-- Run only on an independently restored character database during QA.
-- SQLCMD requires -v TargetDatabase=<exact database name>; this check prevents accidental cross-target use.
:on error exit
SET NOCOUNT ON;
SET XACT_ABORT ON;
IF DB_NAME() <> N'$(TargetDatabase)' THROW 52000, 'Wrong character database target', 1;
IF OBJECT_ID(N'dbo.CHARACTER_TBL',N'U') IS NULL OR OBJECT_ID(N'dbo.CHARACTER_STR',N'P') IS NULL
    THROW 52001, 'Original character schema missing', 1;
IF EXISTS (SELECT 1 FROM dbo.CHARACTER_TBL
           WHERE m_idPlayer IS NULL OR m_idPlayer LIKE '%[^0-9]%'
              OR m_nExp1 IS NULL OR m_nExp1 < 0)
    THROW 52002, 'Invalid existing player ID or EXP for seed', 1;
IF EXISTS (SELECT 1 FROM dbo.CHARACTER_TBL GROUP BY m_idPlayer HAVING COUNT(*) > 1)
    THROW 52003, 'Duplicate player ID for EXP seed', 1;
IF NOT EXISTS (SELECT 1 FROM sys.sql_modules WHERE object_id=OBJECT_ID(N'dbo.CHARACTER_STR')
    AND (CONVERT(varchar(64),HASHBYTES('SHA2_256',CONVERT(varbinary(max),definition)),2) = '7640B8942A604B652418596F37C6DA377D58FFDB728E8DAA3418320F34E3E157'
         OR definition LIKE '%INSERT dbo.EXP_BOX_STATE_V1(owner_player_id,exp_value,revision)%'))
    THROW 52004, 'CHARACTER_STR changed since this candidate was prepared', 1;
GO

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

-- Isolated design contract. Run only against a disposable restored database.
-- Do not install alongside untagged CHARACTER_STR U1 saves.
IF OBJECT_ID(N'dbo.EXP_BOX_STATE_V1',N'U') IS NULL
BEGIN
CREATE TABLE dbo.EXP_BOX_STATE_V1 (
 owner_player_id int NOT NULL PRIMARY KEY,
 exp_value bigint NOT NULL CHECK (exp_value >= 0),
 revision bigint NOT NULL CHECK (revision >= 0)
);
END;
GO
IF OBJECT_ID(N'dbo.EXP_BOX_EVENT_V1',N'U') IS NULL
BEGIN
CREATE TABLE dbo.EXP_BOX_EVENT_V1 (
 owner_player_id int NOT NULL PRIMARY KEY,
 event_id bigint NOT NULL,
 world_id int NOT NULL,
 layer_id int NOT NULL,
 pos_x real NOT NULL, pos_y real NOT NULL, pos_z real NOT NULL,
 amount bigint NOT NULL CHECK (amount > 0),
 claimed bit NOT NULL DEFAULT 0
);
END;
GO
IF OBJECT_ID(N'dbo.EXP_BOX_APPLIED_V1',N'U') IS NULL
BEGIN
CREATE TABLE dbo.EXP_BOX_APPLIED_V1 (
 owner_player_id int NOT NULL,
 event_id bigint NOT NULL,
 operation tinyint NOT NULL CHECK (operation IN (1,2)),
 outcome tinyint NOT NULL CHECK (outcome IN (1,2,3)),
 revision_after bigint NOT NULL,
 CONSTRAINT PK_EXP_BOX_APPLIED_V1 PRIMARY KEY(owner_player_id,event_id,operation)
);
END;
GO
-- All changes to these three tables and the legacy EXP column must happen in
-- the same ordered PLAYER_SAVE_JOB SQL transaction. Outcome 1=applied,
-- 2=duplicate/replayed, 3=stale. Claim cannot acknowledge before commit and
-- journal retirement. Replacement death must not credit an old unclaimed box.

BEGIN TRANSACTION;
INSERT dbo.EXP_BOX_STATE_V1(owner_player_id,exp_value,revision)
SELECT CONVERT(int,c.m_idPlayer),c.m_nExp1,0
  FROM dbo.CHARACTER_TBL AS c
 WHERE NOT EXISTS (SELECT 1 FROM dbo.EXP_BOX_STATE_V1 AS s WITH (UPDLOCK,HOLDLOCK)
                   WHERE s.owner_player_id=CONVERT(int,c.m_idPlayer));
COMMIT TRANSACTION;
GO

-- Disposable restored database only. Call both procedures inside one ordered
-- ODBC PLAYER_SAVE_JOB transaction, with CHARACTER_STR U1 between them.
CREATE OR ALTER PROCEDURE dbo.EXP_BOX_SAVE_GUARD_V1
 @owner int, @expected_revision bigint, @exp_before bigint
AS
BEGIN
 SET NOCOUNT ON;
 IF EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WITH (UPDLOCK,HOLDLOCK)
    WHERE owner_player_id=@owner AND revision=@expected_revision AND exp_value=@exp_before)
    AND EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
    WHERE m_idPlayer=@owner AND m_nExp1=@exp_before)
  SELECT 1 AS SaveFenceOutcome;
 ELSE SELECT 3 AS SaveFenceOutcome;
END;
GO
CREATE OR ALTER PROCEDURE dbo.EXP_BOX_SAVE_ADVANCE_V1
 @owner int, @expected_revision bigint, @exp_before bigint, @exp_after bigint
AS
BEGIN
 SET NOCOUNT ON;
 IF @exp_after<0 OR NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
    WHERE m_idPlayer=@owner AND m_nExp1=@exp_after)
 BEGIN SELECT 3 AS SaveFenceOutcome; RETURN; END;
 UPDATE dbo.EXP_BOX_STATE_V1 SET exp_value=@exp_after,revision=revision+1
  WHERE owner_player_id=@owner AND revision=@expected_revision AND exp_value=@exp_before;
 IF @@ROWCOUNT=1 SELECT 1 AS SaveFenceOutcome;
 ELSE SELECT 3 AS SaveFenceOutcome;
END;

GO
-- Disposable restored DB only. This B175 procedure matches U1-before-claim ordering,
-- not installed into the live database. Call within the ordered ODBC save
-- transaction; do not wrap in another transaction or call from WorldServer.
CREATE OR ALTER PROCEDURE dbo.EXP_BOX_APPLY_V2
 @owner int, @event bigint, @kind tinyint, @expected_revision bigint,
 @exp_before bigint, @exp_after bigint, @amount bigint,
 @world int, @layer int, @x real, @y real, @z real,
 @level_before int=0, @level_after int=0, @boundary bigint=0, @loss bigint=0
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @outcome int=3, @revision bigint, @stored_exp bigint, @applied tinyint;
 IF @owner<=0 OR @event<=0 OR @expected_revision<0 OR @amount<0 OR
    @kind NOT IN (1,2) OR @exp_before<0 OR @exp_after<0 OR @boundary<0 OR @loss<0 OR
    @level_before<0 OR @level_after<0
 BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
 SELECT @applied=outcome FROM dbo.EXP_BOX_APPLIED_V1 WITH (UPDLOCK,HOLDLOCK)
  WHERE owner_player_id=@owner AND event_id=@event AND operation=@kind;
 IF @applied IS NOT NULL BEGIN SELECT 2 AS ExpBoxOutcome; RETURN; END;
 SELECT @revision=revision,@stored_exp=exp_value FROM dbo.EXP_BOX_STATE_V1 WITH (UPDLOCK,HOLDLOCK)
  WHERE owner_player_id=@owner;
 IF @revision IS NULL OR @revision<>@expected_revision OR @stored_exp<>@exp_before
 BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
 IF @kind=1
 BEGIN
  -- CHARACTER_STR U1 ran earlier in this same ODBC transaction. Its EXP must
  -- match the tagged after-value; rollback on duplicate/stale undoes that U1.
  IF ((@level_before=@level_after AND (@boundary<>0 OR @exp_after>@exp_before OR @loss<>@exp_before-@exp_after)) OR
      (@level_before=@level_after+1 AND (@boundary<=0 OR @exp_before>=@boundary OR @exp_after>=@boundary OR
        @loss<>@exp_before+@boundary-@exp_after)) OR
      (@level_before<>@level_after AND @level_before<>@level_after+1)) OR
     @amount<>((@loss/10)*3+((@loss%10)*3)/10) OR
     NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
                WHERE m_idPlayer=@owner AND m_nExp1=@exp_after AND
                 (@level_after=0 OR m_nLevel=@level_after))
  BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
  UPDATE dbo.EXP_BOX_STATE_V1 SET exp_value=@exp_after,revision=revision+1
   WHERE owner_player_id=@owner;
  DELETE FROM dbo.EXP_BOX_EVENT_V1 WHERE owner_player_id=@owner;
  IF @amount>0 INSERT dbo.EXP_BOX_EVENT_V1
   (owner_player_id,event_id,world_id,layer_id,pos_x,pos_y,pos_z,amount,claimed)
   VALUES(@owner,@event,@world,@layer,@x,@y,@z,@amount,0);
 END
 ELSE
 BEGIN
  -- Claim is a standalone FIFO job. Exact owner/event/location and one-claim
  -- condition are server-owned; both EXP stores change in this transaction.
  IF @amount<=0 OR @loss<>0 OR
     ((@level_before=@level_after AND (@boundary<>0 OR @exp_after<>@exp_before+@amount)) OR
      (@level_after=@level_before+1 AND (@boundary<=0 OR @exp_before>=@boundary OR
        @exp_after<>@exp_before+@amount-@boundary)) OR
      (@level_before<>@level_after AND @level_after<>@level_before+1)) OR
     NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_EVENT_V1 WITH (UPDLOCK,HOLDLOCK)
       WHERE owner_player_id=@owner AND event_id=@event AND world_id=@world
         AND layer_id=@layer AND pos_x=@x AND pos_y=@y AND pos_z=@z
         AND amount=@amount AND claimed=0)
  BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
  UPDATE dbo.EXP_BOX_EVENT_V1 SET claimed=1
   WHERE owner_player_id=@owner AND event_id=@event AND claimed=0;
  IF @@ROWCOUNT<>1 BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
  -- CHARACTER_STR U1 has already written the projected claim snapshot in
  -- this same transaction. The earlier save guard verified the before value.
  IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
    WHERE m_idPlayer=@owner AND m_nExp1=@exp_after AND
     (@level_after=0 OR m_nLevel=@level_after))
  BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
  UPDATE dbo.EXP_BOX_STATE_V1 SET exp_value=@exp_after,revision=revision+1
   WHERE owner_player_id=@owner;
 END;
 INSERT dbo.EXP_BOX_APPLIED_V1(owner_player_id,event_id,operation,outcome,revision_after)
  VALUES(@owner,@event,@kind,1,@expected_revision+1);
 SELECT 1 AS ExpBoxOutcome;
END;


GO
/****** Object:  Stored Procedure dbo.CHARACTER_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE OR ALTER PROCEDURE [dbo].[CHARACTER_STR]
	@iGu        		  				CHAR(2) 			= 'S1', 
	@im_idPlayer   				CHAR(6) 			= '000001',
	@iserverindex  				CHAR(2) 			= '01',
	/**********************************************
	 INSERT ?
	**********************************************/
	-- CHARACTER_TBL
	@iaccount 						VARCHAR(32)	= '',
	@im_szName 				VARCHAR(32)	= '',
	@iplayerslot 					INT						= 0,
	@idwWorldID 				INT 						= 0,
	@im_dwIndex 				INT 						= 0,
	@im_vPos_x 					REAL 					= 0,
	@im_vPos_y 					REAL 					= 0,
	@im_vPos_z 					REAL 					= 0,
	@im_szCharacterKey 	VARCHAR(32)	= '',
	@im_dwSkinSet 			INT						= 0,
	@im_dwHairMesh 		INT						= 0,
	@im_dwHairColor 		INT						= 0,
	@im_dwHeadMesh 		INT						= 0,
	@im_dwSex 					INT						= 0,
	/**********************************************
	 UPDATE ?
	**********************************************/
	-- CHARACTER_TBL
	@im_vScale_x				REAL					=	0,
	@im_dwMotion				INT						=	0,
	@im_fAngle					REAL					=	0,
	@im_nHitPoint				INT						=	0,
	@im_nManaPoint			INT						=	0,
	@im_nFatiguePoint		INT						=	0,
	@im_dwRideItemIdx		INT						=	0,
	@im_dwGold					INT						=	0,
	@im_nJob						INT						=	0,
	@im_pActMover				VARCHAR(50)	=	'',
	@im_nStr						INT						=	0,
	@im_nSta						INT						=	0,
	@im_nDex						INT						=	0,
	@im_nInt							INT						=	0,
	@im_nLevel					INT						=	0,
	@im_nExp1					BIGINT						=	0,
	@im_nExp2					BIGINT						=	0,
	@im_aJobSkill				VARCHAR(MAX)	='',
	@im_aLicenseSkill		VARCHAR(MAX)	='',
	@im_aJobLv					VARCHAR(MAX)	='',
	@im_dwExpertLv			INT						=	0,
	@im_idMarkingWorld	INT						=	0,
	@im_vMarkingPos_x	REAL					=	0,
	@im_vMarkingPos_y	REAL					=	0,
	@im_vMarkingPos_z	REAL					=	0,
	@im_nRemainGP			INT						=	0,
	@im_nRemainLP			INT						=	0,
	@im_nFlightLv				INT						=	0,
	@im_nFxp						INT						=	0,
	@im_nTxp						INT						=	0,
	@im_lpQuestCntArray	VARCHAR(MAX)= '',
	@im_chAuthority			CHAR(1)				= '',
	@im_dwMode				INT						=	0,
	@im_idparty					INT						=	0,
	@im_nNumKill				INT						=	0,
	@im_idMuerderer			INT						=	0,
	@im_nSlaughter			INT						=	0,
	@im_nFame					INT						=	0,
	@im_nDeathExp				BIGINT					=  0,
	@im_nDeathLevel				INT					=  0,
	@im_dwFlyTime					INT					=  0,
	@im_nMessengerState 	INT					=  0,
	@iTotalPlayTime			INT						= 	0,
--OLD-ADDON
--	@im_nNumKill				INT					= 0,
--	@im_nSlaughter				INT					= 0,
--ENDOLD-ADDON

	 ---------- Additional end ----------
	-- CARD_CUBE_TBL
	@im_Card 						VARCHAR(MAX)= '',
	@im_Index_Card 			VARCHAR(MAX) 	= '',
	@im_ObjIndex_Card 	VARCHAR(MAX) 	= '',
	@im_Cube 						VARCHAR(MAX)= '',
	@im_Index_Cube 			VARCHAR(MAX) 	= '',
	@im_ObjIndex_Cube 	VARCHAR(MAX) 	= '',
	-- INVENTORY_TBL
	@im_Inventory 				VARCHAR(MAX)= '',
	@im_apIndex 				VARCHAR(MAX) 	= '',
	@im_adwEquipment 	VARCHAR(MAX) 	= '',
	@im_dwObjIndex 			VARCHAR(MAX) 	= '',
	-- TASKBAR_TBL
	@im_aSlotApplet 			VARCHAR(MAX)= '',
	-- TASKBAR_ITEM_TBL
	@im_aSlotItem 				VARCHAR(MAX)= '',
	-- TASKBAR_TBL
	@im_aSlotQueue 			VARCHAR(MAX)= '',
	@im_SkillBar					SMALLINT			= 0,
	-- BANK_TBL
	@im_Bank						VARCHAR(MAX)= '',
	@im_apIndex_Bank		VARCHAR(MAX)= '',
	@im_dwObjIndex_Bank VARCHAR(MAX)= '',
	@im_dwGoldBank			INT						= 0,
	@im_nFuel						INT						= -1,
	@im_tmAccFuel				INT 						= 0,
	@im_dwSMTime			VARCHAR(MAX)='',
	@iSkillInfluence				varchar(MAX) ='',
	@im_dwSkillPoint			INT 						= 0,
	@im_aCompleteQuest	varchar(MAX) = '',
	@im_extInventory			varchar(MAX) = NULL,
	@im_extBank					varchar(MAX) = NULL,
	@im_InventoryPiercing varchar(MAX) = NULL,
	@im_BankPiercing		varchar(MAX) = NULL,
	@im_dwReturnWorldID INT		 				= NULL,
	@im_vReturnPos_x 		REAL					= NULL,
	@im_vReturnPos_y 		REAL					= NULL,
	@im_vReturnPos_z        REAL= NULL,
	@iblockby				varchar(32) = ''

/*******************************************************
	Gu Dividing
    S : SELECT
    I  : INSERT
    U : UPDATE
    D : DELETE


2005.04.11 updated

ALTER TABLE  CHARACTER_TBL  ADD   m_aCompleteQuest  varchar(1024) NULL
ALTER TABLE CHARACTER_TBL  ALTER COLUMN   m_lpQuestCntArray	VARCHAR(3072) NULL

*******************************************************/
AS
-- A committed D1 retirement is authoritative. Unknown missing rows still fail below.
IF @iGu='U1' AND EXISTS(SELECT 1 FROM dbo.V5_DELETED_PLAYER
    WHERE serverindex=@iserverindex AND m_idPlayer=@im_idPlayer)
BEGIN SELECT fError='1',fText='Retired snapshot acknowledged'; RETURN; END;
-- Reject oversized serialized arguments before SQL can truncate or change state.
IF @iGu IN ('U1','I1') AND (
        DATALENGTH(@im_aJobSkill) > 1023
        OR DATALENGTH(@im_aLicenseSkill) > 1023
        OR DATALENGTH(@im_aJobLv) > 499
        OR DATALENGTH(@im_lpQuestCntArray) > 3071
        OR DATALENGTH(@im_Inventory) > 11999
        OR DATALENGTH(@im_apIndex) > 499
        OR DATALENGTH(@im_adwEquipment) > 499
        OR DATALENGTH(@im_dwObjIndex) > 511
        OR DATALENGTH(@im_aSlotApplet) > 3095
        OR DATALENGTH(@im_aSlotItem) > 6191
        OR DATALENGTH(@im_aSlotQueue) > 1023
        OR DATALENGTH(@im_Bank) > 7499
        OR DATALENGTH(@im_apIndex_Bank) > 511
        OR DATALENGTH(@im_dwObjIndex_Bank) > 511
        OR DATALENGTH(@im_dwSMTime) > 3071
        OR DATALENGTH(@iSkillInfluence) > 3071
        OR DATALENGTH(@im_aCompleteQuest) > 1023
        OR DATALENGTH(@im_Card) > 3999
        OR DATALENGTH(@im_Cube) > 3999
        OR DATALENGTH(@im_extInventory) > 1999
        OR DATALENGTH(@im_extBank) > 1999
        OR DATALENGTH(@im_InventoryPiercing) > 1999
        OR DATALENGTH(@im_BankPiercing) > 1999
        OR DATALENGTH(@im_Index_Card) > 511
        OR DATALENGTH(@im_ObjIndex_Card) > 511
        OR DATALENGTH(@im_Index_Cube) > 511
        OR DATALENGTH(@im_ObjIndex_Cube) > 511)
BEGIN
    RAISERROR('Serialized character field exceeds the supported V5 byte capacity',16,1);
    RETURN;
END

set nocount on
declare @last_connect tinyint
set @last_connect = 1

IF @iGu = 'S2' -- Is a player list which follows in the slot cuts coil information bringing,
	BEGIN
		IF @iaccount = '' OR @im_szName  = ''
 		BEGIN
 			SELECT m_chAuthority = '',fError = '1', fText = 'Wrong password'
 			RETURN
 		END
			SELECT	A.dwWorldID, 
							A.m_szName,
					 		A.playerslot,
							A.End_Time, 
							A.BlockTime,
							A.m_dwIndex, 
							A.m_idPlayer, 
							A.m_idparty,
							A.m_dwSkinSet, 
							A.m_dwHairMesh, 
							A.m_dwHeadMesh, 
							A.m_dwHairColor, 
							A.m_dwSex, 
							A.m_nJob, 
							A.m_nLevel, 
							A.m_vPos_x, 
							A.m_vPos_y, 
							A.m_vPos_z, 
							A.m_nStr,
							A.m_nSta,
							A.m_nDex,
							A.m_nInt,
							A.m_nSlaughter,

					--		A.m_nNumKill,
					--		A.m_idMuerderer,
					--		A.m_nFame,
					--		A.m_nDeathExp,
					--		A.m_nDeathLevel,
					--		A.m_dwFlyTime,
						
							A.m_aJobLv,
							A.m_chAuthority,
							A.m_idCompany,
							A.m_nMessengerState,
							B.m_Inventory, 
							B.m_apIndex,
							B.m_adwEquipment,
							B.m_dwObjIndex,
							m_idGuild = CASE WHEN C.m_idGuild  IS NULL THEN '0' ELSE C.m_idGuild END	,
							m_idWar = CASE WHEN C.m_idWar  IS NULL THEN '0' ELSE C.m_idWar END,
							D.m_extInventory,
							D.m_InventoryPiercing,
							A.m_idCompany,
							last_connect = @last_connect
			  FROM 	CHARACTER_TBL A
				inner join INVENTORY_TBL as B on A.m_idPlayer = B.m_idPlayer and A.serverindex = B.serverindex
				inner join INVENTORY_EXT_TBL as D on B.serverindex = D.serverindex and B.m_idPlayer = D.m_idPlayer
				left outer join GUILD_MEMBER_TBL as C on D.m_idPlayer = C.m_idPlayer and D.serverindex = C.serverindex
			WHERE 	A.isblock = 'F'
				AND A.account = @iaccount  
				AND A.serverindex = @iserverindex
			  /*, INVENTORY_TBL B , INVENTORY_EXT_TBL D, GUILD_MEMBER_TBL C
			  LEFT OUTER JOIN INVENTORY_EXT_TBL Z ON Z.m_idPlayer = C.m_idPlayer AND
														Z.serverindex = C.serverindex
														
			WHERE 	A.m_idPlayer = B.m_idPlayer
				  AND 	A.serverindex= B.serverindex	
				  AND  B.m_idPlayer = D.m_idPlayer
				  AND  B.serverindex = D.serverindex
				  AND  Z.m_idPlayer = C.m_idPlayer
				  AND  Z.serverindex = C.serverindex
				  AND  A.isblock = 'F'
				  AND  A.account   	= @iaccount  
				  AND 	A.serverindex= @iserverindex*/
			 ORDER BY A.playerslot			
				RETURN
 	END
/*
	
Is a player list which follows in the slot cuts coil information bringing,
	 ex ) 
	 CHARACTER_STR 'S2',@im_idPlayer (iMode),@iserverindex,@iaccount,@im_szName (iPassword)
	 CHARACTER_STR 'S2','0','02','seghope','1234'


*/

ELSE
IF @iGu = 'S3' -- The server initially idPlayer of characters which will execute all the branch, coming,
	BEGIN
		 SELECT m_szName, m_idPlayer,m_idCompany
			FROM CHARACTER_TBL 
		 WHERE serverindex = @iserverindex 
--			  AND  isblock = 'F'
		 ORDER BY m_idPlayer
		RETURN
	END
/*
	
	 The server initially idPlayer of characters which will execute all the branch, coming,
	 ex ) 
	 CHARACTER_STR 'S3','',@iserverindex
	 CHARACTER_STR 'S3','','02'



*/

ELSE
IF @iGu = 'S4' -- The item confirmation which will add
	BEGIN
/*		if (getdate() >= '2007-10-29 00:00:00' and getdate() <= '2007-10-31 23:59:59')
		begin
			if not exists (select * from EOCRM.MANAGE_DBF.dbo.tblEvent_Halloween_2007 where serverindex = @iserverindex and m_idPlayer = @im_idPlayer)
			begin
				declare @q1 nvarchar(4000)
				declare @ktime bigint
				select @ktime = cast(replace(replace(replace(convert(char(16), dateadd(hh, 72, getdate()), 21), '-', ''),  ' ', ''), ':', '') as bigint)

				set @q1 = '
				insert into ITEM_SEND_TBL (m_idPlayer, serverindex, Item_Name, Item_count, m_nAbilityOption, m_bItemResist, m_nResistAbilityOption, m_bCharged, m_dwKeepTime)
				select @im_idPlayer, @iserverindex, ''26425'', 1, 0, 0, 0, 0, @ktime'
				exec sp_executesql @q1, N'@im_idPlayer char(7), @iserverindex char(2), @ktime bigint', @im_idPlayer, @iserverindex, @ktime

				set @q1 = '

				insert into EOCRM.MANAGE_DBF.dbo.tblEvent_Halloween_2007 (serverindex, m_idPlayer)
				select @iserverindex, @im_idPlayer'
				exec sp_executesql @q1, N'@im_idPlayer char(7), @iserverindex char(2)', @im_idPlayer, @iserverindex

				set @q1 = '
				SELECT 	Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption, m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, m_dwKeepTime, nRandomOptItemId
				FROM ITEM_SEND_TBL 
				WHERE m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0'
				exec sp_executesql @q1, N'@im_idPlayer char(7), @iserverindex char(2)', @im_idPlayer, @iserverindex

			end

			else

			begin
				SELECT 	Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption, m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, m_dwKeepTime, nRandomOptItemId
				FROM ITEM_SEND_TBL 
				WHERE m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0
			end
		end
		else
		begin

			SELECT 	Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption, m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, m_dwKeepTime, nRandomOptItemId
			FROM ITEM_SEND_TBL 
			WHERE m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0

		end*/
		declare @q1 nvarchar(4000)

/*		if ((getdate() >= '2007-12-23 00:00:00') and (getdate() <= '2007-12-25 23:59:59'))
		begin
			if not exists (select * from tblevent_2007_xmas where m_idPlayer = @im_idPlayer)
			begin
				declare @m_dwSex int
				declare @xmas_Item varchar(32)
				select @m_dwSex = m_dwSex from CHARACTER_TBL where m_idPlayer = @im_idPlayer
				if @m_dwSex = 0
				begin
					set @xmas_Item = '26339'
				end
				else
				begin
					set @xmas_Item = '26340'
				end

				set @q1 = 'insert into ITEM_SEND_TBL(m_idPlayer, serverindex, Item_Name, Item_count, m_nAbilityOption, idSender)
					   select @im_idPlayer, ''01'', @xmas_Item, 1, 0, ''0000000'''
				exec sp_executesql @q1, N'@im_idPlayer char(7), @xmas_Item varchar(32)', @im_idPlayer, @xmas_Item

				insert into tblevent_2007_xmas (m_idPlayer)
				select @im_idPlayer
	
				set @q1 = 'SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
						m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, m_dwKeepTime
					FROM ITEM_SEND_TBL
					WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0'
				exec sp_executesql @q1, N'@im_idPlayer char(7), @iserverindex char(2)', @im_idPlayer, @iserverindex
			end
			else
			begin
				set @q1 = 'SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
				m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, m_dwKeepTime
				FROM ITEM_SEND_TBL
				WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0'
				exec sp_executesql @q1, N'@im_idPlayer char(7), @iserverindex char(2)', @im_idPlayer, @iserverindex
			end
		end*/
		if ((getdate() >= '2007-12-31 00:00:00') and (getdate() <= '2007-12-31 23:59:59'))
		begin
			if not exists (select * from tblevent_2007_newyear where m_idPlayer = @im_idPlayer)
			begin
				declare @newyear_Item varchar(32)
				set @newyear_Item = '2904'
				set @q1 = 'insert into ITEM_SEND_TBL(m_idPlayer, serverindex, Item_Name, Item_count, m_nAbilityOption, idSender)
					   select @im_idPlayer, ''01'', @newyear_Item, 5, 0, ''0000000'''
				exec sp_executesql @q1, N'@im_idPlayer char(7), @newyear_Item varchar(32)', @im_idPlayer, @newyear_Item

				insert into tblevent_2007_newyear (m_idPlayer)
				select @im_idPlayer

				set @q1 = 'SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
						m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, adwItemId4, m_dwKeepTime, nRandomOptItemId
					FROM ITEM_SEND_TBL
					WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0'
				exec sp_executesql @q1, N'@im_idPlayer char(7), @iserverindex char(2)', @im_idPlayer, @iserverindex
			end
			else
			begin
				set @q1 = 'SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
						m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, adwItemId4, m_dwKeepTime, nRandomOptItemId
				FROM ITEM_SEND_TBL
				WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0'
				exec sp_executesql @q1, N'@im_idPlayer char(7), @iserverindex char(2)', @im_idPlayer, @iserverindex
			end
		end
		else
		begin
			set @q1 = 'SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
					m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, adwItemId4, m_dwKeepTime, nRandomOptItemId
				FROM ITEM_SEND_TBL
				WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0'
			exec sp_executesql @q1, N'@im_idPlayer char(7), @iserverindex char(2)', @im_idPlayer, @iserverindex
		end
		RETURN
	END
/*
	

Item confirmation
	 ex ) 
	 CHARACTER_STR 'S4',@im_idPlayer,@iserverindex
	 CHARACTER_STR 'S4','000001','01'

*/

ELSE
IF @iGu = 'S5' -- From table after item utmost urgency item elimination
	BEGIN
--		DELETE ITEM_SEND_TBL 
		UPDATE ITEM_SEND_TBL SET ProvideDt=getdate(), ItemFlag=1
 		 WHERE	m_nNo  = @iplayerslot
		IF @@ROWCOUNT = 0
		SELECT fError = '0'
		ELSE
		SELECT fError = '1'
		RETURN
	END
/*
	
From table after item utmost urgency item elimination
	 ex ) 
	 CHARACTER_STR 'S5',@im_idPlayer,@iserverindex,@iaccount
	 CHARACTER_STR 'S5','000001','01','Broom',1,1
*/

ELSE
IF @iGu = 'S6' -- The item confirmation which will eliminate
	BEGIN
		SELECT 	Item_Name, 
					Item_count,
					m_nAbilityOption,
					m_nNo,
					State,
					m_bItemResist,
					m_nResistAbilityOption
			FROM ITEM_REMOVE_TBL 
 		 WHERE	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
			  AND  	ItemFlag = 0
	RETURN
	END
/*
	Item confirmation
	ex )
	 CHARACTER_STR 'S6',@im_idPlayer,@iserverindex
	 CHARACTER_STR 'S6','000001','01'
*/	

ELSE
IF @iGu = 'S7' -- After item eliminating from table item elimination 
	BEGIN
--		DELETE  ITEM_REMOVE_TBL 
		UPDATE ITEM_REMOVE_TBL SET DeleteDt=getdate(), ItemFlag=1
 		 WHERE	m_nNo  = @iplayerslot

		IF @@ROWCOUNT = 0
		SELECT fError = '0'
		ELSE
		SELECT fError = '1'
		RETURN
	END
/*
	 From table after item utmost urgency item elimination
	 ex ) 
	 CHARACTER_STR 'S7',@im_idPlayer,@iserverindex,@iaccount
	 CHARACTER_STR 'S7','000001','01','Broom',1,1
*/

IF @iGu = 'S8' -- The data whole bringing,
	BEGIN
				--PRINT @iaccount

				DECLARE @om_chLoginAuthority CHAR(1)
				-- Fallback only. Join uses CHARACTER_TBL.m_chAuthority when that value is a known auth character.
				SET @om_chLoginAuthority = 'F'
				SELECT @om_chLoginAuthority = m_chLoginAuthority
				  FROM ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL
				 WHERE lower(account) = lower(@iaccount)
				IF @om_chLoginAuthority IS NULL OR @om_chLoginAuthority = ''
					SET @om_chLoginAuthority = 'F'
			--	INSERT INTO [ONLINE_TBL] ([account] ,[name]) VALUES(@iaccount,@im_idPlayer)
				SELECT	m_chLoginAuthority = @om_chLoginAuthority,
								
								B.m_Bank,
								B.m_BankPw,
								B.m_apIndex_Bank,

								BE.m_extBank,
								BE.m_BankPiercing,

					--			GB.m_GuildBank,

					--			GBE.m_extGuildBank,
					--			GBE.m_GuildBankPiercing,

								I.m_Inventory,
								I.m_apIndex,
								I.m_dwObjIndex,
								I.m_adwEquipment,

								IE.m_extInventory,
								IE.m_InventoryPiercing,

								TB.m_aSlotApplet,
								TB.m_aSlotQueue,
								TB.m_SkillBar,

								TBI.m_aSlotItem,
								
								C.account,
								C.serverindex,
								C.playerslot,
								C.m_idPlayer,

								C.m_szName,
								C.m_vScale_x,
								C.m_dwMotion,
								C.dwWorldID,
								C.m_vPos_x,
								C.m_vPos_y,
								C.m_vPos_z,
								C.m_fAngle,
								C.m_szCharacterKey,
								C.m_nHitPoint,
								C.m_nManaPoint,
								C.m_nFatiguePoint,
								C.m_dwSkinSet,
								C.m_dwHairMesh,
								C.m_dwHairColor,
								C.m_dwHeadMesh,
								C.m_dwSex,
								C.m_dwRideItemIdx,
								C.m_dwGold,
								C.m_nJob,
								C.m_idparty,
								C.m_nNumKill,
								C.m_idMuerderer,
								C.m_nSlaughter,
								C.m_nFame,
								C.m_pActMover,
								C.m_nStr,
								C.m_nSta,
								C.m_nDex,
								C.m_nInt,
								C.m_nLevel,
								C.m_nExp1,
								C.m_nExp2,
								C.m_nFuel,
								C.m_tmAccFuel,
								C.m_dwSkillPoint,
								C.m_idMarkingWorld,
								C.m_vMarkingPos_x,
								C.m_vMarkingPos_y,
								C.m_vMarkingPos_z,
								C.m_nRemainGP,
								C.m_nRemainLP,
								C.m_nFlightLv,
								C.m_nFxp,
								C.m_dwMode,
								C.m_nDeathExp,
								C.m_nDeathLevel,
								C.m_aJobSkill,
								C.m_aJobLv,
								C.m_lpQuestCntArray,
								C.m_dwIndex,
								C.m_nMessengerState,
								C.m_dwReturnWorldID,
								C.m_vReturnPos_x,
								C.m_vReturnPos_y,
								C.m_vReturnPos_z,
								C.TotalPlayTime,
								C.m_dwFlyTime,
								C.m_nMaximumLevel,
								C.m_tGuildMember,
								C.m_chAuthority,
m_aCompleteQuest = ISNULL(C.m_aCompleteQuest,'$'),
							--	C.m_aCompleteQuest,
								C.m_idCompany,
								
								

								BIL.m_dwSMTime,
								m_dwSMTime = ISNULL(BIL.m_dwSMTime,'NULL')	,
								SkillInfluence = ISNULL(SKI.SkillInfluence,'$'),
					--			SKI.SkillInfluence,

								IST.m_nNo,
								IST.Item_Name,
								IST.Item_count,
								IST.m_nAbilityOption,
								--IST.State,
								IST.m_bItemResist,
								IST.m_nResistAbilityOption,

								m_idGuild = ISNULL(G.m_idGuild,'0'),
								m_idWar = ISNULL(G.m_idWar,'0'),

						last_connect = @last_connect
						
						FROM CHARACTER_TBL C
						inner join TASKBAR_TBL TB on C.m_idPlayer = TB.m_idPlayer and C.serverindex = TB.serverindex
						inner join TASKBAR_ITEM_TBL TBI on TB.m_idPlayer = TBI.m_idPlayer and TB.serverindex = TBI.serverindex
						inner join INVENTORY_TBL I on TBI.m_idPlayer = I.m_idPlayer and TBI.serverindex = I.serverindex
						inner join SKILLINFLUENCE_TBL SKI on I.m_idPlayer = SKI.m_idPlayer and I.serverindex = SKI.serverindex
						inner join INVENTORY_EXT_TBL IE on SKI.m_idPlayer = IE.m_idPlayer and SKI.serverindex = IE.serverindex
						inner join BANK_EXT_TBL BE on IE.m_idPlayer = BE.m_idPlayer and IE.serverindex = BE.serverindex
						inner join BANK_TBL B on BE.m_idPlayer = B.m_idPlayer and BE.serverindex = B.serverindex
						left outer join ITEM_SEND_TBL IST on C.m_idPlayer = IST.m_idPlayer and C.serverindex = IST.serverindex
						left outer join BILING_ITEM_TBL BIL on C.m_idPlayer = BIL.m_idPlayer and C.serverindex = BIL.serverindex
						left outer join GUILD_MEMBER_TBL G on C.m_idPlayer = G.m_idPlayer and C.serverindex = G.serverindex
						WHERE C.m_idPlayer = @im_idPlayer and C.serverindex = @iserverindex 
/*
								 FROM 	CHARACTER_TBL C,
								 TASKBAR_TBL TB,
								 TASKBAR_ITEM_TBL TBI,
								 INVENTORY_TBL I,
								 SKILLINFLUENCE_TBL SKI,
								 INVENTORY_EXT_TBL IE,								
						--		GUILD_BANK_TBL GB,
						--		GUILD_BANK_EXT_TBL GBE,
						--		GUILD_MEMBER_TBL G,
						--		 ITEM_SEND_TBL IST,
				 				 BANK_EXT_TBL BE,
								 BANK_TBL B
						--		 BILING_ITEM_TBL BIL
				WHERE  C.m_idPlayer   = @im_idPlayer
				     AND 	C.serverindex  = @iserverindex
					  AND	C.m_idPlayer   = TB.m_idPlayer
				     AND 	C.serverindex  = TB.serverindex
				     AND 	TB.m_idPlayer   = TBI.m_idPlayer
				     AND 	TB.serverindex  = TBI.serverindex
				     AND	TBI.m_idPlayer   = I.m_idPlayer
				     AND 	TBI.serverindex  = I.serverindex
				     AND 	I.m_idPlayer   = SKI.m_idPlayer
				     AND 	I.serverindex  = SKI.serverindex
				     AND 	SKI.m_idPlayer   = IE.m_idPlayer
				     AND 	SKI.serverindex  = IE.serverindex
				--	  AND  IE.serverindex = IST.serverindex
				--	  AND  IE.m_idPlayer = IST.m_idPlayer
					--  AND  GB.serverindex = GBE.serverindex
					 -- AND  GB.m_idPlayer = GBE.m_idPlayer
					 -- AND  GBE.serverindex = IST.serverindex
					 -- AND  GBE.m_idPlayer = IST.m_idPlayer
					  AND  IE.serverindex = BE.serverindex
					  AND  IE.m_idPlayer = BE.m_idPlayer --IST^
					  AND  BE.serverindex = B.serverindex
					  AND  BE.m_idPlayer = B.m_idPlayer
				--	  AND  B.serverindex = BIL.serverindex
				--	  AND  B.m_idPlayer = BIL.m_idPlayer

			--		AND G.m_idPlayer = @im_idPlayer
			--		AND G.serverindex = @iserverindex
			--		AND GB.serverindex = @iserverindex
			--		AND GBE.serverindex = @iserverindex
			--		AND C.account = lower(@iaccount)
			*/

/*
								A.account,
								A.m_idPlayer,
								A.playerslot,
								A.serverindex,
								A.dwWorldID,
								A.m_szName,
								A.m_dwIndex,
								A.m_vScale_x,
								A.m_dwMotion,
								A.m_vPos_x,
								A.m_vPos_y,
								A.m_vPos_z,
								A.m_fAngle,
								A.m_szCharacterKey,
						--		A.m_idPlayer,
								A.m_nHitPoint,
								A.m_nManaPoint,
								A.m_nFatiguePoint,
						--		A.m_nFuel,
								A.m_dwSkinSet,
								A.m_dwHairMesh,
								A.m_dwHairColor,
								A.m_dwHeadMesh,
								A.m_dwSex,
								A.m_dwRideItemIdx,
								A.m_dwGold,
								A.m_nJob,
								A.m_pActMover,
								A.m_nStr,
								A.m_nSta,
								A.m_nDex,
								A.m_nInt,
								A.m_nLevel,
							--	A.m_nMaximumLevel,
								A.m_nExp1,
								A.m_nExp2,
								A.m_aJobSkill,
								A.m_aLicenseSkill,
								A.m_aJobLv,
								A.m_dwExpertLv,
								A.m_idMarkingWorld,

								A.m_vMarkingPos_x,
								A.m_vMarkingPos_y,
								A.m_vMarkingPos_z,
								A.m_nRemainGP,
								A.m_nRemainLP,
								A.m_nFlightLv,
								A.m_nFxp,
								A.m_nTxp,
								A.m_lpQuestCntArray,

								A.m_chAuthority,
								A.m_dwMode,
								A.m_idparty,
						
								A.m_nNumKill,
								A.m_idMuerderer,
								A.m_nSlaughter,
								A.m_nFame,
								A.m_nDeathExp,
								A.m_nDeathLevel,
								A.m_dwFlyTime,
								A.m_nMessengerState,
								A.End_Time,
								A.BlockTime,
								A.blockby,
								A.isblock,
								A.TotalPlayTime,
								A.CreateTime,
								A.m_dwSkillPoint,
								B.m_aSlotApplet,								
								B.m_aSlotQueue,
								B.m_SkillBar,
								C.m_aSlotItem,
								D.m_Inventory,
								D.m_apIndex,
								D.m_adwEquipment,
								D.m_dwObjIndex,
								m_idGuild = ISNULL(G.m_idGuild,'0'),

								m_idWar = ISNULL(G.m_idWar,'0'),
								A.m_tmAccFuel,
								A.m_tGuildMember,		
								m_dwSMTime = ISNULL(H.m_dwSMTime,'NULL')	,
								SkillInfluence = ISNULL(E.SkillInfluence,'$'),
								F.m_extInventory,																						 		
								F.m_InventoryPiercing,
								m_aCompleteQuest = ISNULL(A.m_aCompleteQuest,'$'),
								A.m_dwReturnWorldID,
								A.m_idCompany,
								A.m_vReturnPos_x,
								A.m_vReturnPos_y,
								A.m_vReturnPos_z
						
							
								, last_connect = @last_connect
				   FROM 	CHARACTER_TBL A
				   	inner join TASKBAR_TBL B on A.m_idPlayer   = B.m_idPlayer and A.serverindex  = B.serverindex
					inner join TASKBAR_ITEM_TBL C on B.m_idPlayer   = C.m_idPlayer and B.serverindex  = C.serverindex
					inner join INVENTORY_TBL D on C.m_idPlayer   = D.m_idPlayer and C.serverindex  = D.serverindex
					inner join SKILLINFLUENCE_TBL E on D.m_idPlayer   = E.m_idPlayer and D.serverindex  = E.serverindex
					inner join INVENTORY_EXT_TBL F on E.m_idPlayer   = F.m_idPlayer and E.serverindex  = F.serverindex
					left outer join GUILD_MEMBER_TBL G on F.serverindex = G.serverindex and F.m_idPlayer = G.m_idPlayer
					left outer join BILING_ITEM_TBL H on F.serverindex = H.serverindex and F.m_idPlayer = H.m_idPlayer
			WHERE A.m_idPlayer = @im_idPlayer
					AND A.serverindex = @iserverindex
					--AND A.account = lower(@iaccount)
		/*						TASKBAR_TBL B,
								TASKBAR_ITEM_TBL C,
								INVENTORY_TBL D,
								SKILLINFLUENCE_TBL E,
								INVENTORY_EXT_TBL F,								
								GUILD_MEMBER_TBL G
				LEFT OUTER JOIN INVENTORY_EXT_TBL Z ON Z.serverindex = G.serverindex AND
														  Z.m_idPlayer = G.m_idPlayer 
														  , BILING_ITEM_TBL H
				LEFT OUTER JOIN INVENTORY_EXT_TBL X ON X.serverindex = H.serverindex AND
														  X.m_idPlayer = H.m_idPlayer
													      
				WHERE  A.m_idPlayer   = @im_idPlayer
				     AND 	A.serverindex  = @iserverindex
					  AND	A.m_idPlayer   = B.m_idPlayer
				     AND 	A.serverindex  = B.serverindex
				     AND 	B.m_idPlayer   = C.m_idPlayer
				     AND 	B.serverindex  = C.serverindex
				     AND 	C.m_idPlayer   = D.m_idPlayer
				     AND 	C.serverindex  = D.serverindex
				     AND 	D.m_idPlayer   = E.m_idPlayer
				     AND 	D.serverindex  = E.serverindex
				     AND 	E.m_idPlayer   = F.m_idPlayer
				     AND 	E.serverindex  = F.serverindex
					  AND  Z.serverindex = G.serverindex
					  AND  Z.m_idPlayer = G.m_idPlayer
					  AND  X.serverindex = H.serverindex
					  AND  X.m_idPlayer = H.m_idPlayer
					AND A.account = lower(@iaccount)
					*/

				-- Bank information account stars bringing
	
 	/*			DECLARE @bank TABLE (m_idPlayer CHAR(6),serverindex CHAR(2),playerslot INT)
 
 				INSERT @bank
 				(m_idPlayer,serverindex,playerslot)
               SELECT m_idPlayer,serverindex,playerslot 
               FROM CHARACTER_TBL 
               WHERE account = @iaccount 
               AND isblock = 'F'
               ORDER BY playerslot
*/
				SELECT  a.m_idPlayer,
								c.playerslot,
 								a.m_Bank,
								a.m_apIndex_Bank,
								a.m_dwObjIndex_Bank,
								a.m_dwGoldBank,
								a.m_BankPw,				 		
								b.m_extBank,
                            b.m_BankPiercing   --, b.szBankPet
				   FROM 	dbo.BANK_TBL a,
                            dbo.BANK_EXT_TBL b,	
                            dbo.CHARACTER_TBL  c
               WHERE		a.m_idPlayer = @im_idPlayer
						AND	a.serverindex = @iserverindex
						AND b.m_idPlayer = @im_idPlayer
						AND b.serverindex = @iserverindex
						AND c.m_idPlayer = @im_idPlayer
						AND	c.serverindex = @iserverindex
						AND c.isblock = 'F'
						ORDER BY c.playerslot 	
			   --a.m_idPlayer = b.m_idPlayer
                    --AND a.serverindex = b.serverindex
                   -- AND b.m_idPlayer = c.m_idPlayer
                   -- AND b.serverindex = c.serverindex
 					--AND c.account = lower(@iaccount)
                --    AND c.isblock = 'F'
				--ORDER BY c.playerslot
				*/
	

		RETURN
	END
/*
	
	 The data whole bringing, New
	 ex ) 
	 CHARACTER_STR 'S8',@im_idPlayer,@iserverindex,@iaccount
	 CHARACTER_STR 'S8','425120','01','ata3k'
*/
ELSE
IF @iGu = 'U1' -- Character store
    BEGIN
        SET NOCOUNT ON;
        DECLARE @saveOwnsTransaction bit;
        SET @saveOwnsTransaction = CASE WHEN @@TRANCOUNT = 0 THEN 1 ELSE 0 END;
        IF @saveOwnsTransaction = 1 BEGIN TRANSACTION;
        ELSE SAVE TRANSACTION CharacterSavePoint;
        BEGIN TRY
		--DELETE FROM ONLINE_TBL WHERE name = @im_idPlayer
		UPDATE CHARACTER_TBL
		      SET	dwWorldID 				= @idwWorldID,
						m_dwIndex 				= @im_dwIndex,			
					--	m_dwSex	 				= @im_dwSex,
					--	m_vScale_x 				= @im_vScale_x,						
					--	m_dwMotion 				= @im_dwMotion,
						m_vPos_x 					= @im_vPos_x,
						m_vPos_y 					= @im_vPos_y,
						m_vPos_z 					= @im_vPos_z,
m_szCharacterKey 	= @im_szCharacterKey,
--m_fAngle 					= @im_fAngle,
						m_dwSkinSet			= @im_dwSkinSet,
						m_dwHairMesh    	= @im_dwHairMesh,
						m_dwHairColor	    	= @im_dwHairColor,
						m_dwHeadMesh	   	= @im_dwHeadMesh,  -- 2004/11/08 Addition  
							m_dwSex	 				= @im_dwSex,
						m_vScale_x 				= @im_vScale_x,						
						m_dwMotion 				= @im_dwMotion,
						m_fAngle 					= @im_fAngle,
						

						m_nHitPoint 				= @im_nHitPoint,
						m_nManaPoint 			= @im_nManaPoint,
						m_nFatiguePoint 		= @im_nFatiguePoint,

						m_nFuel						= @im_nFuel,
						m_dwRideItemIdx 		= @im_dwRideItemIdx,
						m_dwGold 					= @im_dwGold,
						m_nJob 						= @im_nJob,
						m_pActMover 			= @im_pActMover,
						m_nStr 						= @im_nStr,
						m_nSta 						= @im_nSta,
						m_nDex 						= @im_nDex,
						m_nInt 						= @im_nInt,

						m_nLevel 					= @im_nLevel,
						m_nMaximumLevel	= CASE WHEN m_nMaximumLevel < @im_nLevel THEN @im_nLevel ELSE m_nMaximumLevel END,
						m_nExp1	 				= @im_nExp1,
						m_nExp2 					= @im_nExp2,
						m_aJobSkill 				= @im_aJobSkill,
						m_aLicenseSkill 		= @im_aLicenseSkill,
						m_aJobLv 					= @im_aJobLv,
						m_dwExpertLv 			= @im_dwExpertLv,
						m_idMarkingWorld 	= @im_idMarkingWorld,
						m_vMarkingPos_x 	= @im_vMarkingPos_x,
						m_vMarkingPos_y 	= @im_vMarkingPos_y,
						m_vMarkingPos_z 	= @im_vMarkingPos_z,
						m_nRemainGP 			= @im_nRemainGP,
						m_nRemainLP 			= @im_nRemainLP,
						m_nFlightLv 				= @im_nFlightLv,
						m_nFxp 						= @im_nFxp,
						m_nTxp 						= @im_nTxp,
						m_lpQuestCntArray 	= @im_lpQuestCntArray,
					--	m_chAuthority		= @im_chAuthority,
				m_aCompleteQuest = @im_aCompleteQuest,
						m_dwMode 				= @im_dwMode,
						m_idparty 					= @im_idparty,
					/*	m_nNumKill 				= @im_idMuerderer, --@im_nNumKill,	
						m_idMuerderer 		= @im_nNumKill,--@im_idMuerderer,
						m_nSlaughter 			= @im_nDeathExp,--@im_nSlaughter	,

						m_nFame 					= @im_nFame,	
				--		m_nDeathExp			= @im_dwFlyTime,--@im_nDeathExp,
				--		m_nDeathLevel			= @im_nDeathLevel,

					--	m_dwFlyTime				= @im_nDeathExp,--m_dwFlyTime + @im_dwFlyTime,
						m_dwFlyTime = @im_dwFlyTime,*/
						m_nNumKill = @im_nNumKill,
						m_idMuerderer = @im_idMuerderer,
						m_nSlaughter = @im_nSlaughter,
						m_nFame = @im_nFame,
						m_nDeathExp = @im_nDeathExp,
						m_nDeathLevel = @im_nDeathLevel,
						m_dwFlyTime = @im_dwFlyTime,

						m_nMessengerState = @im_nMessengerState,

						TotalPlayTime 			= TotalPlayTime + @iTotalPlayTime,
						m_tmAccFuel 			= @im_tmAccFuel,
						m_dwSkillPoint			= @im_dwSkillPoint,
						m_dwReturnWorldID= COALESCE(@im_dwReturnWorldID,m_dwReturnWorldID),
						m_idCompany			= m_idCompany, -- V5 omits company state.
						m_vReturnPos_x		= COALESCE(@im_vReturnPos_x,m_vReturnPos_x),
						m_vReturnPos_y		= COALESCE(@im_vReturnPos_y,m_vReturnPos_y),
						m_vReturnPos_z          = COALESCE(@im_vReturnPos_z,m_vReturnPos_z)
					
		 WHERE	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR('Character save missing mandatory CHARACTER_TBL row',16,1);

-- 		if object_id('QUEST_TBL') is not null
-- 			EXEC QUEST_STR 'A1',@im_idPlayer,@iserverindex,@im_lpQuestCntArray

		--Relation of [song] present three request fact Bill rings
		IF @im_dwSMTime > '' 
			BEGIN
				IF EXISTS(SELECT * FROM BILING_ITEM_TBL WHERE m_idPlayer= @im_idPlayer  AND serverindex 	= @iserverindex)
				UPDATE BILING_ITEM_TBL
						SET m_dwSMTime = @im_dwSMTime
				 WHERE	m_idPlayer   				= @im_idPlayer 	
					  AND 	serverindex 				= @iserverindex
				ELSE
				INSERT BILING_ITEM_TBL
					(m_idPlayer,serverindex,m_dwSMTime)
				VALUES
					(@im_idPlayer,@iserverindex,@im_dwSMTime)
			END
		ELSE
			 DELETE BILING_ITEM_TBL
			 WHERE	m_idPlayer   				= @im_idPlayer 	
			      AND 	serverindex 				= @iserverindex

			
 /*		UPDATE 	CARD_CUBE_TBL 
 				SET m_Card 						= @im_Card,
 						m_apIndex_Card 		= @im_Index_Card,
 						m_dwObjIndex_Card= @im_ObjIndex_Card,
 						m_Cube 						= @im_Cube,
 						m_apIndex_Cube 	= @im_Index_Cube,
 						m_dwObjIndex_Cube=@im_ObjIndex_Cube 
 		 WHERE	m_idPlayer   				= @im_idPlayer 	
 			  AND 	serverindex 				= @iserverindex
	*/	
		UPDATE INVENTORY_TBL 
		      SET 	m_Inventory 				= @im_Inventory,
						m_apIndex 				= @im_apIndex,
						m_adwEquipment 	= @im_adwEquipment,
						m_dwObjIndex 			= @im_dwObjIndex
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR('Character save missing mandatory INVENTORY_TBL row',16,1);
		
		
		UPDATE TASKBAR_TBL 
			  SET 	m_aSlotApplet 			= @im_aSlotApplet,
						m_aSlotQueue 			= @im_aSlotQueue,
						m_SkillBar					= @im_SkillBar
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR('Character save missing mandatory TASKBAR_TBL row',16,1);


		UPDATE TASKBAR_ITEM_TBL 
			  SET 	m_aSlotItem 				= @im_aSlotItem						
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR('Character save missing mandatory TASKBAR_ITEM_TBL row',16,1);

		UPDATE BANK_TBL 
			  SET 	m_Bank 						= @im_Bank,
						m_apIndex_Bank 		= @im_apIndex_Bank, 
						m_dwObjIndex_Bank = @im_dwObjIndex_Bank, 
						m_dwGoldBank 		= @im_dwGoldBank
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR('Character save missing mandatory BANK_TBL row',16,1);
		

		UPDATE SKILLINFLUENCE_TBL
			 SET SkillInfluence = @iSkillInfluence
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR('Character save missing mandatory SKILLINFLUENCE_TBL row',16,1);

		UPDATE INVENTORY_EXT_TBL 
		SET m_extInventory = COALESCE(@im_extInventory,m_extInventory),
		    m_InventoryPiercing = COALESCE(@im_InventoryPiercing,m_InventoryPiercing)
		    --, szInventoryPet = @iszInventoryPet
		WHERE m_idPlayer = @im_idPlayer AND serverindex = @iserverindex
		
		UPDATE BANK_EXT_TBL 
		SET m_extBank = COALESCE(@im_extBank,m_extBank)
		 , m_BankPiercing = COALESCE(@im_BankPiercing,m_BankPiercing)
		   -- , szBankPet = @iszBankPet
		WHERE m_idPlayer = @im_idPlayer AND serverindex = @iserverindex


        IF @saveOwnsTransaction = 1 COMMIT TRANSACTION;
        SELECT fError = '1', fText = 'OK';
        RETURN;
        END TRY
        BEGIN CATCH
            DECLARE @saveError nvarchar(2048);
            SET @saveError = ERROR_MESSAGE();
            IF @saveOwnsTransaction = 1 AND XACT_STATE() <> 0 ROLLBACK TRANSACTION;
            ELSE IF @saveOwnsTransaction = 0 AND XACT_STATE() = 1
                ROLLBACK TRANSACTION CharacterSavePoint;
            -- A doomed caller-owned transaction is rolled back by CQueryTransaction.
            RAISERROR('%s',16,1,@saveError);
            RETURN;
        END CATCH
    END
/*
	
Information update
	 ex ) 
	 CHARACTER_STR 'U1', ALL ...
	 CHARACTER_STR 'U1','000001','01' ...
*/

ELSE
IF @iGu = 'U2' -- Total use time correction
	BEGIN
		UPDATE CHARACTER_TBL
		      SET	TotalPlayTime 			= TotalPlayTime + @iplayerslot 
		 WHERE	m_szName  				= @im_szName 	
			  AND 	serverindex 				= @iserverindex
		RETURN
	END

/*

	Total use time correction
	 ex ) 
	 CHARACTER_STR 'U2','',@iserverindex,'',@im_szName,@iplayerslot (@iTotalPlayTime)
	 CHARACTER_STR 'U2','','01','','beat',10234
*/

ELSE
IF @iGu = 'U3' --Total use time correction new
	BEGIN
		UPDATE CHARACTER_TBL
		      SET	TotalPlayTime 			= TotalPlayTime + @iplayerslot 
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
		RETURN
	END
/*

	Total use time correction (new)
	 ex ) 
	 CHARACTER_STR 'U3',@im_idPlayer,@iserverindex,'','',@iplayerslot (@iTotalPlayTime)

	 CHARACTER_STR 'U3','000001','01','','',10234
*/

ELSE
IF @iGu = 'U4' --Character life fringe land
	BEGIN
		IF EXISTS(SELECT m_idPlayer FROM CHARACTER_TBL WHERE lower(m_szName)  = lower(@im_szName)  AND serverindex	= @iserverindex)
			BEGIN
				SELECT fError = '0'
			END
		ELSE
			BEGIN
				UPDATE CHARACTER_TBL
				      SET	m_szName			= @im_szName
				 WHERE 	m_idPlayer   				= @im_idPlayer 	
					  AND 	serverindex 				= @iserverindex
				SELECT fError = '1'
			END
		RETURN
	END

/*


Character life fringe land 
ex) 
CHARACTER_STR ' U4' @im_idPlayer, @iserverindex, @iaccount and @im_szName 
CHARACTER_STR ' U4' ' 000001' ' 01' ' ' ' The morning star princess'
*/
ELSE
IF @iGu = 'D1' -- Transactional removal of this character's owned state.
BEGIN
    SET NOCOUNT ON;
    IF @im_szName=''
    BEGIN SELECT fError='1',fText='Resident number error'; RETURN; END;
    DECLARE @deleteOwnsTransaction bit,@deleteGuildID char(6),@deleteLastID int;
    SET @deleteOwnsTransaction=CASE WHEN @@TRANCOUNT=0 THEN 1 ELSE 0 END;
    BEGIN TRY
        IF @deleteOwnsTransaction=1 BEGIN TRANSACTION;
        ELSE SAVE TRANSACTION CharacterDeletePoint;
        -- Use the same allocator-before-character lock order as I1.
        SET @deleteLastID=0;
        SELECT @deleteLastID=last_id FROM dbo.V5_PLAYER_ID_ALLOCATOR WITH (UPDLOCK,HOLDLOCK)
            WHERE serverindex=@iserverindex;
        IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
            WHERE m_idPlayer=@im_idPlayer AND serverindex=@iserverindex AND account=@iaccount)
        BEGIN
            IF @deleteOwnsTransaction=1 ROLLBACK TRANSACTION;
            ELSE ROLLBACK TRANSACTION CharacterDeletePoint;
            SELECT fError='1',fText='Character/account mismatch'; RETURN;
        END;
        IF EXISTS(SELECT 1 FROM dbo.GUILD_MEMBER_TBL WHERE m_idPlayer=@im_idPlayer
            AND serverindex=@iserverindex AND m_idWar>0)
        BEGIN
            IF @deleteOwnsTransaction=1 ROLLBACK TRANSACTION;
            ELSE ROLLBACK TRANSACTION CharacterDeletePoint;
            SELECT fError='3',fText='In before guild'; RETURN;
        END;
        SET @deleteGuildID=NULL;
        SELECT @deleteGuildID=m_idGuild FROM dbo.GUILD_MEMBER_TBL
            WHERE m_idPlayer=@im_idPlayer AND serverindex=@iserverindex;
        IF @deleteLastID<CONVERT(int,@im_idPlayer)
        BEGIN
            IF EXISTS(SELECT 1 FROM dbo.V5_PLAYER_ID_ALLOCATOR WHERE serverindex=@iserverindex)
                UPDATE dbo.V5_PLAYER_ID_ALLOCATOR SET last_id=CONVERT(int,@im_idPlayer) WHERE serverindex=@iserverindex;
            ELSE INSERT dbo.V5_PLAYER_ID_ALLOCATOR(serverindex,last_id) VALUES(@iserverindex,CONVERT(int,@im_idPlayer));
        END;
        IF NOT EXISTS(SELECT 1 FROM dbo.V5_DELETED_PLAYER WITH (UPDLOCK,HOLDLOCK)
            WHERE serverindex=@iserverindex AND m_idPlayer=@im_idPlayer)
            INSERT dbo.V5_DELETED_PLAYER(serverindex,m_idPlayer,deleted_at)
                VALUES(@iserverindex,@im_idPlayer,GETUTCDATE());
        DELETE FROM dbo.[INVENTORY_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[BANK_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[TASKBAR_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[TASKBAR_ITEM_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[SKILLINFLUENCE_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[INVENTORY_EXT_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[BANK_EXT_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[BILING_ITEM_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[QUEST_TBL] WHERE [m_idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[tblPocket] WHERE [idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[tblPocketExt] WHERE [idPlayer]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.[tblSkillPoint] WHERE [PlayerID]=@im_idPlayer AND serverindex=@iserverindex;
        DELETE FROM dbo.CHARACTER_TBL WHERE m_idPlayer=@im_idPlayer AND serverindex=@iserverindex AND account=@iaccount;
        IF @@ROWCOUNT<>1 RAISERROR('Character deletion lost its owned row',16,1);
        UPDATE dbo.MESSENGER_TBL SET State='D' WHERE serverindex=@iserverindex
            AND (m_idPlayer=@im_idPlayer OR f_idPlayer=@im_idPlayer);
        -- Guild membership is intentionally retained for CoreServer's existing removal handshake.
        -- Mail, logs, other players' shared/reference records and pending item queues are retained.
        IF @deleteOwnsTransaction=1 COMMIT TRANSACTION;
        IF @deleteGuildID IS NOT NULL SELECT fError='4',fText=@deleteGuildID;
        ELSE SELECT fError='0',fText='DELETE OK';
    END TRY
    BEGIN CATCH
        DECLARE @deleteError nvarchar(2048); SET @deleteError=ERROR_MESSAGE();
        IF @deleteOwnsTransaction=1 AND XACT_STATE()<>0 ROLLBACK TRANSACTION;
        ELSE IF @deleteOwnsTransaction=0 AND XACT_STATE()=1 ROLLBACK TRANSACTION CharacterDeletePoint;
        SELECT fError='2',fText=@deleteError;
    END CATCH;
    RETURN;
END
ELSE
IF @iGu = 'I1' -- Create a character from the explicitly installed V5 profile.
BEGIN
    SET NOCOUNT ON;
        -- No authoritative historical starter templates are bundled. A deliberate
        -- reviewed profile/import must supply exactly one complete row per sex.
        IF @im_dwSex NOT IN (0,1)
            OR (SELECT COUNT_BIG(*) FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex)) <> 1
            OR EXISTS(SELECT 1 FROM dbo.BASE_VALUE_TBL
                WHERE g_nSex=CONVERT(char(1),@im_dwSex) AND (
                [g_nSex] IS NULL
                OR [m_vScale_x] IS NULL
                OR [m_dwMotion] IS NULL
                OR [m_fAngle] IS NULL
                OR [m_nHitPoint] IS NULL
                OR [m_nManaPoint] IS NULL
                OR [m_nFatiguePoint] IS NULL
                OR [m_dwRideItemIdx] IS NULL
                OR [m_dwGold] IS NULL
                OR [m_nJob] IS NULL
                OR [m_pActMover] IS NULL
                OR [m_nStr] IS NULL
                OR [m_nSta] IS NULL
                OR [m_nDex] IS NULL
                OR [m_nInt] IS NULL
                OR [m_nLevel] IS NULL
                OR [m_nExp1] IS NULL
                OR [m_nExp2] IS NULL
                OR [m_aJobSkill] IS NULL
                OR [m_aLicenseSkill] IS NULL
                OR [m_aJobLv] IS NULL
                OR [m_dwExpertLv] IS NULL
                OR [m_idMarkingWorld] IS NULL
                OR [m_vMarkingPos_x] IS NULL
                OR [m_vMarkingPos_y] IS NULL
                OR [m_vMarkingPos_z] IS NULL
                OR [m_nRemainGP] IS NULL
                OR [m_nRemainLP] IS NULL
                OR [m_nFlightLv] IS NULL
                OR [m_nFxp] IS NULL
                OR [m_nTxp] IS NULL
                OR [m_lpQuestCntArray] IS NULL
                OR [m_chAuthority] IS NULL
                OR [m_dwMode] IS NULL
                OR [blockby] IS NULL
                OR [TotalPlayTime] IS NULL
                OR [isblock] IS NULL
                OR [m_Inventory] IS NULL
                OR [m_apIndex] IS NULL
                OR [m_adwEquipment] IS NULL
                OR [m_aSlotApplet] IS NULL
                OR [m_aSlotItem] IS NULL
                OR [m_aSlotQueue] IS NULL
                OR [m_SkillBar] IS NULL
                OR [m_dwObjIndex] IS NULL
                OR [m_Card] IS NULL
                OR [m_Cube] IS NULL
                OR [m_apIndex_Card] IS NULL
                OR [m_dwObjIndex_Card] IS NULL
                OR [m_apIndex_Cube] IS NULL
                OR [m_dwObjIndex_Cube] IS NULL
                OR [m_idparty] IS NULL
                OR [m_nNumKill] IS NULL
                OR [m_idMuerderer] IS NULL
                OR [m_nSlaughter] IS NULL
                OR [m_nFame] IS NULL
                OR [m_nDeathExp] IS NULL
                OR [m_nDeathLevel] IS NULL
                OR [m_dwFlyTime] IS NULL
                OR [m_nMessengerState] IS NULL
                OR [m_Bank] IS NULL
                OR [m_apIndex_Bank] IS NULL
                OR [m_dwObjIndex_Bank] IS NULL
                OR [m_dwGoldBank] IS NULL
                OR m_vScale_x <= 0
                OR m_nHitPoint <= 0
                OR m_nLevel <= 0
                OR RIGHT([m_Bank],1) <> '$'
                OR DATALENGTH([m_Bank]) > 7499
                OR RIGHT([m_Card],1) <> '$'
                OR DATALENGTH([m_Card]) > 3999
                OR RIGHT([m_Cube],1) <> '$'
                OR DATALENGTH([m_Cube]) > 3999
                OR RIGHT([m_Inventory],1) <> '$'
                OR DATALENGTH([m_Inventory]) > 11999
                OR RIGHT([m_aJobLv],1) <> '$'
                OR DATALENGTH([m_aJobLv]) > 499
                OR RIGHT([m_aJobSkill],1) <> '$'
                OR DATALENGTH([m_aJobSkill]) > 1023
                OR RIGHT([m_aLicenseSkill],1) <> '$'
                OR DATALENGTH([m_aLicenseSkill]) > 1023
                OR RIGHT([m_aSlotApplet],1) <> '$'
                OR DATALENGTH([m_aSlotApplet]) > 3095
                OR RIGHT([m_aSlotItem],1) <> '$'
                OR DATALENGTH([m_aSlotItem]) > 6191
                OR RIGHT([m_aSlotQueue],1) <> '$'
                OR DATALENGTH([m_aSlotQueue]) > 1023
                OR RIGHT([m_adwEquipment],1) <> '$'
                OR DATALENGTH([m_adwEquipment]) > 499
                OR RIGHT([m_apIndex],1) <> '$'
                OR DATALENGTH([m_apIndex]) > 499
                OR RIGHT([m_apIndex_Bank],1) <> '$'
                OR DATALENGTH([m_apIndex_Bank]) > 511
                OR RIGHT([m_apIndex_Card],1) <> '$'
                OR DATALENGTH([m_apIndex_Card]) > 511
                OR RIGHT([m_apIndex_Cube],1) <> '$'
                OR DATALENGTH([m_apIndex_Cube]) > 511
                OR RIGHT([m_dwObjIndex],1) <> '$'
                OR DATALENGTH([m_dwObjIndex]) > 511
                OR RIGHT([m_dwObjIndex_Bank],1) <> '$'
                OR DATALENGTH([m_dwObjIndex_Bank]) > 511
                OR RIGHT([m_dwObjIndex_Card],1) <> '$'
                OR DATALENGTH([m_dwObjIndex_Card]) > 511
                OR RIGHT([m_dwObjIndex_Cube],1) <> '$'
                OR DATALENGTH([m_dwObjIndex_Cube]) > 511
                OR RIGHT([m_lpQuestCntArray],1) <> '$'
                OR DATALENGTH([m_lpQuestCntArray]) > 3071))
        BEGIN
            SELECT fError='2', fText='Starter template missing or invalid; apply the reviewed V5 starter profile or import verified templates';
            RETURN;
        END

    IF @iplayerslot NOT BETWEEN 0 AND 2
    BEGIN SELECT fError='2',fText='Invalid character slot'; RETURN; END;
    DECLARE @createOwnsTransaction bit, @createNextID int,
            @createPlayerID char(6), @createAuthority char(1);
    SET @createOwnsTransaction=CASE WHEN @@TRANCOUNT=0 THEN 1 ELSE 0 END;
    BEGIN TRY
        IF @createOwnsTransaction=1 BEGIN TRANSACTION;
        ELSE SAVE TRANSACTION CharacterCreatePoint;
        DECLARE @createTemplateCount int;
        SELECT @createTemplateCount=COUNT(*) FROM dbo.BASE_VALUE_TBL WITH (TABLOCK,HOLDLOCK)
            WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        IF @createTemplateCount<>1 RAISERROR('Starter profile changed during character creation',16,1);
        IF EXISTS(SELECT 1 FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex) AND (
[g_nSex] IS NULL
                OR [m_vScale_x] IS NULL
                OR [m_dwMotion] IS NULL
                OR [m_fAngle] IS NULL
                OR [m_nHitPoint] IS NULL
                OR [m_nManaPoint] IS NULL
                OR [m_nFatiguePoint] IS NULL
                OR [m_dwRideItemIdx] IS NULL
                OR [m_dwGold] IS NULL
                OR [m_nJob] IS NULL
                OR [m_pActMover] IS NULL
                OR [m_nStr] IS NULL
                OR [m_nSta] IS NULL
                OR [m_nDex] IS NULL
                OR [m_nInt] IS NULL
                OR [m_nLevel] IS NULL
                OR [m_nExp1] IS NULL
                OR [m_nExp2] IS NULL
                OR [m_aJobSkill] IS NULL
                OR [m_aLicenseSkill] IS NULL
                OR [m_aJobLv] IS NULL
                OR [m_dwExpertLv] IS NULL
                OR [m_idMarkingWorld] IS NULL
                OR [m_vMarkingPos_x] IS NULL
                OR [m_vMarkingPos_y] IS NULL
                OR [m_vMarkingPos_z] IS NULL
                OR [m_nRemainGP] IS NULL
                OR [m_nRemainLP] IS NULL
                OR [m_nFlightLv] IS NULL
                OR [m_nFxp] IS NULL
                OR [m_nTxp] IS NULL
                OR [m_lpQuestCntArray] IS NULL
                OR [m_chAuthority] IS NULL
                OR [m_dwMode] IS NULL
                OR [blockby] IS NULL
                OR [TotalPlayTime] IS NULL
                OR [isblock] IS NULL
                OR [m_Inventory] IS NULL
                OR [m_apIndex] IS NULL
                OR [m_adwEquipment] IS NULL
                OR [m_aSlotApplet] IS NULL
                OR [m_aSlotItem] IS NULL
                OR [m_aSlotQueue] IS NULL
                OR [m_SkillBar] IS NULL
                OR [m_dwObjIndex] IS NULL
                OR [m_Card] IS NULL
                OR [m_Cube] IS NULL
                OR [m_apIndex_Card] IS NULL
                OR [m_dwObjIndex_Card] IS NULL
                OR [m_apIndex_Cube] IS NULL
                OR [m_dwObjIndex_Cube] IS NULL
                OR [m_idparty] IS NULL
                OR [m_nNumKill] IS NULL
                OR [m_idMuerderer] IS NULL
                OR [m_nSlaughter] IS NULL
                OR [m_nFame] IS NULL
                OR [m_nDeathExp] IS NULL
                OR [m_nDeathLevel] IS NULL
                OR [m_dwFlyTime] IS NULL
                OR [m_nMessengerState] IS NULL
                OR [m_Bank] IS NULL
                OR [m_apIndex_Bank] IS NULL
                OR [m_dwObjIndex_Bank] IS NULL
                OR [m_dwGoldBank] IS NULL
                OR m_vScale_x <= 0
                OR m_nHitPoint <= 0
                OR m_nLevel <= 0
                OR RIGHT([m_Bank],1) <> '$'
                OR DATALENGTH([m_Bank]) > 7499
                OR RIGHT([m_Card],1) <> '$'
                OR DATALENGTH([m_Card]) > 3999
                OR RIGHT([m_Cube],1) <> '$'
                OR DATALENGTH([m_Cube]) > 3999
                OR RIGHT([m_Inventory],1) <> '$'
                OR DATALENGTH([m_Inventory]) > 11999
                OR RIGHT([m_aJobLv],1) <> '$'
                OR DATALENGTH([m_aJobLv]) > 499
                OR RIGHT([m_aJobSkill],1) <> '$'
                OR DATALENGTH([m_aJobSkill]) > 1023
                OR RIGHT([m_aLicenseSkill],1) <> '$'
                OR DATALENGTH([m_aLicenseSkill]) > 1023
                OR RIGHT([m_aSlotApplet],1) <> '$'
                OR DATALENGTH([m_aSlotApplet]) > 3095
                OR RIGHT([m_aSlotItem],1) <> '$'
                OR DATALENGTH([m_aSlotItem]) > 6191
                OR RIGHT([m_aSlotQueue],1) <> '$'
                OR DATALENGTH([m_aSlotQueue]) > 1023
                OR RIGHT([m_adwEquipment],1) <> '$'
                OR DATALENGTH([m_adwEquipment]) > 499
                OR RIGHT([m_apIndex],1) <> '$'
                OR DATALENGTH([m_apIndex]) > 499
                OR RIGHT([m_apIndex_Bank],1) <> '$'
                OR DATALENGTH([m_apIndex_Bank]) > 511
                OR RIGHT([m_apIndex_Card],1) <> '$'
                OR DATALENGTH([m_apIndex_Card]) > 511
                OR RIGHT([m_apIndex_Cube],1) <> '$'
                OR DATALENGTH([m_apIndex_Cube]) > 511
                OR RIGHT([m_dwObjIndex],1) <> '$'
                OR DATALENGTH([m_dwObjIndex]) > 511
                OR RIGHT([m_dwObjIndex_Bank],1) <> '$'
                OR DATALENGTH([m_dwObjIndex_Bank]) > 511
                OR RIGHT([m_dwObjIndex_Card],1) <> '$'
                OR DATALENGTH([m_dwObjIndex_Card]) > 511
                OR RIGHT([m_dwObjIndex_Cube],1) <> '$'
                OR DATALENGTH([m_dwObjIndex_Cube]) > 511
                OR RIGHT([m_lpQuestCntArray],1) <> '$'
                OR DATALENGTH([m_lpQuestCntArray]) > 3071))
            RAISERROR('Starter profile changed to invalid data during character creation',16,1);
        -- Serialize ID allocation and duplicate checks, even without legacy unique indexes.
        DECLARE @createLastID int,@createCurrentMaximum int;
        SET @createLastID=0;
        SELECT @createLastID=last_id FROM dbo.V5_PLAYER_ID_ALLOCATOR WITH (UPDLOCK,HOLDLOCK)
            WHERE serverindex=@iserverindex;
        SELECT @createCurrentMaximum=ISNULL(MAX(CONVERT(int,m_idPlayer)),0)
          FROM dbo.CHARACTER_TBL WITH (TABLOCKX,HOLDLOCK) WHERE serverindex=@iserverindex;
        SET @createNextID=CASE WHEN @createLastID>@createCurrentMaximum
            THEN @createLastID ELSE @createCurrentMaximum END+1;
        IF @createNextID>999999 RAISERROR('V5 six-digit player ID space exhausted',16,1);
        IF EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL
                  WHERE serverindex=@iserverindex AND
                       (m_szName=@im_szName OR (account=@iaccount AND playerslot=@iplayerslot)))
        BEGIN
            IF @createOwnsTransaction=1 ROLLBACK TRANSACTION;
            ELSE ROLLBACK TRANSACTION CharacterCreatePoint;
            SELECT fError='0',fText='Character name or slot already exists';
            RETURN;
        END;
        -- This high-water mark is deliberately not removed by character deletion.
        IF EXISTS(SELECT 1 FROM dbo.V5_PLAYER_ID_ALLOCATOR WHERE serverindex=@iserverindex)
            UPDATE dbo.V5_PLAYER_ID_ALLOCATOR SET last_id=@createNextID WHERE serverindex=@iserverindex;
        ELSE INSERT dbo.V5_PLAYER_ID_ALLOCATOR(serverindex,last_id) VALUES(@iserverindex,@createNextID);
        SET @createPlayerID=RIGHT('000000'+CONVERT(varchar(6),@createNextID),6);
        SET @createAuthority='F';
        SELECT @createAuthority=COALESCE(NULLIF(m_chLoginAuthority,''),'F')
          FROM ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL WHERE account=@iaccount;
        INSERT dbo.CHARACTER_TBL (
            [m_idPlayer], [serverindex], [account], [m_szName], [playerslot], [dwWorldID], [m_dwIndex], [m_vScale_x], [m_dwMotion], [m_vPos_x], [m_vPos_y], [m_vPos_z], [m_fAngle], [m_szCharacterKey], [m_nHitPoint], [m_nManaPoint], [m_nFatiguePoint], [m_dwSkinSet], [m_dwHairMesh], [m_dwHairColor], [m_dwHeadMesh], [m_dwSex], [m_dwRideItemIdx], [m_dwGold], [m_nJob], [m_nFuel], [m_pActMover], [m_nStr], [m_nSta], [m_nDex], [m_nInt], [m_nLevel], [m_nMaximumLevel], [m_nExp1], [m_nExp2], [m_aJobSkill], [m_aLicenseSkill], [m_aJobLv], [m_dwExpertLv], [m_idMarkingWorld], [m_vMarkingPos_x], [m_vMarkingPos_y], [m_vMarkingPos_z], [m_nRemainGP], [m_nRemainLP], [m_nFlightLv], [m_nFxp], [m_nTxp], [m_lpQuestCntArray], [m_chAuthority], [m_dwMode], [m_idparty], [m_nNumKill], [m_idMuerderer], [m_nSlaughter], [m_nFame], [m_dwFlyTime], [m_nDeathLevel], [m_nDeathExp], [m_nMessengerState], [blockby], [TotalPlayTime], [isblock], [End_Time], [BlockTime], [CreateTime], [m_tmAccFuel], [m_tGuildMember], [m_dwSkillPoint], [m_aCompleteQuest], [m_dwReturnWorldID], [m_idCompany], [m_vReturnPos_x], [m_vReturnPos_y], [m_vReturnPos_z])
        SELECT 
            @createPlayerID, @iserverindex, @iaccount, @im_szName, @iplayerslot, @idwWorldID, @im_dwIndex, b.[m_vScale_x], b.[m_dwMotion], @im_vPos_x, @im_vPos_y, @im_vPos_z, b.[m_fAngle], @im_szCharacterKey, b.[m_nHitPoint], b.[m_nManaPoint], b.[m_nFatiguePoint], @im_dwSkinSet, @im_dwHairMesh, @im_dwHairColor, @im_dwHeadMesh, @im_dwSex, b.[m_dwRideItemIdx], b.[m_dwGold], b.[m_nJob], -1, b.[m_pActMover], b.[m_nStr], b.[m_nSta], b.[m_nDex], b.[m_nInt], b.[m_nLevel], b.m_nLevel, b.[m_nExp1], b.[m_nExp2], b.[m_aJobSkill], b.[m_aLicenseSkill], b.[m_aJobLv], b.[m_dwExpertLv], b.[m_idMarkingWorld], b.[m_vMarkingPos_x], b.[m_vMarkingPos_y], b.[m_vMarkingPos_z], b.[m_nRemainGP], b.[m_nRemainLP], b.[m_nFlightLv], b.[m_nFxp], b.[m_nTxp], b.[m_lpQuestCntArray], @createAuthority, b.[m_dwMode], b.[m_idparty], b.[m_nNumKill], b.[m_idMuerderer], b.[m_nSlaughter], b.[m_nFame], b.[m_dwFlyTime], b.[m_nDeathLevel], b.[m_nDeathExp], b.[m_nMessengerState], b.[blockby], b.[TotalPlayTime], b.[isblock], CONVERT(char(8),DATEADD(year,3,GETDATE()),112)+'0000', CONVERT(char(8),DATEADD(day,-1,GETDATE()),112), GETDATE(), 0, CONVERT(char(8),DATEADD(day,-1,GETDATE()),112)+'000000', 0, '$', @idwWorldID, '0', @im_vPos_x, @im_vPos_y, @im_vPos_z
          FROM dbo.BASE_VALUE_TBL b WITH (HOLDLOCK)
          WHERE b.g_nSex=CONVERT(char(1),@im_dwSex);
        IF @@ROWCOUNT<>1 RAISERROR('Starter profile changed during character creation',16,1);
        DECLARE @createInventory varchar(max), @serialInventory varchar(max),
                @serialRecord varchar(max), @serialField varchar(32),
                @serialStart int, @serialEnd int, @serialSlash int,
                @serialComma int, @serialIndex int, @serialMask int,
                @serialValue int, @serialRecords int;
        SELECT @createInventory=m_Inventory FROM dbo.BASE_VALUE_TBL
            WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        -- Only the explicitly installed new profile uses reserved -1001..-1004 markers.
        -- Existing non-marker templates retain their owner's legacy serial policy.
        IF CHARINDEX(',-1001,',@createInventory)>0 OR CHARINDEX(',-1002,',@createInventory)>0
            OR CHARINDEX(',-1003,',@createInventory)>0 OR CHARINDEX(',-1004,',@createInventory)>0
        BEGIN
            IF @iserverindex LIKE '%[^0-9]%' OR CONVERT(int,@iserverindex) NOT BETWEEN 0 AND 99
                RAISERROR('New starter serials require numeric two-digit server index',16,1);
            SET @serialInventory=''; SET @serialMask=0; SET @serialRecords=0;
            WHILE @createInventory<>'$'
            BEGIN
                SET @serialSlash=CHARINDEX('/',@createInventory);
                IF @serialSlash<=1 RAISERROR('Malformed starter inventory record',16,1);
                SET @serialRecord=LEFT(@createInventory,@serialSlash-1);
                SET @createInventory=SUBSTRING(@createInventory,@serialSlash+1,12000);
                SET @serialStart=1; SET @serialComma=0;
                WHILE @serialComma<11
                BEGIN
                    SET @serialStart=CHARINDEX(',',@serialRecord,@serialStart);
                    IF @serialStart=0 RAISERROR('Starter inventory serial field is missing',16,1);
                    SET @serialStart=@serialStart+1; SET @serialComma=@serialComma+1;
                END;
                SET @serialEnd=CHARINDEX(',',@serialRecord,@serialStart);
                IF @serialEnd=0 RAISERROR('Starter inventory serial terminator is missing',16,1);
                SET @serialField=SUBSTRING(@serialRecord,@serialStart,@serialEnd-@serialStart);
                IF @serialField NOT IN ('-1001','-1002','-1003','-1004')
                    RAISERROR('New starter profile must contain four unique serial markers',16,1);
                SET @serialIndex=-CONVERT(int,@serialField)-1001;
                IF (@serialMask & CONVERT(int,POWER(2,@serialIndex)))<>0
                    RAISERROR('Duplicate starter serial marker',16,1);
                SET @serialMask=@serialMask | CONVERT(int,POWER(2,@serialIndex));
                SET @serialRecords=@serialRecords+1;
                IF @serialRecords>4 RAISERROR('Too many new starter gear records',16,1);
                SET @serialValue=((CONVERT(int,@iserverindex)*1000000+@createNextID)*4)+@serialIndex;
                SET @serialInventory=@serialInventory+LEFT(@serialRecord,@serialStart-1)
                    +CONVERT(varchar(11),@serialValue)+SUBSTRING(@serialRecord,@serialEnd,12000)+'/';
            END;
            IF @serialMask<>15 OR @serialRecords<>4 RAISERROR('Incomplete new starter serial markers',16,1);
            SET @createInventory=@serialInventory+'$';
            IF CHARINDEX(',-1001,',@createInventory)>0 OR CHARINDEX(',-1002,',@createInventory)>0
                OR CHARINDEX(',-1003,',@createInventory)>0 OR CHARINDEX(',-1004,',@createInventory)>0
                RAISERROR('Starter serial marker remained outside its designated field',16,1);
            IF DATALENGTH(@createInventory)>11999 RAISERROR('Expanded starter inventory exceeds capacity',16,1);
        END;
        INSERT dbo.INVENTORY_TBL(m_idPlayer,serverindex,m_Inventory,m_apIndex,m_adwEquipment,m_dwObjIndex)
            SELECT @createPlayerID,@iserverindex,@createInventory,m_apIndex,m_adwEquipment,m_dwObjIndex
            FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        IF @@ROWCOUNT<>1 RAISERROR('Starter inventory row missing',16,1);
        INSERT dbo.TASKBAR_TBL(m_idPlayer,serverindex,m_aSlotApplet,m_aSlotQueue,m_SkillBar)
            SELECT @createPlayerID,@iserverindex,m_aSlotApplet,m_aSlotQueue,m_SkillBar
            FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        INSERT dbo.TASKBAR_ITEM_TBL(m_idPlayer,serverindex,m_aSlotItem)
            SELECT @createPlayerID,@iserverindex,m_aSlotItem
            FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        INSERT dbo.BANK_TBL(m_idPlayer,serverindex,m_BankPw,m_Bank,m_apIndex_Bank,m_dwObjIndex_Bank,m_dwGoldBank)
            SELECT @createPlayerID,@iserverindex,'0000',m_Bank,m_apIndex_Bank,m_dwObjIndex_Bank,m_dwGoldBank
            FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        INSERT dbo.SKILLINFLUENCE_TBL(m_idPlayer,serverindex,SkillInfluence)
            VALUES(@createPlayerID,@iserverindex,'$');
        INSERT dbo.INVENTORY_EXT_TBL(m_idPlayer,serverindex,m_extInventory,m_InventoryPiercing)
            VALUES(@createPlayerID,@iserverindex,'$','$');
        INSERT dbo.BANK_EXT_TBL(m_idPlayer,serverindex,m_extBank,m_BankPiercing,szBankPet)
            VALUES(@createPlayerID,@iserverindex,'$','$','$');
        INSERT dbo.EXP_BOX_STATE_V1(owner_player_id,exp_value,revision)
            VALUES(@createNextID,0,0);
        IF @createOwnsTransaction=1 COMMIT TRANSACTION;
        SELECT fError='1',fText='OK',m_idPlayer=@createPlayerID;
    END TRY
    BEGIN CATCH
        DECLARE @createError nvarchar(2048); SET @createError=ERROR_MESSAGE();
        IF @createOwnsTransaction=1 AND XACT_STATE()<>0 ROLLBACK TRANSACTION;
        ELSE IF @createOwnsTransaction=0 AND XACT_STATE()=1 ROLLBACK TRANSACTION CharacterCreatePoint;
        SELECT fError='2',fText=@createError;
    END CATCH;
    RETURN;
END;
RETURN;

GO