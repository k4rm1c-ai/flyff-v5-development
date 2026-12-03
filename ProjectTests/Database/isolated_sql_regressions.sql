-- PROVIDED BUT NOT EXECUTED. This harness performs temporary game-data writes.
-- Use ONLY an isolated disposable SQL instance containing all four initialized
-- game databases, repaired procedures, and reviewed minimal starter templates.
-- Nothing in this task starts/connects an instance or automatically runs this file.
USE [CHARACTER_01_DBF]
GO
SET XACT_ABORT ON;
DECLARE @AllowIsolatedFixtureWrites bit=0; -- Deliberately edit to 1 only on a disposable instance.
IF @AllowIsolatedFixtureWrites<>1
BEGIN
    RAISERROR('Harness disabled: explicitly authorize isolated disposable fixture writes in this file',16,1);
    RETURN;
END;
BEGIN TRY
    BEGIN TRANSACTION;
    IF EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE account='codex_sql_fixture')
        RAISERROR('Fixture account already has characters; choose a clean disposable instance',16,1);
    DECLARE @created TABLE(fError varchar(1),fText nvarchar(2048),m_idPlayer char(6));
    -- Account authority is optional in this SQL-only fixture; absent authority defaults F.
    INSERT @created EXEC dbo.CHARACTER_STR @iGu='I1',@iserverindex='01',
        @iaccount='codex_sql_fixture',@im_szName='CodexSqlFixture',@iplayerslot=0,
        @idwWorldID=1,@im_dwIndex=11,@im_vPos_x=1,@im_vPos_y=1,@im_vPos_z=1,@im_dwSex=0;
    IF NOT EXISTS(SELECT 1 FROM @created WHERE fError='1')
        RAISERROR('Character creation/profile fixture failed',16,1);
    DECLARE @player char(6); SELECT @player=m_idPlayer FROM @created;
    DECLARE @inventory varchar(max); SET @inventory=REPLICATE(CAST('x' AS varchar(max)),11998)+'$';
    -- The SQL transport capacity is tested independently of item grammar.
    EXEC dbo.CHARACTER_STR @iGu='U1',@im_idPlayer=@player,@iserverindex='01',
        @im_Inventory=@inventory,@im_aCompleteQuest='101/202/$',@im_Bank='$';
    IF NOT EXISTS(SELECT 1 FROM dbo.INVENTORY_TBL WHERE m_idPlayer=@player AND serverindex='01'
                  AND DATALENGTH(m_Inventory)=11999 AND m_Inventory=@inventory)
        RAISERROR('11999-byte inventory did not roundtrip',16,1);
    IF NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer=@player AND serverindex='01'
                  AND m_aCompleteQuest='101/202/$') RAISERROR('Completed quest save failed',16,1);
    UPDATE dbo.INVENTORY_EXT_TBL SET m_extInventory='preserve-me',m_InventoryPiercing='preserve-piercing'
        WHERE m_idPlayer=@player AND serverindex='01';
    UPDATE dbo.BANK_EXT_TBL SET m_extBank='preserve-bank',m_BankPiercing='preserve-bank-piercing',szBankPet='preserve-pet'
        WHERE m_idPlayer=@player AND serverindex='01';
    EXEC dbo.CHARACTER_STR @iGu='U1',@im_idPlayer=@player,@iserverindex='01',@im_Inventory='$',@im_Bank='$';
    EXEC dbo.ADD_BANK_STR @iGu='U1',@im_idPlayer=@player,@iserverindex='01',@im_Bank='$';
    IF NOT EXISTS(SELECT 1 FROM dbo.INVENTORY_EXT_TBL WHERE m_idPlayer=@player AND serverindex='01'
        AND m_extInventory='preserve-me' AND m_InventoryPiercing='preserve-piercing')
        RAISERROR('Omitted inventory extension fields were cleared',16,1);
    IF NOT EXISTS(SELECT 1 FROM dbo.BANK_EXT_TBL WHERE m_idPlayer=@player AND serverindex='01'
        AND m_extBank='preserve-bank' AND m_BankPiercing='preserve-bank-piercing' AND szBankPet='preserve-pet')
        RAISERROR('Omitted secondary bank extension fields were cleared',16,1);
    EXEC dbo.MESSENGER_STR @iGu='A1',@im_idPlayer=@player,@iserverindex='01',@if_idPlayer='999998',@im_dwState=5;
    IF NOT EXISTS(SELECT 1 FROM dbo.MESSENGER_TBL WHERE m_idPlayer=@player AND serverindex='01'
        AND f_idPlayer='999998' AND m_dwState=5) RAISERROR('First friendship insert lost state',16,1);
    EXEC dbo.MESSENGER_STR @iGu='A1',@im_idPlayer=@player,@iserverindex='01',@if_idPlayer='999998',@im_dwState=5;
    IF (SELECT COUNT(*) FROM dbo.MESSENGER_TBL WHERE m_idPlayer=@player AND serverindex='01'
        AND f_idPlayer='999998' AND m_dwState=5)<>1 RAISERROR('Friendship replay is not equivalent',16,1);
    DECLARE @tooLong varchar(max),@rejected bit; SET @tooLong=REPLICATE(CAST('x' AS varchar(max)),12000); SET @rejected=0;
    BEGIN TRY
        EXEC dbo.CHARACTER_STR @iGu='U1',@im_idPlayer=@player,@iserverindex='01',@im_Inventory=@tooLong;
    END TRY
    BEGIN CATCH
        SET @rejected=1;
    END CATCH;
    IF @rejected<>1 RAISERROR('12000-byte inventory was not rejected',16,1);
    EXEC dbo.CHARACTER_STR @iGu='D1',@im_idPlayer=@player,@iserverindex='01',@iaccount='codex_sql_fixture',@im_szName='fixture';
    IF EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WHERE m_idPlayer=@player AND serverindex='01')
        RAISERROR('Deleted character remains live',16,1);
    IF EXISTS(SELECT 1 FROM dbo.TASKBAR_TBL WHERE m_idPlayer=@player AND serverindex='01')
        RAISERROR('Owned taskbar state survived deletion',16,1);
    IF NOT EXISTS(SELECT 1 FROM dbo.V5_DELETED_PLAYER WHERE m_idPlayer=@player AND serverindex='01')
        RAISERROR('Deletion retirement was not recorded',16,1);
    -- Already journaled absolute snapshots must settle without resurrecting personal state.
    EXEC dbo.CHARACTER_STR @iGu='U1',@im_idPlayer=@player,@iserverindex='01',@im_Inventory='$',@im_Bank='$';
    EXEC dbo.ADD_BANK_STR @iGu='U1',@im_idPlayer=@player,@iserverindex='01',@im_Bank='$';
    EXEC dbo.MESSENGER_STR @iGu='A1',@im_idPlayer=@player,@iserverindex='01',@if_idPlayer='999997',@im_dwState=5;
    IF EXISTS(SELECT 1 FROM dbo.MESSENGER_TBL WHERE m_idPlayer=@player AND serverindex='01' AND f_idPlayer='999997')
        RAISERROR('Retired friend state was reactivated',16,1);
    DELETE FROM @created;
    INSERT @created EXEC dbo.CHARACTER_STR @iGu='I1',@iserverindex='01',
        @iaccount='codex_sql_fixture',@im_szName='CodexSqlFixture',@iplayerslot=0,
        @idwWorldID=1,@im_dwIndex=11,@im_vPos_x=1,@im_vPos_y=1,@im_vPos_z=1,@im_dwSex=0;
    IF NOT EXISTS(SELECT 1 FROM @created WHERE fError='1' AND CONVERT(int,m_idPlayer)>CONVERT(int,@player))
        RAISERROR('Highest deleted character ID was reused',16,1);
    ROLLBACK TRANSACTION;
    SELECT 'PASS: fixture transaction rolled back' result;
END TRY
BEGIN CATCH
    IF XACT_STATE()<>0 ROLLBACK TRANSACTION;
    DECLARE @error nvarchar(2048); SET @error=ERROR_MESSAGE();
    RAISERROR('%s',16,1,@error);
END CATCH;
