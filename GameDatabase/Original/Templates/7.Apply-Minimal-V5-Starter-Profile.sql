-- USER-CHOSEN NEW MINIMAL V5 PROFILE; not a recovered historical/default FlyFF profile.
-- Level 1 Vagrant, STR/STA/DEX/INT 15, gold 0, source-derived full vitals,
-- per-sex practice gear. The reviewed starter values/formats are retained below.
-- Add only missing sex rows; retain and validate any existing template unchanged.
-- CURRENT ORIGINAL 88+31 PROFILE: run after the inventory format-v3 cutover. Review on a disposable instance.
-- Reserved serial markers are replaced by CHARACTER_STR I1 per new player/shard.
-- Starter inventory mappings upgraded losslessly from the reviewed legacy profile; see scripts/inventory88/starter119.py.
USE [CHARACTER_01_DBF]
GO
SET XACT_ABORT ON;
IF COL_LENGTH(N'dbo.INVENTORY_TBL',N'inventory_format_version') IS NULL
    THROW 53220,'Current starter profile requires inventory format v3',1;
IF NOT EXISTS (SELECT 1 FROM sys.default_constraints d JOIN sys.columns c ON c.default_object_id=d.object_id WHERE d.parent_object_id=OBJECT_ID(N'dbo.INVENTORY_TBL') AND c.name=N'inventory_format_version' AND REPLACE(REPLACE(d.definition,'(',''),')','')='3')
    THROW 53221,'Current starter profile requires inventory format v3 default',1;
BEGIN TRY
BEGIN TRANSACTION;
DECLARE @profileRows int;
SELECT @profileRows=COUNT(*) FROM dbo.BASE_VALUE_TBL WITH (TABLOCKX,HOLDLOCK);
IF EXISTS(SELECT g_nSex FROM dbo.BASE_VALUE_TBL WHERE g_nSex IN ('0','1') GROUP BY g_nSex HAVING COUNT(*)>1)
    RAISERROR('Duplicate starter rows: manually review existing templates; no rows were replaced',16,1);
INSERT dbo.BASE_VALUE_TBL([g_nSex],[m_vScale_x],[m_dwMotion],[m_fAngle],[m_nHitPoint],[m_nManaPoint],[m_nFatiguePoint],[m_dwRideItemIdx],[m_dwGold],[m_nJob],[m_pActMover],[m_nStr],[m_nSta],[m_nDex],[m_nInt],[m_nLevel],[m_nExp1],[m_nExp2],[m_aJobSkill],[m_aLicenseSkill],[m_aJobLv],[m_dwExpertLv],[m_idMarkingWorld],[m_vMarkingPos_x],[m_vMarkingPos_y],[m_vMarkingPos_z],[m_nRemainGP],[m_nRemainLP],[m_nFlightLv],[m_nFxp],[m_nTxp],[m_lpQuestCntArray],[m_chAuthority],[m_dwMode],[blockby],[TotalPlayTime],[isblock],[m_Inventory],[m_apIndex],[m_adwEquipment],[m_aSlotApplet],[m_aSlotItem],[m_aSlotQueue],[m_SkillBar],[m_dwObjIndex],[m_Card],[m_Cube],[m_apIndex_Card],[m_dwObjIndex_Card],[m_apIndex_Cube],[m_dwObjIndex_Cube],[m_idparty],[m_nNumKill],[m_idMuerderer],[m_nSlaughter],[m_nFame],[m_nDeathExp],[m_nDeathLevel],[m_dwFlyTime],[m_nMessengerState],[m_Bank],[m_apIndex_Bank],[m_dwObjIndex_Bank],[m_dwGoldBank])
SELECT '0',1.0,0,0,230,63,32,0,0,0,'0,0',15,15,15,15,1,0,0,'0,1,1,0/0,1,2,0/0,1,3,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/$','0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/$','1/0/0/0/0/0/0/0/0/0/0/0/0/0/0/0/$',0,-1,0,0,0,0,0,0,0,0,'$','F',0,'',0,'F','0,502,0,0,,1,0,9000000,0,0,0,-1001,0,0,0,0/1,506,0,0,,1,0,5850000,0,0,0,-1002,0,0,0,0/2,510,0,0,,1,0,4500000,0,0,0,-1003,0,0,0,0/3,20,0,0,,1,0,7200000,0,0,0,-1004,0,0,0,0/$','88/89/90/91/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20/21/22/23/24/25/26/27/28/29/30/31/32/33/34/35/36/37/38/39/40/41/42/43/44/45/46/47/48/49/50/51/52/53/54/55/56/57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/-1/-1/0/-1/1/2/-1/-1/-1/-1/3/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/$','-1/-1/502/-1/506/510/-1/-1/-1/-1/20/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/$','$','$','$',0,'90/92/93/98/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20/21/22/23/24/25/26/27/28/29/30/31/32/33/34/35/36/37/38/39/40/41/42/43/44/45/46/47/48/49/50/51/52/53/54/55/56/57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/0/1/2/3/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/$','$','$','$','$','$','$',0,0,0,0,0,0,0,0,0,'$','0/1/2/3/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20/21/22/23/24/25/26/27/28/29/30/31/32/33/34/35/36/37/38/39/40/41/$','0/1/2/3/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20/21/22/23/24/25/26/27/28/29/30/31/32/33/34/35/36/37/38/39/40/41/$',0
WHERE NOT EXISTS(SELECT 1 FROM dbo.BASE_VALUE_TBL WHERE g_nSex='0');
INSERT dbo.BASE_VALUE_TBL([g_nSex],[m_vScale_x],[m_dwMotion],[m_fAngle],[m_nHitPoint],[m_nManaPoint],[m_nFatiguePoint],[m_dwRideItemIdx],[m_dwGold],[m_nJob],[m_pActMover],[m_nStr],[m_nSta],[m_nDex],[m_nInt],[m_nLevel],[m_nExp1],[m_nExp2],[m_aJobSkill],[m_aLicenseSkill],[m_aJobLv],[m_dwExpertLv],[m_idMarkingWorld],[m_vMarkingPos_x],[m_vMarkingPos_y],[m_vMarkingPos_z],[m_nRemainGP],[m_nRemainLP],[m_nFlightLv],[m_nFxp],[m_nTxp],[m_lpQuestCntArray],[m_chAuthority],[m_dwMode],[blockby],[TotalPlayTime],[isblock],[m_Inventory],[m_apIndex],[m_adwEquipment],[m_aSlotApplet],[m_aSlotItem],[m_aSlotQueue],[m_SkillBar],[m_dwObjIndex],[m_Card],[m_Cube],[m_apIndex_Card],[m_dwObjIndex_Card],[m_apIndex_Cube],[m_dwObjIndex_Cube],[m_idparty],[m_nNumKill],[m_idMuerderer],[m_nSlaughter],[m_nFame],[m_nDeathExp],[m_nDeathLevel],[m_dwFlyTime],[m_nMessengerState],[m_Bank],[m_apIndex_Bank],[m_dwObjIndex_Bank],[m_dwGoldBank])
SELECT '1',1.0,0,0,230,63,32,0,0,0,'0,0',15,15,15,15,1,0,0,'0,1,1,0/0,1,2,0/0,1,3,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/0,1,-1,0/$','0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/0,0,0,0/$','1/0/0/0/0/0/0/0/0/0/0/0/0/0/0/0/$',0,-1,0,0,0,0,0,0,0,0,'$','F',0,'',0,'F','0,504,0,0,,1,0,9000000,0,0,0,-1001,0,0,0,0/1,508,0,0,,1,0,5850000,0,0,0,-1002,0,0,0,0/2,512,0,0,,1,0,4500000,0,0,0,-1003,0,0,0,0/3,20,0,0,,1,0,7200000,0,0,0,-1004,0,0,0,0/$','88/89/90/91/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20/21/22/23/24/25/26/27/28/29/30/31/32/33/34/35/36/37/38/39/40/41/42/43/44/45/46/47/48/49/50/51/52/53/54/55/56/57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/-1/-1/0/-1/1/2/-1/-1/-1/-1/3/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/$','-1/-1/504/-1/508/512/-1/-1/-1/-1/20/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/$','$','$','$',0,'90/92/93/98/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20/21/22/23/24/25/26/27/28/29/30/31/32/33/34/35/36/37/38/39/40/41/42/43/44/45/46/47/48/49/50/51/52/53/54/55/56/57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/0/1/2/3/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/-1/$','$','$','$','$','$','$',0,0,0,0,0,0,0,0,0,'$','0/1/2/3/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20/21/22/23/24/25/26/27/28/29/30/31/32/33/34/35/36/37/38/39/40/41/$','0/1/2/3/4/5/6/7/8/9/10/11/12/13/14/15/16/17/18/19/20/21/22/23/24/25/26/27/28/29/30/31/32/33/34/35/36/37/38/39/40/41/$',0
WHERE NOT EXISTS(SELECT 1 FROM dbo.BASE_VALUE_TBL WHERE g_nSex='1');
IF EXISTS(SELECT 1 FROM dbo.BASE_VALUE_TBL WHERE g_nSex IN ('0','1') AND (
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
                OR LEN([m_apIndex])-LEN(REPLACE([m_apIndex],'/',''))<>119
                OR LEN([m_dwObjIndex])-LEN(REPLACE([m_dwObjIndex],'/',''))<>119
                OR LEN([m_adwEquipment])-LEN(REPLACE([m_adwEquipment],'/',''))<>31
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
    RAISERROR('Existing or supplied starter row is incomplete/invalid; no templates were replaced',16,1);
COMMIT TRANSACTION;
SELECT 'Minimal profile ready; existing valid rows preserved' result;
END TRY
BEGIN CATCH
IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
DECLARE @profileError nvarchar(2048); SET @profileError=ERROR_MESSAGE();
RAISERROR('%s',16,1,@profileError);
END CATCH;
GO
