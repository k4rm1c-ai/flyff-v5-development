USE [master]
--RAISERROR( 'Step 1: Clearing backup history',0,1) WITH NOWAIT
GO
EXEC msdb.dbo.sp_delete_database_backuphistory @database_name = N'CHARACTER_01_DBF'
GO
EXEC msdb.dbo.sp_delete_database_backuphistory @database_name = N'RANKING_DBF'
GO
EXEC msdb.dbo.sp_delete_database_backuphistory @database_name = N'ITEM_DBF'
GO
EXEC msdb.dbo.sp_delete_database_backuphistory @database_name = N'ACCOUNT_DBF'
GO
--RAISERROR( 'Step 2: Dropping logins if exists',0,1) WITH NOWAIT
IF EXISTS (SELECT name FROM sys.servers WHERE (server_id != 0) AND [name] = 'ACCOUNT')
EXEC master.dbo.sp_dropserver @server=N'ACCOUNT', @droplogins='droplogins'
GO
IF EXISTS (SELECT name FROM sys.servers WHERE (server_id != 0) AND [name] = 'CHR01')
EXEC master.dbo.sp_dropserver @server=N'CHR01', @droplogins='droplogins'
GO
IF EXISTS (SELECT name FROM sys.servers WHERE (server_id != 0) AND [name] = 'RANKING')
EXEC master.dbo.sp_dropserver @server=N'RANKING', @droplogins='droplogins'
GO
IF EXISTS (SELECT name FROM sys.servers WHERE (server_id != 0) AND [name] = 'LOG01')
EXEC master.dbo.sp_dropserver @server=N'LOG01', @droplogins ='droplogins'
GO
--RAISERROR( 'Step 3: Deleting if databases if exists',0,1) WITH NOWAIT
GO
IF  EXISTS (SELECT name FROM sys.databases WHERE name = N'CHARACTER_01_DBF')
DROP DATABASE [CHARACTER_01_DBF]
GO
IF  EXISTS (SELECT name FROM sys.databases WHERE name = N'RANKING_DBF')
DROP DATABASE [RANKING_DBF]
GO
IF  EXISTS (SELECT name FROM sys.databases WHERE name = N'LOGGING_01_DBF')
DROP DATABASE [LOGGING_01_DBF]
GO
IF  EXISTS (SELECT name FROM sys.databases WHERE name = N'ACCOUNT_DBF')
DROP DATABASE [ACCOUNT_DBF]
GO
--RAISERROR( 'Step 4: Create [CHARACTER_01_DBF',0,1) WITH NOWAIT
GO
CREATE DATABASE [CHARACTER_01_DBF]
GO
ALTER DATABASE [CHARACTER_01_DBF] SET COMPATIBILITY_LEVEL = 100
GO
ALTER DATABASE [CHARACTER_01_DBF] SET ANSI_NULL_DEFAULT OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET ANSI_NULLS OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET ANSI_PADDING OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET ANSI_WARNINGS OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET ARITHABORT OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET AUTO_CLOSE OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET AUTO_CREATE_STATISTICS ON 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET AUTO_SHRINK OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET AUTO_UPDATE_STATISTICS ON 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET CURSOR_CLOSE_ON_COMMIT OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET CURSOR_DEFAULT  GLOBAL 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET CONCAT_NULL_YIELDS_NULL OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET NUMERIC_ROUNDABORT OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET QUOTED_IDENTIFIER OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET RECURSIVE_TRIGGERS OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET AUTO_UPDATE_STATISTICS_ASYNC OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET DATE_CORRELATION_OPTIMIZATION OFF 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET PARAMETERIZATION SIMPLE 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET  READ_WRITE 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET RECOVERY SIMPLE 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET  MULTI_USER 
GO
ALTER DATABASE [CHARACTER_01_DBF] SET PAGE_VERIFY CHECKSUM  
GO
USE [CHARACTER_01_DBF]
GO
IF NOT EXISTS (SELECT name FROM sys.filegroups WHERE is_default=1 AND name = N'PRIMARY') ALTER DATABASE [CHARACTER_01_DBF] MODIFY FILEGROUP [PRIMARY] DEFAULT
GO
--RAISERROR( 'Step 5: Create [ACCOUNT_DBF',0,1) WITH NOWAIT
GO
CREATE DATABASE [ACCOUNT_DBF]
GO
ALTER DATABASE [ACCOUNT_DBF] SET COMPATIBILITY_LEVEL = 100
GO
ALTER DATABASE [ACCOUNT_DBF] SET ANSI_NULL_DEFAULT OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET ANSI_NULLS OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET ANSI_PADDING OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET ANSI_WARNINGS OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET ARITHABORT OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET AUTO_CLOSE OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET AUTO_CREATE_STATISTICS ON 
GO
ALTER DATABASE [ACCOUNT_DBF] SET AUTO_SHRINK OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET AUTO_UPDATE_STATISTICS ON 
GO
ALTER DATABASE [ACCOUNT_DBF] SET CURSOR_CLOSE_ON_COMMIT OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET CURSOR_DEFAULT  GLOBAL 
GO
ALTER DATABASE [ACCOUNT_DBF] SET CONCAT_NULL_YIELDS_NULL OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET NUMERIC_ROUNDABORT OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET QUOTED_IDENTIFIER OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET RECURSIVE_TRIGGERS OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET AUTO_UPDATE_STATISTICS_ASYNC OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET DATE_CORRELATION_OPTIMIZATION OFF 
GO
ALTER DATABASE [ACCOUNT_DBF] SET PARAMETERIZATION SIMPLE 
GO
ALTER DATABASE [ACCOUNT_DBF] SET  READ_WRITE 
GO
ALTER DATABASE [ACCOUNT_DBF] SET RECOVERY SIMPLE 
GO
ALTER DATABASE [ACCOUNT_DBF] SET  MULTI_USER 
GO
ALTER DATABASE [ACCOUNT_DBF] SET PAGE_VERIFY CHECKSUM  
GO
USE [ACCOUNT_DBF]
GO
IF NOT EXISTS (SELECT name FROM sys.filegroups WHERE is_default=1 AND name = N'PRIMARY') ALTER DATABASE [ACCOUNT_DBF] MODIFY FILEGROUP [PRIMARY] DEFAULT
GO
--RAISERROR( 'Step 6: Create [RANKING_DBF]',0,1) WITH NOWAIT
GO
CREATE DATABASE [RANKING_DBF]
GO
ALTER DATABASE [RANKING_DBF] SET COMPATIBILITY_LEVEL = 100
GO
ALTER DATABASE [RANKING_DBF] SET ANSI_NULL_DEFAULT OFF 
GO
ALTER DATABASE [RANKING_DBF] SET ANSI_NULLS OFF 
GO
ALTER DATABASE [RANKING_DBF] SET ANSI_PADDING OFF 
GO
ALTER DATABASE [RANKING_DBF] SET ANSI_WARNINGS OFF 
GO
ALTER DATABASE [RANKING_DBF] SET ARITHABORT OFF 
GO
ALTER DATABASE [RANKING_DBF] SET AUTO_CLOSE OFF 
GO
ALTER DATABASE [RANKING_DBF] SET AUTO_CREATE_STATISTICS ON 
GO
ALTER DATABASE [RANKING_DBF] SET AUTO_SHRINK OFF 
GO
ALTER DATABASE [RANKING_DBF] SET AUTO_UPDATE_STATISTICS ON 
GO
ALTER DATABASE [RANKING_DBF] SET CURSOR_CLOSE_ON_COMMIT OFF 
GO
ALTER DATABASE [RANKING_DBF] SET CURSOR_DEFAULT  GLOBAL 
GO
ALTER DATABASE [RANKING_DBF] SET CONCAT_NULL_YIELDS_NULL OFF 
GO
ALTER DATABASE [RANKING_DBF] SET NUMERIC_ROUNDABORT OFF 
GO
ALTER DATABASE [RANKING_DBF] SET QUOTED_IDENTIFIER OFF 
GO
ALTER DATABASE [RANKING_DBF] SET RECURSIVE_TRIGGERS OFF 
GO
ALTER DATABASE [RANKING_DBF] SET AUTO_UPDATE_STATISTICS_ASYNC OFF 
GO
ALTER DATABASE [RANKING_DBF] SET DATE_CORRELATION_OPTIMIZATION OFF 
GO
ALTER DATABASE [RANKING_DBF] SET PARAMETERIZATION SIMPLE 
GO
ALTER DATABASE [RANKING_DBF] SET  READ_WRITE 
GO
ALTER DATABASE [RANKING_DBF] SET RECOVERY SIMPLE 
GO
ALTER DATABASE [RANKING_DBF] SET  MULTI_USER 
GO
ALTER DATABASE [RANKING_DBF] SET PAGE_VERIFY CHECKSUM  
GO
USE [RANKING_DBF]
GO
IF NOT EXISTS (SELECT name FROM sys.filegroups WHERE is_default=1 AND name = N'PRIMARY') ALTER DATABASE [RANKING_DBF] MODIFY FILEGROUP [PRIMARY] DEFAULT
GO
--RAISERROR( 'Step 7: Create [LOGGING_01_DBF]',0,1) WITH NOWAIT
GO
CREATE DATABASE [LOGGING_01_DBF]
GO
ALTER DATABASE [LOGGING_01_DBF] SET COMPATIBILITY_LEVEL = 100
GO
ALTER DATABASE [LOGGING_01_DBF] SET ANSI_NULL_DEFAULT OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET ANSI_NULLS OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET ANSI_PADDING OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET ANSI_WARNINGS OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET ARITHABORT OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET AUTO_CLOSE OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET AUTO_CREATE_STATISTICS ON 
GO
ALTER DATABASE [LOGGING_01_DBF] SET AUTO_SHRINK OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET AUTO_UPDATE_STATISTICS ON 
GO
ALTER DATABASE [LOGGING_01_DBF] SET CURSOR_CLOSE_ON_COMMIT OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET CURSOR_DEFAULT  GLOBAL 
GO
ALTER DATABASE [LOGGING_01_DBF] SET CONCAT_NULL_YIELDS_NULL OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET NUMERIC_ROUNDABORT OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET QUOTED_IDENTIFIER OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET RECURSIVE_TRIGGERS OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET AUTO_UPDATE_STATISTICS_ASYNC OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET DATE_CORRELATION_OPTIMIZATION OFF 
GO
ALTER DATABASE [LOGGING_01_DBF] SET PARAMETERIZATION SIMPLE 
GO
ALTER DATABASE [LOGGING_01_DBF] SET  READ_WRITE 
GO
ALTER DATABASE [LOGGING_01_DBF] SET RECOVERY SIMPLE 
GO
ALTER DATABASE [LOGGING_01_DBF] SET  MULTI_USER 
GO
ALTER DATABASE [LOGGING_01_DBF] SET PAGE_VERIFY CHECKSUM  
GO
USE [LOGGING_01_DBF]
GO
IF NOT EXISTS (SELECT name FROM sys.filegroups WHERE is_default=1 AND name = N'PRIMARY') ALTER DATABASE [LOGGING_01_DBF] MODIFY FILEGROUP [PRIMARY] DEFAULT
GO
--RAISERROR( 'Step 11: Configure [ACCOUNT_DBF]',0,1) WITH NOWAIT
GO
USE [ACCOUNT_DBF]
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[PCZoneIP](
	[IPID] [int] NOT NULL,
	[PCZoneID] [int] NOT NULL,
	[IPFrom1] [tinyint] NOT NULL,
	[IPFrom2] [tinyint] NOT NULL,
	[IPFrom3] [tinyint] NOT NULL,
	[IPFrom4] [tinyint] NOT NULL,
	[IPTo4] [tinyint] NOT NULL,
	[IsUse] [tinyint] NOT NULL,
	[RegDate] [datetime] NOT NULL,
	[OperID] [varchar](32) NULL,
	[OperDate] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[PCZone](
	[PCZoneID] [int] NOT NULL,
	[PCZoneName] [varchar](100) NOT NULL,
	[Address] [varchar](100) NOT NULL,
	[Phone] [varchar](100) NOT NULL,
	[CPU] [varchar](100) NOT NULL,
	[VGA] [varchar](100) NOT NULL,
	[RAM] [varchar](100) NOT NULL,
	[Monitor] [varchar](100) NOT NULL,
	[Comment] [varchar](1000) NOT NULL,
	[Grade] [tinyint] NOT NULL,
	[Account] [varchar](32) NOT NULL,
	[RegDate] [datetime] NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblEventRecommend](
	[ofaccount] [varchar](32) NULL,
	[byaccount] [varchar](32) NULL,
	[regdate] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblEvent_Board_Provide](
	[account] [varchar](32) NULL,
	[serverindex] [char](2) NULL,
	[m_idPlayer] [char](7) NULL,
	[m_szName] [varchar](32) NULL,
	[regdate] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE proc [dbo].[usp_MessengerList]
@serverindex char(2),
@m_szName varchar(32)
as

set nocount on

declare @q1 nvarchar(4000)
declare @m_idPlayer char(7)
set @q1 = '
select @m_idPlayer = m_idPlayer from CHR' + @serverindex + '.CHARACTER_' + @serverindex + '_DBF.dbo.CHARACTER_TBL where m_szName = ''' + @m_szName + ''''
exec sp_executesql @q1, N'@m_idPlayer char(7) output', @m_idPlayer output

set @q1 = '
select c.m_szName, m_idPlayer
from CHR' + @serverindex + '.CHARACTER_' + @serverindex + '_DBF.dbo.tblMessenger as m
	inner join CHR' + @serverindex + '.CHARACTER_' + @serverindex + '_DBF.dbo.CHARACTER_TBL as c on m.idFriend = c.m_idPlayer
where m.idPlayer = ''' + @m_idPlayer + ''' and isblock = ''F'' and chUse = ''T'' order by m.idFriend'
exec sp_executesql @q1
GO
/****** Object:  Table [dbo].[Event_PCZone_20091027_01]    Script Date: 04/03/2010 12:41:04 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[Event_PCZone_20091027_01](
	[SEQ] [bigint] NOT NULL,
	[id_no1] [varchar](6) NOT NULL,
	[id_no2] [varchar](7) NOT NULL,
	[account] [varchar](32) NOT NULL,
	[s_date] [char](8) NOT NULL,
	[RegIP] [varchar](15) NOT NULL,
	[Gift_Item] [bit] NOT NULL,
	[Gift_Date] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[Event_PCZone_20091027]    Script Date: 04/03/2010 12:41:04 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[Event_PCZone_20091027](
	[SEQ] [bigint] NOT NULL,
	[id_no1] [varchar](32) NOT NULL,
	[id_no2] [varchar](32) NOT NULL,
	[account] [varchar](32) NOT NULL,
	[s_date] [char](8) NOT NULL,
	[RegIP] [varchar](15) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[Gift_Item] [bit] NOT NULL,
	[Gift_Date] [datetime] NULL,
	[serverindex] [char](2) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[CashHistory]    Script Date: 04/03/2010 12:41:04 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[CashHistory](
	[account] [varchar](32) NULL,
	[beforeCash] [int] NULL,
	[afterCash] [int] NULL,
	[regdate] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[AccountPlay]    Script Date: 04/03/2010 12:41:04 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[AccountPlay](
	[Account] [varchar](32) NOT NULL,
	[PlayDate] [int] NOT NULL,
	[PlayTime] [int] NOT NULL,
 CONSTRAINT [PK_AccountPlay] PRIMARY KEY CLUSTERED 
(
	[Account] ASC
)WITH (PAD_INDEX  = OFF, STATISTICS_NORECOMPUTE  = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS  = ON, ALLOW_PAGE_LOCKS  = ON) ON [PRIMARY]
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[ACCOUNT_TBL_DETAIL]    Script Date: 04/03/2010 12:41:04 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[ACCOUNT_TBL_DETAIL](
	[account] [varchar](32) NOT NULL,
	[gamecode] [char](4) NOT NULL,
	[tester] [char](1) NOT NULL,
	[m_chLoginAuthority] [char](1) NOT NULL,
	[regdate] [datetime] NOT NULL,
	[BlockTime] [char](8) NULL,
	[EndTime] [char](8) NULL,
	[WebTime] [char](8) NULL,
	[isuse] [char](1) NOT NULL,
	[secession] [datetime] NULL,
	[email] [varchar](100) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[ACCOUNT_TBL]    Script Date: 04/03/2010 12:41:04 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[ACCOUNT_TBL](
	[account] [varchar](32) NOT NULL,
	[password] [varchar](32) NOT NULL,
	[isuse] [char](1) NOT NULL,
	[member] [char](1) NOT NULL,
	[id_no1] [varchar](32) NULL,
	[id_no2] [varchar](32) NULL,
	[realname] [char](1) NOT NULL,
	[reload] [char](1) NULL,
	[OldPassword] [varchar](32) NULL,
	[TempPassword] [varchar](32) NULL,
	[cash] [int] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  StoredProcedure [dbo].[ACCOUNT_STR]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE  PROC [dbo].[ACCOUNT_STR]
@iaccount   	VARCHAR(32),
@ipassword VARCHAR(16)
/***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************



	ACCOUNT_STR ????
	??? : ???
	??? : 2004.01.18

	ex) ACCOUNT_STR 'example_account','example_password'

***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************/
AS
set nocount on
IF EXISTS(SELECT a.account FROM ACCOUNT_TBL a,ACCOUNT_TBL_DETAIL b 
                  WHERE a.account = b.account AND a.account = @iaccount AND gamecode = 'A000')
	BEGIN
		IF EXISTS(SELECT account FROM ACCOUNT_TBL  
                        WHERE account = @iaccount  AND password = @ipassword )
-- 			BEGIN
-- 			
-- 				DECLARE @birthyear CHAR(4),@currdate CHAR(8)
-- 				SELECT  @birthyear = 	CASE 	WHEN  SUBSTRING(id_no2,1,1) IN ('9','0') THEN '18' + SUBSTRING(id_no1,1,2)
-- 							             							WHEN  SUBSTRING(id_no2,1,1) IN ('1','2') THEN '19' + SUBSTRING(id_no1,1,2)
-- 																	WHEN	 SUBSTRING(id_no2,1,1) IN ('3','4') THEN '20' + SUBSTRING(id_no1,1,2)
-- 																	WHEN  SUBSTRING(id_no2,1,1) IN ('5','6') THEN '21' + SUBSTRING(id_no1,1,2)			
-- 																	WHEN  SUBSTRING(id_no2,1,1) IN ('7','8') THEN '22' + SUBSTRING(id_no1,1,2)
-- 														END			 
-- 				   FROM ACCOUNT_TBL
-- 				WHERE account = @iaccount
-- 
-- 				SELECT @currdate = CONVERT(CHAR(8),GETDATE(),112)
-- 
-- 				SELECT	fError = 	CASE 	WHEN a.id_no1 = 'a00000' 
-- 																THEN '0' 
-- 								 							WHEN b.BlockTime >= @currdate AND b.EndTime < @currdate
-- 										   						THEN '3' 		
-- 															WHEN a.realname = 'F' 
-- 																THEN '4' 										 			
-- 												 			WHEN  @birthyear >  DATEADD(Year,-13,@currdate)
-- 																THEN '5'
-- 												 			WHEN  @birthyear >=  DATEADD(Year,-11,@currdate) AND b.tester = '0'
-- 																THEN '6'															
-- 															ELSE '0' 	END,
-- 
-- 								fText 	=	CASE 	WHEN a.id_no1 = 'a00000' 
-- 																THEN '?? ? ??'	
-- 												 			WHEN b.BlockTime >= @currdate AND b.EndTime < @currdate
-- 														   		THEN '??????? ??? ??'			
-- 															WHEN a.realname = 'F' 
-- 																THEN '????? ???'									 			
-- 												 			WHEN  @birthyear >  DATEADD(Year,-13,@currdate)
-- 																THEN '???? 12? ?? ??? ??? ????? ?? ????.'	
-- 												 			WHEN  @birthyear >=  DATEADD(Year,-11,@currdate) AND b.tester = '0'
-- 																THEN '14? ?? ??? ??? ??? ???? ????? ?? ??? ?????'																
-- 															ELSE  '????? 14? ??' END
-- 				   FROM 	ACCOUNT_TBL a, ACCOUNT_TBL_DETAIL b 
-- 				WHERE 	a.account = b.account AND b.account = @iaccount AND a.[password] = @ipassword
-- 			END
			BEGIN
				SELECT fError = '0', fText = 'OK'
			END
		ELSE
			BEGIN
				SELECT fError = '1', fText = 'Wrong Password !!'
			END
	END	
ELSE
	BEGIN
		SELECT fError = '2', fText = 'Account Not Exists !!'
	END
RETURN

-- ?? ?? Rule
-- 1. (fError=2 ??) ????? ??. ????? "gamecode = A000" ? ??? ??.
-- 2. (fError=1 ??) ????.
-- 3. (fError=0 ??) ?? ? ?? ??( id_no1? a0000 )?? ??.??.??? ??
-- 4. (fError=3 ??) ?????, ???? ??.
-- 5. (fError=4 ??) ????.
-- 6. (fError=5 ??) 12? ???? ??. ???? "???? 12? ?? ??? ??? ]
--                            ????? ?? ????." ?? ??.
-- 7. (fError=6 ??) ?????? ?? ?? ?? tester = 0 ?? "14? ?? ??? ??? 
--                            ?????? ????? ?? ??? ?????"?? ??.
-- 8. (fError=0 ??) ?? ???? ?? ???? ??.
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[LOGIN_RELOAD_STR]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE        PROC [dbo].[LOGIN_RELOAD_STR]
/**********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************
	LOGIN_RELOAD_STR ????
	??? : ???
	??? : 2005.01.24
	ex) LOGIN_RELOAD_STR

**********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************/

AS
set nocount on
SELECT account FROM ACCOUNT_TBL WHERE reload='T'
set nocount off

RETURN
GO
/****** Object:  StoredProcedure [dbo].[usp_Event_PCZone_20091027]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE   procedure [dbo].[usp_Event_PCZone_20091027] 
	@id_no1 char(6),
	@id_no2 char(7),
	@account varchar(32),
	@RegIP varchar(15)
as
set nocount on
set transaction isolation level read uncommitted

declare @s_date char(8)
set @s_date = convert(char(8), getdate(), 112)

if not exists (select * from Event_PCZone_20091027 where s_date= @s_date and id_no1 = @id_no1 and id_no2 = @id_no2)
	begin
		insert into Event_PCZone_20091027 (id_no1, id_no2, account, s_date, RegIP)
		select @id_no1, @id_no2, @account, @s_date, @RegIP
	end
else if exists (select * from Event_PCZone_20091027 where s_date= @s_date and id_no1 = @id_no1 and id_no2 = @id_no2 and  Gift_Item = 0)
	begin
		update Event_PCZone_20091027 set account = @account
		where s_date= @s_date and id_no1 = @id_no1 and id_no2 = @id_no2 and  Gift_Item = 0
	end
GO
/****** Object:  StoredProcedure [dbo].[usp_CreateNewAccount]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE proc [dbo].[usp_CreateNewAccount]
@account varchar(32),
@pw varchar(32),
@cash int = 0,
@email varchar(100) = ''
as
set nocount on
set xact_abort on

if not exists (select * from ACCOUNT_TBL where account = @account)
begin


	begin tran
	INSERT ACCOUNT_TBL(account,password,isuse,member,id_no1,id_no2,realname, cash)
	VALUES(@account, @pw, 'T', 'A', '', '', '', @cash)
	INSERT ACCOUNT_TBL_DETAIL(account,gamecode,tester,m_chLoginAuthority,regdate,BlockTime,EndTime,WebTime,isuse,secession, email)
	VALUES(@account,'A000','2','F',GETDATE(),CONVERT(CHAR(8),GETDATE()-1,112),CONVERT(CHAR(8),DATEADD(year,10,GETDATE()),112),CONVERT(CHAR(8),GETDATE()-1,112),'T',NULL, @email)
	insert AccountPlay (Account, PlayDate)
	select @account, convert(int, convert(char(8), getdate(), 112))

	if @@error <> 0
	begin
		rollback tran
		select -1
	end
	else
	begin
		commit tran
		select 1
	end
end
else
begin
	select 0
end
GO
/****** Object:  StoredProcedure [dbo].[usp_ChangePW]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE proc [dbo].[usp_ChangePW]
@account varchar(32),
@pw varchar(32)
as
set nocount on
set xact_abort on

if exists (select * from ACCOUNT_TBL where account = @account)
begin


	begin tran
	update ACCOUNT_TBL
	set [password] = @pw
	where account = @account

	if @@error <> 0
	begin
		rollback tran
		select -1
	end
	else
	begin
		commit tran
		select 1
	end
end
else
begin
	select 0
end
GO
/****** Object:  StoredProcedure [dbo].[usp_ChangeEmail]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE proc [dbo].[usp_ChangeEmail]
@account varchar(32),
@email varchar(100)
as
set nocount on
set xact_abort on

if exists (select * from ACCOUNT_TBL_DETAIL where account = @account)
begin
	begin tran
	update ACCOUNT_TBL_DETAIL
	set email = @email
	where account = @account

	if @@error <> 0
	begin
		rollback tran
		select -1
	end
	else
	begin
		commit tran
		select 1
	end
end
else
begin
	select 0
end
GO
/****** Object:  StoredProcedure [dbo].[uspVerifyEventReturnAccount]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE  PROCEDURE [dbo].[uspVerifyEventReturnAccount] 
@paccount	varchar(32)
,@return_value char(1) output
AS

SET NOCOUNT ON

	IF EXISTS (SELECT * FROM tblEventReturn200607 WHERE account=@paccount) BEGIN
		UPDATE tblEventReturn200607 SET ConfirmDt=getdate() WHERE account=@paccount
		SET @return_value = 1
		PRINT(@return_value)
		RETURN 1
	END
	ELSE BEGIN
		SET @return_value = 0
		PRINT(@return_value)
		RETURN 0
	END

SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspRecommendAccount]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
create proc [dbo].[uspRecommendAccount]

@ofaccount varchar(32),
@byaccount varchar(32)

as

set nocount on

insert into tblEventRecommend(ofaccount, byaccount)
select @ofaccount, @byaccount
GO
/****** Object:  StoredProcedure [dbo].[uspChangePassword]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE proc [dbo].[uspChangePassword]
@pAccount		varchar(32),
@pFlag			int=1,
@pPassword		varchar(32)=''
AS
SET NOCOUNT ON
	
	DECLARE @PasswordString	varchar(50)
	DECLARE @hashPassword char(32)
	DECLARE @oldPassword  char(32)
	
	SELECT @oldPassword=password FROM ACCOUNT_TBL WHERE account=@pAccount
	
	IF @@ROWCOUNT=0 BEGIN
		SELECT retValue=9000 
		RETURN
	END
	ELSE BEGIN
		IF @pFlag=0 BEGIN
			IF @pPassword='' BEGIN
				PRINT 'A password is required; no default password is configured'
				THROW 51010, 'A password is required', 1
			END
			
			
			UPDATE ACCOUNT_TBL SET password=@pPassword WHERE account=@pAccount
			
			IF @@ROWCOUNT=0 BEGIN
				SELECT retValue=9001
				RETURN
			END
				
			INSERT INTO MANAGE_DBF.dbo.tblChangePasswordHistory(account, ChangeDt, Password, NewPassword) VALUES (@pAccount, getdate(), @oldPassword, lower(@hashPassword))
			
			IF @@ROWCOUNT=0 BEGIN
				SELECT retValue=9001
				RETURN
			END
		END
		ELSE BEGIN
			SELECT TOP 1 @oldPassword=Password FROM MANAGE_DBF.dbo.tblChangePasswordHistory WHERE account=@pAccount ORDER BY ChangeDt DESC
			
			IF @@ROWCOUNT=0 BEGIN
				SELECT retValue=9002
				RETURN
			END
			ELSE BEGIN
				UPDATE ACCOUNT_DBF.dbo.ACCOUNT_TBL SET password=@oldPassword WHERE account=@pAccount
			
				IF @@ROWCOUNT=0 BEGIN
					SELECT retValue=9003
					RETURN
				END
			END
		END
	END
	
	PRINT 'Change Successfully'
	SELECT retValue=1
	RETURN
	
SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[usp_UpdateCashInfo]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE proc [dbo].[usp_UpdateCashInfo]
@account varchar(32),
@cash int
as
set nocount on
set xact_abort on

if exists (select * from ACCOUNT_TBL where account = @account)
begin
	begin tran
		insert into CashHistory (account, beforeCash, afterCash)
		select @account, cash, @cash from ACCOUNT_TBL where account = @account

		update ACCOUNT_TBL
		set cash = @cash
		where account = @account
	if @@error <> 0
	begin
		rollback tran
		select -1
	end
	else
	begin
		commit tran
		select 1
	end
end
else
begin
	select 0
end
GO
/****** Object:  StoredProcedure [dbo].[usp_undopw]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
create proc [dbo].[usp_undopw]
@id varchar(20),
@dtime varchar(25)
as

set nocount on
set xact_abort on

declare @check int
declare @oldPassword varchar(40)

set @check = (select count([Password]) from MANAGE_DBF.dbo.tblChangePasswordHistory where account = @id and ChangeDt >= @dtime + '.000' and ChangeDt <= @dtime + '.999')

if(@check = 0)
	select 0
else
begin
	set @oldPassword = (select [Password] from MANAGE_DBF.dbo.tblChangePasswordHistory where account = @id and ChangeDt >= @dtime + '.000' and ChangeDt <= @dtime + '.999')

	update ACCOUNT_DBF.dbo.ACCOUNT_TBL
	set [password] = @oldPassword
	where account=@id

	select 1
end
GO
/****** Object:  StoredProcedure [dbo].[USP_PCZoneIP_Check]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
/*
declare @o_Grade tinyint
exec dbo.USP_PCZoneIP_Check '218.38.238.131', @o_Grade output
select @o_Grade

-- Example login call removed from public template
*/
CREATE   proc [dbo].[USP_PCZoneIP_Check]
     @i_IPAddress varchar(15)
    , @o_Grade tinyint output
as
set nocount on
set transaction isolation level read uncommitted

declare @i_IP1 tinyint
declare @i_IP2 tinyint
declare @i_IP3 tinyint
declare @i_IP4 tinyint

declare @index int

--@i_IP1
set @index = charindex('.', @i_IPAddress)
set @i_IP1 = left(@i_IPAddress, @index-1)
set @i_IPAddress = right(@i_IPAddress, len(@i_IPAddress)-@index)

--@i_IP2
set @index = charindex('.', @i_IPAddress)
set @i_IP2 = left(@i_IPAddress, @index-1)
set @i_IPAddress = right(@i_IPAddress, len(@i_IPAddress)-@index)

--@i_IP3, @i_IP4 
set @index = charindex('.', @i_IPAddress)
set @i_IP3 = left(@i_IPAddress, @index-1)
set @i_IP4 = right(@i_IPAddress, len(@i_IPAddress)-@index)

--PCZoneIP_Check
select @o_Grade = b.Grade
from PCZoneIP a
        inner join PCZone b
            on a.PCZoneID = b.PCZoneID
where IsUse in (1, 9)
and IPFrom1 = @i_IP1
and IPFrom2 = @i_IP2
and IPFrom3 = @i_IP3
and IPFrom4 <= @i_IP4 and IPTo4 >= @i_IP4

select @o_Grade = isnull(@o_Grade, 0)
GO
/****** Object:  StoredProcedure [dbo].[usp_passwordhistory]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
create proc [dbo].[usp_passwordhistory]
@account varchar(20)
as

set nocount on
set xact_abort on

select ChangeDt
from MANAGE_DBF.dbo.tblChangePasswordHistory
where account = @account
order by ChangeDt desc
GO
/****** Object:  StoredProcedure [dbo].[usp_og_ChangePassWord]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE proc [dbo].[usp_og_ChangePassWord]
@account varchar(32),
@password varchar(32)
as
set nocount on
set xact_abort on

if exists (select * from ACCOUNT_TBL where account = @account)
begin	
	begin tran			
		Update ACCOUNT_TBL SET Password = @password Where account=@account
		if @@error <> 0
		begin
			rollback tran
			select -1
		end
		else
		begin
			commit tran
			select 1
		end
end
else
begin
	select 0
end
GO
/****** Object:  StoredProcedure [dbo].[sp_UpdateAccountPassword]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE  PROCEDURE [dbo].[sp_UpdateAccountPassword]
		@account		varchar(32),
		@password	varchar(32)
AS
SET NOCOUNT ON


	Update ACCOUNT_TBL SET Password = @password Where Account=@account
GO
/****** Object:  StoredProcedure [dbo].[LOGINJOIN_STR]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE  PROC [dbo].[LOGINJOIN_STR]
	@iGu        		CHAR(2) 			= 'A1', 
	@iaccount   	VARCHAR(32)
/***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************

	LOGINJOIN_STR ????
	??? : ???
	??? : 2004.01.30 
	??? : 2004.04.08  @iGu = 'A3' WHERE ?? ??

	ex) LOGINONOFF_STR 'A1','1234'

***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************/

AS
set nocount on

IF @iGu = 'A1' -- ON
	BEGIN
		UPDATE ACCOUNT_TBL_DETAIL
		SET isuse = 'J'
		WHERE account = @iaccount
	RETURN
	END

ELSE
IF @iGu = 'A2' -- OFF
	BEGIN
		UPDATE ACCOUNT_TBL_DETAIL
		SET isuse = 'O'
		WHERE account = @iaccount	
	RETURN
	END

ELSE
IF @iGu = 'A3' -- ALL OFF
	BEGIN
		UPDATE ACCOUNT_TBL_DETAIL
		SET isuse = 'O'
		WHERE  isuse = 'J'
	RETURN
	END

set nocount off
GO
/****** Object:  StoredProcedure [dbo].[LOGIN_STR]    Script Date: 04/03/2010 12:41:02 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE PROC [dbo].[LOGIN_STR]
	@iaccount   	VARCHAR(32),
	@ipassword 		char(32)
   -- Ver. 14 PCZoneIP
   ,@i_IPAddress varchar(15) = '0.0.0.0'
/***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************



	ACCOUNT_STR ????
	??? : ???
	??? : 2004.01.18

	ex) ACCOUNT_STR 'example_account','example_password'
SELECT * FROM ACCOUNT_TBL_DETAIL WHERE account='example_account'

***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************/
AS
set nocount on

-- Ver 14. PCZoneIP_Check
declare @o_Grade tinyint
exec dbo.USP_PCZoneIP_Check @i_IPAddress, @o_Grade output      

IF EXISTS(SELECT a.account FROM ACCOUNT_TBL a,ACCOUNT_TBL_DETAIL b 
                  WHERE a.account = b.account AND a.account = @iaccount ) -- AND gamecode = 'A000') 
BEGIN
	
	DECLARE @curDate char(8)

		IF EXISTS(SELECT account FROM ACCOUNT_TBL  
                        WHERE account = @iaccount  AND password = @ipassword) BEGIN

			SELECT 	@curDate=CONVERT(CHAR(8), getdate(), 112)
			
			SELECT 	fError=CASE 
							-- WHEN session<>@isession OR sessionExpireDt<getdate() THEN '91'
							WHEN BlockTime>=@curDate THEN '9' 
							ELSE '0' END,
				   	fText= CASE 
							-- WHEN session<>@isession OR sessionExpireDt<getdate() THEN 'Session Expired'
							WHEN BlockTime>=@curDate THEN 'Block' ELSE 'OK' END,
				   	fCheck=tester,
					f18='1' 
					-- Ver14. PCZoneIP
					 ,fPCZone = @o_Grade
			FROM ACCOUNT_TBL a INNER JOIN ACCOUNT_TBL_DETAIL b ON (a.account=b.account)
			WHERE a.account=@iaccount
		END
		ELSE BEGIN
			SELECT fError = '1', fText = 'Wrong Password !!',fCheck ='',f18='1', fPCZone = '0'			-- PCZoneIP (, fPCZone = '0' ??)
		END
END	
ELSE BEGIN
	SELECT fError = '2', fText = 'Account Not Exists !!',fCheck ='',f18='1', fPCZone = '0'			-- PCZoneIP (, fPCZone = '0' ??)
END

RETURN

-- ?? ?? Rule
-- 1. (fError=2 ??) ????? ??. ????? "gamecode = A000" ? ??? ??.
-- 2. (fError=1 ??) ????.
-- 3. (fError=0 ??) ?? ? ?? ??( id_no1? a0000 )?? ??.??.??? ??
-- 4. (fError=3 ??) ?????, ???? ??.
-- 5. (fError=4 ??) ????.
-- 6. (fError=5 ??) 12? ???? ??. ???? "???? 12? ?? ??? ??? ]
--                            ????? ?? ????." ?? ??.
-- 7. (fError=6 ??) ?????? ?? ?? ?? tester = 0 ?? "14? ?? ??? ??? 
--                            ?????? ????? ?? ??? ?????"?? ??.
-- 8. (fError=0 ??) ?? ???? ?? ???? ??.
set nocount off
GO
/****** Object:  Default [DF_AccountPlay_Account]    Script Date: 04/03/2010 12:41:04 ******/
ALTER TABLE [dbo].[AccountPlay] ADD  CONSTRAINT [DF_AccountPlay_Account]  DEFAULT ('') FOR [Account]
GO
/****** Object:  Default [DF_AccountPlay_PlayDate]    Script Date: 04/03/2010 12:41:04 ******/
ALTER TABLE [dbo].[AccountPlay] ADD  CONSTRAINT [DF_AccountPlay_PlayDate]  DEFAULT ('') FOR [PlayDate]
GO
/****** Object:  Default [DF_AccountPlay_PlayTime]    Script Date: 04/03/2010 12:41:04 ******/
ALTER TABLE [dbo].[AccountPlay] ADD  CONSTRAINT [DF_AccountPlay_PlayTime]  DEFAULT ((0)) FOR [PlayTime]
GO
/****** Object:  Default [DF_CashHistory_regdate]    Script Date: 04/03/2010 12:41:04 ******/
ALTER TABLE [dbo].[CashHistory] ADD  CONSTRAINT [DF_CashHistory_regdate]  DEFAULT (getdate()) FOR [regdate]
GO
--RAISERROR( 'Step 12: Configure [CHARACTER_01_DBF]',0,1) WITH NOWAIT
GO

USE [CHARACTER_01_DBF]
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspChangeMultiServer]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspChangeMultiServer    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE     PROCEDURE [dbo].[uspChangeMultiServer]
		@pserverindex 	char(2),
		@pidPlayer		char(7),
		@pMultiServer	int
AS
SET NOCOUNT ON	
/*	UPDATE CHARACTER_TBL SET MultiServer=@pMultiServer
		WHERE m_idPlayer=@pidPlayer and serverindex=@pserverindex

	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001
		RETURN
	END

*/	SELECT 1
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspInitMultiServer]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspInitMultiServer    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE PROCEDURE [dbo].[uspInitMultiServer]
		@pserverindex	char(2),
		@pMultiServer	int
AS
SET NOCOUNT ON
/*	UPDATE CHARACTER_TBL SET MultiServer=0
		WHERE serverindex=@pserverindex AND MultiServer=@pMultiServer

*/	SELECT 1
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[COMPANY_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[COMPANY_TBL](
	[m_idCompany] [char](6) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_szCompany] [varchar](16) NULL,
	[m_leaderid] [char](6) NULL,
	[isuse] [char](1) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_BANK_EXT_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_BANK_EXT_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_extGuildBank] [varchar](1296) NULL,
	[m_GuildBankPiercing] [varchar](1872) NULL,
	[szGuildBankPet] [varchar](2688) NULL CONSTRAINT [DF_GUILD_BANK_EXT_TBL_szGuildBankPet]  DEFAULT ('$')
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_BANK_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_BANK_TBL](
	[m_idGuild] [varchar](6) NOT NULL,
	[serverindex] [varchar](2) NOT NULL,
	[m_apIndex] [varchar](500) NULL,
	[m_dwObjIndex] [varchar](512) NULL,
	[m_GuildBank] [text] NULL
) ON [PRIMARY] TEXTIMAGE_ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_COMBAT_1TO1_BATTLE_PERSON_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_COMBAT_1TO1_BATTLE_PERSON_TBL](
	[serverindex] [char](2) NOT NULL,
	[combatID] [int] NOT NULL,
	[m_idGuild] [char](6) NOT NULL,
	[m_idPlayer] [char](7) NOT NULL,
	[m_nSeq] [int] NULL,
	[Start_Time] [datetime] NULL,
	[End_Time] [datetime] NULL,
	[State] [char](1) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_COMBAT_1TO1_TENDER_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_COMBAT_1TO1_TENDER_TBL](
	[serverindex] [char](2) NOT NULL,
	[combatID] [int] NOT NULL,
	[m_idGuild] [char](6) NOT NULL,
	[m_nPenya] [int] NOT NULL CONSTRAINT [DF__GUILD_COM__m_nPe__7167D3BD]  DEFAULT ((0)),
	[s_date] [datetime] NOT NULL CONSTRAINT [DF__GUILD_COM__s_dat__725BF7F6]  DEFAULT (getdate()),
	[State] [char](1) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_COMBAT_1TO1_BATTLE_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_COMBAT_1TO1_BATTLE_TBL](
	[serverindex] [char](2) NOT NULL,
	[combatID] [int] NOT NULL,
	[m_idWorld] [int] NOT NULL,
	[Start_Time] [datetime] NOT NULL CONSTRAINT [DF__GUILD_COM__Start__74444068]  DEFAULT (getdate()),
	[End_Time] [datetime] NULL,
	[m_idGuild_1st] [char](6) NOT NULL,
	[m_idGuild_2nd] [char](6) NOT NULL,
	[State] [char](1) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_MEMBER_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_MEMBER_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_idGuild] [char](6) NOT NULL,
	[m_szAlias] [varchar](20) NULL,
	[m_nWin] [int] NULL,
	[m_nLose] [int] NULL,
	[m_nSurrender] [int] NULL,
	[m_nMemberLv] [int] NULL,
	[m_nGiveGold] [bigint] NULL,
	[m_nGivePxp] [int] NULL,
	[m_idWar] [int] NULL,
	[m_idVote] [int] NULL,
	[isuse] [char](1) NULL,
	[CreateTime] [datetime] NULL,
	[m_nClass] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_QUEST_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_QUEST_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[n_Id] [int] NOT NULL,
	[nState] [int] NULL,
	[s_date] [char](14) NULL,
	[e_date] [char](14) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[Lv_1] [int] NULL,
	[Lv_2] [int] NULL,
	[Lv_3] [int] NULL,
	[Lv_4] [int] NULL,
	[Pay_0] [int] NULL,
	[Pay_1] [int] NULL,
	[Pay_2] [int] NULL,
	[Pay_3] [int] NULL,
	[Pay_4] [int] NULL,
	[m_szGuild] [varchar](48) NULL,
	[m_nLevel] [int] NULL,
	[m_nGuildGold] [int] NULL,
	[m_nGuildPxp] [int] NULL,
	[m_nWin] [int] NULL,
	[m_nLose] [int] NULL,
	[m_nSurrender] [int] NULL,
	[m_nWinPoint] [int] NULL,
	[m_dwLogo] [int] NULL,
	[m_szNotice] [varchar](127) NULL,
	[isuse] [char](1) NULL,
	[CreateTime] [datetime] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_VOTE_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_VOTE_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_idVote] [int] NULL,
	[m_cbStatus] [char](1) NULL,
	[m_szTitle] [varchar](128) NULL,
	[m_szQuestion] [varchar](255) NULL,
	[m_szString1] [varchar](32) NULL,
	[m_szString2] [varchar](32) NULL,
	[m_szString3] [varchar](32) NULL,
	[m_szString4] [varchar](32) NULL,
	[m_cbCount1] [int] NULL,
	[m_cbCount2] [int] NULL,
	[m_cbCount3] [int] NULL,
	[m_cbCount4] [int] NULL,
	[CreateTime] [datetime] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_WAR_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[GUILD_WAR_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_idWar] [int] NULL,
	[f_idGuild] [char](6) NULL,
	[m_nDeath] [int] NULL,
	[m_nSurrender] [int] NULL,
	[m_nCount] [int] NULL,
	[m_nAbsent] [int] NULL,
	[f_nDeath] [int] NULL,
	[f_nSurrender] [int] NULL,
	[f_nCount] [char](10) NULL,
	[f_nAbsent] [int] NULL,
	[State] [char](1) NULL,
	[StartTime] [char](12) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[G_TOP_VOID_ACCOUNT]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[G_TOP_VOID_ACCOUNT](
	[account_name] [varchar](50) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[G_TOP_VOID_CHAR]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[G_TOP_VOID_CHAR](
	[character_name] [varchar](32) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[MESSENGER_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[MESSENGER_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[f_idPlayer] [char](7) NULL,
	[m_nJob] [int] NULL,
	[m_dwSex] [int] NULL,
	[State] [char](1) NULL,
	[CreateTime] [datetime] NULL,
	[m_dwState] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[MESSENGER_TBL_sos]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[MESSENGER_TBL_sos](
	[f_idPlayer] [char](7) NULL,
	[m_nJob] [int] NULL,
	[m_dwSex] [int] NULL,
	[m_dwState] [char](1) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[ONLINE_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[ONLINE_TBL](
	[account] [varchar](50) NULL,
	[name] [varchar](50) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[PARTY_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[PARTY_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[partyname] [varchar](16) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[QUEST_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[QUEST_TBL](
	[m_idPlayer] [char](6) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_wId] [int] NULL,
	[m_nState] [tinyint] NULL,
	[m_wTime] [int] NULL,
	[m_nKillNPCNum_0] [tinyint] NULL,
	[m_nKillNPCNum_1] [tinyint] NULL,
	[m_bPatrol] [tinyint] NULL,
	[m_bDialog] [tinyint] NULL,
	[m_bReserve3] [tinyint] NULL,
	[m_bReserve4] [tinyint] NULL,
	[m_bReserve5] [tinyint] NULL,
	[m_bReserve6] [tinyint] NULL,
	[m_bReserve7] [tinyint] NULL,
	[m_bReserve8] [tinyint] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[SKILLINFLUENCE_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[SKILLINFLUENCE_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NULL,
	[SkillInfluence] [varchar](7500) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[SKILL_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[SKILL_TBL](
	[Index] [float] NULL,
	[szName] [nvarchar](255) NULL,
	[job] [float] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[TAG_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[TAG_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[f_idPlayer] [char](7) NULL,
	[m_Message] [varchar](255) NULL,
	[State] [char](1) NULL,
	[CreateTime] [datetime] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[TASKBAR_ITEM_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[TASKBAR_ITEM_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_aSlotItem] [varchar](6885) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[TASKBAR_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[TASKBAR_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_aSlotApplet] [varchar](3100) NULL,
	[m_aSlotQueue] [varchar](1024) NULL,
	[m_SkillBar] [smallint] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[WANTED_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[WANTED_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[penya] [bigint] NULL,
	[szMsg] [varchar](40) NULL,
	[s_date] [char](12) NULL,
	[CreateTime] [datetime] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[byGMCharacter]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[byGMCharacter](
	[account] [varchar](32) NULL,
	[m_szName] [varchar](32) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[event_item]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[event_item](
	[m_idPlayer] [char](7) NULL,
	[min] [int] NULL,
	[max] [int] NULL,
	[rid] [int] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[item2row_tbl]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[item2row_tbl](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NULL,
	[m_dwItemId] [int] NULL,
	[m_nItemNum] [int] NULL,
	[m_nAbilityOption] [int] NULL,
	[m_dwObjId] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblCombatJoinGuild]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblCombatJoinGuild](
	[CombatID] [int] NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[GuildID] [char](6) NOT NULL,
	[Status] [varchar](3) NOT NULL,
	[ApplyDt] [datetime] NOT NULL,
	[CombatFee] [bigint] NOT NULL,
	[ReturnCombatFee] [bigint] NOT NULL,
	[Reward] [bigint] NOT NULL,
	[Point] [int] NOT NULL,
	[RewardDt] [datetime] NULL,
	[CancelDt] [datetime] NULL,
	[StraightWin] [int] NOT NULL CONSTRAINT [DF_tblCombatJoinGuild_StraightWin]  DEFAULT ((0))
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblCombatJoinPlayer]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblCombatJoinPlayer](
	[CombatID] [int] NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[GuildID] [char](6) NOT NULL,
	[PlayerID] [char](7) NULL,
	[Status] [varchar](3) NOT NULL CONSTRAINT [DF_tblCombatJoinPlayer_Status]  DEFAULT ('30'),
	[Point] [int] NOT NULL CONSTRAINT [DF_tblCombatJoinPlayer_Point]  DEFAULT ((0)),
	[Reward] [bigint] NOT NULL CONSTRAINT [DF_tblCombatJoinPlayer_Reward]  DEFAULT ((0)),
	[RewardDt] [datetime] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblMessenger]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblMessenger](
	[idPlayer] [char](7) NOT NULL,
	[idFriend] [char](7) NOT NULL,
	[bBlock] [int] NOT NULL CONSTRAINT [DF_tblMessenger_dwState]  DEFAULT ((0)),
	[chUse] [char](1) NOT NULL CONSTRAINT [DF_tblMessenger_chUse]  DEFAULT ('T'),
	[serverindex] [char](2) NOT NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblPocket]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblPocket](
	[serverindex] [char](2) NOT NULL,
	[idPlayer] [char](7) NOT NULL,
	[nPocket] [int] NOT NULL,
	[szItem] [varchar](4290) NOT NULL,
	[szIndex] [varchar](215) NOT NULL,
	[szObjIndex] [varchar](215) NOT NULL,
	[bExpired] [int] NOT NULL,
	[tExpirationDate] [int] NOT NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblPocketExt]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblPocketExt](
	[serverindex] [char](2) NOT NULL,
	[idPlayer] [char](7) NOT NULL,
	[nPocket] [int] NOT NULL,
	[szExt] [varchar](2000) NOT NULL,
	[szPiercing] [varchar](2000) NOT NULL,
	[szPet] [varchar](2688) NOT NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblRemoveItemFromGuildBank]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblRemoveItemFromGuildBank](
	[nNum] [int] IDENTITY(1,1) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[idGuild] [char](6) NOT NULL,
	[ItemIndex] [varchar](32) NOT NULL,
	[ItemSerialNum] [int] NOT NULL,
	[ItemCnt] [int] NOT NULL CONSTRAINT [DF_tblRemoveItemFromGuildBank_ItemCnt]  DEFAULT ((0)),
	[DeleteRequestCnt] [int] NOT NULL CONSTRAINT [DF_tblRemoveItemFromGuildBank_DeleteRequestCnt]  DEFAULT ((0)),
	[DeleteCnt] [int] NOT NULL CONSTRAINT [DF_tblRemoveItemFromGuildBank_DeleteCnt]  DEFAULT ((0)),
	[ItemFlag] [int] NOT NULL CONSTRAINT [DF_tblRemoveItemFromGuildBank_ItemFlag]  DEFAULT ((0)),
	[RegisterDt] [datetime] NOT NULL CONSTRAINT [DF_tblRemoveItemFromGuildBank_RegisterDt]  DEFAULT (getdate()),
	[DeleteDt] [datetime] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblSkillPoint]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblSkillPoint](
	[serverindex] [char](2) NOT NULL,
	[PlayerID] [char](7) NULL,
	[SkillID] [int] NOT NULL,
	[SkillLv] [int] NOT NULL,
	[SkillPosition] [int] NOT NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblevent_2007_newyear]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblevent_2007_newyear](
	[m_idPlayer] [char](7) NULL,
	[regdate] [datetime] NULL CONSTRAINT [DF__tblevent___regda__3EA749C6]  DEFAULT (getdate())
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblevent_2007_xmas]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblevent_2007_xmas](
	[m_idPlayer] [char](7) NULL,
	[regdate] [datetime] NULL CONSTRAINT [DF__tblevent___regda__3CBF0154]  DEFAULT (getdate())
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tcr]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tcr](
	[serverindex] [char](2) NOT NULL,
	[CharName] [varchar](32) NOT NULL,
	[account] [varchar](32) NOT NULL,
	[Level] [int] NOT NULL,
	[Exp] [bigint] NOT NULL,
	[PlayTime] [bigint] NOT NULL,
	[RankDt] [smalldatetime] NOT NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[temp1]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[temp1](
	[m_dwItemId] [int] NULL,
	[dwItemLV] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tmp01]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tmp01](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[rid] [int] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[INVENTORY_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[INVENTORY_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_Inventory] [varchar](max) NULL,
	[m_apIndex] [varchar](500) NULL,
	[m_adwEquipment] [varchar](500) NULL,
	[m_dwObjIndex] [varchar](512) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[ITEM_REMOVE_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[ITEM_REMOVE_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[Item_Name] [varchar](32) NULL,
	[m_nAbilityOption] [int] NULL,
	[Item_count] [int] NULL,
	[State] [char](1) NULL,
	[m_nNo] [int] IDENTITY(1,1) NOT NULL,
	[End_Time] [char](8) NULL,
	[m_bItemResist] [int] NULL,
	[m_nResistAbilityOption] [int] NULL,
	[ItemFlag] [int] NULL CONSTRAINT [DF_RemoveItemFlag]  DEFAULT ((0)),
	[ReceiveDt] [datetime] NULL CONSTRAINT [DF_ITEM_REMOVE_TBL_ReceiveDt]  DEFAULT (getdate()),
	[DeleteDt] [datetime] NULL,
	[RequestUser] [varchar](30) NULL CONSTRAINT [DF_RequestUser]  DEFAULT ('UNKNOWN'),
	[RandomOption] [bigint] NULL CONSTRAINT [DF_ITEM_REMOVE_RandomOpt]  DEFAULT ((0))
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[ITEM_SEND_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[ITEM_SEND_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[Item_Name] [varchar](32) NULL,
	[Item_count] [int] NULL,
	[m_nAbilityOption] [int] NULL,
	[m_nNo] [int] IDENTITY(1,1) NOT NULL,
	[End_Time] [char](8) NULL,
	[m_bItemResist] [int] NULL,
	[m_nResistAbilityOption] [int] NULL,
	[m_bCharged] [int] NULL,
	[idSender] [char](7) NULL CONSTRAINT [DF_ITEM_SEND_TBL_idRecvd]  DEFAULT ('000000'),
	[nPiercedSize] [int] NULL,
	[adwItemId0] [int] NULL,
	[adwItemId1] [int] NULL,
	[adwItemId2] [int] NULL,
	[adwItemId3] [int] NULL,
	[m_dwKeepTime] [bigint] NULL,
	[ItemFlag] [int] NULL CONSTRAINT [DF_ItemFlag]  DEFAULT ((0)),
	[ReceiveDt] [datetime] NULL CONSTRAINT [DF_ReceiveDt]  DEFAULT (getdate()),
	[ProvideDt] [datetime] NULL,
	[nRandomOptItemId] [bigint] NULL CONSTRAINT [DF_ITEM_SEND_RandomOpt]  DEFAULT ((0)),
	[adwItemId4] [int] NULL CONSTRAINT [DF_ITEM_SEND_adwItemId4]  DEFAULT ((0))
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[BACKSYSTEM_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.BACKSYSTEM_STR    Script Date: 7/29/2008 3:34:04 AM ******/




CREATE PROCEDURE [dbo].[BACKSYSTEM_STR]
@iGu		CHAR(2) 	= ''S1'',
@iIndex		INT		= 0
AS
set nocount on
IF @iGu = ''G1''  -- Base GameSetting
	BEGIN
		select * from Base_GameSetteing
		RETURN
	END
ELSE
IF @iGu = ''G2'' -- QUEST_TBL Data Insert
	BEGIN
		RETURN
	END

set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GET_INSERT_SCRIPT_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.GET_INSERT_SCRIPT_STR    Script Date: 7/29/2008 3:34:04 AM ******/





CREATE PROC [dbo].[GET_INSERT_SCRIPT_STR]
@tbl_name VARCHAR(128) 
AS
/*

     email : beatchoi@yahoo.co.kr
     Program : Sukjoon Choi
     Date : 2005.4.29
*/


-- DECLARE @tbl_name VARCHAR(128)
-- 
-- SET @tbl_name = ''sysfiles''

DECLARE @column VARCHAR(8000)
DECLARE @value VARCHAR(8000)

DECLARE @columnsStr VARCHAR(8000)
DECLARE @valuesStr VARCHAR(8000)

SET @column = ''''
SET @value = ''''
SET @columnsStr = ''''
SET @valuesStr = ''''

DECLARE TBL_Column_Cursor CURSOR 
FOR 
SELECT 
[column] = QUOTENAME(a.name) + '','',
[value] = CASE  WHEN b.xprec = 23 
                        THEN   '''''''''''''' + CONVERT(VARCHAR,(ISNULL(''+ a.name + '',''''''''))) + ''''''''''
                        WHEN b.xprec = 0 
                        THEN   '''''''''''''' + ISNULL(''+ a.name + '','''''''') + ''''''''''  
                        ELSE  '''''' + CONVERT(VARCHAR,(ISNULL(''+ a.name + '',''''''''))) + '' 
              END +'''''',''
FROM syscolumns a,systypes b 
WHERE a.id = object_id( @tbl_name) 
AND a.xtype = b.xtype
ORDER BY  a.colid

OPEN TBL_Column_Cursor

FETCH NEXT FROM TBL_Column_Cursor 
INTO @column,@value

WHILE @@FETCH_STATUS = 0
BEGIN
SET	@columnsStr = @columnsStr + @column
SET	@valuesStr = @valuesStr + @value  

FETCH NEXT FROM TBL_Column_Cursor 
INTO   @column,@value
END

SET @columnsStr = LEFT(@columnsStr,LEN(@columnsStr) -1)
SET @valuesStr = LEFT(@valuesStr,LEN(@valuesStr) -1)

CLOSE TBL_Column_Cursor
DEALLOCATE TBL_Column_Cursor

EXEC(''SELECT ''''INSERT INTO ''  + @tbl_name + '' (''  + @columnsStr + '''''''' +'' + '''') VALUES ('' + @valuesStr + '')'''' 
           FROM  '' +  @tbl_name)

RETURN
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[1-BANK_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[1-BANK_TBL](
	[serverindex] [char](2) NULL,
	[m_idPlayer] [char](7) NULL,
	[m_Bank] [varchar](8000) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[1-GUILD_BANK_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[1-GUILD_BANK_TBL](
	[serverindex] [char](2) NULL,
	[m_idGuild] [char](6) NULL,
	[m_GuildBank] [varchar](8000) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[1-INVENTORY_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[1-INVENTORY_TBL](
	[serverindex] [char](2) NULL,
	[m_idPlayer] [char](7) NULL,
	[m_Inventory] [varchar](max) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[BANK_EXT_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[BANK_EXT_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_extBank] [varchar](2000) NULL CONSTRAINT [DF_BANK_EXT_TBL_m_extBank]  DEFAULT ('$'),
	[m_BankPiercing] [varchar](2000) NULL CONSTRAINT [DF_BANK_EXT_TBL_m_BankPiercing]  DEFAULT (($0.0000)),
	[szBankPet] [varchar](2688) NULL CONSTRAINT [DF_BANK_EXT_TBL_szBankPet]  DEFAULT (($0.0000))
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[MAIL_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[MAIL_TBL](
	[serverindex] [char](2) NOT NULL,
	[nMail] [bigint] NOT NULL,
	[idReceiver] [char](7) NULL,
	[idSender] [char](7) NULL,
	[nGold] [bigint] NOT NULL,
	[tmCreate] [int] NULL CONSTRAINT [DF_MAIL_TBL_tmCreate]  DEFAULT ((0)),
	[byRead] [int] NULL CONSTRAINT [DF_MAIL_TBL_byRead]  DEFAULT ((0)),
	[szTitle] [varchar](128) NOT NULL,
	[szText] [varchar](255) NOT NULL,
	[dwItemId] [int] NOT NULL,
	[nItemNum] [int] NOT NULL,
	[nRepairNumber] [int] NOT NULL,
	[nHitPoint] [int] NOT NULL,
	[nMaxHitPoint] [int] NOT NULL,
	[nMaterial] [int] NOT NULL,
	[byFlag] [int] NOT NULL,
	[dwSerialNumber] [int] NOT NULL,
	[nOption] [int] NOT NULL,
	[bItemResist] [int] NOT NULL,
	[nResistAbilityOption] [int] NOT NULL,
	[idGuild] [int] NOT NULL,
	[nResistSMItemId] [int] NOT NULL,
	[bCharged] [int] NOT NULL,
	[dwKeepTime] [int] NOT NULL,
	[nRandomOptItemId] [bigint] NULL,
	[nPiercedSize] [int] NOT NULL,
	[dwItemId1] [int] NOT NULL,
	[dwItemId2] [int] NOT NULL,
	[dwItemId3] [int] NOT NULL,
	[dwItemId4] [int] NOT NULL,
	[SendDt] [datetime] NULL,
	[ReadDt] [datetime] NULL,
	[GetGoldDt] [datetime] NULL,
	[DeleteDt] [datetime] NULL,
	[ItemFlag] [int] NOT NULL CONSTRAINT [DF_MAIL_TBL_ItemFlag]  DEFAULT ((0)),
	[ItemReceiveDt] [datetime] NULL,
	[GoldFlag] [int] NOT NULL CONSTRAINT [DF_MAIL_TBL_GoldFag]  DEFAULT ((0)),
	[bPet] [int] NULL CONSTRAINT [DF__MAIL_TBL__bPet__6319B466]  DEFAULT ((0)),
	[nKind] [int] NULL CONSTRAINT [DF__MAIL_TBL__nKind__640DD89F]  DEFAULT ((0)),
	[nLevel] [int] NULL CONSTRAINT [DF__MAIL_TBL__nLevel__6501FCD8]  DEFAULT ((0)),
	[dwExp] [int] NULL CONSTRAINT [DF__MAIL_TBL__dwExp__65F62111]  DEFAULT ((0)),
	[wEnergy] [int] NULL CONSTRAINT [DF__MAIL_TBL__wEnerg__66EA454A]  DEFAULT ((0)),
	[wLife] [int] NULL CONSTRAINT [DF__MAIL_TBL__wLife__67DE6983]  DEFAULT ((0)),
	[anAvailLevel_D] [int] NULL CONSTRAINT [DF__MAIL_TBL__anAvai__68D28DBC]  DEFAULT ((0)),
	[anAvailLevel_C] [int] NULL CONSTRAINT [DF__MAIL_TBL__anAvai__69C6B1F5]  DEFAULT ((0)),
	[anAvailLevel_B] [int] NULL CONSTRAINT [DF__MAIL_TBL__anAvai__6ABAD62E]  DEFAULT ((0)),
	[anAvailLevel_A] [int] NULL CONSTRAINT [DF__MAIL_TBL__anAvai__6BAEFA67]  DEFAULT ((0)),
	[anAvailLevel_S] [int] NULL CONSTRAINT [DF__MAIL_TBL__anAvai__6CA31EA0]  DEFAULT ((0)),
	[dwItemId5] [int] NULL CONSTRAINT [DF__MAIL_TBL__dwItem__6D9742D9]  DEFAULT ((0))
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[INVENTORY_EXT_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[INVENTORY_EXT_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_extInventory] [varchar](2000) NULL,
	[m_InventoryPiercing] [varchar](2000) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[usp_get_item_dupes]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.usp_get_item_dupes    Script Date: 7/29/2008 4:44:43 AM ******/
CREATE proc [dbo].[usp_get_item_dupes]
	@server char(2)
as
set nocount on

 	Create table #scantemp(
	ObjectID bigint,
	ItemIndex bigint,
	ItemName varchar(500),
	ItemCount bigint,
	ItemSerialNum bigint not null,
	ItemAbilityOpt bigint,
	ItemResist bigint,
	ItemResistAbility bigint,
	RandomOption bigint,
	Ultimate varchar(5000))

 	Create table #chartemp(
	ItemSerialNum bigint not null,
	ItemIndex int,
	ItemCnt int,
	m_szName varchar(40))

create index sid on #chartemp (ItemSerialNum)

create index sid on #scantemp (ItemSerialNum)

create table #names (
	m_szName varchar(40),
	m_Inventory varchar(5000))

exec(''insert into #names select m_szName,m_Inventory from openquery(,''''select top 5000 m_szName,m_Inventory from INVENTORY_TBL i with(nolock) left join CHARACTER_TBL c with(nolock) on c.m_idPlayer=i.m_idPlayer'''')'')

declare tmp cursor for 
select * from #names

open tmp
declare @m_Inv varchar(5000)
declare @m_szName varchar(40)
fetch next from tmp into @m_szName, @m_Inv
while(@@fetch_status=0) begin
	insert into #scantemp exec uspInquiryItemList_New @m_Inv, '''', '''', ''''

	insert into #chartemp select ItemSerialNum,ItemIndex,ItemCount,@m_szName from #scantemp
	truncate table #scantemp

	fetch next from tmp into @m_szName,@m_Inv
	if(@@fetch_status<>0) begin
		break
	end
end

close tmp
deallocate tmp


delete from #chartemp where ItemIndex in (select distinct(ItemIndex) from #chartemp where ItemCnt>1)

--select ItemSerialNum from #scantemp
select m_szName,ItemSerialNum,ItemIndex,szNameEn,(select count(*)from #chartemp p where c.ItemSerialNum=p.ItemSerialNum) as count
from #chartemp c left join ITEM_DBF.dbo.ITEM_TBL i on i.[Index]=c.ItemIndex where ItemSerialNum in (
select sid from (select count(*) count,ItemSerialNum sid,ItemIndex from #chartemp group by ItemSerialNum,ItemIndex)a where count>1 and sid!=0
)
order by count desc, ItemSerialNum

drop table #chartemp
drop table #scantemp
drop table #names
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[usp_ranking]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.usp_ranking    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE proc [dbo].[usp_ranking]

as

/**************************************************
	created by soondai@aeonsoft.co.kr
	??? ?? ?? ???? ??
	???? : ???, ????, ??????
***************************************************/

set nocount on
set xact_abort on

declare @RankDt varchar

set @RankDt = getdate()

select account into #tmpaccount
from ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL where m_chLoginAuthority <> ''F''

insert into #tmpaccount select account from byGMCharacter

select top 100  serverindex, m_szName, account, m_nLevel, m_nExp1, TotalPlayTime, @RankDt as RankDt, m_nJob into #tmp1
from CHARACTER_02_DBF.dbo.CHARACTER_TBL
where m_chAuthority =''F'' and account not in (select account  from #tmpaccount)
order by m_nLevel desc, m_nExp1 desc, TotalPlayTime asc

select top 100  serverindex, m_szName, account, m_nLevel, m_nExp1, TotalPlayTime, @RankDt as RankDt, m_nJob into #tmp2
from CHARACTER_02_DBF.dbo.CHARACTER_TBL
--where m_chAuthority =''F'' and account in (select account  from ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL where m_chLoginAuthority = ''F'')
where m_chAuthority =''F'' and account not in (select account  from #tmpaccount)
order by m_nLevel desc, m_nExp1 desc, TotalPlayTime asc

select top 100  serverindex, m_szName, account, m_nLevel, m_nExp1, TotalPlayTime, @RankDt as RankDt, m_nJob into #tmp3
from CHARACTER_03_DBF.dbo.CHARACTER_TBL
--where m_chAuthority =''F'' and account in (select account  from ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL where m_chLoginAuthority = ''F'')
where m_chAuthority =''F'' and account not in (select account  from #tmpaccount)
order by m_nLevel desc, m_nExp1 desc, TotalPlayTime asc

select top 100  serverindex, m_szName, account, m_nLevel, m_nExp1, TotalPlayTime, @RankDt as RankDt, m_nJob into #tmp4
from CHARACTER_04_DBF.dbo.CHARACTER_TBL
--where m_chAuthority =''F'' and account in (select account  from ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL where m_chLoginAuthority = ''F'')
where m_chAuthority =''F'' and account not in (select account  from #tmpaccount)
order by m_nLevel desc, m_nExp1 desc, TotalPlayTime asc

select top 100  serverindex, m_szName, account, m_nLevel, m_nExp1, TotalPlayTime, @RankDt as RankDt, m_nJob into #tmp5
from CHARACTER_05_DBF.dbo.CHARACTER_TBL
--where m_chAuthority =''F'' and account in (select account  from ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL where m_chLoginAuthority = ''F'')
where m_chAuthority =''F'' and account not in (select account  from #tmpaccount)
order by m_nLevel desc, m_nExp1 desc, TotalPlayTime asc

select top 100  serverindex, m_szName, account, m_nLevel, m_nExp1, TotalPlayTime, @RankDt as RankDt, m_nJob into #tmp6
from CHARACTER_06_DBF.dbo.CHARACTER_TBL
--where m_chAuthority =''F'' and account in (select account  from ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL where m_chLoginAuthority = ''F'')
where m_chAuthority =''F'' and account not in (select account  from #tmpaccount)
order by m_nLevel desc, m_nExp1 desc, TotalPlayTime asc

select top 100  serverindex, m_szName, account, m_nLevel, m_nExp1, TotalPlayTime, @RankDt as RankDt, m_nJob into #tmp7
from CHARACTER_07_DBF.dbo.CHARACTER_TBL
--where m_chAuthority =''F'' and account in (select account  from ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL where m_chLoginAuthority = ''F'')
where m_chAuthority =''F'' and account not in (select account  from #tmpaccount)
order by m_nLevel desc, m_nExp1 desc, TotalPlayTime asc

truncate table tblCharacterRank

insert into tblCharacterRank
select * from #tmp1
union all
select * from #tmp2
union all
select * from #tmp3
union all
select * from #tmp4
union all
select * from #tmp5
union all
select * from #tmp6
union all
select * from #tmp7
order by m_nLevel desc, m_nExp1 desc, TotalPlayTime asc

drop table #tmp1, #tmp2, #tmp3, #tmp4, #tmp5, #tmp6, #tmp7, #tmpaccount

set nocount off
set xact_abort off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[BANK_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[BANK_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_BankPw] [char](4) NULL,
	[m_Bank] [varchar](7500) NULL CONSTRAINT [DF_BANK_TBL_m_Bank]  DEFAULT (($0.0000)),
	[m_apIndex_Bank] [varchar](512) NULL CONSTRAINT [DF_BANK_TBL_m_apIndex_Bank]  DEFAULT (($0.0000)),
	[m_dwObjIndex_Bank] [varchar](512) NULL CONSTRAINT [DF_BANK_TBL_m_dwObjIndex_Bank]  DEFAULT (($0.0000)),
	[m_dwGoldBank] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[BASE_VALUE_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[BASE_VALUE_TBL](
	[g_nSex] [char](1) NULL,
	[m_vScale_x] [float] NULL,
	[m_dwMotion] [int] NULL,
	[m_fAngle] [float] NULL,
	[m_nHitPoint] [int] NULL,
	[m_nManaPoint] [int] NULL,
	[m_nFatiguePoint] [int] NULL,
	[m_dwRideItemIdx] [int] NULL,
	[m_dwGold] [int] NULL,
	[m_nJob] [int] NULL,
	[m_pActMover] [varchar](50) NULL,
	[m_nStr] [int] NULL,
	[m_nSta] [int] NULL,
	[m_nDex] [int] NULL,
	[m_nInt] [int] NULL,
	[m_nLevel] [int] NULL,
	[m_nExp1] [bigint] NULL,
	[m_nExp2] [bigint] NULL,
	[m_aJobSkill] [varchar](1024) NULL,
	[m_aLicenseSkill] [varchar](1024) NULL,
	[m_aJobLv] [varchar](500) NULL,
	[m_dwExpertLv] [int] NULL,
	[m_idMarkingWorld] [int] NULL,
	[m_vMarkingPos_x] [float] NULL,
	[m_vMarkingPos_y] [float] NULL,
	[m_vMarkingPos_z] [float] NULL,
	[m_nRemainGP] [int] NULL,
	[m_nRemainLP] [int] NULL,
	[m_nFlightLv] [int] NULL,
	[m_nFxp] [int] NULL,
	[m_nTxp] [int] NULL,
	[m_lpQuestCntArray] [varchar](3072) NULL,
	[m_chAuthority] [char](1) NULL,
	[m_dwMode] [int] NULL,
	[blockby] [varchar](32) NULL,
	[TotalPlayTime] [int] NULL,
	[isblock] [char](1) NULL,
	[m_Inventory] [varchar](max) NULL,
	[m_apIndex] [varchar](500) NULL,
	[m_adwEquipment] [varchar](500) NULL,
	[m_aSlotApplet] [varchar](3100) NULL,
	[m_aSlotItem] [varchar](6885) NULL,
	[m_aSlotQueue] [varchar](1024) NULL,
	[m_SkillBar] [smallint] NULL,
	[m_dwObjIndex] [varchar](512) NULL,
	[m_Card] [varchar](4000) NULL,
	[m_Cube] [varchar](4000) NULL,
	[m_apIndex_Card] [varchar](512) NULL,
	[m_dwObjIndex_Card] [varchar](512) NULL,
	[m_apIndex_Cube] [varchar](512) NULL,
	[m_dwObjIndex_Cube] [varchar](512) NULL,
	[m_idparty] [int] NULL,
	[m_nNumKill] [int] NULL,
	[m_idMuerderer] [int] NULL,
	[m_nSlaughter] [int] NULL,
	[m_nFame] [int] NULL,
	[m_nDeathExp] [int] NULL,
	[m_nDeathLevel] [int] NULL,
	[m_dwFlyTime] [int] NULL,
	[m_nMessengerState] [int] NULL,
	[m_Bank] [varchar](7500) NULL,
	[m_apIndex_Bank] [varchar](512) NULL,
	[m_dwObjIndex_Bank] [varchar](512) NULL,
	[m_dwGoldBank] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[item_stat_tbl]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[item_stat_tbl](
	[m_dwItemId] [int] NULL,
	[szName] [nvarchar](459) NULL,
	[lv 1-10] [int] NULL,
	[lv 11-20] [int] NULL,
	[lv 21-30] [int] NULL,
	[lv 31-40] [int] NULL,
	[lv 41-50] [int] NULL,
	[lv 51-60] [int] NULL,
	[lv 61-70] [int] NULL,
	[lv 71-80] [int] NULL,
	[lv 81-90] [int] NULL,
	[lv 91-100] [int] NULL,
	[lv 101-110] [int] NULL,
	[lv 111-120] [int] NULL,
	[lv 121-130] [int] NULL,
	[lv 131-140] [int] NULL,
	[lv 141-150] [int] NULL,
	[lv 151-160] [int] NULL,
	[lv 161-170] [int] NULL,
	[lv 171-180] [int] NULL,
	[lv 181-190] [int] NULL,
	[lv 191-200] [int] NULL,
	[lv 201-210] [int] NULL,
	[lv 211-220] [int] NULL,
	[lv 221-230] [int] NULL,
	[lv 231-240] [int] NULL,
	[lv 241-250] [int] NULL,
	[lv 251-260] [int] NULL,
	[lv 261-270] [int] NULL,
	[lv 271-280] [int] NULL,
	[lv 281-290] [int] NULL,
	[lv 291-300] [int] NULL,
	[cnt] [int] NULL,
	[dwItemLV] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[level]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[level](
	[Col001] [float] NULL,
	[Col002] [float] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[stat_pet_inven]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[stat_pet_inven](
	[rid] [int] NULL,
	[petlevel] [int] NULL,
	[petdiv] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblCharacterRank]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblCharacterRank](
	[serverindex] [char](2) NOT NULL,
	[CharName] [varchar](32) NOT NULL,
	[account] [varchar](32) NOT NULL,
	[Level] [int] NOT NULL,
	[Exp] [bigint] NOT NULL,
	[PlayTime] [bigint] NOT NULL,
	[RankDt] [smalldatetime] NOT NULL,
	[m_nJob] [int] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[tblCombatInfo]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[tblCombatInfo](
	[CombatID] [int] NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[Status] [varchar](3) NOT NULL,
	[StartDt] [datetime] NULL,
	[EndDt] [datetime] NULL,
	[Comment] [varchar](1000) NOT NULL CONSTRAINT [DF_tblCombatInfo_Comment]  DEFAULT ('')
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[CHARACTER_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[CHARACTER_TBL](
	[m_idPlayer] [char](6) NULL,
	[serverindex] [char](2) NOT NULL,
	[account] [varchar](32) NULL,
	[m_szName] [varchar](32) NULL,
	[playerslot] [int] NULL,
	[dwWorldID] [int] NULL,
	[m_dwIndex] [int] NULL,
	[m_vScale_x] [real] NULL,
	[m_dwMotion] [int] NULL,
	[m_vPos_x] [real] NULL,
	[m_vPos_y] [real] NULL,
	[m_vPos_z] [real] NULL,
	[m_fAngle] [real] NULL,
	[m_szCharacterKey] [varchar](32) NULL,
	[m_nHitPoint] [int] NULL,
	[m_nManaPoint] [int] NULL,
	[m_nFatiguePoint] [int] NULL,
	[m_dwSkinSet] [int] NULL,
	[m_dwHairMesh] [int] NULL,
	[m_dwHairColor] [int] NULL,
	[m_dwHeadMesh] [int] NULL,
	[m_dwSex] [int] NULL,
	[m_dwRideItemIdx] [int] NULL,
	[m_dwGold] [int] NULL,
	[m_nJob] [int] NULL,
	[m_nFuel] [int] NULL CONSTRAINT [m_nFuel_default]  DEFAULT ((-1)),
	[m_pActMover] [varchar](50) NULL,
	[m_nStr] [int] NULL,
	[m_nSta] [int] NULL,
	[m_nDex] [int] NULL,
	[m_nInt] [int] NULL,
	[m_nLevel] [int] NULL,
	[m_nMaximumLevel] [int] NULL,
	[m_nExp1] [bigint] NULL,
	[m_nExp2] [bigint] NULL,
	[m_aJobSkill] [varchar](1024) NULL,
	[m_aLicenseSkill] [varchar](1024) NULL,
	[m_aJobLv] [varchar](500) NULL,
	[m_dwExpertLv] [int] NULL,
	[m_idMarkingWorld] [int] NULL,
	[m_vMarkingPos_x] [real] NULL,
	[m_vMarkingPos_y] [real] NULL,
	[m_vMarkingPos_z] [real] NULL,
	[m_nRemainGP] [int] NULL,
	[m_nRemainLP] [int] NULL,
	[m_nFlightLv] [int] NULL,
	[m_nFxp] [int] NULL,
	[m_nTxp] [int] NULL,
	[m_lpQuestCntArray] [varchar](3072) NULL,
	[m_chAuthority] [char](1) NULL,
	[m_dwMode] [int] NULL,
	[m_idparty] [int] NULL,
	[m_nNumKill] [int] NULL,
	[m_idMuerderer] [int] NULL,
	[m_nSlaughter] [int] NULL,
	[m_nFame] [int] NULL,
	[m_dwFlyTime] [int] NULL,
	[m_nDeathLevel] [int] NULL,
	[m_nDeathExp] [bigint] NULL,
	[m_nMessengerState] [int] NULL,
	[blockby] [varchar](32) NULL,
	[TotalPlayTime] [int] NULL,
	[isblock] [char](1) NULL,
	[End_Time] [char](12) NULL,
	[BlockTime] [char](8) NULL,
	[CreateTime] [datetime] NULL,
	[m_tmAccFuel] [int] NULL,
	[m_tGuildMember] [char](14) NULL,
	[m_dwSkillPoint] [int] NULL,
	[m_aCompleteQuest] [varchar](1024) NULL,
	[m_dwReturnWorldID] [int] NULL,
	[m_idCompany] [char](6) NULL,
	[m_vReturnPos_x] [real] NULL,
	[m_vReturnPos_y] [real] NULL,
	[m_vReturnPos_z] [real] NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[BILING_ITEM_TBL]') AND type in (N'U'))
BEGIN
CREATE TABLE [dbo].[BILING_ITEM_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_dwSMTime] [varchar](3072) NULL
) ON [PRIMARY]
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[COMPANY_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.COMPANY_STR    Script Date: 7/29/2008 3:34:04 AM ******/





CREATE  PROC [dbo].[COMPANY_STR]
	@iGu        		  				CHAR(2) 			, 
	@im_idCompany			CHAR(6) 			= ''000001'',
	@iserverindex  				CHAR(2) 			= ''01'',
	@im_leaderid					CHAR(6) 			= ''000001'',
	@im_szCompany			VARCHAR(16)	=	''''

AS
set nocount on
IF 	@iGu = ''A1''
	BEGIN
		IF EXISTS(SELECT * FROM  COMPANY_TBL  WHERE m_szCompany = @im_szCompany  AND serverindex = @iserverindex AND isuse = ''T'')
			BEGIN
				SELECT fError = ''1'', fText = ''??? ??? ??''
				RETURN	
			END
		ELSE
		IF EXISTS(SELECT * FROM  COMPANY_TBL  WHERE m_leaderid = @im_leaderid  AND serverindex = @iserverindex AND isuse = ''T'')
			BEGIN
				SELECT fError = ''2'', fText = ''??? ??''
				RETURN	
			END

		ELSE
			BEGIN

			UPDATE CHARACTER_TBL SET m_idCompany = @im_idCompany WHERE m_idPlayer = @im_leaderid AND  serverindex = @iserverindex 
			INSERT COMPANY_TBL
				(m_idCompany,serverindex,m_szCompany,m_leaderid,isuse)
			VALUES
				(@im_idCompany,@iserverindex,@im_szCompany,@im_leaderid,''T'')	
	
			SELECT fError = ''0'', fText = ''OK''
			RETURN

			END
	END			
/*
	
	 ??? ??  ????
	 ex ) 
	 COMPANY_STR ''A1'',@im_idCompany,@iserverindex,@im_leaderid,@im_szCompany
	 COMPANY_STR ''A1'',''000001'',''01'',''000001'',''??????''

*/

ELSE
IF	@iGu = ''A2''
	BEGIN
		UPDATE  CHARACTER_TBL
			   SET m_idCompany = @im_idCompany
		 WHERE m_idPlayer = @im_leaderid
		      AND serverindex = @iserverindex
		RETURN
	END
/*
	
	 ??? ????
	 ex ) 
	 COMPANY_STR ''A2'',@im_idCompany,@iserverindex,@im_leaderid(m_idPlayer),@im_szCompany
	 COMPANY_STR ''A2'',''000001'',''01'',''000001''

*/

ELSE
IF	@iGu = ''S1''
	BEGIN
		DECLARE @maxid CHAR(6)
		SELECT @maxid = max(m_idCompany) FROM COMPANY_TBL
		SELECT m_idCompany,m_szCompany,m_leaderid,maxid = @maxid
			FROM COMPANY_TBL
	     WHERE  serverindex = @iserverindex
			    AND isuse = ''T''
		  ORDER BY m_idCompany
		RETURN
	END
/*
	
	 ??? ?? ????
	 ex ) 
	 COMPANY_STR ''S1'',@im_idCompany,@iserverindex
	 COMPANY_STR ''S1'','''',''01''

*/

ELSE
IF @iGu = ''D1''
	BEGIN
		UPDATE COMPANY_TBL
			SET  isuse = ''F''
		WHERE m_idCompany = @im_idCompany
		    AND serverindex = @iserverindex

		UPDATE CHARACTER_TBL
			SET m_idCompany = ''000000''
		WHERE m_idCompany = @im_idCompany
		    AND serverindex = @iserverindex
		SELECT  fError = ''0'', fText = ''OK''
	RETURN
	END
/*
	
	 ??? ??
	 ex ) 
	 COMPANY_STR ''D1'',@im_idCompany,@iserverindex
	 COMPANY_STR ''D1'',''000001'',''01''

*/

ELSE
IF @iGu = ''D2''
	BEGIN
		UPDATE CHARACTER_TBL
			SET  m_idCompany = ''000000''
		WHERE m_idPlayer = @im_idCompany
		    AND serverindex = @iserverindex
		SELECT  fError = ''0'', fText = ''OK''
	RETURN
	END
/*
	
	 ??? ??
	 ex ) 
	 COMPANY_STR ''D2'',@im_idCompany(m_idPlayer),@iserverindex
	 COMPANY_STR ''D2'',''000001'',''01''

*/

set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.GUILD_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE PROC [dbo].[GUILD_STR]
	@iGu        		  				CHAR(2) 			=	''S1'', 
	@im_idPlayer					CHAR(7) 			= ''0000001'',
	@iserverindex  				CHAR(2) 			= ''01'',
	@im_idGuild					CHAR(6)				= ''000001'',
	@im_szGuild					varCHAR(48)			='''',
	@iLv_1								INT 						=1,
	@iLv_2								INT 						=1,
	@iLv_3								INT 						=1,
	@iLv_4								INT 						=1,
	@im_nLevel					INT 						=1,
	@im_nGuildGold			INT 						=0,
	@im_nGuildPxp				INT 						=0,
	@im_nWin						INT 						=0,
	@im_nLose					INT 						=0,
	@im_nSurrender			INT 						=0,
	@im_dwLogo					INT 						=0,
	@im_szNotice				VARCHAR(127)	='''',
	@im_nClass					INT 						=0
AS
set nocount on
IF @iGu = ''S1''
	BEGIN
		SELECT  m_idGuild,serverindex,Lv_1,Lv_2,Lv_3,Lv_4,Pay_0,Pay_1,Pay_2,Pay_3,Pay_4,m_szGuild,m_nLevel,
						m_nGuildGold,m_nGuildPxp,m_nWin,m_nLose,m_nSurrender,m_nWinPoint,
						m_dwLogo,m_szNotice
		   FROM GUILD_TBL 
		 WHERE serverindex = @iserverindex
					AND isuse=''T''
		 ORDER BY m_idGuild
		RETURN
	END
/*

	

	SELECT * FROM GUILD_TBL
	SELECT * FROM GUILD_MEMBER_TBL
	SELECT * FROM GUILD_BANK_TBL WHERE serverindex =''07''
	
	DELETE GUILD_TBL WHERE serverindex =''07''
	DELETE GUILD_MEMBER_TBL WHERE serverindex =''07''
	DELETE GUILD_BANK_TBL WHERE serverindex =''07''

	 GUILD ?? ???? - ???
	 ex ) 
	 GUILD_STR ''S1'',@im_idPlayer,@iserverindex
	 GUILD_STR ''S1'','''',''01''

*/
ELSE
IF @iGu = ''S2''
	BEGIN
		SELECT 	A.m_idPlayer,A.serverindex,A.m_idGuild,A.m_szAlias,A.m_nWin,A.m_nLose,A.m_nSurrender,
						A.m_nMemberLv,A.m_nClass,A.m_nGiveGold,A.m_nGivePxp,B.m_nJob,B.m_nLevel,B.m_dwSex,
						m_idWar=ISNULL(A.m_idWar,0),m_idVote=ISNULL(A.m_idVote,0)
		   FROM GUILD_MEMBER_TBL A, CHARACTER_TBL B
		 WHERE A.m_idPlayer = B.m_idPlayer
		      AND A.serverindex = B.serverindex
				AND B.serverindex = @iserverindex
--		      AND B.isblock=''F''
			   AND A.isuse = ''T''
		 ORDER BY A.m_idPlayer
		RETURN
	END

/*
	

	 GUILD ?? ?? ????- ???
	 ex ) 
	 GUILD_STR ''S2'',@im_idPlayer,@iserverindex
	 GUILD_STR ''S2'','''',''01''

*/
ELSE
IF @iGu = ''A1''
	BEGIN
-- 		IF NOT EXISTS (SELECT * FROM GUILD_TBL WHERE m_szGuild = @im_szGuild AND serverindex = @iserverindex)
-- 			BEGIN
				IF (NOT EXISTS (SELECT * FROM GUILD_TBL WHERE m_idGuild = @im_idGuild AND serverindex = @iserverindex) and  NOT EXISTS (SELECT * FROM GUILD_BANK_TBL WHERE m_idGuild = @im_szGuild AND serverindex = @iserverindex))
					BEGIN
						INSERT  GUILD_TBL
							(
								m_idGuild,serverindex,Lv_1,Lv_2,Lv_3,Lv_4,Pay_0,Pay_1,Pay_2,Pay_3,Pay_4,
							 	m_szGuild,m_nLevel,m_nGuildGold,m_nGuildPxp,
								m_nWin,m_nLose,m_nSurrender,m_nWinPoint,m_dwLogo,
								m_szNotice,isuse,CreateTime
							)
						VALUES
							(
								@im_idGuild,@iserverindex,@iLv_1,@iLv_2,@iLv_3,@iLv_4,0,0,0,0,0,
							 	@im_szGuild,1,0,0,
								0,0,0,0,@im_dwLogo,
								@im_szNotice,''T'',GETDATE()
							)
						INSERT GUILD_BANK_TBL
							(
								m_idGuild,serverindex,m_apIndex,
								m_dwObjIndex,m_GuildBank
							)
						VALUES
							(
								@im_idGuild,@iserverindex,''$'',
								''$'',''$''
							)

						INSERT GUILD_BANK_EXT_TBL
							(
								m_idGuild,serverindex,m_extGuildBank,m_GuildBankPiercing
							)
						VALUES
							(
								@im_idGuild,@iserverindex,''$'',''$''
							)
-- 						IF @@SERVERNAME=''CHAR-DB1''
-- 						BEGIN
-- 						INSERT [LOG].LOG_DBF.dbo.GUILD_TBL  --?? ??? ?? ?? ??? ?? ????
-- 							(
-- 								m_idGuild,serverindex,m_szGuild,isuse
-- 							)
-- 						VALUES
-- 							(
-- 								@im_idGuild,@iserverindex,@im_szGuild,''T''
-- 							)
-- 						END
						SELECT  nError = ''1'', fText = ''?? ?? OK''
					END
				ELSE
					BEGIN
						SELECT  nError = ''2'', fText = ''?? ??? ??''
					END
-- 			END
-- 		ELSE
-- 			BEGIN
-- 				SELECT  nError = ''3'', fText = ''?? ?? ??''
-- 			END	
-- 		RETURN
	END
/*
	
	 GUILD ??- ???
	 ex ) 
	 GUILD_STR ''A1'',@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild,@iLv_1,@iLv_2,@iLv_3,@iLv_4,@im_nLevel,@im_nGuildGold,
								  @im_nGuildPxp,@im_nWin,@im_nLose,@im_nSurrender,@im_dwLogo,@im_szNotice

	 GUILD_STR ''A1'',''000000'',''01'',''000004'',''?????'',1,1,1,1,1,0,
								  0,0,0,0,0,''??????? ???? ??? ?????.''

*/
ELSE
IF @iGu = ''A2''
	BEGIN		
		IF NOT EXISTS( SELECT * FROM GUILD_MEMBER_TBL  WHERE  m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND m_idGuild = @im_idGuild)
		INSERT  GUILD_MEMBER_TBL 
			(
				m_idPlayer,serverindex,m_idGuild,m_szAlias,
				m_nWin,m_nLose,m_nSurrender,m_nMemberLv,m_nClass,
				m_nGiveGold,m_nGivePxp,m_idWar,m_idVote,isuse,CreateTime
			)
		VALUES
			(
				@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild, 	--(@im_szGuild = m_szAlias)
				0,0,0,@im_nLevel,	0,														--(@iLv_1 = m_nPay , @im_nLevel = m_nMemberLv)
				@im_nGuildGold,@im_nGuildPxp,0,'''',''T'',GETDATE()				--(@im_nGuildGold = m_nGiveGold,@im_nGuildPxp= m_nGivePxp)
			)
		RETURN
	END
/*
	
	 GUILD ??
	 ex ) 
	 GUILD_STR ''A2'',@im_idPlayer,@iserverindex,@im_idGuild(@im_szGuild = m_szAlias),@im_szGuild,@iLv_1(@iLv_1 = m_nPay),
								 @iLv_2,@iLv_3,@iLv_4,@im_nLevel(@im_nLevel = m_nMemberLv),@im_nGuildGold(@im_nGuildGold = m_nGiveGold),
								  @im_nGuildPxp(@im_nGuildPxp= m_nGivePxp)

	 GUILD_STR ''A2'',''000023'',''01'',''000001'','''',1,
									0,0,0,0,1,0,
								  	0
*/
ELSE
IF @iGu = ''U1''
	BEGIN
		UPDATE GUILD_TBL
			  SET	Lv_1 = @iLv_1,
						Lv_2 = @iLv_2,
						Lv_3 = @iLv_3,
						Lv_4 = @iLv_4			 			
		 WHERE m_idGuild = @im_idGuild
			  AND serverindex = @iserverindex
			  AND isuse = ''T''
		RETURN
	END
/*
	
	 GUILD ?? ?? - ???
	 ex ) 
	 GUILD_STR ''U1'',@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild,@iLv_1,@iLv_2,@iLv_3,@iLv_4

	 GUILD_STR ''U1'',''000000'',''01'',''000001'','''',0,0,0,0,0
*/

ELSE
IF @iGu = ''U2''
	BEGIN
		UPDATE GUILD_MEMBER_TBL
			  SET	m_nMemberLv = @im_nLevel,
						m_nClass = 0		 			-- ??? ????
		 WHERE m_idPlayer = @im_idPlayer
			  AND serverindex = @iserverindex
			  AND isuse = ''T''
		RETURN
	END
/*
	
	 GUILD ?? ?? ??- ???
	 ex ) 
	 GUILD_STR ''U2'',@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild,@iLv_1,@iLv_2,@iLv_3,@iLv_4,@im_nLevel

	 GUILD_STR ''U2'',''000000'',''01'',''000001'','''',0,0,0,0,0,12
*/
ELSE
IF @iGu = ''U3''
	BEGIN
		UPDATE GUILD_TBL
			SET m_dwLogo = @im_dwLogo
		 WHERE m_idGuild = @im_idGuild
		      AND serverindex = @iserverindex
		RETURN
	END
/*
	
	 GUILD ?? ????- ???
	 ex ) 
	 GUILD_STR ''U3'',@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild,@iLv_1,@iLv_2,@iLv_3,@iLv_4,@im_nLevel,@im_nGuildGold,
								  @im_nGuildPxp,@im_nWin,@im_nLose,@im_nSurrender,@im_dwLogo,@im_szNotice

	 GUILD_STR ''U3'',''000000'',''01'',''000001'','''',0,0,0,0,0,0,
								  0,0,0,0,0,123,@im_szNotice

*/


ELSE
IF @iGu = ''U4''
	BEGIN
		UPDATE GUILD_TBL
			SET m_nLevel = @im_nLevel,
                  m_nGuildGold = @im_nGuildGold,
                  m_nGuildPxp = @im_nGuildPxp
	   WHERE m_idGuild = @im_idGuild
		      AND serverindex = @iserverindex

		UPDATE GUILD_MEMBER_TBL
			SET m_nGiveGold = m_nGiveGold +  @iLv_1,
                  m_nGivePxp = m_nGivePxp +  @iLv_2
		WHERE  m_idGuild = @im_idGuild
		      AND serverindex = @iserverindex
			  AND m_idPlayer = @im_idPlayer
		RETURN
	END
/*
	
	 GUILD ?? - ???
	 ex ) 
	GUILD_STR ''U4'',@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild,@iLv_1,@iLv_2,@iLv_3,@iLv_4,@im_nLevel,@im_nGuildGold,
								  @im_nGuildPxp

	GUILD_STR ''U4'',''000000'',''01'',''000001'','''',0,0,0,0,16,1000,
								  14

*/


ELSE
IF @iGu = ''U5''
	BEGIN
		UPDATE GUILD_TBL
			SET m_szNotice = @im_szNotice
		 WHERE m_idGuild = @im_idGuild
		      AND serverindex = @iserverindex
		RETURN
	END

/*
	
	 GUILD ???? - ???
	 ex ) 
	 GUILD_STR ''U5'',@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild,@iLv_1,@iLv_2,@iLv_3,@iLv_4,@im_nLevel,@im_nGuildGold,
								  @im_nGuildPxp,@im_nWin,@im_nLose,@im_nSurrender,@im_dwLogo,@im_szNotice

	 GUILD_STR ''U5'',''000000'',''01'',''000001'','''',0,0,0,0,0,0,
								  0,0,0,0,0,0,''??????? ???? ??? ?????.''

*/


ELSE
IF @iGu = ''U6''
	BEGIN
		UPDATE GUILD_TBL
			SET Pay_0 = @im_dwLogo,
					Pay_1 = @iLv_1,
					Pay_2 = @iLv_2,
					Pay_3 = @iLv_3,
					Pay_4 = @iLv_4
		 WHERE m_idGuild = @im_idGuild
		      AND serverindex = @iserverindex
		RETURN
	END

/*
	
	 GUILD ???? - ???
	 ex ) 
	 GUILD_STR ''U6'',@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild,@iLv_1,@iLv_2,@iLv_3,@iLv_4,@im_nLevel,@im_nGuildGold,
								  @im_nGuildPxp,@im_nWin,@im_nLose,@im_nSurrender,@im_dwLogo

	 GUILD_STR ''U6'',''000000'',''01'',''000001'','''',100,80,60,40,0,0,
								  0,0,0,0,0,20

*/


ELSE
IF @iGu = ''U7''
	BEGIN
		INSERT ITEM_SEND_TBL
			(m_idPlayer,serverindex,Item_Name,Item_count,m_nAbilityOption,End_Time)

		SELECT 	A.m_idPlayer,
						A.serverindex,
						''penya'',
						CASE A.m_nMemberLv 	WHEN 0 THEN  B.Pay_0 
																	WHEN 1 THEN  B.Pay_1 
																	WHEN 2 THEN  B.Pay_2
																	WHEN 3 THEN  B.Pay_3
																	WHEN 4 THEN  B.Pay_4 
																 	ELSE 0 END ,
						0,
						NULL
			FROM GUILD_MEMBER_TBL A,GUILD_TBL B
        WHERE A.m_idGuild =B.m_idGuild
				AND B.m_idGuild = @im_idGuild
		      AND A.serverindex = B.serverindex
			  AND B.serverindex = @iserverindex
			  AND A.isuse = ''T''
			  AND (
							(A.m_nMemberLv = 0 AND B.Pay_0  > 0)  OR
						  	(A.m_nMemberLv = 1 AND B.Pay_1  > 0)  OR 
						  	(A.m_nMemberLv = 2 AND B.Pay_2  > 0)  OR 
						  	(A.m_nMemberLv = 3 AND B.Pay_3  > 0)  OR 
						  	(A.m_nMemberLv = 4 AND B.Pay_4  > 0) 
						)

		UPDATE GUILD_TBL 
			   SET m_nGuildGold = @iLv_1	
			 WHERE m_idGuild = @im_idGuild  AND serverindex = @iserverindex
		SELECT nError = ''1'',fText =''OK''
	RETURN
	END

/*
	
	 GUILD ???? - ???
	 ex ) 
	 GUILD_STR ''U7'',@im_idPlayer,@iserverindex,@im_idGuild,'''',@iLv_1

	 GUILD_STR ''U7'',''000000'',''02'',''000029'','''',10000


*/

ELSE
IF @iGu = ''U8''
	BEGIN
		UPDATE GUILD_TBL
			SET m_szGuild = @im_szGuild
		 WHERE m_idGuild = @im_idGuild
		      AND serverindex = @iserverindex

-- 		IF @@SERVERNAME=''CHAR-DB1''
-- 		BEGIN
-- 		UPDATE [LOG].LOG_DBF.dbo.GUILD_TBL  --?? ??? ?? ?? ??? ?? ????
-- 			SET  m_szGuild = @im_szGuild
-- 		 WHERE m_idGuild = @im_idGuild
-- 		      AND serverindex = @iserverindex
-- 		END
		RETURN
	END


/*
	
	 GUILD ?? ?? - ???
	 ex ) 
	 GUILD_STR ''U8'',@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild

	 GUILD_STR ''U8'', ''000000'', ''01'', ''000001'', ''asasas''    


*/
ELSE
IF @iGu = ''U9''
	BEGIN
		UPDATE GUILD_MEMBER_TBL 
			SET m_nClass = @im_nClass
		 WHERE m_idPlayer = @im_idPlayer
		      AND serverindex = @iserverindex
		RETURN
	END


/*
	
	 GUILD? ?? ?? - ???
	 ex ) 
	 GUILD_STR ''U9'',,@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild,@iLv_1,@iLv_2,@iLv_3,@iLv_4,@im_nLevel,@im_nGuildGold,
								  @im_nGuildPxp,@im_nWin,@im_nLose,@im_nSurrender,@im_dwLogo,@im_nClass

	 GUILD_STR ''U9'',''000000'',''01'',''000001'','''',100,80,60,40,0,0,
								  0,0,0,0,0,20,2


*/

ELSE
IF @iGu = ''UA''
	BEGIN
		UPDATE GUILD_MEMBER_TBL 
			SET m_szAlias = @im_szGuild --m_szAlias
		 WHERE m_idPlayer = @im_idPlayer
		      AND serverindex = @iserverindex
		RETURN
	END


/*
	
	 GUILD? ?? ?? - ???
	 ex ) 
	 GUILD_STR ''UA'',,@im_idPlayer,@iserverindex,@im_idGuild,@im_szGuild(m_szAlias)

	 GUILD_STR ''UA'',''000000'',''01'',''000001'',''????''


*/
ELSE
IF @iGu = ''D1''
	BEGIN
		
			UPDATE CHARACTER_TBL
	         	SET m_tGuildMember = CONVERT(CHAR(8),DATEADD(d,2,GETDATE()),112) 
										+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(hh,DATEADD(d,2,GETDATE()))),2) 
										+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(mi,DATEADD(d,2,GETDATE()))),2) 
										+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(ss,DATEADD(d,2,GETDATE()))),2)
				FROM CHARACTER_TBL A,GUILD_MEMBER_TBL B
			 WHERE A.m_idPlayer = B.m_idPlayer
					AND B.m_idGuild = @im_idGuild
					AND A.serverindex = B.serverindex
			      AND B.serverindex = @iserverindex

			DELETE GUILD_TBL
			 WHERE m_idGuild = @im_idGuild
			      AND serverindex = @iserverindex
	
			DELETE GUILD_MEMBER_TBL
			 WHERE m_idGuild = @im_idGuild
			      AND serverindex = @iserverindex
	
			DELETE GUILD_BANK_TBL
			 WHERE m_idGuild = @im_idGuild
		      AND serverindex = @iserverindex

			DELETE GUILD_BANK_EXT_TBL
			 WHERE m_idGuild = @im_idGuild
		      AND serverindex = @iserverindex

-- 			IF @@SERVERNAME=''CHAR-DB1''
-- 			BEGIN
-- 			UPDATE [LOG].LOG_DBF.dbo.GUILD_TBL  --?? ??? ?? ?? ??? ?? ????
-- 				SET  isuse = ''D''
-- 			 WHERE m_idGuild = @im_idGuild
-- 			      AND serverindex = @iserverindex
-- 
-- 			END





--		??? ??? (??? ????)
-- 		UPDATE GUILD_TBL
-- 			SET isuse = ''F''
-- 		 WHERE m_idGuild = @im_idGuild
-- 		      AND serverindex = @iserverindex
-- 
-- 		UPDATE GUILD_MEMBER_TBL
-- 			SET isuse = ''F''
-- 		 WHERE m_idGuild = @im_idGuild
-- 		      AND serverindex = @iserverindex
		RETURN
	END

/*
	
	 GUILD ??- ???
	 ex ) 
	 GUILD_STR ''D1'',@im_idPlayer,@iserverindex,@im_idGuild

	 GUILD_STR ''D1'',''000000'',''01'',''000001''

*/

ELSE
IF @iGu = ''D2''
	BEGIN

		UPDATE CHARACTER_TBL
         	SET m_tGuildMember = CONVERT(CHAR(8),DATEADD(d,2,GETDATE()),112) 
									+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(hh,DATEADD(d,2,GETDATE()))),2) 
									+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(mi,DATEADD(d,2,GETDATE()))),2) 
									+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(ss,DATEADD(d,2,GETDATE()))),2)
		 WHERE m_idPlayer = @im_idPlayer
		      AND serverindex = @iserverindex


		DELETE  GUILD_MEMBER_TBL
		 WHERE m_idPlayer = @im_idPlayer
		      AND serverindex = @iserverindex


--		??? ??? (??? ????)
-- 		UPDATE GUILD_MEMBER_TBL
-- 			SET isuse = ''F''
-- 		 WHERE m_idGuild = @im_idGuild
-- 		      AND serverindex = @iserverindex
 		RETURN
	END

/*
	
	 GUILD ??/?? - ???
	 ex ) 
	 GUILD_STR ''D2'',@im_idPlayer,@iserverindex,@im_idGuild

	 GUILD_STR ''D2'',''000000'',''01'',''000001''

*/
set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_BANK_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.GUILD_BANK_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE  PROC [dbo].[GUILD_BANK_STR]
	@iGu        		  				CHAR(2) 				,	 
	@im_idGuild					CHAR(6)					,
	@iserverindex				CHAR(2)					,
	@im_nGuildGold			INT = 0,
	@im_apIndex 				VARCHAR(215) = '''',
	@im_dwObjIndex 			VARCHAR(215) = '''',
	@im_GuildBank				TEXT 				   = '''',
	@im_idPlayer					CHAR(7) = '''',
	@im_extGuildBank		varchar(2000) = '''',
	@im_GuildBankPiercing varchar(2000) = ''''
	, @iszGuildBankPet varchar(2688) = ''$''
AS
set nocount on
IF @iGu = ''S1''
	BEGIN
		SELECT A.m_idGuild, A.serverindex, B.m_nGuildGold, A.m_apIndex, A.m_dwObjIndex, A.m_GuildBank,C.m_extGuildBank,C.m_GuildBankPiercing, C.szGuildBankPet
			FROM GUILD_BANK_TBL A, GUILD_TBL B, GUILD_BANK_EXT_TBL C
		WHERE A.m_idGuild = B.m_idGuild
			 AND B.m_idGuild = C.m_idGuild
			AND A.serverindex = B.serverindex 
			AND B.serverindex = C.serverindex 
			AND C.serverindex = @iserverindex
	RETURN
	END
/*
	 GUILD BANK ?? ????
	 ex ) 
	 GUILD_BANK_STR ''S1'',@im_idGuild,@iserverindex
	 GUILD_BANK_STR ''S1'',''000000'',''01''

*/
IF @iGu = ''U1''
	BEGIN

		DECLARE @om_nGuildGold INT

		SELECT @om_nGuildGold =  m_nGuildGold - @im_nGuildGold
			FROM GUILD_TBL
		 WHERE 	m_idGuild   				= @im_idGuild	
			  AND 	serverindex 				= @iserverindex

		UPDATE GUILD_BANK_TBL 
			  SET 	m_apIndex = @im_apIndex,
						m_dwObjIndex = @im_dwObjIndex,
						m_GuildBank = @im_GuildBank
		 WHERE 	m_idGuild   				= @im_idGuild	
			  AND 	serverindex 				= @iserverindex

		UPDATE GUILD_BANK_EXT_TBL 
			  SET 	m_extGuildBank = @im_extGuildBank,
						m_GuildBankPiercing = @im_GuildBankPiercing
			, szGuildBankPet = @iszGuildBankPet
		 WHERE 	m_idGuild   				= @im_idGuild	
			  AND 	serverindex 				= @iserverindex

		UPDATE GUILD_TBL 
			SET m_nGuildGold = @im_nGuildGold
		 WHERE 	m_idGuild   				= @im_idGuild	
			  AND 	serverindex 				= @iserverindex

		IF (@om_nGuildGold > 0 and @im_idPlayer <> ''0000000'')
			BEGIN
				UPDATE GUILD_MEMBER_TBL
					   SET m_nGiveGold = m_nGiveGold - @om_nGuildGold
				 WHERE m_idPlayer = @im_idPlayer
					  AND 	serverindex  = @iserverindex
			END
	RETURN
	END
/*
	 GUILD BANK ????
	 ex ) 
	 GUILD_BANK_STR ''U1'',@im_idGuild,@iserverindex,@im_nGuildGold,@im_apIndex,@im_dwObjIndex,@im_GuildBank,@im_idPlayer
	 GUILD_BANK_STR ''U1'',''000001'',''01'',0,''$'',''$'',''$'', 1000  
	 GUILD_BANK_STR ''U1'',''000001'',''01'',0,''$'',''$'',''$'',  0       
*/


set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[usp_Guild_Combat_1to1_Battle_Person]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.usp_Guild_Combat_1to1_Battle_Person    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[usp_Guild_Combat_1to1_Battle_Person]
@serverindex char(2),
@combatID int,
@m_idGuild char(6),
@m_idPlayer char(7),
@m_nSeq int,
@State char(1),
@iGu char(2)
as
set nocount on
set xact_abort on

if @iGu = ''I1''
begin
        insert into GUILD_COMBAT_1TO1_BATTLE_PERSON_TBL (serverindex, combatID, m_idGuild, m_idPlayer, m_nSeq, State)
        select @serverindex, @combatID, @m_idGuild, @m_idPlayer, @m_nSeq, @State
end

if @iGu = ''U1''
begin
        if @State = ''N''
        begin
                update GUILD_COMBAT_1TO1_BATTLE_PERSON_TBL
                set Start_Time = getdate(), State = @State
                where serverindex = @serverindex and combatID = @combatID and m_idGuild = @m_idGuild and m_idPlayer = @m_idPlayer
        end
        else
        begin
                update GUILD_COMBAT_1TO1_BATTLE_PERSON_TBL
                set End_Time = getdate(), State = @State
                where serverindex = @serverindex and combatID = @combatID and m_idGuild = @m_idGuild and m_idPlayer = @m_idPlayer
        end
end

if @iGu = ''S1''
begin
        select m_idPlayer
        from GUILD_COMBAT_1TO1_BATTLE_PERSON_TBL
        where serverindex = @serverindex and combatID = @combatID and m_idGuild = @m_idGuild
        order by m_nSeq
end

if @iGu = ''D1''
begin
        delete from GUILD_COMBAT_1TO1_BATTLE_PERSON_TBL
        where serverindex = @serverindex and combatID = @combatID and m_idGuild = @m_idGuild
end
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[usp_Guild_Combat_1to1_CombatID]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.usp_Guild_Combat_1to1_CombatID    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[usp_Guild_Combat_1to1_CombatID]
@serverindex char(2)
as
set nocount on

if not exists (select * from GUILD_COMBAT_1TO1_TENDER_TBL where serverindex = @serverindex)
begin
        select 0 as combatID
end
else
begin
        select max(combatID) as combatID
        from GUILD_COMBAT_1TO1_TENDER_TBL
        where serverindex = @serverindex
end
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[usp_Guild_Combat_1to1_Tender]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.usp_Guild_Combat_1to1_Tender    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[usp_Guild_Combat_1to1_Tender]
@serverindex char(2),
@combatID int,
@m_idGuild char(6),
@m_nPenya int,
@State char(1),
@iGu char(2)
as
set nocount on
set xact_abort on

if @iGu = ''I1''
begin
        insert into GUILD_COMBAT_1TO1_TENDER_TBL(serverindex, combatID, m_idGuild, m_nPenya, State)
        select @serverindex, @combatID, @m_idGuild, @m_nPenya, @State
end

-- T : ?? ? ?? ??
-- F : ?? ??
-- C : ?? ??
-- E : ?? ??
-- G : ?? ?? ?? ??? ?? ??
-- N : ?? ?? ?? ??? ?? ?? ?? 1:1???? ??
if @iGu = ''U1''
begin
        if @State = ''F'' or @State = ''C'' or @State = ''E''
        begin
                update GUILD_COMBAT_1TO1_TENDER_TBL
                set m_nPenya = @m_nPenya, State = @State, s_date = getdate()
                where serverindex = @serverindex and combatID = @combatID and m_idGuild = @m_idGuild and State = ''T''
        end
        else if @State =''N'' or @State = ''G''
        begin
                update GUILD_COMBAT_1TO1_TENDER_TBL
                set m_nPenya = @m_nPenya, State = @State, s_date = getdate()
                where serverindex = @serverindex and m_idGuild = @m_idGuild and State = ''F''
        end
        else
        begin
                update GUILD_COMBAT_1TO1_TENDER_TBL
                set m_nPenya = @m_nPenya, State = @State, s_date = getdate()
                where serverindex = @serverindex and combatID = @combatID and m_idGuild = @m_idGuild
        end
end

-- ?? ?? ??
if @iGu = ''S1''
begin
        select m_idGuild, m_nPenya
        from GUILD_COMBAT_1TO1_TENDER_TBL
        where serverindex = @serverindex and combatID = @combatID and State = ''T''
        order by m_nPenya desc, s_date asc
end

-- ?? ?? ?? ??
if @iGu = ''S2''
begin
        select m_idGuild, m_nPenya
        from GUILD_COMBAT_1TO1_TENDER_TBL
        where serverindex = @serverindex and State = ''F''
--      where combatID in (select max(combatID), (max(combatID) - 1) from GUILD_COMBAT_1TO1_TENDER_TBL where State = ''F'') and State = ''F''
        order by m_nPenya desc
end
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[usp_Guild_Combat_1to1_Battle]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.usp_Guild_Combat_1to1_Battle    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[usp_Guild_Combat_1to1_Battle]
@serverindex char(2),
@combatID int,
@m_idWorld int,
@m_idGuild_1st char(6),
@m_idGuild_2nd char(6),
@State char(1),
@iGu char(2)
as
set nocount on
set xact_abort on

if @iGu = ''I1''
begin
        delete from GUILD_COMBAT_1TO1_BATTLE_TBL
        where serverindex = @serverindex and combatID = @combatID and m_idWorld = @m_idWorld

        insert into GUILD_COMBAT_1TO1_BATTLE_TBL(serverindex, combatID, m_idWorld, m_idGuild_1st, m_idGuild_2nd, State)
        select @serverindex, @combatID, @m_idWorld, @m_idGuild_1st, @m_idGuild_2nd, @State
end

if @iGu = ''U1''
begin
        update GUILD_COMBAT_1TO1_BATTLE_TBL
        set End_Time = getdate(), State = @State
        where serverindex = @serverindex and combatID = @combatID and m_idWorld = @m_idWorld
end
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_VOTE_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.GUILD_VOTE_STR    Script Date: 7/29/2008 3:34:04 AM ******/





CREATE   PROC [dbo].[GUILD_VOTE_STR]
@iGu CHAR(2) =''S1'',
@iserverindex CHAR(2) = ''01'',
@im_idGuild CHAR(6) = ''000000'',
@im_idVote INT = 0,
@im_szTitle VARCHAR(128) ='''',
@im_szQuestion VARCHAR(255) = '''',
@im_szString1 VARCHAR(32) = '''',
@im_szString2 VARCHAR(32) = '''',
@im_szString3 VARCHAR(32) = '''',
@im_szString4 VARCHAR(32) = '''',
@im_cbCount	INT = 0
AS
set nocount on
IF @iGu = ''S1''
	BEGIN
		SELECT 	m_idGuild,serverindex,m_idVote,m_cbStatus,m_szTitle,m_szQuestion,
						m_szString1,m_szString2,m_szString3,m_szString4,
						m_cbCount1,m_cbCount2,m_cbCount3,m_cbCount4
		   FROM GUILD_VOTE_TBL
		WHERE serverindex = @iserverindex
			  AND m_cbStatus IN (''1'',''2'')
		ORDER BY m_idGuild,m_idVote DESC
	RETURN
	END

/*
	 GUILD ?? ?? ????
	 ex ) 
	 GUILD_VOTE_STR ''S1'',	@iserverindex
	 GUILD_VOTE_STR ''S1'',	''01''

*/
ELSE
IF @iGu = ''A1''
	BEGIN
		DECLARE @om_idVote INT,@oCount INT,@om_idVoteMin INT
	
		SELECT @om_idVote = ISNULL(MAX(m_idVote),0) + 1 
			FROM  GUILD_VOTE_TBL 
		 WHERE serverindex = @iserverindex
	
		SELECT @oCount = COUNT(m_idGuild),@om_idVoteMin = MIN(m_idVote) 
		   FROM GUILD_VOTE_TBL
		WHERE m_idGuild = @im_idGuild
			AND serverindex = @iserverindex
			AND m_cbStatus IN (''1'',''2'')

		IF @oCount >= 20
		UPDATE GUILD_VOTE_TBL
			SET m_cbStatus = ''3''
		WHERE m_idVote = @om_idVoteMin 
		    AND  m_idGuild = @im_idGuild
		

		INSERT GUILD_VOTE_TBL
		(
			m_idGuild,serverindex,m_idVote,m_cbStatus,m_szTitle,m_szQuestion,
			m_szString1,m_szString2,m_szString3,m_szString4,
			m_cbCount1,m_cbCount2,m_cbCount3,m_cbCount4,CreateTime
		)
		VALUES
		(
			@im_idGuild,@iserverindex,@om_idVote,''1'',@im_szTitle,@im_szQuestion,
			@im_szString1,@im_szString2,@im_szString3,@im_szString4,
			0,0,0,0,GETDATE()
		)
		SELECT m_idVote  = @om_idVote 
	RETURN
	END
/*
	 GUILD ?? ????
	 ex ) 
	 GUILD_VOTE_STR ''A1'',	@iserverindex,@im_idGuild,@im_idVote,@im_szTitle,@im_szQuestion,
												@im_szString1,@im_szString2,@im_szString3,@im_szString4

	 GUILD_VOTE_STR ''A1'',	''01'',''000001'',0,''??? ???'',''??? ????? ?????'',
												''??'',''???'',''????'',''''

*/
ELSE
IF @iGu = ''U1''
	BEGIN
		IF EXISTS(SELECT * FROM GUILD_MEMBER_TBL WHERE m_idPlayer= @im_idGuild AND serverindex = @iserverindex  AND m_idVote = @im_idVote)
			SELECT n_Error = ''2'',f_Text = ''?? ???????.''
		ELSE
			BEGIN
			DECLARE @om_cbCount CHAR(1)
			SET @om_cbCount =  CONVERT(CHAR(1),@im_cbCount)
			EXEC(''
			UPDATE GUILD_VOTE_TBL 
				SET m_cbCount '' + @om_cbCount + '' =  m_cbCount'' + @om_cbCount +  '' + 1
			WHERE m_idVote = + '' + @im_idVote + ''
			UPDATE GUILD_MEMBER_TBL
				SET m_idVote = '''''' + @im_idVote + '''''' 
			WHERE m_idPlayer= '''''' + @im_idGuild + ''''''
			     AND serverindex = '''''' + @iserverindex  + ''''''''
			)
			SELECT n_Error = ''1'',f_Text = ''OK.''
			END
	RETURN
	END
/*
	 GUILD ?? ??
	 ex ) 
	 GUILD_VOTE_STR ''U1'',	@iserverindex,@im_idGuild,@im_idVote,@im_szTitle,@im_szQuestion,
												@im_szString1,@im_szString2,@im_szString3,@im_szString4,
												@im_cbCount
	 GUILD_VOTE_STR ''U1'',	''01'',''000001'',0,''??? ???'',''??? ????? ?????'',
												''??'',''???'',''????'','''',
												0

*/
IF @iGu = ''U2''
	BEGIN
		UPDATE GUILD_VOTE_TBL 
			SET 	m_cbStatus = ''2''
		WHERE m_idVote = @im_idVote
		     AND serverindex = @iserverindex
	RETURN
	END

/*
	 GUILD ?? ????
	 ex ) 
	 GUILD_VOTE_STR ''U2'',@iserverindex,@im_idGuild,@im_idVote
	 GUILD_VOTE_STR ''U2'',''01'',''000000'',123

*/
IF @iGu = ''D1''
	BEGIN
		UPDATE GUILD_VOTE_TBL 
			SET 	m_cbStatus = ''3''
		WHERE m_idVote = @im_idVote
		     AND serverindex = @iserverindex
	RETURN
	END

/*
	 GUILD ?? ????
	 ex ) 
	 GUILD_VOTE_STR ''D1'',@iserverindex,@im_idGuild,@im_idVote
	 GUILD_VOTE_STR ''D1'',''01'',''000000'',123

*/

set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadGuildMember]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadGuildMember    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspLoadGuildMember]
		@pserverindex	char(2),
		@pGuildID		char(6)
AS
SET NOCOUNT ON

	SELECT	m_idPlayer 
	  FROM	GUILD_MEMBER_TBL
	 WHERE	m_idGuild=@pGuildID
	 
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_WAR_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.GUILD_WAR_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE PROC [dbo].[GUILD_WAR_STR]
	@iGu        		  				CHAR(2) 				,	 
	@im_idGuild					CHAR(6)					,
	@iserverindex				CHAR(2)					,
	@im_idWar						INT			=0,	
	@iState							CHAR(1) = '''', -- 0:?? 1:?????? 2:?????? 3:?????? 4:?????? 9:???
	@if_idGuild						CHAR(7)	= '''',
	@im_idPlayer					CHAR(7)='''',
	@im_nWinPoint				INT =0,
	@if_nWinPoint				INT =0
AS
set nocount on
IF @iGu = ''S1''
	BEGIN


		SELECT m_idGuild,serverindex,f_idGuild,m_idWar,m_nDeath,m_nSurrender,m_nCount,m_nAbsent,f_nDeath,f_nSurrender,f_nCount,f_nAbsent,State,StartTime
 			FROM GUILD_WAR_TBL 
		WHERE 	serverindex 				= @iserverindex
			AND State = ''0''
-- 		UNION ALL
-- 		SELECT m_idGuild=f_idGuild,serverindex,m_idWar,m_nDeath=f_nDeath,m_nSurrender=f_nSurrender,m_nCount=f_nCount,State,StartTime
--  			FROM GUILD_WAR_TBL 
-- 		WHERE 	serverindex 				= @iserverindex
-- 			AND State = ''0''
		ORDER BY m_idWar,serverindex
	RETURN
	END
/*
	 GUILD WAR ?? ????
	 ex ) 
	 GUILD_WAR_STR ''S1'',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild
	 GUILD_WAR_STR ''S1'',''000000'',''01''

*/
ELSE
IF @iGu = ''S2''
	BEGIN
		SELECT Max_m_idWar = ISNULL(MAX(m_idWar),0)
 			FROM GUILD_WAR_TBL 
		WHERE 	serverindex 				= @iserverindex
	RETURN
	END
/*
	 Max m_idWAR ????
	 ex ) 
	 GUILD_WAR_STR ''S2'','''',@iserverindex
	 GUILD_WAR_STR ''S2'','''',''01''

*/

ELSE
IF @iGu = ''A1''
	BEGIN
		DECLARE @currDate char(12),@om_nCount INT,@of_nCount INT				
		SET @currDate = CONVERT(CHAR(8),GETDATE(),112) 
								   + RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(hh,GETDATE())),2) 
								   + RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(mi,GETDATE())),2)

		
		SELECT @om_nCount = COUNT(m_idGuild) FROM GUILD_MEMBER_TBL WHERE m_idGuild = @im_idGuild AND isuse = ''T''
		SELECT @of_nCount = COUNT(m_idGuild) FROM GUILD_MEMBER_TBL WHERE m_idGuild = @if_idGuild AND isuse = ''T''

		INSERT GUILD_WAR_TBL
			(
				m_idGuild,serverindex,m_idWar,f_idGuild,m_nDeath,m_nSurrender,m_nCount,m_nAbsent,f_nDeath,f_nSurrender,f_nCount,f_nAbsent,State,StartTime
			)
		VALUES
			(
				@im_idGuild,@iserverindex,@im_idWar,@if_idGuild,0,0,@om_nCount,0,0,0,@of_nCount,0,''0'',@currDate
			)
		UPDATE GUILD_MEMBER_TBL
			   SET m_idWar = @im_idWar
		 WHERE m_idGuild IN (@im_idGuild,@if_idGuild)
		      AND serverindex = @iserverindex
			   AND isuse = ''T''

	RETURN
	END
/*
	 GUILD ? ????
	 ex ) 
	 GUILD_WAR_STR ''A1'',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild
	 GUILD_WAR_STR ''A1'',''000001'',''01'',123,'''',''000002''

*/
ELSE
IF @iGu = ''U1''
	BEGIN
		UPDATE GUILD_WAR_TBL
			   SET m_nSurrender = m_nSurrender + 1
		 WHERE m_idWar = @im_idWar
			  AND m_idGuild = @im_idGuild
			  AND serverindex = @iserverindex
			  AND State  = ''0''

		UPDATE GUILD_WAR_TBL
			   SET f_nSurrender = f_nSurrender + 1
		 WHERE m_idWar = @im_idWar
			  AND f_idGuild = @im_idGuild
			  AND serverindex 	= @iserverindex
			  AND State  = ''0''

		UPDATE GUILD_MEMBER_TBL
			  SET m_idWar = 0,
					  m_nSurrender = m_nSurrender + 1 		
		 WHERE m_idPlayer = @im_idPlayer
			AND serverindex 	= @iserverindex
			AND m_idWar > 0

	RETURN
	END
/*
	 GUILD ?? ??
	 ex ) 
	 GUILD_WAR_STR ''U1'',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild,@im_idPlayer
	 GUILD_WAR_STR ''U1'',''000001'',''01'',123,'''',''000002''

*/
ELSE
IF @iGu = ''U2''
	BEGIN
		UPDATE GUILD_WAR_TBL
			   SET m_nDeath = m_nDeath + 1
		 WHERE m_idWar = @im_idWar
			  AND m_idGuild = @im_idGuild
			  AND serverindex = @iserverindex

		UPDATE GUILD_WAR_TBL
			   SET f_nDeath = f_nDeath + 1
		 WHERE m_idWar = @im_idWar
			  AND f_idGuild = @im_idGuild
			  AND serverindex 	= @iserverindex

	RETURN
	END
/*
	 GUILD ?? ??
	 ex ) 
	 GUILD_WAR_STR ''U2'',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild (m_idPlayer)
	 GUILD_WAR_STR ''U2'',''000001'',''01'',123,'''',''000002''

*/
ELSE
IF @iGu = ''U3''
	BEGIN
		UPDATE GUILD_WAR_TBL
			   SET State = @iState
		 WHERE m_idWar = @im_idWar
		      AND serverindex = serverindex

		IF @iState = ''1'' -- ??? ????
			BEGIN
				UPDATE GUILD_TBL
					SET m_nWin = m_nWin + 1,m_nWinPoint = @im_nWinPoint
				WHERE m_idGuild = @im_idGuild
				     AND serverindex = @iserverindex

				UPDATE GUILD_TBL
					SET m_nLose = m_nLose + 1,m_nWinPoint = @if_nWinPoint
				WHERE m_idGuild = @if_idGuild
				     AND serverindex = @iserverindex
	
				UPDATE GUILD_MEMBER_TBL
					  SET m_nWin = m_nWin + 1
				WHERE m_idGuild = @im_idGuild
					  AND serverindex = @iserverindex
				     AND m_idWar > 0
					  AND isuse=''T''
	
				UPDATE GUILD_MEMBER_TBL
					  SET  m_nLose = m_nLose + 1
				WHERE m_idGuild = @if_idGuild
					  AND serverindex = @iserverindex
				     AND m_idWar > 0
					  AND isuse=''T''
			END
		ELSE
		IF @iState = ''2'' -- ??? ????
			BEGIN
				UPDATE GUILD_TBL
					SET m_nWin = m_nWin + 1,m_nWinPoint = @im_nWinPoint
				WHERE m_idGuild = @im_idGuild
				     AND serverindex = @iserverindex	

				UPDATE GUILD_TBL
					SET m_nSurrender = m_nSurrender + 1,m_nWinPoint = @if_nWinPoint
				WHERE m_idGuild = @if_idGuild
				     AND serverindex = @iserverindex

				UPDATE GUILD_MEMBER_TBL
					  SET m_nWin = m_nWin + 1
				WHERE m_idGuild = @im_idGuild
					  AND serverindex = @iserverindex
				     AND m_idWar > 0
					  AND isuse=''T''
	
				UPDATE GUILD_MEMBER_TBL
					  SET  m_nLose = m_nLose + 1
				WHERE m_idGuild = @if_idGuild
					  AND serverindex = @iserverindex
				     AND m_idWar > 0
					  AND isuse=''T''
			END
		ELSE
		IF  @iState = ''3''  -- ??? ????
			BEGIN
				UPDATE GUILD_TBL
					SET m_nLose = m_nLose + 1,m_nWinPoint = @im_nWinPoint
				WHERE m_idGuild = @im_idGuild
				     AND serverindex = @iserverindex

				UPDATE GUILD_TBL
					SET  m_nWin = m_nWin + 1,m_nWinPoint = @if_nWinPoint
				WHERE m_idGuild = @if_idGuild
				     AND serverindex = @iserverindex
	
				UPDATE GUILD_MEMBER_TBL
					  SET  m_nLose = m_nLose + 1
				WHERE m_idGuild = @im_idGuild
					  AND serverindex = @iserverindex
					  AND m_idWar > 0
					  AND isuse=''T''

				UPDATE GUILD_MEMBER_TBL
					  SET m_nWin = m_nWin + 1
				WHERE m_idGuild = @if_idGuild
					  AND serverindex = @iserverindex
				     AND m_idWar > 0
					  AND isuse=''T''
			END
		ELSE
		IF  @iState = ''4''   -- ??? ????
			BEGIN
				UPDATE GUILD_TBL
					SET m_nSurrender = m_nSurrender + 1,m_nWinPoint = @im_nWinPoint
				WHERE m_idGuild = @im_idGuild
				     AND serverindex = @iserverindex	

				UPDATE GUILD_TBL
					SET  m_nWin = m_nWin + 1,m_nWinPoint = @if_nWinPoint
				WHERE m_idGuild = @if_idGuild
				     AND serverindex = @iserverindex
	
				UPDATE GUILD_MEMBER_TBL
					  SET  m_nLose = m_nLose + 1
				WHERE m_idGuild = @im_idGuild
					  AND serverindex = @iserverindex
				     AND m_idWar > 0	
					  AND isuse=''T''

				UPDATE GUILD_MEMBER_TBL
					  SET  m_nWin = m_nWin + 1
				WHERE m_idGuild = @if_idGuild
					  AND serverindex = @iserverindex
				     AND m_idWar > 0
					  AND isuse=''T''
			END

		UPDATE GUILD_MEMBER_TBL 
				SET m_idWar = 0
		 WHERE m_idWar = @im_idWar
			  AND serverindex = @iserverindex
		     AND m_idWar > 0
 		     AND isuse=''T''			

	RETURN
	END
/*
	 GUILD ? ??
	 ex ) 
	 GUILD_WAR_STR ''U3'',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild 
	 GUILD_WAR_STR ''U3'',''000001'',''01'',123,'''',''000002''

*/
ELSE
IF @iGu = ''U4''
	BEGIN
		UPDATE GUILD_WAR_TBL
			   SET m_nAbsent=m_nAbsent+1
		 WHERE m_idWar = @im_idWar
			  AND m_idGuild = @im_idGuild
			  AND serverindex = @iserverindex

		UPDATE GUILD_WAR_TBL
			   SET f_nAbsent=f_nAbsent+1
		 WHERE m_idWar = @im_idWar
			  AND f_idGuild = @im_idGuild
			  AND serverindex 	= @iserverindex

	RETURN
	END
/*
	 GUILD ??? ??
	 ex ) 
	 GUILD_WAR_STR ''U4'',@im_idGuild,@iserverindex,@im_idWar,@iState,@if_idGuild (m_idPlayer)
	 GUILD_WAR_STR ''U4'',''000001'',''01'',123,'''',''000002''

*/
set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[CHARACTER_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'CREATE     proc [dbo].[CHARACTER_STR]
	@iGu        		  				CHAR(2) 			= ''S1'', 
	@im_idPlayer   				CHAR(6) 			= ''000001'',
	@iserverindex  				CHAR(2) 			= ''01'',
	/**********************************************
	 INSERT ?
	**********************************************/
	-- CHARACTER_TBL
	@iaccount 						VARCHAR(32)	= '''',
	@im_szName 				VARCHAR(32)	= '''',
	@iplayerslot 					INT						= 0,
	@idwWorldID 				INT 						= 0,
	@im_dwIndex 				INT 						= 0,
	@im_vPos_x 					REAL 					= 0,
	@im_vPos_y 					REAL 					= 0,
	@im_vPos_z 					REAL 					= 0,
	@im_szCharacterKey 	VARCHAR(32)	= '''',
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
	@im_pActMover				VARCHAR(50)	=	'''',
	@im_nStr						INT						=	0,
	@im_nSta						INT						=	0,
	@im_nDex						INT						=	0,
	@im_nInt							INT						=	0,
	@im_nLevel					INT						=	0,
	@im_nExp1					BIGINT						=	0,
	@im_nExp2					BIGINT						=	0,
	@im_aJobSkill				VARCHAR(MAX)	='''',
	@im_aLicenseSkill		VARCHAR(MAX)	='''',
	@im_aJobLv					VARCHAR(MAX)	='''',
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
	@im_lpQuestCntArray	VARCHAR(MAX)= '''',
	@im_chAuthority			CHAR(1)				= '''',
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
	@im_Card 						VARCHAR(MAX)= '''',
	@im_Index_Card 			VARCHAR(MAX) 	= '''',
	@im_ObjIndex_Card 	VARCHAR(MAX) 	= '''',
	@im_Cube 						VARCHAR(MAX)= '''',
	@im_Index_Cube 			VARCHAR(MAX) 	= '''',
	@im_ObjIndex_Cube 	VARCHAR(MAX) 	= '''',
	-- INVENTORY_TBL
	@im_Inventory 				VARCHAR(MAX)= '''',
	@im_apIndex 				VARCHAR(MAX) 	= '''',
	@im_adwEquipment 	VARCHAR(MAX) 	= '''',
	@im_dwObjIndex 			VARCHAR(MAX) 	= '''',
	-- TASKBAR_TBL
	@im_aSlotApplet 			VARCHAR(MAX)= '''',
	-- TASKBAR_ITEM_TBL
	@im_aSlotItem 				VARCHAR(MAX)= '''',
	-- TASKBAR_TBL
	@im_aSlotQueue 			VARCHAR(MAX)= '''',
	@im_SkillBar					SMALLINT			= 0,
	-- BANK_TBL
	@im_Bank						VARCHAR(MAX)= '''',
	@im_apIndex_Bank		VARCHAR(MAX)= '''',
	@im_dwObjIndex_Bank VARCHAR(MAX)= '''',
	@im_dwGoldBank			INT						= 0,
	@im_nFuel						INT						= -1,
	@im_tmAccFuel				INT 						= 0,
	@im_dwSMTime			VARCHAR(MAX)='''',
	@iSkillInfluence				varchar(MAX) ='''',
	@im_dwSkillPoint			INT 						= 0,
	@im_aCompleteQuest	varchar(MAX) = '''',
	@im_extInventory			varchar(MAX) = NULL,
	@im_extBank					varchar(MAX) = NULL,
	@im_InventoryPiercing varchar(MAX) = NULL,
	@im_BankPiercing		varchar(MAX) = NULL,
	@im_dwReturnWorldID INT		 				= NULL,
	@im_vReturnPos_x 		REAL					= NULL,
	@im_vReturnPos_y 		REAL					= NULL,
	@im_vReturnPos_z        REAL= NULL,
	@iblockby				varchar(32) = ''''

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
IF @iGu=''U1'' AND EXISTS(SELECT 1 FROM dbo.V5_DELETED_PLAYER
    WHERE serverindex=@iserverindex AND m_idPlayer=@im_idPlayer)
BEGIN SELECT fError=''1'',fText=''Retired snapshot acknowledged''; RETURN; END;
-- Reject oversized serialized arguments before SQL can truncate or change state.
IF @iGu IN (''U1'',''I1'') AND (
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
    RAISERROR(''Serialized character field exceeds the supported V5 byte capacity'',16,1);
    RETURN;
END

set nocount on
declare @last_connect tinyint
set @last_connect = 1

IF @iGu = ''S2'' -- Is a player list which follows in the slot cuts coil information bringing,
	BEGIN
		IF @iaccount = '''' OR @im_szName  = ''''
 		BEGIN
 			SELECT m_chAuthority = '''',fError = ''1'', fText = ''Wrong password''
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
							m_idGuild = CASE WHEN C.m_idGuild  IS NULL THEN ''0'' ELSE C.m_idGuild END	,
							m_idWar = CASE WHEN C.m_idWar  IS NULL THEN ''0'' ELSE C.m_idWar END,
							D.m_extInventory,
							D.m_InventoryPiercing,
							A.m_idCompany,
							last_connect = @last_connect
			  FROM 	CHARACTER_TBL A
				inner join INVENTORY_TBL as B on A.m_idPlayer = B.m_idPlayer and A.serverindex = B.serverindex
				inner join INVENTORY_EXT_TBL as D on B.serverindex = D.serverindex and B.m_idPlayer = D.m_idPlayer
				left outer join GUILD_MEMBER_TBL as C on D.m_idPlayer = C.m_idPlayer and D.serverindex = C.serverindex
			WHERE 	A.isblock = ''F''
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
				  AND  A.isblock = ''F''
				  AND  A.account   	= @iaccount  
				  AND 	A.serverindex= @iserverindex*/
			 ORDER BY A.playerslot			
				RETURN
 	END
/*
	
Is a player list which follows in the slot cuts coil information bringing,
	 ex ) 
	 CHARACTER_STR ''S2'',@im_idPlayer (iMode),@iserverindex,@iaccount,@im_szName (iPassword)
	 CHARACTER_STR ''S2'',''0'',''02'',''seghope'',''1234''


*/

ELSE
IF @iGu = ''S3'' -- The server initially idPlayer of characters which will execute all the branch, coming,
	BEGIN
		 SELECT m_szName, m_idPlayer,m_idCompany
			FROM CHARACTER_TBL 
		 WHERE serverindex = @iserverindex 
--			  AND  isblock = ''F''
		 ORDER BY m_idPlayer
		RETURN
	END
/*
	
	 The server initially idPlayer of characters which will execute all the branch, coming,
	 ex ) 
	 CHARACTER_STR ''S3'','''',@iserverindex
	 CHARACTER_STR ''S3'','''',''02''



*/

ELSE
IF @iGu = ''S4'' -- The item confirmation which will add
	BEGIN
/*		if (getdate() >= ''2007-10-29 00:00:00'' and getdate() <= ''2007-10-31 23:59:59'')
		begin
			if not exists (select * from EOCRM.MANAGE_DBF.dbo.tblEvent_Halloween_2007 where serverindex = @iserverindex and m_idPlayer = @im_idPlayer)
			begin
				declare @q1 nvarchar(4000)
				declare @ktime bigint
				select @ktime = cast(replace(replace(replace(convert(char(16), dateadd(hh, 72, getdate()), 21), ''-'', ''''),  '' '', ''''), '':'', '''') as bigint)

				set @q1 = ''
				insert into ITEM_SEND_TBL (m_idPlayer, serverindex, Item_Name, Item_count, m_nAbilityOption, m_bItemResist, m_nResistAbilityOption, m_bCharged, m_dwKeepTime)
				select @im_idPlayer, @iserverindex, ''''26425'''', 1, 0, 0, 0, 0, @ktime''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @iserverindex char(2), @ktime bigint'', @im_idPlayer, @iserverindex, @ktime

				set @q1 = ''

				insert into EOCRM.MANAGE_DBF.dbo.tblEvent_Halloween_2007 (serverindex, m_idPlayer)
				select @iserverindex, @im_idPlayer''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @iserverindex char(2)'', @im_idPlayer, @iserverindex

				set @q1 = ''
				SELECT 	Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption, m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, m_dwKeepTime, nRandomOptItemId
				FROM ITEM_SEND_TBL 
				WHERE m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @iserverindex char(2)'', @im_idPlayer, @iserverindex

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

/*		if ((getdate() >= ''2007-12-23 00:00:00'') and (getdate() <= ''2007-12-25 23:59:59''))
		begin
			if not exists (select * from tblevent_2007_xmas where m_idPlayer = @im_idPlayer)
			begin
				declare @m_dwSex int
				declare @xmas_Item varchar(32)
				select @m_dwSex = m_dwSex from CHARACTER_TBL where m_idPlayer = @im_idPlayer
				if @m_dwSex = 0
				begin
					set @xmas_Item = ''26339''
				end
				else
				begin
					set @xmas_Item = ''26340''
				end

				set @q1 = ''insert into ITEM_SEND_TBL(m_idPlayer, serverindex, Item_Name, Item_count, m_nAbilityOption, idSender)
					   select @im_idPlayer, ''''01'''', @xmas_Item, 1, 0, ''''0000000''''''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @xmas_Item varchar(32)'', @im_idPlayer, @xmas_Item

				insert into tblevent_2007_xmas (m_idPlayer)
				select @im_idPlayer
	
				set @q1 = ''SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
						m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, m_dwKeepTime
					FROM ITEM_SEND_TBL
					WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @iserverindex char(2)'', @im_idPlayer, @iserverindex
			end
			else
			begin
				set @q1 = ''SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
				m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, m_dwKeepTime
				FROM ITEM_SEND_TBL
				WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @iserverindex char(2)'', @im_idPlayer, @iserverindex
			end
		end*/
		if ((getdate() >= ''2007-12-31 00:00:00'') and (getdate() <= ''2007-12-31 23:59:59''))
		begin
			if not exists (select * from tblevent_2007_newyear where m_idPlayer = @im_idPlayer)
			begin
				declare @newyear_Item varchar(32)
				set @newyear_Item = ''2904''
				set @q1 = ''insert into ITEM_SEND_TBL(m_idPlayer, serverindex, Item_Name, Item_count, m_nAbilityOption, idSender)
					   select @im_idPlayer, ''''01'''', @newyear_Item, 5, 0, ''''0000000''''''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @newyear_Item varchar(32)'', @im_idPlayer, @newyear_Item

				insert into tblevent_2007_newyear (m_idPlayer)
				select @im_idPlayer

				set @q1 = ''SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
						m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, adwItemId4, m_dwKeepTime, nRandomOptItemId
					FROM ITEM_SEND_TBL
					WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @iserverindex char(2)'', @im_idPlayer, @iserverindex
			end
			else
			begin
				set @q1 = ''SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
						m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, adwItemId4, m_dwKeepTime, nRandomOptItemId
				FROM ITEM_SEND_TBL
				WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0''
				exec sp_executesql @q1, N''@im_idPlayer char(7), @iserverindex char(2)'', @im_idPlayer, @iserverindex
			end
		end
		else
		begin
			set @q1 = ''SELECT Item_Name, Item_count, m_nAbilityOption, m_nNo, m_bItemResist, m_nResistAbilityOption,
					m_bCharged, nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3, adwItemId4, m_dwKeepTime, nRandomOptItemId
				FROM ITEM_SEND_TBL
				WHERE	m_idPlayer = @im_idPlayer AND serverindex = @iserverindex AND ItemFlag = 0''
			exec sp_executesql @q1, N''@im_idPlayer char(7), @iserverindex char(2)'', @im_idPlayer, @iserverindex
		end
		RETURN
	END
/*
	

Item confirmation
	 ex ) 
	 CHARACTER_STR ''S4'',@im_idPlayer,@iserverindex
	 CHARACTER_STR ''S4'',''000001'',''01''

*/

ELSE
IF @iGu = ''S5'' -- From table after item utmost urgency item elimination
	BEGIN
--		DELETE ITEM_SEND_TBL 
		UPDATE ITEM_SEND_TBL SET ProvideDt=getdate(), ItemFlag=1
 		 WHERE	m_nNo  = @iplayerslot
		IF @@ROWCOUNT = 0
		SELECT fError = ''0''
		ELSE
		SELECT fError = ''1''
		RETURN
	END
/*
	
From table after item utmost urgency item elimination
	 ex ) 
	 CHARACTER_STR ''S5'',@im_idPlayer,@iserverindex,@iaccount
	 CHARACTER_STR ''S5'',''000001'',''01'',''Broom'',1,1
*/

ELSE
IF @iGu = ''S6'' -- The item confirmation which will eliminate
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
	 CHARACTER_STR ''S6'',@im_idPlayer,@iserverindex
	 CHARACTER_STR ''S6'',''000001'',''01''
*/	

ELSE
IF @iGu = ''S7'' -- After item eliminating from table item elimination 
	BEGIN
--		DELETE  ITEM_REMOVE_TBL 
		UPDATE ITEM_REMOVE_TBL SET DeleteDt=getdate(), ItemFlag=1
 		 WHERE	m_nNo  = @iplayerslot

		IF @@ROWCOUNT = 0
		SELECT fError = ''0''
		ELSE
		SELECT fError = ''1''
		RETURN
	END
/*
	 From table after item utmost urgency item elimination
	 ex ) 
	 CHARACTER_STR ''S7'',@im_idPlayer,@iserverindex,@iaccount
	 CHARACTER_STR ''S7'',''000001'',''01'',''Broom'',1,1
*/

IF @iGu = ''S8'' -- The data whole bringing,
	BEGIN
				--PRINT @iaccount

				DECLARE @om_chLoginAuthority CHAR(1)
				-- Fallback only. Join uses CHARACTER_TBL.m_chAuthority when that value is a known auth character.
				SET @om_chLoginAuthority = ''F''
				SELECT @om_chLoginAuthority = m_chLoginAuthority
				  FROM ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL
				 WHERE lower(account) = lower(@iaccount)
				IF @om_chLoginAuthority IS NULL OR @om_chLoginAuthority = ''''
					SET @om_chLoginAuthority = ''F''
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
m_aCompleteQuest = ISNULL(C.m_aCompleteQuest,''$''),
							--	C.m_aCompleteQuest,
								C.m_idCompany,
								
								

								BIL.m_dwSMTime,
								m_dwSMTime = ISNULL(BIL.m_dwSMTime,''NULL'')	,
								SkillInfluence = ISNULL(SKI.SkillInfluence,''$''),
					--			SKI.SkillInfluence,

								IST.m_nNo,
								IST.Item_Name,
								IST.Item_count,
								IST.m_nAbilityOption,
								--IST.State,
								IST.m_bItemResist,
								IST.m_nResistAbilityOption,

								m_idGuild = ISNULL(G.m_idGuild,''0''),
								m_idWar = ISNULL(G.m_idWar,''0''),

						last_connect = @last_connect, B.m_dwObjIndex_Bank, B.m_dwGoldBank, C.m_aLicenseSkill, C.m_dwExpertLv, C.m_nTxp
						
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
								m_idGuild = ISNULL(G.m_idGuild,''0''),

								m_idWar = ISNULL(G.m_idWar,''0''),
								A.m_tmAccFuel,
								A.m_tGuildMember,		
								m_dwSMTime = ISNULL(H.m_dwSMTime,''NULL'')	,
								SkillInfluence = ISNULL(E.SkillInfluence,''$''),
								F.m_extInventory,																						 		
								F.m_InventoryPiercing,
								m_aCompleteQuest = ISNULL(A.m_aCompleteQuest,''$''),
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
               AND isblock = ''F''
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
						AND c.isblock = ''F''
						ORDER BY c.playerslot 	
			   --a.m_idPlayer = b.m_idPlayer
                    --AND a.serverindex = b.serverindex
                   -- AND b.m_idPlayer = c.m_idPlayer
                   -- AND b.serverindex = c.serverindex
 					--AND c.account = lower(@iaccount)
                --    AND c.isblock = ''F''
				--ORDER BY c.playerslot
				*/
	

		RETURN
	END
/*
	
	 The data whole bringing, New
	 ex ) 
	 CHARACTER_STR ''S8'',@im_idPlayer,@iserverindex,@iaccount
	 CHARACTER_STR ''S8'',''425120'',''01'',''ata3k''
*/
ELSE
IF @iGu = ''U1'' -- Character store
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
        IF @@ROWCOUNT <> 1 RAISERROR(''Character save missing mandatory CHARACTER_TBL row'',16,1);

-- 		if object_id(''QUEST_TBL'') is not null
-- 			EXEC QUEST_STR ''A1'',@im_idPlayer,@iserverindex,@im_lpQuestCntArray

		--Relation of [song] present three request fact Bill rings
		IF @im_dwSMTime > '''' 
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
        IF @@ROWCOUNT <> 1 RAISERROR(''Character save missing mandatory INVENTORY_TBL row'',16,1);
		
		
		UPDATE TASKBAR_TBL 
			  SET 	m_aSlotApplet 			= @im_aSlotApplet,
						m_aSlotQueue 			= @im_aSlotQueue,
						m_SkillBar					= @im_SkillBar
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR(''Character save missing mandatory TASKBAR_TBL row'',16,1);


		UPDATE TASKBAR_ITEM_TBL 
			  SET 	m_aSlotItem 				= @im_aSlotItem						
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR(''Character save missing mandatory TASKBAR_ITEM_TBL row'',16,1);

		UPDATE BANK_TBL 
			  SET 	m_Bank 						= @im_Bank,
						m_apIndex_Bank 		= @im_apIndex_Bank, 
						m_dwObjIndex_Bank = @im_dwObjIndex_Bank, 
						m_dwGoldBank 		= @im_dwGoldBank
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR(''Character save missing mandatory BANK_TBL row'',16,1);
		

		UPDATE SKILLINFLUENCE_TBL
			 SET SkillInfluence = @iSkillInfluence
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex
        IF @@ROWCOUNT <> 1 RAISERROR(''Character save missing mandatory SKILLINFLUENCE_TBL row'',16,1);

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
        SELECT fError = ''1'', fText = ''OK'';
        RETURN;
        END TRY
        BEGIN CATCH
            DECLARE @saveError nvarchar(2048);
            SET @saveError = ERROR_MESSAGE();
            IF @saveOwnsTransaction = 1 AND XACT_STATE() <> 0 ROLLBACK TRANSACTION;
            ELSE IF @saveOwnsTransaction = 0 AND XACT_STATE() = 1
                ROLLBACK TRANSACTION CharacterSavePoint;
            -- A doomed caller-owned transaction is rolled back by CQueryTransaction.
            RAISERROR(''%s'',16,1,@saveError);
            RETURN;
        END CATCH
    END
/*
	
Information update
	 ex ) 
	 CHARACTER_STR ''U1'', ALL ...
	 CHARACTER_STR ''U1'',''000001'',''01'' ...
*/

ELSE
IF @iGu = ''U2'' -- Total use time correction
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
	 CHARACTER_STR ''U2'','''',@iserverindex,'''',@im_szName,@iplayerslot (@iTotalPlayTime)
	 CHARACTER_STR ''U2'','''',''01'','''',''beat'',10234
*/

ELSE
IF @iGu = ''U3'' --Total use time correction new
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
	 CHARACTER_STR ''U3'',@im_idPlayer,@iserverindex,'''','''',@iplayerslot (@iTotalPlayTime)

	 CHARACTER_STR ''U3'',''000001'',''01'','''','''',10234
*/

ELSE
IF @iGu = ''U4'' --Character life fringe land
	BEGIN
		IF EXISTS(SELECT m_idPlayer FROM CHARACTER_TBL WHERE lower(m_szName)  = lower(@im_szName)  AND serverindex	= @iserverindex)
			BEGIN
				SELECT fError = ''0''
			END
		ELSE
			BEGIN
				UPDATE CHARACTER_TBL
				      SET	m_szName			= @im_szName
				 WHERE 	m_idPlayer   				= @im_idPlayer 	
					  AND 	serverindex 				= @iserverindex
				SELECT fError = ''1''
			END
		RETURN
	END

/*


Character life fringe land 
ex) 
CHARACTER_STR '' U4'' @im_idPlayer, @iserverindex, @iaccount and @im_szName 
CHARACTER_STR '' U4'' '' 000001'' '' 01'' '' '' '' The morning star princess''
*/
ELSE
IF @iGu = ''D1'' -- Transactional removal of this character''s owned state.
BEGIN
    SET NOCOUNT ON;
    IF @im_szName=''''
    BEGIN SELECT fError=''1'',fText=''Resident number error''; RETURN; END;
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
            SELECT fError=''1'',fText=''Character/account mismatch''; RETURN;
        END;
        IF EXISTS(SELECT 1 FROM dbo.GUILD_MEMBER_TBL WHERE m_idPlayer=@im_idPlayer
            AND serverindex=@iserverindex AND m_idWar>0)
        BEGIN
            IF @deleteOwnsTransaction=1 ROLLBACK TRANSACTION;
            ELSE ROLLBACK TRANSACTION CharacterDeletePoint;
            SELECT fError=''3'',fText=''In before guild''; RETURN;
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
        IF @@ROWCOUNT<>1 RAISERROR(''Character deletion lost its owned row'',16,1);
        UPDATE dbo.MESSENGER_TBL SET State=''D'' WHERE serverindex=@iserverindex
            AND (m_idPlayer=@im_idPlayer OR f_idPlayer=@im_idPlayer);
        -- Guild membership is intentionally retained for CoreServer''s existing removal handshake.
        -- Mail, logs, other players'' shared/reference records and pending item queues are retained.
        IF @deleteOwnsTransaction=1 COMMIT TRANSACTION;
        IF @deleteGuildID IS NOT NULL SELECT fError=''4'',fText=@deleteGuildID;
        ELSE SELECT fError=''0'',fText=''DELETE OK'';
    END TRY
    BEGIN CATCH
        DECLARE @deleteError nvarchar(2048); SET @deleteError=ERROR_MESSAGE();
        IF @deleteOwnsTransaction=1 AND XACT_STATE()<>0 ROLLBACK TRANSACTION;
        ELSE IF @deleteOwnsTransaction=0 AND XACT_STATE()=1 ROLLBACK TRANSACTION CharacterDeletePoint;
        SELECT fError=''2'',fText=@deleteError;
    END CATCH;
    RETURN;
END
ELSE
IF @iGu = ''I1'' -- Create a character from the explicitly installed V5 profile.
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
                OR RIGHT([m_Bank],1) <> ''$''
                OR DATALENGTH([m_Bank]) > 7499
                OR RIGHT([m_Card],1) <> ''$''
                OR DATALENGTH([m_Card]) > 3999
                OR RIGHT([m_Cube],1) <> ''$''
                OR DATALENGTH([m_Cube]) > 3999
                OR RIGHT([m_Inventory],1) <> ''$''
                OR DATALENGTH([m_Inventory]) > 11999
                OR RIGHT([m_aJobLv],1) <> ''$''
                OR DATALENGTH([m_aJobLv]) > 499
                OR RIGHT([m_aJobSkill],1) <> ''$''
                OR DATALENGTH([m_aJobSkill]) > 1023
                OR RIGHT([m_aLicenseSkill],1) <> ''$''
                OR DATALENGTH([m_aLicenseSkill]) > 1023
                OR RIGHT([m_aSlotApplet],1) <> ''$''
                OR DATALENGTH([m_aSlotApplet]) > 3095
                OR RIGHT([m_aSlotItem],1) <> ''$''
                OR DATALENGTH([m_aSlotItem]) > 6191
                OR RIGHT([m_aSlotQueue],1) <> ''$''
                OR DATALENGTH([m_aSlotQueue]) > 1023
                OR RIGHT([m_adwEquipment],1) <> ''$''
                OR DATALENGTH([m_adwEquipment]) > 499
                OR RIGHT([m_apIndex],1) <> ''$''
                OR DATALENGTH([m_apIndex]) > 499
                OR RIGHT([m_apIndex_Bank],1) <> ''$''
                OR DATALENGTH([m_apIndex_Bank]) > 511
                OR RIGHT([m_apIndex_Card],1) <> ''$''
                OR DATALENGTH([m_apIndex_Card]) > 511
                OR RIGHT([m_apIndex_Cube],1) <> ''$''
                OR DATALENGTH([m_apIndex_Cube]) > 511
                OR RIGHT([m_dwObjIndex],1) <> ''$''
                OR DATALENGTH([m_dwObjIndex]) > 511
                OR RIGHT([m_dwObjIndex_Bank],1) <> ''$''
                OR DATALENGTH([m_dwObjIndex_Bank]) > 511
                OR RIGHT([m_dwObjIndex_Card],1) <> ''$''
                OR DATALENGTH([m_dwObjIndex_Card]) > 511
                OR RIGHT([m_dwObjIndex_Cube],1) <> ''$''
                OR DATALENGTH([m_dwObjIndex_Cube]) > 511
                OR RIGHT([m_lpQuestCntArray],1) <> ''$''
                OR DATALENGTH([m_lpQuestCntArray]) > 3071))
        BEGIN
            SELECT fError=''2'', fText=''Starter template missing or invalid; apply the reviewed V5 starter profile or import verified templates'';
            RETURN;
        END

    IF @iplayerslot NOT BETWEEN 0 AND 2
    BEGIN SELECT fError=''2'',fText=''Invalid character slot''; RETURN; END;
    DECLARE @createOwnsTransaction bit, @createNextID int,
            @createPlayerID char(6), @createAuthority char(1);
    SET @createOwnsTransaction=CASE WHEN @@TRANCOUNT=0 THEN 1 ELSE 0 END;
    BEGIN TRY
        IF @createOwnsTransaction=1 BEGIN TRANSACTION;
        ELSE SAVE TRANSACTION CharacterCreatePoint;
        DECLARE @createTemplateCount int;
        SELECT @createTemplateCount=COUNT(*) FROM dbo.BASE_VALUE_TBL WITH (TABLOCK,HOLDLOCK)
            WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        IF @createTemplateCount<>1 RAISERROR(''Starter profile changed during character creation'',16,1);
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
                OR RIGHT([m_Bank],1) <> ''$''
                OR DATALENGTH([m_Bank]) > 7499
                OR RIGHT([m_Card],1) <> ''$''
                OR DATALENGTH([m_Card]) > 3999
                OR RIGHT([m_Cube],1) <> ''$''
                OR DATALENGTH([m_Cube]) > 3999
                OR RIGHT([m_Inventory],1) <> ''$''
                OR DATALENGTH([m_Inventory]) > 11999
                OR RIGHT([m_aJobLv],1) <> ''$''
                OR DATALENGTH([m_aJobLv]) > 499
                OR RIGHT([m_aJobSkill],1) <> ''$''
                OR DATALENGTH([m_aJobSkill]) > 1023
                OR RIGHT([m_aLicenseSkill],1) <> ''$''
                OR DATALENGTH([m_aLicenseSkill]) > 1023
                OR RIGHT([m_aSlotApplet],1) <> ''$''
                OR DATALENGTH([m_aSlotApplet]) > 3095
                OR RIGHT([m_aSlotItem],1) <> ''$''
                OR DATALENGTH([m_aSlotItem]) > 6191
                OR RIGHT([m_aSlotQueue],1) <> ''$''
                OR DATALENGTH([m_aSlotQueue]) > 1023
                OR RIGHT([m_adwEquipment],1) <> ''$''
                OR DATALENGTH([m_adwEquipment]) > 499
                OR RIGHT([m_apIndex],1) <> ''$''
                OR DATALENGTH([m_apIndex]) > 499
                OR RIGHT([m_apIndex_Bank],1) <> ''$''
                OR DATALENGTH([m_apIndex_Bank]) > 511
                OR RIGHT([m_apIndex_Card],1) <> ''$''
                OR DATALENGTH([m_apIndex_Card]) > 511
                OR RIGHT([m_apIndex_Cube],1) <> ''$''
                OR DATALENGTH([m_apIndex_Cube]) > 511
                OR RIGHT([m_dwObjIndex],1) <> ''$''
                OR DATALENGTH([m_dwObjIndex]) > 511
                OR RIGHT([m_dwObjIndex_Bank],1) <> ''$''
                OR DATALENGTH([m_dwObjIndex_Bank]) > 511
                OR RIGHT([m_dwObjIndex_Card],1) <> ''$''
                OR DATALENGTH([m_dwObjIndex_Card]) > 511
                OR RIGHT([m_dwObjIndex_Cube],1) <> ''$''
                OR DATALENGTH([m_dwObjIndex_Cube]) > 511
                OR RIGHT([m_lpQuestCntArray],1) <> ''$''
                OR DATALENGTH([m_lpQuestCntArray]) > 3071))
            RAISERROR(''Starter profile changed to invalid data during character creation'',16,1);
        -- Serialize ID allocation and duplicate checks, even without legacy unique indexes.
        DECLARE @createLastID int,@createCurrentMaximum int;
        SET @createLastID=0;
        SELECT @createLastID=last_id FROM dbo.V5_PLAYER_ID_ALLOCATOR WITH (UPDLOCK,HOLDLOCK)
            WHERE serverindex=@iserverindex;
        SELECT @createCurrentMaximum=ISNULL(MAX(CONVERT(int,m_idPlayer)),0)
          FROM dbo.CHARACTER_TBL WITH (TABLOCKX,HOLDLOCK) WHERE serverindex=@iserverindex;
        SET @createNextID=CASE WHEN @createLastID>@createCurrentMaximum
            THEN @createLastID ELSE @createCurrentMaximum END+1;
        IF @createNextID>999999 RAISERROR(''V5 six-digit player ID space exhausted'',16,1);
        IF EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL
                  WHERE serverindex=@iserverindex AND
                       (m_szName=@im_szName OR (account=@iaccount AND playerslot=@iplayerslot)))
        BEGIN
            IF @createOwnsTransaction=1 ROLLBACK TRANSACTION;
            ELSE ROLLBACK TRANSACTION CharacterCreatePoint;
            SELECT fError=''0'',fText=''Character name or slot already exists'';
            RETURN;
        END;
        -- This high-water mark is deliberately not removed by character deletion.
        IF EXISTS(SELECT 1 FROM dbo.V5_PLAYER_ID_ALLOCATOR WHERE serverindex=@iserverindex)
            UPDATE dbo.V5_PLAYER_ID_ALLOCATOR SET last_id=@createNextID WHERE serverindex=@iserverindex;
        ELSE INSERT dbo.V5_PLAYER_ID_ALLOCATOR(serverindex,last_id) VALUES(@iserverindex,@createNextID);
        SET @createPlayerID=RIGHT(''000000''+CONVERT(varchar(6),@createNextID),6);
        SET @createAuthority=''F'';
        SELECT @createAuthority=COALESCE(NULLIF(m_chLoginAuthority,''''),''F'')
          FROM ACCOUNT_DBF.dbo.ACCOUNT_TBL_DETAIL WHERE account=@iaccount;
        INSERT dbo.CHARACTER_TBL (
            [m_idPlayer], [serverindex], [account], [m_szName], [playerslot], [dwWorldID], [m_dwIndex], [m_vScale_x], [m_dwMotion], [m_vPos_x], [m_vPos_y], [m_vPos_z], [m_fAngle], [m_szCharacterKey], [m_nHitPoint], [m_nManaPoint], [m_nFatiguePoint], [m_dwSkinSet], [m_dwHairMesh], [m_dwHairColor], [m_dwHeadMesh], [m_dwSex], [m_dwRideItemIdx], [m_dwGold], [m_nJob], [m_nFuel], [m_pActMover], [m_nStr], [m_nSta], [m_nDex], [m_nInt], [m_nLevel], [m_nMaximumLevel], [m_nExp1], [m_nExp2], [m_aJobSkill], [m_aLicenseSkill], [m_aJobLv], [m_dwExpertLv], [m_idMarkingWorld], [m_vMarkingPos_x], [m_vMarkingPos_y], [m_vMarkingPos_z], [m_nRemainGP], [m_nRemainLP], [m_nFlightLv], [m_nFxp], [m_nTxp], [m_lpQuestCntArray], [m_chAuthority], [m_dwMode], [m_idparty], [m_nNumKill], [m_idMuerderer], [m_nSlaughter], [m_nFame], [m_dwFlyTime], [m_nDeathLevel], [m_nDeathExp], [m_nMessengerState], [blockby], [TotalPlayTime], [isblock], [End_Time], [BlockTime], [CreateTime], [m_tmAccFuel], [m_tGuildMember], [m_dwSkillPoint], [m_aCompleteQuest], [m_dwReturnWorldID], [m_idCompany], [m_vReturnPos_x], [m_vReturnPos_y], [m_vReturnPos_z])
        SELECT 
            @createPlayerID, @iserverindex, @iaccount, @im_szName, @iplayerslot, @idwWorldID, @im_dwIndex, b.[m_vScale_x], b.[m_dwMotion], @im_vPos_x, @im_vPos_y, @im_vPos_z, b.[m_fAngle], @im_szCharacterKey, b.[m_nHitPoint], b.[m_nManaPoint], b.[m_nFatiguePoint], @im_dwSkinSet, @im_dwHairMesh, @im_dwHairColor, @im_dwHeadMesh, @im_dwSex, b.[m_dwRideItemIdx], b.[m_dwGold], b.[m_nJob], -1, b.[m_pActMover], b.[m_nStr], b.[m_nSta], b.[m_nDex], b.[m_nInt], b.[m_nLevel], b.m_nLevel, b.[m_nExp1], b.[m_nExp2], b.[m_aJobSkill], b.[m_aLicenseSkill], b.[m_aJobLv], b.[m_dwExpertLv], b.[m_idMarkingWorld], b.[m_vMarkingPos_x], b.[m_vMarkingPos_y], b.[m_vMarkingPos_z], b.[m_nRemainGP], b.[m_nRemainLP], b.[m_nFlightLv], b.[m_nFxp], b.[m_nTxp], b.[m_lpQuestCntArray], @createAuthority, b.[m_dwMode], b.[m_idparty], b.[m_nNumKill], b.[m_idMuerderer], b.[m_nSlaughter], b.[m_nFame], b.[m_dwFlyTime], b.[m_nDeathLevel], b.[m_nDeathExp], b.[m_nMessengerState], b.[blockby], b.[TotalPlayTime], b.[isblock], CONVERT(char(8),DATEADD(year,3,GETDATE()),112)+''0000'', CONVERT(char(8),DATEADD(day,-1,GETDATE()),112), GETDATE(), 0, CONVERT(char(8),DATEADD(day,-1,GETDATE()),112)+''000000'', 0, ''$'', @idwWorldID, ''0'', @im_vPos_x, @im_vPos_y, @im_vPos_z
          FROM dbo.BASE_VALUE_TBL b WITH (HOLDLOCK)
          WHERE b.g_nSex=CONVERT(char(1),@im_dwSex);
        IF @@ROWCOUNT<>1 RAISERROR(''Starter profile changed during character creation'',16,1);
        DECLARE @createInventory varchar(max), @serialInventory varchar(max),
                @serialRecord varchar(max), @serialField varchar(32),
                @serialStart int, @serialEnd int, @serialSlash int,
                @serialComma int, @serialIndex int, @serialMask int,
                @serialValue int, @serialRecords int;
        SELECT @createInventory=m_Inventory FROM dbo.BASE_VALUE_TBL
            WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        -- Only the explicitly installed new profile uses reserved -1001..-1004 markers.
        -- Existing non-marker templates retain their owner''s legacy serial policy.
        IF CHARINDEX('',-1001,'',@createInventory)>0 OR CHARINDEX('',-1002,'',@createInventory)>0
            OR CHARINDEX('',-1003,'',@createInventory)>0 OR CHARINDEX('',-1004,'',@createInventory)>0
        BEGIN
            IF @iserverindex LIKE ''%[^0-9]%'' OR CONVERT(int,@iserverindex) NOT BETWEEN 0 AND 99
                RAISERROR(''New starter serials require numeric two-digit server index'',16,1);
            SET @serialInventory=''''; SET @serialMask=0; SET @serialRecords=0;
            WHILE @createInventory<>''$''
            BEGIN
                SET @serialSlash=CHARINDEX(''/'',@createInventory);
                IF @serialSlash<=1 RAISERROR(''Malformed starter inventory record'',16,1);
                SET @serialRecord=LEFT(@createInventory,@serialSlash-1);
                SET @createInventory=SUBSTRING(@createInventory,@serialSlash+1,12000);
                SET @serialStart=1; SET @serialComma=0;
                WHILE @serialComma<11
                BEGIN
                    SET @serialStart=CHARINDEX('','',@serialRecord,@serialStart);
                    IF @serialStart=0 RAISERROR(''Starter inventory serial field is missing'',16,1);
                    SET @serialStart=@serialStart+1; SET @serialComma=@serialComma+1;
                END;
                SET @serialEnd=CHARINDEX('','',@serialRecord,@serialStart);
                IF @serialEnd=0 RAISERROR(''Starter inventory serial terminator is missing'',16,1);
                SET @serialField=SUBSTRING(@serialRecord,@serialStart,@serialEnd-@serialStart);
                IF @serialField NOT IN (''-1001'',''-1002'',''-1003'',''-1004'')
                    RAISERROR(''New starter profile must contain four unique serial markers'',16,1);
                SET @serialIndex=-CONVERT(int,@serialField)-1001;
                IF (@serialMask & CONVERT(int,POWER(2,@serialIndex)))<>0
                    RAISERROR(''Duplicate starter serial marker'',16,1);
                SET @serialMask=@serialMask | CONVERT(int,POWER(2,@serialIndex));
                SET @serialRecords=@serialRecords+1;
                IF @serialRecords>4 RAISERROR(''Too many new starter gear records'',16,1);
                SET @serialValue=((CONVERT(int,@iserverindex)*1000000+@createNextID)*4)+@serialIndex;
                SET @serialInventory=@serialInventory+LEFT(@serialRecord,@serialStart-1)
                    +CONVERT(varchar(11),@serialValue)+SUBSTRING(@serialRecord,@serialEnd,12000)+''/'';
            END;
            IF @serialMask<>15 OR @serialRecords<>4 RAISERROR(''Incomplete new starter serial markers'',16,1);
            SET @createInventory=@serialInventory+''$'';
            IF CHARINDEX('',-1001,'',@createInventory)>0 OR CHARINDEX('',-1002,'',@createInventory)>0
                OR CHARINDEX('',-1003,'',@createInventory)>0 OR CHARINDEX('',-1004,'',@createInventory)>0
                RAISERROR(''Starter serial marker remained outside its designated field'',16,1);
            IF DATALENGTH(@createInventory)>11999 RAISERROR(''Expanded starter inventory exceeds capacity'',16,1);
        END;
        INSERT dbo.INVENTORY_TBL(m_idPlayer,serverindex,m_Inventory,m_apIndex,m_adwEquipment,m_dwObjIndex)
            SELECT @createPlayerID,@iserverindex,@createInventory,m_apIndex,m_adwEquipment,m_dwObjIndex
            FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        IF @@ROWCOUNT<>1 RAISERROR(''Starter inventory row missing'',16,1);
        INSERT dbo.TASKBAR_TBL(m_idPlayer,serverindex,m_aSlotApplet,m_aSlotQueue,m_SkillBar)
            SELECT @createPlayerID,@iserverindex,m_aSlotApplet,m_aSlotQueue,m_SkillBar
            FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        INSERT dbo.TASKBAR_ITEM_TBL(m_idPlayer,serverindex,m_aSlotItem)
            SELECT @createPlayerID,@iserverindex,m_aSlotItem
            FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        INSERT dbo.BANK_TBL(m_idPlayer,serverindex,m_BankPw,m_Bank,m_apIndex_Bank,m_dwObjIndex_Bank,m_dwGoldBank)
            SELECT @createPlayerID,@iserverindex,''0000'',m_Bank,m_apIndex_Bank,m_dwObjIndex_Bank,m_dwGoldBank
            FROM dbo.BASE_VALUE_TBL WHERE g_nSex=CONVERT(char(1),@im_dwSex);
        INSERT dbo.SKILLINFLUENCE_TBL(m_idPlayer,serverindex,SkillInfluence)
            VALUES(@createPlayerID,@iserverindex,''$'');
        INSERT dbo.INVENTORY_EXT_TBL(m_idPlayer,serverindex,m_extInventory,m_InventoryPiercing)
            VALUES(@createPlayerID,@iserverindex,''$'',''$'');
        INSERT dbo.BANK_EXT_TBL(m_idPlayer,serverindex,m_extBank,m_BankPiercing,szBankPet)
            VALUES(@createPlayerID,@iserverindex,''$'',''$'',''$'');
        IF @createOwnsTransaction=1 COMMIT TRANSACTION;
        SELECT fError=''1'',fText=''OK'',m_idPlayer=@createPlayerID;
    END TRY
    BEGIN CATCH
        DECLARE @createError nvarchar(2048); SET @createError=ERROR_MESSAGE();
        IF @createOwnsTransaction=1 AND XACT_STATE()<>0 ROLLBACK TRANSACTION;
        ELSE IF @createOwnsTransaction=0 AND XACT_STATE()=1 ROLLBACK TRANSACTION CharacterCreatePoint;
        SELECT fError=''2'',fText=@createError;
    END CATCH;
    RETURN;
END;
RETURN;
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[GUILD_QUEST_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.GUILD_QUEST_STR    Script Date: 7/29/2008 3:34:04 AM ******/














CREATE               PROC [dbo].[GUILD_QUEST_STR]
	@iGu        		  				CHAR(2) 			=	''S1'', 
	@im_idGuild				CHAR(6) 			= ''000001'',
	@iserverindex  				CHAR(2) 		= ''01'',
	@in_Id					INT					= 0,
	@in_State						INT					= 0
AS
set nocount on


DECLARE @odate CHAR(14)
  SELECT @odate = CONVERT(CHAR(8),GETDATE(),112) 
									+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(hh,GETDATE())),2) 
									+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(mi,GETDATE())),2) 
									+ RIGHT(''00'' + CONVERT(VARCHAR(2),DATEPART(ss,GETDATE())),2)

IF @iGu = ''S1''
	BEGIN
		SELECT m_idGuild,serverindex,n_Id,nState,s_date,e_date
          FROM GUILD_QUEST_TBL
		 WHERE serverindex = @iserverindex 
		 ORDER BY m_idGuild,serverindex,n_Id
		RETURN
	END
/*
  	?? ??? ? ????
	 ex ) 
   GUILD_QUEST_STR ''S1'', @im_idGuild,@iserverindex

   	GUILD_QUEST_STR ''S1'', '''',''01''
*/
ELSE
IF @iGu = ''A1''
	BEGIN
		IF NOT EXISTS(SELECT *  FROM GUILD_QUEST_TBL WHERE m_idGuild= @im_idGuild AND serverindex = @iserverindex AND n_Id	= @in_Id)
			INSERT GUILD_QUEST_TBL
				(m_idGuild,serverindex,n_Id,nState,s_date,e_date)
			VALUES
				(@im_idGuild,@iserverindex,@in_Id,0,@odate,'''')
		RETURN
	END
/*
  	?? ??? ??
	 ex ) 
   GUILD_QUEST_STR ''A1'', @im_idGuild,@iserverindex,@in_Id

   	GUILD_QUEST_STR ''A1'', ''000001'',''01'',0
*/
ELSE
IF @iGu = ''U1''
	BEGIN
		UPDATE GUILD_QUEST_TBL
			   SET nState = @in_State,
						e_date =  @odate
		 WHERE m_idGuild= @im_idGuild 
             AND serverindex = @iserverindex 
             AND n_Id	= @in_Id
		RETURN
	END
/*
  	?? ??? ??
	 ex ) 
   GUILD_QUEST_STR ''U1'', @im_idGuild,@iserverindex,@in_Id,@in_State

   	GUILD_QUEST_STR ''U1'', ''000001'',''01'',0,1
*/
ELSE
IF @iGu = ''D1''
	BEGIN
		DELETE GUILD_QUEST_TBL
		 WHERE m_idGuild= @im_idGuild 
             AND serverindex = @iserverindex 
             AND n_Id	= @in_Id
		RETURN
	END
/*
  	?? ??? ??
	 ex ) 
   GUILD_QUEST_STR ''D1'', @im_idGuild,@iserverindex,@in_Id,@in_State

   	GUILD_QUEST_STR ''D1'', ''000001'',''01'',0,1
*/
set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[NEW_MESSENGER_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.NEW_MESSENGER_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE  Procedure [dbo].[NEW_MESSENGER_STR]
	@iGu         			char(2)		= ''S1'', 
	@im_idPlayer 			char(7)		= ''0000001'',
	@iserverindex  			char(2)		= ''01'',
	@if_idPlayer 			char(7)		=	'''',
	@im_dwSex 				int			= 0,
	@im_nJob				int			= 0,
	@iState 				char(1)		='''',
	@im_dwState				int			= 0
AS
SET NOCOUNT ON

	DECLARE	@sql	nvarchar(4000)
	SET	@sql=''''
	
	IF	@iGu = ''A1''
		BEGIN
			IF EXISTS(SELECT * FROM  MESSENGER_TBL  WHERE m_idPlayer = @im_idPlayer  AND serverindex = @iserverindex  AND f_idPlayer = @if_idPlayer)
			UPDATE MESSENGER_TBL
				SET State = ''T'',
						m_dwState = @im_dwState
			WHERE m_idPlayer = @im_idPlayer
				AND serverindex = @iserverindex
				AND f_idPlayer = @if_idPlayer
			ELSE
			INSERT MESSENGER_TBL
				(m_idPlayer,serverindex,f_idPlayer,m_nJob,m_dwSex,m_dwState,State,CreateTime)
			VALUES
				(@im_idPlayer,@iserverindex,@if_idPlayer,@im_nJob,@im_dwSex,0,''T'',GETDATE())	
			RETURN
		END
	/*
		
		??? ?? ????
		ex ) 
		NEW_MESSENGER_STR ''A1'',@im_idPlayer,@iserverindex,@if_idPlayer,@im_nJob,@im_dwSex
		NEW_MESSENGER_STR ''A1'',''000001'',''01'',''000002'',1,1
	*/
	ELSE
	----------------------------------------
	--	??? ??? ????
	--	NEW_MESSENGER_STR ''S1'',''000001'',''01''
	IF @iGu = ''S1''	BEGIN
		SET @sql=N''
			EXEC uspLoadMessengerList @pserverindex, @pPlayerID
		''
		
		EXECUTE sp_executesql	@sql, 
								N''@pPlayerID char(7), @pserverindex char(2)'', 
								@im_idPlayer, @iserverindex

		RETURN
	END
	----------------------------------------
	--	?? ??? ??? ??? ????
	--	NEW_MESSENGER_STR ''S2'',''000001'',''02''
	ELSE
	IF @iGu = ''S2''	BEGIN
		SET @sql=N''
			EXEC uspLoadMessengerListRegisterMe @pserverindex, @pPlayerID
		''
		
		EXECUTE sp_executesql	@sql, 
								N''@pPlayerID char(7), @pserverindex char(2)'', 
								@im_idPlayer, @iserverindex

			RETURN
		END
	ELSE
	IF	@iGu = ''D1''
		BEGIN
			UPDATE MESSENGER_TBL
				SET State = ''D''
			WHERE m_idPlayer = @im_idPlayer
				AND serverindex = @iserverindex
				AND f_idPlayer = @if_idPlayer
				AND State = ''T''
			RETURN
		END
	ELSE
	IF @iGu = ''D2''
		BEGIN
			DELETE MESSENGER_TBL
			WHERE m_idPlayer NOT IN
			(SELECT m_idPlayer 
				FROM CHARACTER_TBL where serverindex = @iserverindex)
				and  serverindex = @iserverindex

			DELETE MESSENGER_TBL
			WHERE f_idPlayer NOT IN
			(SELECT m_idPlayer 
				FROM CHARACTER_TBL where serverindex = @iserverindex)
				and  serverindex = @iserverindex

			DELETE MESSENGER_TBL
			WHERE State = ''D''
			and  serverindex = @iserverindex
			RETURN
		END

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[MESSENGER_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.MESSENGER_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE   Procedure [dbo].[MESSENGER_STR]
	@iGu         			char(2)		= ''S1'', 
	@im_idPlayer 			char(7)		= ''0000001'',
	@iserverindex  			char(2)		= ''01'',
	@if_idPlayer 			char(7)		=	'''',
	@im_dwSex 				int			= 0,
	@im_nJob				int			= 0,
	@iState 				char(1)		='''',
	@im_dwState				int			= 0
AS
SET NOCOUNT ON

	DECLARE	@sql	nvarchar(4000)
	SET	@sql=''''
	
	IF	@iGu = ''A1''
		BEGIN
            DECLARE @friendOwnsTransaction bit;
            SET @friendOwnsTransaction=CASE WHEN @@TRANCOUNT=0 THEN 1 ELSE 0 END;
            BEGIN TRY
                IF @friendOwnsTransaction=1 BEGIN TRANSACTION;
                ELSE SAVE TRANSACTION MessengerSavePoint;
                -- Hold key ranges until commit; D1 cannot retire then be reactivated here.
                IF NOT EXISTS(SELECT 1 FROM dbo.V5_DELETED_PLAYER WITH (HOLDLOCK)
                    WHERE serverindex=@iserverindex AND (m_idPlayer=@im_idPlayer OR m_idPlayer=@if_idPlayer))
                BEGIN
                    IF EXISTS(SELECT 1 FROM dbo.MESSENGER_TBL WITH (UPDLOCK,HOLDLOCK)
                        WHERE m_idPlayer=@im_idPlayer AND serverindex=@iserverindex AND f_idPlayer=@if_idPlayer)
                        UPDATE dbo.MESSENGER_TBL SET State=''T'',m_dwState=@im_dwState
                            WHERE m_idPlayer=@im_idPlayer AND serverindex=@iserverindex AND f_idPlayer=@if_idPlayer;
                    ELSE INSERT dbo.MESSENGER_TBL(m_idPlayer,serverindex,f_idPlayer,m_nJob,m_dwSex,m_dwState,State,CreateTime)
                        VALUES(@im_idPlayer,@iserverindex,@if_idPlayer,@im_nJob,@im_dwSex,@im_dwState,''T'',GETDATE());
                END;
                IF @friendOwnsTransaction=1 COMMIT TRANSACTION;
            END TRY
            BEGIN CATCH
                DECLARE @friendError nvarchar(2048); SET @friendError=ERROR_MESSAGE();
                IF @friendOwnsTransaction=1 AND XACT_STATE()<>0 ROLLBACK TRANSACTION;
                ELSE IF @friendOwnsTransaction=0 AND XACT_STATE()=1 ROLLBACK TRANSACTION MessengerSavePoint;
                RAISERROR(''%s'',16,1,@friendError);
            END CATCH;
            RETURN;
        END

	/*
		
		??? ?? ????
		ex ) 
		MESSENGER_STR ''A1'',@im_idPlayer,@iserverindex,@if_idPlayer,@im_nJob,@im_dwSex
		MESSENGER_STR ''A1'',''000001'',''01'',''000002'',1,1
	*/
	ELSE
	----------------------------------------
	--	??? ??? ????
	--	MESSENGER_STR ''S1'',''000001'',''01''
	IF @iGu = ''S1''	BEGIN
		SET @sql=N''
			EXEC uspLoadMessengerList @pserverindex, @pPlayerID
		''
		
		EXECUTE sp_executesql	@sql, 
								N''@pPlayerID char(7), @pserverindex char(2)'', 
								@im_idPlayer, @iserverindex

		RETURN
	END
	----------------------------------------
	--	?? ??? ??? ??? ????
	--	MESSENGER_STR ''S2'',''000001'',''02''
	ELSE
	IF @iGu = ''S2''	BEGIN
		SET @sql=N''
			EXEC uspLoadMessengerListRegisterMe @pserverindex, @pPlayerID
		''
		
		EXECUTE sp_executesql	@sql, 
								N''@pPlayerID char(7), @pserverindex char(2)'', 
								@im_idPlayer, @iserverindex

			RETURN
		END
	ELSE
	IF	@iGu = ''D1''
		BEGIN
			UPDATE MESSENGER_TBL
				SET State = ''D''
			WHERE m_idPlayer = @im_idPlayer
				AND serverindex = @iserverindex
				AND f_idPlayer = @if_idPlayer
				AND State = ''T''
			RETURN
		END
	ELSE
	IF @iGu = ''D2''
		BEGIN
			DELETE MESSENGER_TBL
			WHERE m_idPlayer NOT IN
			(SELECT m_idPlayer 
				FROM CHARACTER_TBL where serverindex = @iserverindex)
				and  serverindex = @iserverindex

			DELETE MESSENGER_TBL
			WHERE f_idPlayer NOT IN
			(SELECT m_idPlayer 
				FROM CHARACTER_TBL where serverindex = @iserverindex)
				and  serverindex = @iserverindex

			DELETE MESSENGER_TBL
			WHERE State = ''D''
			and  serverindex = @iserverindex
			RETURN
		END

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspSetSealChar]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspSetSealChar    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspSetSealChar]
@serverindex    char(2),
@im_idPlayer    CHAR(7) = ''''
AS
SET NOCOUNT ON
        
UPDATE CHARACTER_TBL
SET     isblock = ''S'' 
WHERE   m_idPlayer = @im_idPlayer AND serverindex = @serverindex

UPDATE MESSENGER_TBL
SET State = ''D''
WHERE m_idPlayer = @im_idPlayer AND serverindex = @serverindex AND State = ''T''

UPDATE MAIL_TBL
SET byRead=90, DeleteDt = getdate() 
WHERE idReceiver = @im_idPlayer AND serverindex = @serverindex AND byRead<>90
RETURN
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadMessengerList]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadMessengerList    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE    Procedure [dbo].[uspLoadMessengerList]
	@pserverindex		char(2),
	@pPlayerID		char(7)
AS
SET NOCOUNT ON

--select f_idPlayer, m_nJob, m_dwSex, m_dwState
--from MESSENGER_TBL_sos

	SELECT	a.f_idPlayer, b.m_nJob, b.m_dwSex, a.m_dwState
	FROM	dbo.MESSENGER_TBL a
			INNER JOIN dbo.CHARACTER_TBL b
				ON (a.serverindex=b.serverindex AND a.f_idPlayer=b.m_idPlayer)
	WHERE	a.serverindex=@pserverindex
		AND	a.m_idPlayer=@pPlayerID
		AND	a.State=''T''
		AND	b.isblock=''F''
	ORDER BY	a.CreateTime
	
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadMessengerListRegisterMe]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadMessengerListRegisterMe    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE    Procedure [dbo].[uspLoadMessengerListRegisterMe]
	@pserverindex		char(2),
	@pPlayerID		char(7)
AS
SET NOCOUNT ON

--select f_idPlayer, m_dwState
--from MESSENGER_TBL_sos

	SELECT	a.f_idPlayer, count(a.f_idPlayer)
	FROM	MESSENGER_TBL a, MESSENGER_TBL b
	WHERE	a.f_idPlayer=b.m_idPlayer
		AND	a.serverindex=b.serverindex
		AND	a.m_idPlayer = @pPlayerID
		AND a.serverindex = @pserverindex
		AND a.State = ''T''
		AND b.State = ''T''
	GROUP BY a.f_idPlayer
	
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[PARTY_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.PARTY_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE   PROC [dbo].[PARTY_STR]
	@iGu        		  				CHAR(2) 			= ''S1'', 
	@im_idPlayer   				CHAR(7) 			= ''0000001'',
	@iserverindex  				CHAR(2) 			= ''01'',
	@ipartyname 				VARCHAR(16)				=	''''
AS
set nocount on
IF 	@iGu = ''A1''
	BEGIN
		IF EXISTS(SELECT * FROM  PARTY_TBL  WHERE m_idPlayer = @im_idPlayer  AND serverindex = @iserverindex)
		UPDATE PARTY_TBL
			SET partyname = @ipartyname
		WHERE m_idPlayer = @im_idPlayer
		    AND serverindex = @iserverindex
		ELSE
		INSERT PARTY_TBL
			(m_idPlayer,serverindex,partyname)
		VALUES
			(@im_idPlayer,@iserverindex,@ipartyname)	
		RETURN
	END
/*
	
	 ????  ????
	 ex ) 
	 PARTY_STR ''A1'',@im_idPlayer,@iserverindex,@ipartyname
	 PARTY_STR ''A1'',''000001'',''01'',''??????''

*/

ELSE
IF @iGu = ''S1''
	BEGIN
		SELECT partyname
		   FROM PARTY_TBL
		WHERE m_idPlayer = @im_idPlayer
		    AND serverindex = @iserverindex
		RETURN
	END
/*
	
	 ?? ???? ????
	 ex ) 
	 PARTY_STR ''S1'',@im_idPlayer,@iserverindex
	 PARTY_STR ''S1'',''000001'',''01''

*/

ELSE
IF @iGu = ''S2''
	BEGIN
		SELECT partyname,m_idPlayer
		   FROM PARTY_TBL
		WHERE serverindex = @iserverindex
	    ORDER BY partyname
		RETURN
	END
/*
	
	 ?? ???? ?? ????
	 ex ) 
	 PARTY_STR ''S2'','''',@iserverindex
	 PARTY_STR ''S2'','''',''01''

*/
set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[QUEST_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.QUEST_STR    Script Date: 7/29/2008 3:34:04 AM ******/
-- select m_idPlayer,serverindex,m_wId from QUEST_TBL
-- GROUP BY m_idPlayer,serverindex,m_wId
-- 
-- QUEST_STR ''D1'',''001011'',''02'',36
-- QUEST_STR ''S1'',''001022'',''01''

CREATE PROC [dbo].[QUEST_STR]
@iGu CHAR(2) = ''S1'',
@m_idPlayer CHAR(7) = ''0000001'',
@serverindex CHAR(2) = ''01'',
@m_wId int = null,
@m_nState tinyint = null,
@m_wTime int = null,
@m_nKillNPCNum_0 tinyint = null,
@m_nKillNPCNum_1 tinyint = null,
@m_bPatrol tinyint = null,
@m_bDialog tinyint = null,
@m_bReserve3 tinyint = null,
@m_bReserve4 tinyint = null,
@m_bReserve5 tinyint = null,
@m_bReserve6 tinyint = null,
@m_bReserve7 tinyint = null,
@m_bReserve8 tinyint = null,
@m_Inventory varchar(6940) = '''', 
@m_apIndex varchar(345) = '''', 
@m_adwEquipment varchar(135) = '''', 
@m_dwObjIndex varchar(345) = ''''
AS
IF @iGu = ''S1''
	BEGIN
		SELECT m_idPlayer,serverindex,m_wId,m_nState,m_wTime,m_nKillNPCNum_0,m_nKillNPCNum_1,
                    m_bPatrol,m_bDialog,m_bReserve3,m_bReserve4,m_bReserve5,m_bReserve6,m_bReserve7,m_bReserve8
         FROM QUEST_TBL
		WHERE m_idPlayer = @m_idPlayer
            AND serverindex = @serverindex
       ORDER BY m_idPlayer,serverindex,m_wId
	END
/*
	
	 ??? ?? ????
	 ex ) 
	 QUEST_STR ''S1'',@m_idPlayer,@serverindex
	 QUEST_STR ''S1'',''000001'',''01''

*/
IF @iGu = ''A1''
	BEGIN 
		IF NOT EXISTS(SELECT * FROM QUEST_TBL WHERE m_idPlayer = @m_idPlayer AND  serverindex = @serverindex AND m_wId = @m_wId)
	       INSERT QUEST_TBL	
			( m_idPlayer,serverindex,m_wId,m_nState,m_wTime,m_nKillNPCNum_0,m_nKillNPCNum_1,
	          m_bPatrol,m_bDialog,m_bReserve3,m_bReserve4,m_bReserve5,m_bReserve6,m_bReserve7,m_bReserve8)
			VALUES
			(@m_idPlayer,@serverindex,@m_wId,@m_nState,@m_wTime,@m_nKillNPCNum_0,@m_nKillNPCNum_1,
	         @m_bPatrol,@m_bDialog,@m_bReserve3,@m_bReserve4,@m_bReserve5,@m_bReserve6,@m_bReserve7,@m_bReserve8)
		ELSE
			UPDATE QUEST_TBL
                 SET m_nState = @m_nState,
                        m_wTime = @m_wTime,
                        m_nKillNPCNum_0 = @m_nKillNPCNum_0,
                        m_nKillNPCNum_1 = @m_nKillNPCNum_1,
                        m_bPatrol = @m_bPatrol,
                        m_bDialog = @m_bDialog,
                        m_bReserve3 = @m_bReserve3,
                        m_bReserve4 = @m_bReserve4,
                        m_bReserve5 = @m_bReserve5,
                        m_bReserve6 = @m_bReserve6,
                        m_bReserve7 = @m_bReserve7,
                        m_bReserve8 = @m_bReserve8
			 WHERE m_idPlayer = @m_idPlayer 
		         AND  serverindex = @serverindex 
	             AND m_wId = @m_wId

		IF @m_Inventory <> ''''
			UPDATE INVENTORY_TBL
				   SET m_Inventory = @m_Inventory, 
                         m_apIndex = @m_apIndex, 
                         m_adwEquipment = @m_adwEquipment, 
                         m_dwObjIndex = @m_dwObjIndex
			 WHERE m_idPlayer = @m_idPlayer 
		         AND  serverindex = @serverindex 
	END
/*
	
	 ??? ????
	 ex ) 
	QUEST_STR ''A1'',@m_idPlayer,@serverindex,@m_wId,@m_nState,@m_wTime,@m_nKillNPCNum_0,@m_nKillNPCNum_1,@m_bPatrol,@m_bDialog,
                               @m_bReserve3,@m_bReserve4,@m_bReserve5,@m_bReserve6,@m_bReserve7,@m_bReserve8,@m_Inventory, @m_apIndex, @m_adwEquipmen, @m_dwObjIndex

	QUEST_STR ''A1'',@m_idPlayer,@serverindex,@m_wId = 1,@m_nState = 0,@m_wTime = 65535,@m_nKillNPCNum_0 = 0,@m_nKillNPCNum_1 = 0,@m_bPatrol = 0,@m_bDialog = 0,
                              @m_bReserve3 = 0,@m_bReserve4 = 0,@m_bReserve5 = 0,@m_bReserve6 = 0,@m_bReserve7 = 0,@m_bReserve8 = 0,@m_Inventory = ''$'', @m_apIndex = ''$'', @m_adwEquipmen = ''$'', @m_dwObjIndex = ''$''


*/

IF @iGu = ''U1''
	BEGIN
		UPDATE QUEST_TBL
               SET m_nState = @m_nState,
                      m_wTime = @m_wTime,
                      m_nKillNPCNum_0 = @m_nKillNPCNum_0,
                      m_nKillNPCNum_1 = @m_nKillNPCNum_1,
                      m_bPatrol = @m_bPatrol,
                      m_bDialog = @m_bDialog,
                      m_bReserve3 = @m_bReserve3,
                      m_bReserve4 = @m_bReserve4,
                      m_bReserve5 = @m_bReserve5,
                      m_bReserve6 = @m_bReserve6,
                      m_bReserve7 = @m_bReserve7,
                      m_bReserve8 = @m_bReserve8
		 WHERE m_idPlayer = @m_idPlayer 
	         AND  serverindex = @serverindex 
             AND m_wId = @m_wId

		IF @m_Inventory <> ''''
			UPDATE INVENTORY_TBL
				   SET m_Inventory = @m_Inventory, 
                         m_apIndex = @m_apIndex, 
                         m_adwEquipment = @m_adwEquipment, 
                         m_dwObjIndex = @m_dwObjIndex
			 WHERE m_idPlayer = @m_idPlayer 
		         AND  serverindex = @serverindex 	

   END

/*
	
	 ??? ????
	 ex ) 
	QUEST_STR ''U1'',@m_idPlayer,@serverindex,@m_wId,@m_nState,@m_wTime,@m_nKillNPCNum_0,@m_nKillNPCNum_1,@m_bPatrol,@m_bDialog,
                               @m_bReserve3,@m_bReserve4,@m_bReserve5,@m_bReserve6,@m_bReserve7,@m_bReserve8,@m_Inventory, @m_apIndex, @m_adwEquipmen, @m_dwObjIndex

	QUEST_STR ''U1'',@m_idPlayer,@serverindex,@m_wId = 1,@m_nState = 0,@m_wTime = 65535,@m_nKillNPCNum_0 = 0,@m_nKillNPCNum_1 = 0,@m_bPatrol = 0,@m_bDialog = 0,
                              @m_bReserve3 = 0,@m_bReserve4 = 0,@m_bReserve5 = 0,@m_bReserve6 = 0,@m_bReserve7 = 0,@m_bReserve8 = 0,@m_Inventory = ''$'', @m_apIndex = ''$'', @m_adwEquipmen = ''$'', @m_dwObjIndex = ''$''


*/
IF @iGu = ''D1''
	BEGIN	
			DELETE QUEST_TBL
			 WHERE m_idPlayer = @m_idPlayer 
		         AND  serverindex = @serverindex 
	             AND m_wId = @m_wId

		IF @m_Inventory <> ''''
			UPDATE INVENTORY_TBL
				   SET m_Inventory = @m_Inventory, 
                         m_apIndex = @m_apIndex, 
                         m_adwEquipment = @m_adwEquipment, 
                         m_dwObjIndex = @m_dwObjIndex
			 WHERE m_idPlayer = @m_idPlayer 
		         AND  serverindex = @serverindex 
   END
/*
	
	 ??? ????
	 ex ) 
	QUEST_STR ''D1'',@m_idPlayer,@serverindex,@m_wId,@m_nState,@m_wTime,@m_nKillNPCNum_0,@m_nKillNPCNum_1,@m_bPatrol,@m_bDialog,
                               @m_bReserve3,@m_bReserve4,@m_bReserve5,@m_bReserve6,@m_bReserve7,@m_bReserve8,@m_Inventory, @m_apIndex, @m_adwEquipmen, @m_dwObjIndex

	QUEST_STR ''D1'',@m_idPlayer,@serverindex,@m_wId = 1,@m_nState = 0,@m_wTime = 65535,@m_nKillNPCNum_0 = 0,@m_nKillNPCNum_1 = 0,@m_bPatrol = 0,@m_bDialog = 0,
                              @m_bReserve3 = 0,@m_bReserve4 = 0,@m_bReserve5 = 0,@m_bReserve6 = 0,@m_bReserve7 = 0,@m_bReserve8 = 0,@m_Inventory = ''$'', @m_apIndex = ''$'', @m_adwEquipmen = ''$'', @m_dwObjIndex = ''$''


*/

RETURN
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[TAG_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.TAG_STR    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE    PROC [dbo].[TAG_STR]
	@iGu        		  				CHAR(2) 			= ''S1'', 
	@im_idPlayer   				CHAR(7) 			= ''0000001'',
	@iserverindex  				CHAR(2) 			= ''01'',
	@if_idPlayer 					CHAR(7)				=	'''',
	@im_Message 				VARCHAR(255)	=	''''
AS
set nocount on

IF 	@iGu = ''A1''
	BEGIN
	DECLARE @count int
	SELECT @count = COUNT(*) 
      FROM TAG_TBL
	WHERE  m_idPlayer = @im_idPlayer
	     AND serverindex = @iserverindex
		 AND State = ''T''

	IF @count < 20 
	 BEGIN
		INSERT TAG_TBL
			(m_idPlayer,serverindex,f_idPlayer,m_Message,State,CreateTime)
		VALUES
			(@im_idPlayer,@iserverindex,@if_idPlayer,@im_Message,''T'',GETDATE())	
		SELECT fError=''0''
		RETURN
	 END
	ELSE
	 BEGIN
		SELECT fError=''1''
		RETURN
	 END
	END
/*
	
	 ?? ????
	 ex ) 
	 TAG_STR ''A1'',@im_idPlayer,@iserverindex,@if_idPlayer,@im_Message
	 TAG_STR ''A1'',''000001'',''01'',''000002'',''??????''
*/
ELSE
IF @iGu = ''S1''
	BEGIN
		SELECT a.f_idPlayer, b.m_szName, a.m_Message,CreateTime=CONVERT(CHAR(8),a.CreateTime,112)
		   FROM TAG_TBL a, CHARACTER_TBL b
		WHERE a.m_idPlayer = @im_idPlayer
			AND a.m_idPlayer = b.m_idPlayer
		    AND a.serverindex = @iserverindex
		   AND  a.serverindex =  b.serverindex
			AND a.State = ''T''
		ORDER BY a.CreateTime
		
		UPDATE TAG_TBL
		      SET State = ''D''
		 WHERE m_idPlayer = @im_idPlayer
			  AND serverindex = @iserverindex

		SELECT fError=''0''
		RETURN
	END
/*
	
	 ?? ????
	 ex ) 
	 TAG_STR ''S1'',@im_idPlayer,@iserverindex
	 TAG_STR ''S1'',''000001'',''01''


*/


ELSE
IF	@iGu = ''D1''
	BEGIN
		DELETE TAG_TBL
		WHERE m_idPlayer NOT IN
		   (SELECT m_idPlayer 
			FROM CHARACTER_TBL)

		DELETE TAG_TBL
		WHERE f_idPlayer NOT IN
		   (SELECT m_idPlayer 
			FROM CHARACTER_TBL)

		DELETE TAG_TBL
		WHERE State = ''D''
			AND CreateTime < DATEADD(d,-7,GETDATE())
		RETURN
	END

/*
	
	 ?? ????( ??? ?????, ????? ???? )
	 ex ) 
	 TAG_STR ''D1''
	 TAG_STR ''D1''

*/
set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[WANTED_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.WANTED_STR    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE PROC [dbo].[WANTED_STR]
@iGu char(2) = ''S1'',
@im_idPlayer CHAR(7) = '''',
@iserverindex CHAR(2) = '''',
@ipenya INT = 0,
@iszMsg VARCHAR(40) = ''''
AS
SET NOCOUNT ON
IF @iGu = ''A1''
	BEGIN 
		IF EXISTS(SELECT m_idPlayer FROM WANTED_TBL WHERE m_idPlayer =@im_idPlayer AND serverindex = @iserverindex)
			UPDATE WANTED_TBL
				   SET penya = penya + @ipenya,
							szMsg = CASE WHEN @iszMsg = '''' THEN szMsg ELSE @iszMsg END,
							s_date = CONVERT(CHAR(8),DATEADD(d,30,GETDATE()),112) + ''2359''
			 WHERE m_idPlayer =@im_idPlayer 
			       AND serverindex = @iserverindex
		ELSE
			INSERT WANTED_TBL
				(m_idPlayer,serverindex,penya,szMsg,s_date,CreateTime)
			VALUES
				(@im_idPlayer,@iserverindex,@ipenya, @iszMsg,CONVERT(CHAR(8),DATEADD(d,30,GETDATE()),112) + ''2359'',GETDATE())
	END 
/*
	
	 ??? ??
	 ex ) 
	 WANTED_STR ''A1'',@im_idPlayer,@iserverindex,@ipenya,@iszMsg
	 WANTED_STR ''A1'',''000001'',''01'',1000,1
*/
ELSE
IF @iGu = ''S1''
	BEGIN
		IF EXISTS(SELECT m_idPlayer FROM  WANTED_TBL WHERE s_date  <= CONVERT(CHAR(8),GETDATE(),112) + ''2359'' AND serverindex = @iserverindex) 
			DELETE WANTED_TBL
			WHERE s_date  <= CONVERT(CHAR(8),GETDATE(),112) + ''2359''
			    AND serverindex = @iserverindex

		SELECT A.m_idPlayer,A.serverindex,B.m_szName,szMsg = ISNULL(A.szMsg,''''),A.penya,A.s_date
		   FROM WANTED_TBL A,CHARACTER_TBL B
		 WHERE A.m_idPlayer = B.m_idPlayer
		      AND A.serverindex = B.serverindex
	END
/*
	
	 ??? ??? ????
	 ex ) 
	 WANTED_STR ''S1'',@im_idPlayer,@iserverindex
	WANTED_STR ''S1'','''',''01''
*/
ELSE
IF @iGu = ''D1''
	BEGIN
		DELETE WANTED_TBL
		WHERE m_idPlayer =@im_idPlayer 
		     AND serverindex = @iserverindex
	END
/*
	
	 ??? ??
	 ex ) 
	 WANTED_STR ''D1'',@im_idPlayer,@iserverindex
	WANTED_STR ''D1'',''000001'',''01''
*/
RETURN
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspStartCombat]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspStartCombat    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspStartCombat]
		@pCombatID		int,
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	UPDATE tblCombatInfo SET Status=''20'' WHERE CombatID=@pCombatID AND serverindex=@pserverindex AND Status=''10''
	
	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END
		
	UPDATE tblCombatJoinGuild SET Status=''20'' WHERE CombatID=@pCombatID AND serverindex=@pserverindex AND Status=''10''
	
	IF @@ROWCOUNT=0 BEGIN
		SELECT 9002 as retValue
		RETURN
	END

	SELECT 1 as retValue
	RETURN
		
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadMaxCombatID]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadMaxCombatID    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspLoadMaxCombatID]
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	SELECT	ISNULL(MAX(CombatID),0) as MaxNum FROM tblCombatInfo
	 WHERE	serverindex=@pserverindex
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadCombatList]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadCombatList    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspLoadCombatList]
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	SELECT	CombatID, serverindex, Status, StartDt, EndDt, Comment 
	  FROM	tblCombatInfo
	 WHERE	serverindex=@pserverindex
 
	RETURN


SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadCombatInfo]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadCombatInfo    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspLoadCombatInfo]
		@pCombatID		int,
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	SELECT	CombatID, serverindex, Status, StartDt, EndDt, Comment 
	  FROM	tblCombatInfo
	 WHERE	serverindex=@pserverindex
	   AND	CombatID=@pCombatID
 
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspAddNewCombat]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspAddNewCombat    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspAddNewCombat]
		@pCombatID		int,
		@pserverindex	char(2),
		@pComment		varchar(1000)=''''
AS
SET NOCOUNT ON

	INSERT INTO tblCombatInfo(CombatID,serverindex,Status,StartDt,EndDt,Comment)
			VALUES (@pCombatID, @pserverindex, ''10'', NULL, NULL, @pComment)

	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END
	
	SELECT 1 as retValue
	RETURN
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspEndCombat]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspEndCombat    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspEndCombat]
		@pCombatID		int,
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	UPDATE tblCombatInfo SET Status=''30'',EndDt=getdate() WHERE CombatID=@pCombatID AND serverindex=@pserverindex

	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END

	SELECT 1 as retValue
	RETURN 1
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspGradeCombatGuild]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspGradeCombatGuild    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspGradeCombatGuild]
		@pCombatID		int,
		@pserverindex	char(2),
		@pGuildID		char(6),
		@pPoint			int,
		@pReturnCombatFee	bigint=0,
		@pReward		bigint=0,
		@pStraightWin	int=0
AS
SET NOCOUNT ON

	DECLARE @Status	varchar(3)
	
	IF @pReward=0 AND @pReturnCombatFee=0 
		SET @Status=''31''
	ELSE
		SET @Status=''30''
	
	UPDATE	tblCombatJoinGuild 
	   SET	Point=@pPoint,
			ReturnCombatFee=@pReturnCombatFee,
			Reward=@pReward,
			StraightWin=@pStraightWin,
			Status=@Status
	 WHERE	CombatID=@pCombatID
	   AND	serverindex=@pserverindex
	   AND	GuildID=@pGuildID
	
	
	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END
	
	SELECT 1 as retValue
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadWinnerGuildInfo]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadWinnerGuildInfo    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspLoadWinnerGuildInfo]
		@pCombatID		int,
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	SELECT	CombatID, serverindex, GuildID, Status, ApplyDt, CombatFee, StraightWin, Reward, Point
	  FROM	tblCombatJoinGuild
	 WHERE	CombatID=@pCombatID
	   AND	serverindex=@pserverindex
	   AND	StraightWin>0
	   
	RETURN
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadCombatUnpaidList]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadCombatUnpaidList    Script Date: 7/29/2008 3:34:05 AM ******/


CREATE  Procedure [dbo].[uspLoadCombatUnpaidList]
		@pserverindex	char(2)
AS
SET NOCOUNT ON

		SELECT	''G'' as Flag, CombatID, serverindex, GuildID, Status, ''0000000'' as PlayerID, CombatFee, ReturnCombatFee, Reward
		FROM 	tblCombatJoinGuild
		WHERE serverindex=@pserverindex
		AND  Status=''30''
	UNION ALL
		SELECT  ''P'' as Flag, CombatID, serverindex, GuildID, Status, PlayerID, 0 as CombatFee, 0 as ReturnCombatFee,Reward
		FROM tblCombatJoinPlayer 
		WHERE serverindex=@pserverindex
		AND Status=''30''
		AND Reward>0
	ORDER BY CombatID, Flag, Reward, ReturnCombatFee, GuildID

	RETURN
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspCancelGuildToCombat]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspCancelGuildToCombat    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspCancelGuildToCombat]
		@pCombatID		int,
		@pserverindex	char(2),
		@pGuildID		char(6)
AS
SET NOCOUNT ON

	UPDATE tblCombatJoinGuild SET Status=''11'' WHERE CombatID=@pCombatID AND serverindex=@pserverindex AND GuildID=@pGuildID
		
	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END

	SELECT 1 retValue
	RETURN 

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspRewardCombatGuild]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspRewardCombatGuild    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspRewardCombatGuild]
		@pCombatID		int,
		@pserverindex	char(2),
		@pGuildID		char(6)
AS
SET NOCOUNT ON

	UPDATE	tblCombatJoinGuild
	   SET	RewardDt=getdate(),
			Status=''31''
	 WHERE	CombatID=@pCombatID
	   AND	serverindex=@pserverindex
	   AND	GuildID=@pGuildID
	   
	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END

	SELECT 1 as retValue	
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadCombatGuildInfo]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadCombatGuildInfo    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspLoadCombatGuildInfo]
		@pserverindex	char(2),
		@pGuildID		char(6)
AS
SET NOCOUNT ON

	SELECT	a.CombatID, a.GuildID, a.Status, a.CombatFee, a.ReturnCombatFee, a.Point, a.Reward
	  FROM	tblCombatJoinGuild a 
	 WHERE	a.serverindex=@pserverindex
	   AND  a.GuildID=@pGuildID
	   AND	a.RewardDt is NULL

	RETURN
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadCombatGuildList]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadCombatGuildList    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE  Procedure [dbo].[uspLoadCombatGuildList]
		@pCombatID		int,
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	SELECT	CombatID, serverindex, GuildID, Status, ApplyDt, CombatFee, StraightWin, Reward, Point
	  FROM	tblCombatJoinGuild
	 WHERE	CombatID=@pCombatID
	   AND	serverindex=@pserverindex
	order by ApplyDt

	RETURN
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspJoinGuildToCombat]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspJoinGuildToCombat    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspJoinGuildToCombat]
		@pCombatID		int,
		@pserverindex	char(2),
		@pGuildID		char(6),
		@pCombatFee		bigint = 0,
		@pStraightWin	int = 0
AS
SET NOCOUNT ON

	IF EXISTS ( SELECT * FROM tblCombatJoinGuild WHERE CombatID=@pCombatID and GuildID=@pGuildID and serverindex=@pserverindex) BEGIN
		UPDATE	tblCombatJoinGuild SET Status=''12'', CombatFee=@pCombatFee, ApplyDt=getdate(), CancelDt=getdate(), StraightWin=@pStraightWin 
		WHERE	CombatID=@pCombatID
		AND		serverindex=@pserverindex
		AND		GuildID=@pGuildID
		
		IF @@ROWCOUNT=0 BEGIN
			SELECT 9003 as retValue
			RETURN
		END
	END
	ELSE BEGIN
		INSERT INTO tblCombatJoinGuild(CombatID, serverindex, GuildID, Status, ApplyDt, CombatFee, ReturnCombatFee, Reward, Point, RewardDt, CancelDt, StraightWin)
			VALUES (@pCombatID, @pserverindex, @pGuildID, ''10'', getdate(), @pCombatFee, 0, 0, 0, NULL, NULL, @pStraightWin)
	END
			
	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END
	
	SELECT 1 as retValue
	RETURN
				

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspExpireCombatReward]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspExpireCombatReward    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE  Procedure [dbo].[uspExpireCombatReward]
		@pCombatID		int,
		@pserverindex	char(2),
		@pGuildID		char(6),
		@pPlayerID		char(7) = ''0000000''
AS
SET NOCOUNT ON

	IF @pPlayerID=''0000000'' BEGIN
		UPDATE	tblCombatJoinGuild SET Status=''32'' 
		WHERE	CombatID=@pCombatID
		  AND	serverindex=@pserverindex
		  AND	GuildID=@pGuildID
		
		IF @@ROWCOUNT=0 BEGIN
			SELECT 9001 as retValue
			RETURN
		END
	END
	ELSE BEGIN
		UPDATE	tblCombatJoinPlayer SET Status=''32'' 
		WHERE	CombatID=@pCombatID
		  AND	serverindex=@pserverindex
		  AND	GuildID=@pGuildID
		  AND	PlayerID=@pPlayerID
		  
		IF @@ROWCOUNT=0 BEGIN
			SELECT 9002 as retValue
			RETURN
		END
	END

	SELECT 1 as retValue

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspCombatContinue]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspCombatContinue    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspCombatContinue]
@pCombatID	int,
@pserverindex	char(2),
@pGuildID	char(6),
@pStraightWin	int
AS
SET NOCOUNT ON

	UPDATE dbo.tblCombatJoinGuild
	SET	StraightWin = @pStraightWin
	WHERE	CombatID=@pCombatID
	   AND	serverindex=@pserverindex
	   AND	GuildID=@pGuildID

	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END

	SELECT 1 as retValue	
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspGradeCombatPlayer]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspGradeCombatPlayer    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE  Procedure [dbo].[uspGradeCombatPlayer]
		@pCombatID		int,
		@pserverindex	char(2),
		@pGuildID		char(6),
		@pPlayerID		char(7),
		@pPoint			int,
		@pReward		bigint=0
AS
SET NOCOUNT ON

	INSERT INTO tblCombatJoinPlayer(CombatID, serverindex, GuildID, PlayerID, Point, Reward, Status)
			VALUES (@pCombatID, @pserverindex, @pGuildID, @pPlayerID, @pPoint, @pReward, DEFAULT)

	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END

	SELECT 1 as retValue
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspRewardCombatPlayer]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspRewardCombatPlayer    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE  Procedure [dbo].[uspRewardCombatPlayer]
		@pCombatID		int,
		@pserverindex	char(2),
		@pGuildID		char(6),
		@pPlayerID		char(7)
AS
SET NOCOUNT ON

	UPDATE	tblCombatJoinPlayer 
		SET	RewardDt=getdate(),
			Status=''31''
	  WHERE	CombatID=@pCombatID
	  AND	serverindex=@pserverindex
	  AND	GuildID=@pGuildID
	  AND	PlayerID=@pPlayerID
			
	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001 as retValue
		RETURN
	END

	SELECT 1 as retValue
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadCombatBestPlayer]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadCombatBestPlayer    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspLoadCombatBestPlayer]
		@pCombatID		int,
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	SELECT	TOP 1 PlayerID
	  FROM	tblCombatJoinPlayer
	 WHERE	CombatID=@pCombatID
	   AND	serverindex=@pserverindex
	   AND	Reward>0
	   
	RETURN
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspRankGuildCombatPlayer]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspRankGuildCombatPlayer    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE Procedure [dbo].[uspRankGuildCombatPlayer]
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	SELECT	a.PlayerID, max(b.m_nJob) as Job, sum(a.Point) as PointSummary
	  FROM	tblCombatJoinPlayer a INNER JOIN CHARACTER_TBL b ON (a.PlayerID=b.m_idPlayer)
	GROUP BY	a.PlayerID
	HAVING sum(a.Point)>0
	ORDER BY sum(a.Point)

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspDeleteMessenger]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspDeleteMessenger    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspDeleteMessenger]
@serverindex    char(2),
@idPlayer               char(7),
@idFriend               char(7)
AS
SET NOCOUNT ON

UPDATE tblMessenger
SET chUse = ''F''
WHERE serverindex = @serverindex
	AND ( ( idPlayer = @idPlayer AND idFriend = @idFriend ) OR ( idPlayer = @idFriend AND idFriend = @idPlayer ) )
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadMessenger]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadMessenger    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspLoadMessenger]
@serverindex    char(2),
@idPlayer       char(7)
AS
SET NOCOUNT ON
SELECT idPlayer, idFriend, bBlock FROM tblMessenger
WHERE   serverindex = @serverindex AND idPlayer = @idPlayer AND chUse = ''T''
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspUpdateMessenger]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspUpdateMessenger    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspUpdateMessenger]
@serverindex	char(2),
@idPlayer	char(7),
@idFriend	char(7),
@bBlock	int
AS
SET NOCOUNT ON

UPDATE tblMessenger
SET bBlock = @bBlock
WHERE serverindex = @serverindex
	AND idPlayer = @idPlayer
	AND idFriend = @idFriend
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspAddMessenger]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspAddMessenger    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspAddMessenger]
@serverindex    char(2),
@idPlayer       char(7),
@idFriend       char(7)
AS
SET NOCOUNT ON

IF EXISTS(SELECT * FROM tblMessenger WHERE serverindex = @serverindex AND idPlayer = @idPlayer AND idFriend = @idFriend)
BEGIN
        UPDATE tblMessenger SET chUse = ''T'', bBlock = 0
        WHERE serverindex = @serverindex AND idPlayer = @idPlayer AND idFriend = @idFriend
END
ELSE
BEGIN
        INSERT tblMessenger (serverindex, idPlayer, idFriend) VALUES (@serverindex, @idPlayer, @idFriend)
END

IF EXISTS(SELECT * FROM tblMessenger WHERE serverindex = @serverindex AND idPlayer = @idFriend AND idFriend = @idPlayer)
BEGIN
        UPDATE tblMessenger SET chUse = ''T'', bBlock = 0
        WHERE serverindex = @serverindex AND idPlayer = @idFriend AND idFriend = @idPlayer
END
ELSE
BEGIN
        INSERT tblMessenger (serverindex, idPlayer, idFriend) VALUES (@serverindex, @idFriend, @idPlayer)
END
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspSavePocket]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspSavePocket    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspSavePocket]
@serverindex	CHAR(2),
@idPlayer	CHAR(7),
@nPocket	int,
@pszItem	VARCHAR(4290) = ''$'',
@pszIndex	VARCHAR(215) = ''$'',
@pszObjIndex	VARCHAR(215) = ''$'',
@pszExt		VARCHAR(2000) = ''$'',
@pszPiercing	VARCHAR(2000) = ''$'',
@pszPet		VARCHAR(2689) = ''$'',
@bExpired	int = 1,
@tExpirationDate	int = 0
AS
set nocount on

UPDATE  tblPocket
SET     szItem = @pszItem,
        szIndex = @pszIndex,
        szObjIndex = @pszIndex,
        bExpired = @bExpired,
        tExpirationDate = @tExpirationDate
WHERE   serverindex = @serverindex AND idPlayer = @idPlayer AND nPocket = @nPocket

UPDATE  tblPocketExt
SET     szExt = @pszExt,
        szPiercing = @pszPiercing,
        szPet = @pszPet
WHERE   serverindex = @serverindex AND idPlayer = @idPlayer AND nPocket = @nPocket
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspRemoveItemFromGuildBank]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspRemoveItemFromGuildBank    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspRemoveItemFromGuildBank]
		@pserverindex	char(2),
		@pNum			int,
		@pDeleteCnt		int
AS
SET NOCOUNT ON

	UPDATE tblRemoveItemFromGuildBank
		SET ItemFlag=1, DeleteCnt=@pDeleteCnt, DeleteDt=getdate()
	WHERE	serverindex=@pserverindex 
	AND		nNum=@pNum
	
	IF @@ROWCOUNT=0 BEGIN
		SELECT retValue =''0''
	END
	ELSE BEGIN
		SELECT retValue = ''1''
	END
	
	RETURN
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadRemoveItemFromGuildBank]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadRemoveItemFromGuildBank    Script Date: 7/29/2008 3:34:04 AM ******/

CREATE Procedure [dbo].[uspLoadRemoveItemFromGuildBank]
		@pserverindex	char(2)
AS
SET NOCOUNT ON
	
	SELECT	nNum,
			idGuild,
			ItemIndex,
			ItemSerialNum,
			ItemCnt,
			DeleteCnt,
			DeleteRequestCnt
	FROM	tblRemoveItemFromGuildBank
	WHERE	serverindex=@pserverindex
	AND		ItemFlag=0

	-- Error Handling
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLearnSkill]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLearnSkill    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE    PROCEDURE [dbo].[uspLearnSkill]
		@serverindex 		char(2),
		@pPlayerID			char(7),
		@pSkillID			int,
		@pSkillLv			int,
		@pSkillPosition		int
AS
SET NOCOUNT ON

	IF @pSkillID=-1 BEGIN
		IF EXISTS ( SELECT * FROM dbo.tblSkillPoint WHERE serverindex=@serverindex AND PlayerID=@pPlayerID AND SkillPosition=@pSkillPosition) BEGIN
			
			DELETE	tblSkillPoint 
			WHERE	serverindex=@serverindex AND PlayerID=@pPlayerID and SkillPosition=@pSkillPosition
			
		END
	END
	ELSE BEGIN
		IF EXISTS ( SELECT * FROM dbo.tblSkillPoint WHERE serverindex=@serverindex AND PlayerID=@pPlayerID AND SkillPosition=@pSkillPosition) BEGIN
			
			UPDATE	tblSkillPoint 
			SET		SkillID=@pSkillID,SkillLv=@pSkillLv 
			WHERE	serverindex=@serverindex AND PlayerID=@pPlayerID AND SkillPosition=@pSkillPosition
			
		END
		ELSE BEGIN
		
			INSERT INTO tblSkillPoint VALUES (@serverindex, @pPlayerID, @pSkillID, @pSkillLv, @pSkillPosition)
			
		END
	END
		
	RETURN

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadCharacterSkill]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadCharacterSkill    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE  PROCEDURE [dbo].[uspLoadCharacterSkill]
	@serverindex	char(2),
	@pPlayerID	char(7)
AS
SET NOCOUNT ON

	SELECT PlayerID, SkillID, SkillLv, SkillPosition FROM tblSkillPoint 
	WHERE 	PlayerID=@pPlayerID 
	and		serverindex=@serverindex

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspReservRemoveItemFromCharacter_1]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspReservRemoveItemFromCharacter_1    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE proc [dbo].[uspReservRemoveItemFromCharacter_1]
@pserverindex	char(2),
@pPlayerID	char(7),
@pItemIndex	varchar(32),
@pItemCnt	int=1,
@pStorage	char(1)=''I'',
@pAbilityOpt	varchar(20),
@pItemResist	int=0,
@pResAbilityOpt	varchar(20),
@pRandomOpt	int=0,
@pPiercedSize	int=0,
@pPierceID1	int=0,
@pPierceID2	int=0,
@pPierceID3	int=0,
@pPierceID4	int=0,
@pRequestUser	varchar(32)=''EoCRM''
AS
SET NOCOUNT ON

if @pAbilityOpt = ''&4'' or @pResAbilityOpt = ''&8''
	select @pAbilityOpt = 0, @pResAbilityOpt = 0, @pItemResist = 0, @pRandomOpt = 0

INSERT INTO ITEM_REMOVE_TBL
	(serverindex, m_idPlayer, Item_Name, Item_count, m_nAbilityOption, m_bItemResist, m_nResistAbilityOption, RandomOption, State, RequestUser)
VALUES
	(@pserverindex, @pPlayerID, @pItemIndex, @pItemCnt, cast(@pAbilityOpt as int), @pItemResist, cast(@pResAbilityOpt as int), @pRandomOpt, @pStorage, @pRequestUser)
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspReservRemoveItemFromCharacter]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspReservRemoveItemFromCharacter    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE  Procedure [dbo].[uspReservRemoveItemFromCharacter]
		@pserverindex		char(2),
		@pPlayerID			char(7),
		@pItemIndex			int,
		@pItemCnt			int=1,
		@pStorage			char(1)=''I'',
		@pAbilityOpt		int=0,
		@pItemResist		int=0,
		@pResAbilityOpt		int=0,
		@pRandomOpt			int=0,
		@pPiercedSize		int=0,
		@pPierceID1			int=0,
		@pPierceID2			int=0,
		@pPierceID3			int=0,
		@pPierceID4			int=0,
		@pRequestUser		varchar(32)=''EoCRM''
AS
SET NOCOUNT ON

	INSERT INTO ITEM_REMOVE_TBL
		(serverindex, m_idPlayer, 
			Item_Name, Item_count, m_nAbilityOption, m_bItemResist, m_nResistAbilityOption, RandomOption,
			State, 
			RequestUser)
	VALUES
		(@pserverindex, @pPlayerID,
			@pItemIndex, @pItemCnt, @pAbilityOpt, @pItemResist, @pResAbilityOpt, @pRandomOpt,
			@pStorage,
			@pRequestUser) 

SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspProvideItemToCharacter]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspProvideItemToCharacter    Script Date: 7/29/2008 3:34:05 AM ******/
CREATE  Procedure [dbo].[uspProvideItemToCharacter]
		@pPlayerID			char(7),
		@pserverindex		char(2),
		@pItemIndex			int,
		@pItemCnt			int=1,
		@pAbilityOption		int=0,
		@pEndTime			char(8)=NULL,
		@pItemResist		int=0,
		@pResAbilityOpt		int=0,
		@pCharged			int=0,
		@pSender			char(7)=''0000000'',
		@pRandomOption		int=0,
		@pPiercedSize		int=0,
		@pPierceID1			int=0,
		@pPierceID2			int=0,
		@pPierceID3			int=0,
		@pPierceID4			int=0,
		@pKeepTime			int=0
AS
SET NOCOUNT ON

	DECLARE	@ItemName	varchar(32)

	IF @pItemIndex=12 OR @pItemIndex=13 OR @pItemIndex=14 OR @pItemIndex=15 BEGIN
		SET @ItemName=''penya''
	END
	ELSE BEGIN
		SET @ItemName=@pItemIndex
	END
	
	INSERT INTO ITEM_SEND_TBL
		(m_idPlayer, serverindex, 
				Item_Name, Item_count, m_nAbilityOption, End_Time, m_bItemResist, m_nResistAbilityOption, nRandomOptItemId,
				m_bCharged, idSender, 
				nPiercedSize, adwItemId0, adwItemId1, adwItemId2, adwItemId3,
				m_dwKeepTime)
		VALUES
		(@pPlayerID, @pserverindex,
				@ItemName, @pItemCnt, @pAbilityOption, @pEndTime, @pItemResist, @pResAbilityOpt, @pRandomOption,
				@pCharged, @pSender,
				@pPiercedSize, @pPierceID1, @pPierceID2, @pPierceID3, @pPierceID4,
				@pKeepTime) 
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[ADD_BANK_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.ADD_BANK_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE  PROC [dbo].[ADD_BANK_STR]
	@iGu        		  				CHAR(2) 			= ''U1'', 
	@im_idPlayer   				CHAR(7) 			= ''0000001'',
	@iserverindex  				CHAR(2) 			= ''01'',
	-- BANK_TBL
	@im_Bank						VARCHAR(MAX)= '''',
	@im_apIndex_Bank		VARCHAR(MAX)= '''',
	@im_dwObjIndex_Bank VARCHAR(MAX)= '''',
	@im_dwGoldBank			INT						= 0,
	@im_extBank	varchar(2000) = NULL,
	@im_BankPiercing	varchar(2000) = NULL
	, @iszBankPet varchar(2688) = NULL

/*******************************************************
	Gu ??
    S : SELECT
    I  : INSERT
    U : UPDATE
    D : DELETE
*******************************************************/
AS
set nocount on
IF @iGu=''U1'' AND EXISTS(SELECT 1 FROM dbo.V5_DELETED_PLAYER
    WHERE serverindex=@iserverindex AND m_idPlayer=@im_idPlayer)
BEGIN SELECT fError=''1'',fText=''Retired bank snapshot acknowledged''; RETURN; END;
IF DATALENGTH(@im_Bank)>7499 OR DATALENGTH(@im_apIndex_Bank)>511 OR DATALENGTH(@im_dwObjIndex_Bank)>511
BEGIN RAISERROR(''Serialized bank field exceeds supported V5 byte capacity'',16,1); RETURN; END
IF @iGu = ''U1'' -- ??? ??
	BEGIN
		UPDATE BANK_TBL 
			  SET 	m_Bank 						= @im_Bank,
						m_apIndex_Bank 		= @im_apIndex_Bank, 
						m_dwObjIndex_Bank = @im_dwObjIndex_Bank, 
						m_dwGoldBank 		= @im_dwGoldBank
		 WHERE 	m_idPlayer   				= @im_idPlayer 	
			  AND 	serverindex 				= @iserverindex

        IF @@ROWCOUNT <> 1 BEGIN RAISERROR(''Bank save missing mandatory BANK_TBL row'',16,1); RETURN; END
		UPDATE BANK_EXT_TBL
		SET m_extBank = COALESCE(@im_extBank,m_extBank),
		       m_BankPiercing = COALESCE(@im_BankPiercing,m_BankPiercing),
		       szBankPet = COALESCE(@iszBankPet,szBankPet)
		WHERE m_idPlayer = @im_idPlayer AND serverindex = @iserverindex

		SELECT fError = ''1'', fText = ''OK''
		RETURN
	END
/*
	
	??????
	 ex ) 
ADD_BANK_STR ''U1'', @iGu,@im_idPlayer,@iserverindex,@im_Bank	,@im_apIndex_Bank	,@im_dwObjIndex_Bank,@im_dwGoldBank
ADD_BANK_STR ''U1'',''000001'',''01'',''$'',''$'',''$'',1000

*/
set nocount off
RETURN
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadMaxMailID]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadMaxMailID    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE Procedure [dbo].[uspLoadMaxMailID]
		@pserverindex	char(2)
AS
SET NOCOUNT ON

	SELECT	MAX(nMail) as MaxMailID 
	FROM 	dbo.MAIL_TBL
	WHERE	serverindex=@pserverindex
	
SET NOCOUNT OFF
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[MAIL_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.MAIL_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE   proc [dbo].[MAIL_STR]
	@iGu		CHAR(2),
	@nMail		INT,
	@serverindex	CHAR(2),
	@idReceiver	CHAR(7)	= ''0000000'',
	@idSender	CHAR(7)	= ''0000000'',
	@nGold		INT	= 0,
	@tmCreate	INT	= 0,
	@byRead	INT	= 0,
	@szTitle		VARCHAR(128)	= '''',
	@szText		VARCHAR(1024)	= '''',
	@dwItemId	INT	= 0,
	@nItemNum	INT	= 0,
	@nRepairNumber	INT	= 0,
	@nHitPoint	INT	= 0,
	@nMaxHitPoint	INT	= 0,
	@nMaterial	INT	= 0,
	@byFlag		INT	= 0,
	@dwSerialNumber	INT	= 0,
	@nOption	INT	= 0,
	@bItemResist	INT	= 0,
	@nResistAbilityOption	INT	= 0,
	@idGuild		INT	= 0,
	@nResistSMItemId	INT	= 0,
	@bCharged	INT	= 0,
	@dwKeepTime	INT	= 0,
	@nRandomOptItemId	bigINT	= 0,
	@nPiercedSize	INT	= 0,
	@dwItemId1	INT	= 0,
	@dwItemId2	INT	= 0,
	@dwItemId3	INT	= 0,
	@dwItemId4	INT	= 0
        ------------------- Version9 Pet
        ,@bPet    int = 0,
        @nKind  int = 0,
        @nLevel int = 0,
        @dwExp              int = 0,
        @wEnergy          int = 0,
        @wLife   int = 0,
        @anAvailLevel_D int = 0, 
        @anAvailLevel_C int = 0,
        @anAvailLevel_B int = 0,
        @anAvailLevel_A int = 0,
        @anAvailLevel_S int = 0,

        @dwItemId5 int = 0

AS
set nocount on
IF @iGu	= ''S1''
	BEGIN
		SELECT * FROM MAIL_TBL WHERE serverindex = @serverindex AND byRead<90 order by nMail
	RETURN
	END
ELSE
IF @iGu	= ''A1''
	BEGIN
		INSERT MAIL_TBL
			(
				nMail,
				serverindex,
				idReceiver,
				idSender,
				nGold,
				tmCreate,
				byRead,
				szTitle,
				szText,
				dwItemId,
				nItemNum,
				nRepairNumber,
				nHitPoint,
				nMaxHitPoint,
				nMaterial,
				byFlag,
				dwSerialNumber,
				nOption,
				bItemResist,
				nResistAbilityOption,
				idGuild,
				nResistSMItemId,
				bCharged,
				dwKeepTime,
				nRandomOptItemId,
				nPiercedSize,
				dwItemId1,
				dwItemId2,
				dwItemId3,
				dwItemId4,
				SendDt
				,bPet, nKind, nLevel, dwExp, wEnergy, wLife, anAvailLevel_D, anAvailLevel_C, anAvailLevel_B, anAvailLevel_A, anAvailLevel_S, dwItemId5
			)
			VALUES 
			(
				@nMail,
				@serverindex,
				@idReceiver,
				@idSender,
				@nGold,
				@tmCreate,
				@byRead,
				@szTitle,
				@szText,
				@dwItemId,
				@nItemNum,
				@nRepairNumber,
				@nHitPoint,
				@nMaxHitPoint,
				@nMaterial,
				@byFlag,
				@dwSerialNumber,
				@nOption,
				@bItemResist,
				@nResistAbilityOption,
				@idGuild,
				@nResistSMItemId,
				@bCharged,
				@dwKeepTime,
				@nRandomOptItemId,
				@nPiercedSize,
				@dwItemId1,
				@dwItemId2,
				@dwItemId3,
				@dwItemId4,
				getdate()
				,@bPet, @nKind, @nLevel, @dwExp, @wEnergy, @wLife, @anAvailLevel_D, @anAvailLevel_C, @anAvailLevel_B, @anAvailLevel_A, @anAvailLevel_S ,@dwItemId5
			)
	RETURN
	END
IF @iGu	= ''D1''
	BEGIN
		UPDATE MAIL_TBL SET byRead=90, DeleteDt=getdate() WHERE nMail = @nMail AND serverindex = @serverindex
	RETURN
	END

IF @iGu	= ''U1''
	BEGIN
		UPDATE MAIL_TBL SET 
			ItemFlag=90, ItemReceiveDt=getdate()
			WHERE nMail = @nMail AND serverindex = @serverindex
	RETURN
	END

IF @iGu	= ''U2''
	BEGIN
		UPDATE MAIL_TBL SET GoldFlag=90, GetGoldDt=getdate() WHERE nMail = @nMail AND serverindex = @serverindex
	RETURN
	END


IF @iGu	= ''U3''
	BEGIN
		UPDATE MAIL_TBL SET byRead = 1, ReadDt=getdate() WHERE nMail = @nMail AND serverindex = @serverindex
	RETURN
	END

set nocount off
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[BANK_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.BANK_STR    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE    PROC [dbo].[BANK_STR]
	@iGu        		  				CHAR(1) 			, 
	@im_idPlayer					CHAR(7) 			= ''0000001'',
	@iserverindex  				CHAR(2) 			= ''01'',
	@im_BankPw					CHAR(4)

AS
set nocount on
IF 	@iGu = ''U''
	BEGIN
		UPDATE BANK_TBL 
			   SET m_BankPw = @im_BankPw
		WHERE  m_idPlayer = @im_idPlayer
		      AND serverindex = @iserverindex
		RETURN
	END			
/*
	
	 BANK ????  ????
	 ex ) 
	 BANK_STR ''U'',@im_idPlayer,@iserverindex,@im_BankPw
	 BANK_STR ''U'',''000001'',''01'',''1234''

*/
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[MoveUserToTown]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.MoveUserToTown    Script Date: 7/29/2008 3:34:04 AM ******/
CREATE PROCEDURE [dbo].[MoveUserToTown]
	@pName varchar(32),
	@serverindex char(2),
	@pDestination int = 0
	
AS
	SET NOCOUNT ON 
	
	DECLARE @PosX FLOAT, @PosY FLOAT, @PosZ FLOAT
	
	IF NOT EXISTS ( SELECT * FROM CHARACTER_TBL WHERE m_szName=@pName ) BEGIN
		SELECT retValue = 9001, retMsg=''There are no user''
		RETURN
	END

	IF @pDestination=2 BEGIN	
		SET @PosX=3896
		SET @PosY=59
		SET @PosZ=4378
	END
	ELSE IF @pDestination=1 BEGIN
		SET @PosX=8321
		SET @PosY=100
		SET @PosZ=3720
	END
	ELSE BEGIN
		SET @PosX=7161
		SET @PosY=100
		SET @PosZ=3264
	END
			
	UPDATE CHARACTER_TBL SET dwWorldID=1, m_vPos_x=@PosX, m_vPos_y=@PosY, m_vPos_z=@PosZ, m_idCompany=1
		WHERE m_szName=@pName
		
	IF @@ROWCOUNT=0
		SELECT retValue=9002, retMsg=''Error during update data''
	ELSE
		SELECT retValue=1, retMsg=''Move user success''

		 
	RETURN 
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadSealChar]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadSealChar    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspLoadSealChar]
@serverindex    char(2),
@account        VARCHAR(32)     = ''''
AS
SET NOCOUNT ON
select TOP 3 playerslot,m_idPlayer,m_szName
from CHARACTER_TBL
where serverindex=@serverindex and account= @account and isblock=''F''
order by playerslot
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspSetSealCharUpdate]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspSetSealCharUpdate    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspSetSealCharUpdate]
@serverindex    char(2),
@im_idPlayer    CHAR(7) = '''',
@account        VARCHAR(32)     = '''',
@nPlayerSlot    INT     =0,
@im_idPlayerW   CHAR(7) = ''''
AS
SET NOCOUNT ON
        
UPDATE CHARACTER_TBL
SET     isblock = ''F'' ,account = @account, playerslot = @nPlayerSlot
WHERE   m_idPlayer = @im_idPlayerW AND serverindex = @serverindex AND isblock = ''S''
RETURN
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[uspLoadPlayerData]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.uspLoadPlayerData    Script Date: 7/29/2008 3:34:05 AM ******/
create proc [dbo].[uspLoadPlayerData]
@iserverindex   char(2)
AS
SET NOCOUNT ON

SELECT m_idPlayer, m_szName, m_dwSex, m_nLevel, m_nJob, m_nMessengerState
FROM CHARACTER_TBL
WHERE   serverindex = @iserverindex ORDER BY m_idPlayer
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[DEL_FALSE_CHARACTER_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.DEL_FALSE_CHARACTER_STR    Script Date: 7/29/2008 3:34:04 AM ******/





CREATE   PROC [dbo].[DEL_FALSE_CHARACTER_STR]
@serverindex char(2) = ''01''
AS
UPDATE CHARACTER_TBL
SET isblock = ''D''
 --select m_idPlayer,TotalPlayTime  from CHARACTER_TBL
  where m_idPlayer in (
			select x.m_idPlayer
			from 
			(
				select a.m_idPlayer 
				  from CHARACTER_TBL a,
					     (
	                          select account, playerslot
					        from CHARACTER_TBL 
					      where isblock=''F''
							and serverindex =@serverindex
					       group by account,playerslot 
					      having count(account)>1
	                        ) b
				  where a.account=b.account
				    and a.playerslot =b.playerslot
					 and serverindex =@serverindex
				    and a.isblock = ''F''
			) x
			where x.m_idPlayer NOT IN(  select m_idPlayer = min(m_idPlayer) 
													   from CHARACTER_TBL
													 where isblock=''F''
														  and serverindex =@serverindex
													   group by account,playerslot 
													  having count(account)>1)
			)
  and isblock = ''F''
  and serverindex =@serverindex
RETURN
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[MAIL_STR_FLOATTIME]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.MAIL_STR_FLOATTIME    Script Date: 7/29/2008 3:34:04 AM ******/
create proc [dbo].[MAIL_STR_FLOATTIME]

        @iGu            VARCHAR(2),
        @serverindex    VARCHAR(2),
        @nMail_Before   INT = 0,
        @nMail_After    INT = 0,
        @idPlayer       CHAR(7) = ''0000000'',
        @nLevel         INT = 0,
        @iaccount       VARCHAR(32) = '''',
        @tmCreate       INT = 0,
        @dwSerialNumber INT = 0,
        @nHitPoint      INT = 0
as
set nocount on

declare @sdate varchar
declare @edate varchar
declare @iserverindex char(2)

set @sdate = ''2007-07-18 00:00:00''--''2007-07-10 00:00:00''       -- ''2007-07-18 00:00:00''
set @edate = ''2007-08-31 23:59:00''--''2007-07-10 23:00:00''  -- ''2007-08-31 23:59:00''
set @iserverindex = cast((cast(@serverindex as int) + 50) as char(2))

IF @iGu = ''S1''
        BEGIN
                SELECT * FROM MAIL_TBL 
                WHERE serverindex = @iserverindex AND byRead<90  
                ORDER BY nMail
        RETURN
        END
ELSE
IF @iGu = ''U1''
        BEGIN
                UPDATE MAIL_TBL SET nMail = @nMail_After, serverindex = @serverindex, dwSerialNumber = @dwSerialNumber, nHitPoint = @nHitPoint
                WHERE serverindex = @iserverindex and nMail = @nMail_Before
        RETURN
        END
ELSE
IF @iGu  = ''I1''
        BEGIN
                -- ?? ??? ???? ??
                IF(getdate() < @sdate or getdate() > @edate) BEGIN
                        RETURN
                END
                -- ??? ?? ??            -- select top 10 * from ACCOUNT_DBF.dbo.tblEventRecommend
--                IF( NOT EXISTS(SELECT * FROM ACCOUNT_DBF.dbo.tblEventRecommend where  byaccount  = @iaccount ) )        BEGIN
--                        RETURN
--                END

                -- ??? ?? ???? ??? ??
                DECLARE @ItemID int
                DECLARE @ItemNum int
                DECLARE @bBinds int
                SET @ItemID = 0
                SET @ItemNum = 1
                SET @bBinds = 2
                

                IF( @nLevel = 20 ) BEGIN
                        SET @ItemID = 26112
                END
                ELSE IF( @nLevel = 40 ) BEGIN
                        SET @ItemID = 26211
                END
                ELSE IF( @nLevel = 60 ) BEGIN
                        SET @ItemID = 26103
                END
                ELSE IF( @nLevel = 80 ) BEGIN
                        SET @ItemID = 30135
                END
                ELSE IF( @nLevel = 100 ) BEGIN
                        SET @ItemID = 5800
                        SET @bBinds = 0
                END
                ELSE IF( @nLevel = 120 ) BEGIN
                        SET @ItemID = 4703
                        SET @bBinds = 0
                END
                
                IF( @ItemID = 0 ) BEGIN
                        RETURN
                END

                -- ?? ??? ?? ??
                DECLARE @nMaxMailID int
                SELECT @nMaxMailID = MAX(nMail)+1 from MAIL_TBL where serverindex = @iserverindex
                SET @nMaxMailID = ISNULL( @nMaxMailID, 0 )

                -- ??? ??
                DECLARE @szTitle                VARCHAR(128)
                DECLARE @szText         VARCHAR(1024)
                SET @szTitle = ''?? ?? ?? ????!''
                SET @szText = ''??? ?? ? ?? ??? ?????? ^?^* ???? ?? ??? ?? ???? ????. ?????.''

                EXEC dbo.MAIL_STR ''A1'', @nMaxMailID, @iserverindex, @idPlayer, ''0000000'', 0, @tmCreate, 0, @szTitle, @szText,@ItemID, @ItemNum, 0, 0, 0, 0, @bBinds
                RETURN
        END
' 
END
GO
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
IF NOT EXISTS (SELECT * FROM sys.objects WHERE object_id = OBJECT_ID(N'[dbo].[CHARACTER_DELETE_STR]') AND type in (N'P', N'PC'))
BEGIN
EXEC dbo.sp_executesql @statement = N'/****** Object:  Stored Procedure dbo.CHARACTER_DELETE_STR    Script Date: 7/29/2008 3:34:04 AM ******/










CREATE       PROC [dbo].[CHARACTER_DELETE_STR]
AS
DECLARE @serverindex char(2)

DECLARE Delete_Server CURSOR FOR 
SELECT serverindex FROM CHARACTER_TBL GROUP BY serverindex ORDER BY serverindex

OPEN Delete_Server

FETCH NEXT FROM Delete_Server 
INTO @serverindex

WHILE @@FETCH_STATUS = 0
BEGIN

	DELETE CHARACTER_TBL WHERE isblock=''D'' AND  End_Time <= convert(char(8),DATEADD(d,-10,getdate()),112) and serverindex = @serverindex
					
	DECLARE @name varchar(256)
	DECLARE Delete_Cursor CURSOR FOR 
	
	SELECT	B.name
		FROM	syscolumns A,sysobjects B
		WHERE	A.id = B.id
	   AND B.name NOT IN(''CHARACTER_TBL'',''MESSENGER_TBL'')
	   AND A.name = ''m_idPlayer''
	   AND B.type=''U''
	ORDER BY B.name
		
	OPEN Delete_Cursor
	
	FETCH NEXT FROM Delete_Cursor 
	INTO @name
					
	WHILE @@FETCH_STATUS = 0
	BEGIN
		PRINT @name + '' TABLE DELETE''
		EXEC(''DELETE '' + @name + '' WHERE m_idPlayer NOT IN (SELECT m_idPlayer FROM CHARACTER_TBL where serverindex = '''''' + @serverindex + '''''') and serverindex = '''''' + @serverindex + '''''''')
	        FETCH NEXT FROM Delete_Cursor 
		      INTO @name
	END
					
	PRINT ''NOTE DELETE''
	DELETE TAG_TBL  WHERE f_idPlayer NOT IN (SELECT m_idPlayer FROM CHARACTER_TBL where serverindex = @serverindex) and serverindex = @serverindex
					
	PRINT ''FRIEND LIST DELETE(OTHER USER)''
	EXEC MESSENGER_STR ''D2'','''',@serverindex
					
	CLOSE Delete_Cursor
	DEALLOCATE Delete_Cursor

FETCH NEXT FROM Delete_Server 
INTO @serverindex

END
CLOSE Delete_Server
DEALLOCATE Delete_Server

RETURN
' 
END

--RAISERROR( 'Step 13: Configure [LOGGING_01_DBF]',0,1) WITH NOWAIT
GO

-- Durable retirement lets already-journaled absolute saves settle after D1.
IF OBJECT_ID(N'dbo.V5_DELETED_PLAYER',N'U') IS NULL
BEGIN
    CREATE TABLE dbo.V5_DELETED_PLAYER(
        serverindex char(2) NOT NULL,
        m_idPlayer char(6) NOT NULL,
        deleted_at datetime NOT NULL,
        PRIMARY KEY(serverindex,m_idPlayer));
END;
IF (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.V5_DELETED_PLAYER'))<>3
 OR NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.V5_DELETED_PLAYER') AND name='serverindex' AND system_type_id=175 AND max_length=2 AND is_nullable=0)
 OR NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.V5_DELETED_PLAYER') AND name='m_idPlayer' AND system_type_id=175 AND max_length=6 AND is_nullable=0)
 OR NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.V5_DELETED_PLAYER') AND name='deleted_at' AND system_type_id=61 AND is_nullable=0)
 OR NOT EXISTS(SELECT 1 FROM sys.indexes i WHERE i.object_id=OBJECT_ID(N'dbo.V5_DELETED_PLAYER') AND i.is_unique=1 AND i.has_filter=0 AND i.is_disabled=0
    AND 2=(SELECT COUNT(*) FROM sys.index_columns ic WHERE ic.object_id=i.object_id AND ic.index_id=i.index_id AND ic.key_ordinal>0)
    AND EXISTS(SELECT 1 FROM sys.index_columns ic JOIN sys.columns c ON c.object_id=ic.object_id AND c.column_id=ic.column_id WHERE ic.object_id=i.object_id AND ic.index_id=i.index_id AND ic.key_ordinal=1 AND c.name='serverindex')
    AND EXISTS(SELECT 1 FROM sys.index_columns ic JOIN sys.columns c ON c.object_id=ic.object_id AND c.column_id=ic.column_id WHERE ic.object_id=i.object_id AND ic.index_id=i.index_id AND ic.key_ordinal=2 AND c.name='m_idPlayer'))
    RAISERROR('Existing V5_DELETED_PLAYER metadata has incompatible shape or unique key',16,1);
IF EXISTS(SELECT 1 FROM dbo.V5_DELETED_PLAYER WHERE m_idPlayer LIKE '%[^0-9]%' OR LEN(m_idPlayer)<>6)
    RAISERROR('Existing retirement metadata has invalid V5 player IDs',16,1);
-- Additive metadata only: never reset or delete a high-water mark.
IF OBJECT_ID(N'dbo.V5_PLAYER_ID_ALLOCATOR',N'U') IS NULL
BEGIN
    CREATE TABLE dbo.V5_PLAYER_ID_ALLOCATOR(
        serverindex char(2) NOT NULL PRIMARY KEY,
        last_id int NOT NULL CHECK(last_id BETWEEN 0 AND 999999));
END;
IF (SELECT COUNT(*) FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.V5_PLAYER_ID_ALLOCATOR'))<>2
 OR NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.V5_PLAYER_ID_ALLOCATOR') AND name='serverindex' AND system_type_id=175 AND max_length=2 AND is_nullable=0)
 OR NOT EXISTS(SELECT 1 FROM sys.columns WHERE object_id=OBJECT_ID(N'dbo.V5_PLAYER_ID_ALLOCATOR') AND name='last_id' AND system_type_id=56 AND is_nullable=0)
 OR NOT EXISTS(SELECT 1 FROM sys.indexes i WHERE i.object_id=OBJECT_ID(N'dbo.V5_PLAYER_ID_ALLOCATOR') AND i.is_unique=1 AND i.has_filter=0 AND i.is_disabled=0
    AND 1=(SELECT COUNT(*) FROM sys.index_columns ic WHERE ic.object_id=i.object_id AND ic.index_id=i.index_id AND ic.key_ordinal>0)
    AND EXISTS(SELECT 1 FROM sys.index_columns ic JOIN sys.columns c ON c.object_id=ic.object_id AND c.column_id=ic.column_id
        WHERE ic.object_id=i.object_id AND ic.index_id=i.index_id AND ic.key_ordinal=1 AND c.name='serverindex'))
    RAISERROR('Existing V5_PLAYER_ID_ALLOCATOR has incompatible shape or missing unique server key',16,1);
IF EXISTS(SELECT 1 FROM dbo.V5_PLAYER_ID_ALLOCATOR WHERE last_id<0 OR last_id>999999)
    RAISERROR('Existing V5 player ID allocator is outside the supported six-digit range',16,1);
DECLARE @allocatorFloor TABLE(serverindex char(2) PRIMARY KEY,last_id int);
INSERT @allocatorFloor(serverindex,last_id)
 SELECT serverindex,MAX(player_id) FROM (
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_leaderid])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_leaderid]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_leaderid]))) ELSE 0 END player_id FROM dbo.[COMPANY_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[GUILD_COMBAT_1TO1_BATTLE_PERSON_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[GUILD_MEMBER_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[MESSENGER_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([f_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([f_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([f_idPlayer]))) ELSE 0 END player_id FROM dbo.[MESSENGER_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[PARTY_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[QUEST_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[SKILLINFLUENCE_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[TAG_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([f_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([f_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([f_idPlayer]))) ELSE 0 END player_id FROM dbo.[TAG_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[TASKBAR_ITEM_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[TASKBAR_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[WANTED_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[item2row_tbl]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([PlayerID])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([PlayerID]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([PlayerID]))) ELSE 0 END player_id FROM dbo.[tblCombatJoinPlayer]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([idPlayer]))) ELSE 0 END player_id FROM dbo.[tblMessenger]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([idFriend])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([idFriend]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([idFriend]))) ELSE 0 END player_id FROM dbo.[tblMessenger]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([idPlayer]))) ELSE 0 END player_id FROM dbo.[tblPocket]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([idPlayer]))) ELSE 0 END player_id FROM dbo.[tblPocketExt]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([PlayerID])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([PlayerID]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([PlayerID]))) ELSE 0 END player_id FROM dbo.[tblSkillPoint]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[tmp01]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[INVENTORY_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[ITEM_REMOVE_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[ITEM_SEND_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([idSender])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([idSender]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([idSender]))) ELSE 0 END player_id FROM dbo.[ITEM_SEND_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[1-BANK_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[1-INVENTORY_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[BANK_EXT_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([idReceiver])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([idReceiver]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([idReceiver]))) ELSE 0 END player_id FROM dbo.[MAIL_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([idSender])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([idSender]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([idSender]))) ELSE 0 END player_id FROM dbo.[MAIL_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[INVENTORY_EXT_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[BANK_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[CHARACTER_TBL]
 UNION ALL
SELECT serverindex,CASE WHEN LTRIM(RTRIM([m_idPlayer])) NOT LIKE '%[^0-9]%' AND LEN(LTRIM(RTRIM([m_idPlayer]))) BETWEEN 1 AND 6 THEN CONVERT(int,LTRIM(RTRIM([m_idPlayer]))) ELSE 0 END player_id FROM dbo.[BILING_ITEM_TBL]
 UNION ALL
SELECT serverindex,CONVERT(int,m_idPlayer) player_id FROM dbo.V5_DELETED_PLAYER
 ) old_state WHERE serverindex IS NOT NULL GROUP BY serverindex;
UPDATE a SET last_id=f.last_id FROM dbo.V5_PLAYER_ID_ALLOCATOR a
 JOIN @allocatorFloor f ON f.serverindex=a.serverindex WHERE f.last_id>a.last_id;
INSERT dbo.V5_PLAYER_ID_ALLOCATOR(serverindex,last_id)
 SELECT f.serverindex,f.last_id FROM @allocatorFloor f
 WHERE NOT EXISTS(SELECT 1 FROM dbo.V5_PLAYER_ID_ALLOCATOR a WITH (UPDLOCK,HOLDLOCK) WHERE a.serverindex=f.serverindex);

GO
USE [LOGGING_01_DBF]
GO
/****** Object:  Table [dbo].[LOG_DEATH_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_DEATH_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[dwWorldID] [int] NULL,
	[killed_m_szName] [varchar](32) NULL,
	[m_vPos_x] [real] NULL,
	[m_vPos_y] [real] NULL,
	[m_vPos_z] [real] NULL,
	[m_nLevel] [int] NULL,
	[attackPower] [int] NULL,
	[max_HP] [int] NULL,
	[s_date] [char](14) NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_CHARACTER_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_CHARACTER_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[account] [varchar](32) NULL,
	[m_szName] [varchar](32) NULL,
	[CreateTime] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_BILLING_ITEM_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_BILLING_ITEM_TBL](
	[m_szName] [varchar](32) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_GetszName] [varchar](32) NULL,
	[dwWorldID] [int] NULL,
	[m_dwGold] [int] NULL,
	[m_nRemainGold] [int] NULL,
	[Item_UniqueNo] [int] NULL,
	[Item_Name] [varchar](32) NULL,
	[Item_durability] [int] NULL,
	[m_nAbilityOption] [int] NULL,
	[m_GetdwGold] [int] NULL,
	[Item_count] [int] NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL,
	[m_nSlot0] [int] NULL,
	[m_nSlot1] [int] NULL,
	[m_bItemResist] [int] NULL,
	[m_nResistAbilityOption] [int] NULL,
	[m_bCharged] [int] NULL,
	[m_dwKeepTime] [int] NULL,
	[m_nRandomOptItemId] [bigint] NULL,
	[nPiercedSize] [int] NULL,
	[adwItemId0] [int] NULL,
	[adwItemId1] [int] NULL,
	[adwItemId2] [int] NULL,
	[adwItemId3] [int] NULL,
	[MaxDurability] [int] NULL,
	[adwItemId4] [int] NULL,
	[nPetKind] [int] NULL,
	[nPetLevel] [int] NULL,
	[dwPetExp] [int] NULL,
	[wPetEnergy] [int] NULL,
	[wPetLife] [int] NULL,
	[nPetAL_D] [int] NULL,
	[nPetAL_C] [int] NULL,
	[nPetAL_B] [int] NULL,
	[nPetAL_A] [int] NULL,
	[nPetAL_S] [int] NULL,
	[adwItemId5] [int] NULL,
	[adwItemId6] [int] NULL,
	[adwItemId7] [int] NULL,
	[adwItemId8] [int] NULL,
	[adwItemId9] [int] NULL,
	[nUMPiercedSize] [int] NULL,
	[adwUMItemId0] [int] NULL,
	[adwUMItemId1] [int] NULL,
	[adwUMItemId2] [int] NULL,
	[adwUMItemId3] [int] NULL,
	[adwUMItemId4] [int] NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  UserDefinedFunction [dbo].[gethmstime]    Script Date: 04/03/2010 12:45:47 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE	 function  [dbo].[gethmstime]
( 
		 @date		int
)  
returns varchar(50)
as

begin

declare @c_date varchar(50)
	select @c_date = RIGHT('00' + convert(varchar(44),@date / 3600),2) + ':' + right('00' + convert(varchar(2),(@date % 3600) / 60),2) + ':'  +  right('00' + convert(varchar(2),@date % 60),2)  
	return @c_date 
end
GO
/****** Object:  UserDefinedFunction [dbo].[getdatetime]    Script Date: 04/03/2010 12:45:47 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE	 function  [dbo].[getdatetime]
( 
		 @s_date		varchar(14)
)  
returns datetime
as

begin

declare @c_date datetime

	select @c_date = convert(datetime,substring(@s_date,1,4) + '-' +  substring(@s_date,5,2) + '-' +  substring(@s_date,7,2) + ' ' 
							  +  substring(@s_date,9,2) + ':' +  substring(@s_date,11,2) + ':' +  CASE substring(@s_date,13,2) WHEN '' THEN '00' ELSE substring(@s_date,13,2) END  + '.000' )
	return @c_date 
end
GO
/****** Object:  Table [dbo].[CHARACTER_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[CHARACTER_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[account] [varchar](32) NULL,
	[m_szName] [varchar](32) NULL,
	[isblock] [char](1) NULL,
	[m_nLevel] [int] NULL,
	[m_nJob] [int] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_GUILD_SERVICE_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_GUILD_SERVICE_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_nLevel] [int] NULL,
	[m_GuildLv] [int] NULL,
	[GuildPoint] [int] NULL,
	[Gold] [int] NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_GUILD_DISPERSION_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_GUILD_DISPERSION_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_GUILD_BANK_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_GUILD_BANK_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_nGuildGold] [int] NULL,
	[m_GuildBank] [text] NULL,
	[m_Item] [int] NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL,
	[m_nAbilityOption] [int] NULL,
	[Item_count] [int] NULL,
	[Item_UniqueNo] [int] NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY] TEXTIMAGE_ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_GAMEMASTER_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_GAMEMASTER_TBL](
	[serverindex] [char](2) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[m_szWords] [char](1030) NULL,
	[s_date] [char](14) NULL,
	[m_idGuild] [char](6) NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_SKILL_FREQUENCY_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_SKILL_FREQUENCY_TBL](
	[m_nid] [int] NULL,
	[m_nFrequency] [int] NULL,
	[s_date] [char](14) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_RESPAWN_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_RESPAWN_TBL](
	[m_nid] [int] NULL,
	[m_nFrequency] [int] NULL,
	[s_date] [char](14) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  StoredProcedure [dbo].[LOG_RESET_STR]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE  PROC [dbo].[LOG_RESET_STR]
AS
DECLARE @name varchar(128)
DECLARE LogReset_Cursor CURSOR FOR 
SELECT name 
   FROM sysobjects 
 WHERE  type= 'U'
      AND category = 0 
  ORDER BY name

OPEN LogReset_Cursor

FETCH NEXT FROM LogReset_Cursor 
INTO @name

WHILE @@FETCH_STATUS = 0
BEGIN
	PRINT 'DELETE ' + @name
	EXEC('DELETE ' + @name)
   FETCH NEXT FROM LogReset_Cursor 
   INTO @name
END

CLOSE LogReset_Cursor
DEALLOCATE LogReset_Cursor
RETURN
GO
/****** Object:  Table [dbo].[LOG_QUEST_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_QUEST_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[Quest_Index] [int] NULL,
	[State] [char](1) NULL,
	[Start_Time] [char](14) NULL,
	[End_Time] [char](14) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_PK_PVP_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_PK_PVP_TBL](
	[serverindex] [char](2) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[m_nLevel] [int] NULL,
	[m_vPos_x] [real] NULL,
	[m_vPos_z] [real] NULL,
	[killed_m_idPlayer] [char](7) NULL,
	[killed_m_nLevel] [int] NULL,
	[m_GetPoint] [int] NULL,
	[m_nSlaughter] [int] NULL,
	[m_nFame] [int] NULL,
	[killed_m_nSlaughter] [int] NULL,
	[killed_m_nFame] [int] NULL,
	[m_KillNum] [int] NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_LOGIN_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_LOGIN_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[dwWorldID] [int] NULL,
	[Start_Time] [char](14) NULL,
	[End_Time] [char](14) NULL,
	[TotalPlayTime] [int] NULL,
	[m_dwGold] [int] NULL,
	[remoteIP] [varchar](15) NULL,
	[account] [varchar](32) NULL,
	[CharLevel] [int] NULL,
	[Job] [int] NULL,
	[State] [tinyint] NOT NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_LEVELUP_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_LEVELUP_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[m_nExp1] [bigint] NULL,
	[m_nLevel] [int] NULL,
	[m_nJob] [int] NULL,
	[m_nJobLv] [int] NULL,
	[m_nFlightLv] [int] NULL,
	[m_nStr] [int] NULL,
	[m_nDex] [int] NULL,
	[m_nInt] [int] NULL,
	[m_nSta] [int] NULL,
	[m_nRemainGP] [int] NULL,
	[m_nRemainLP] [int] NULL,
	[m_dwGold] [int] NULL,
	[TotalPlayTime] [int] NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_ITEM_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_ITEM_TBL](
	[m_szName] [varchar](32) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_GetszName] [varchar](32) NULL,
	[dwWorldID] [int] NULL,
	[m_dwGold] [int] NULL,
	[m_nRemainGold] [int] NULL,
	[Item_UniqueNo] [int] NULL,
	[Item_Name] [varchar](32) NULL,
	[Item_durability] [int] NULL,
	[m_nAbilityOption] [int] NULL,
	[m_GetdwGold] [int] NULL,
	[Item_count] [int] NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL,
	[m_nSlot0] [int] NULL,
	[m_nSlot1] [int] NULL,
	[m_bItemResist] [int] NULL,
	[m_nResistAbilityOption] [int] NULL,
	[m_bCharged] [int] NULL,
	[m_dwKeepTime] [int] NULL,
	[m_nRandomOptItemId] [bigint] NULL,
	[nPiercedSize] [int] NULL,
	[adwItemId0] [int] NULL,
	[adwItemId1] [int] NULL,
	[adwItemId2] [int] NULL,
	[adwItemId3] [int] NULL,
	[MaxDurability] [int] NULL,
	[adwItemId4] [int] NULL,
	[nPetKind] [int] NULL,
	[nPetLevel] [int] NULL,
	[dwPetExp] [int] NULL,
	[wPetEnergy] [int] NULL,
	[wPetLife] [int] NULL,
	[nPetAL_D] [int] NULL,
	[nPetAL_C] [int] NULL,
	[nPetAL_B] [int] NULL,
	[nPetAL_A] [int] NULL,
	[nPetAL_S] [int] NULL,
	[adwItemId5] [int] NULL,
	[adwItemId6] [int] NULL,
	[adwItemId7] [int] NULL,
	[adwItemId8] [int] NULL,
	[adwItemId9] [int] NULL,
	[nUMPiercedSize] [int] NULL,
	[adwUMItemId0] [int] NULL,
	[adwUMItemId1] [int] NULL,
	[adwUMItemId2] [int] NULL,
	[adwUMItemId3] [int] NULL,
	[adwUMItemId4] [int] NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblTradeLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblTradeLog](
	[TradeID] [int] NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[WorldID] [int] NOT NULL,
	[TradeDt] [datetime] NOT NULL,
 CONSTRAINT [PK_tblTradeLog] PRIMARY KEY CLUSTERED 
(
	[TradeID] ASC,
	[serverindex] ASC
)WITH (PAD_INDEX  = OFF, STATISTICS_NORECOMPUTE  = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS  = ON, ALLOW_PAGE_LOCKS  = ON) ON [PRIMARY]
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblTradeItemLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblTradeItemLog](
	[TradeID] [int] NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[idPlayer] [char](7) NOT NULL,
	[ItemIndex] [int] NOT NULL,
	[ItemSerialNum] [int] NOT NULL,
	[ItemCnt] [int] NOT NULL,
	[AbilityOpt] [int] NOT NULL,
	[ItemResist] [int] NOT NULL,
	[ResistAbilityOpt] [int] NOT NULL,
	[RandomOpt] [int] NOT NULL,
 CONSTRAINT [PK_tblTradeItemLog] PRIMARY KEY CLUSTERED 
(
	[TradeID] ASC,
	[serverindex] ASC,
	[idPlayer] ASC,
	[ItemIndex] ASC,
	[ItemSerialNum] ASC
)WITH (PAD_INDEX  = OFF, STATISTICS_NORECOMPUTE  = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS  = ON, ALLOW_PAGE_LOCKS  = ON) ON [PRIMARY]
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblTradeDetailLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblTradeDetailLog](
	[TradeID] [int] NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[idPlayer] [char](7) NOT NULL,
	[Job] [int] NOT NULL,
	[Level] [int] NOT NULL,
	[TradeGold] [bigint] NOT NULL,
	[PlayerIP] [varchar](15) NOT NULL,
 CONSTRAINT [PK_tblTradeDetailLog] PRIMARY KEY CLUSTERED 
(
	[TradeID] ASC,
	[serverindex] ASC,
	[idPlayer] ASC
)WITH (PAD_INDEX  = OFF, STATISTICS_NORECOMPUTE  = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS  = ON, ALLOW_PAGE_LOCKS  = ON) ON [PRIMARY]
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblSystemErrorLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblSystemErrorLog](
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NULL,
	[account] [varchar](32) NULL,
	[nChannel] [int] NULL,
	[chType] [char](1) NULL,
	[szError] [varchar](1024) NULL,
	[s_date] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'Sequence Number' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblSystemErrorLog', @level2type=N'COLUMN',@level2name=N'SEQ'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???? ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblSystemErrorLog', @level2type=N'COLUMN',@level2name=N'm_idPlayer'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblSystemErrorLog', @level2type=N'COLUMN',@level2name=N'serverindex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblSystemErrorLog', @level2type=N'COLUMN',@level2name=N'account'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblSystemErrorLog', @level2type=N'COLUMN',@level2name=N'nChannel'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblSystemErrorLog', @level2type=N'COLUMN',@level2name=N'chType'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblSystemErrorLog', @level2type=N'COLUMN',@level2name=N'szError'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblSystemErrorLog', @level2type=N'COLUMN',@level2name=N's_date'
GO
/****** Object:  Table [dbo].[tblSkillPointLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblSkillPointLog](
	[serverindex] [char](2) NULL,
	[PlayerID] [char](7) NULL,
	[SkillID] [int] NULL,
	[SkillLevel] [int] NULL,
	[SkillPoint] [int] NULL,
	[HoldingSkillPoint] [int] NULL,
	[TotalSkillPoint] [int] NULL,
	[SkillExp] [bigint] NULL,
	[UsingBy] [int] NULL,
	[ActionDt] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblQuizUserLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblQuizUserLog](
	[SEQ] [int] IDENTITY(1,1) NOT NULL,
	[m_idQuizEvent] [int] NOT NULL,
	[m_idPlayer] [char](7) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_nChannel] [int] NOT NULL,
	[s_date] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'SEQ' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizUserLog', @level2type=N'COLUMN',@level2name=N'SEQ'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'????? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizUserLog', @level2type=N'COLUMN',@level2name=N'm_idQuizEvent'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???? ???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizUserLog', @level2type=N'COLUMN',@level2name=N'm_idPlayer'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizUserLog', @level2type=N'COLUMN',@level2name=N'serverindex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizUserLog', @level2type=N'COLUMN',@level2name=N'm_nChannel'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizUserLog', @level2type=N'COLUMN',@level2name=N's_date'
GO
/****** Object:  Table [dbo].[tblQuizLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblQuizLog](
	[SEQ] [int] IDENTITY(1,1) NOT NULL,
	[m_idQuizEvent] [int] NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_nChannel] [int] NOT NULL,
	[m_nQuizType] [int] NOT NULL,
	[Start_Time] [datetime] NOT NULL,
	[End_Time] [datetime] NULL,
	[m_nWinnerCount] [int] NULL,
	[m_nQuizCount] [int] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'SEQ' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'SEQ'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'????? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'm_idQuizEvent'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'serverindex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'm_nChannel'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ?? (OX : 1, ??? : 2)' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'm_nQuizType'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ??? ?? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'Start_Time'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ??? ?? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'End_Time'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ?' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'm_nWinnerCount'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ? ?? ?' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizLog', @level2type=N'COLUMN',@level2name=N'm_nQuizCount'
GO
/****** Object:  Table [dbo].[tblQuizAnswerLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblQuizAnswerLog](
	[SEQ] [int] IDENTITY(1,1) NOT NULL,
	[m_idQuizEvent] [int] NOT NULL,
	[m_idPlayer] [char](7) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_nChannel] [int] NOT NULL,
	[m_nQuizNum] [int] NOT NULL,
	[m_nSelect] [int] NULL,
	[m_nAnswer] [int] NULL,
	[s_date] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'SEQ' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N'SEQ'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N'm_idQuizEvent'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???? ???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N'm_idPlayer'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N'serverindex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N'm_nChannel'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N'm_nQuizNum'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??? ??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N'm_nSelect'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N'm_nAnswer'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblQuizAnswerLog', @level2type=N'COLUMN',@level2name=N's_date'
GO
/****** Object:  Table [dbo].[tblQuestLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblQuestLog](
	[serverindex] [char](2) NOT NULL,
	[idPlayer] [char](7) NULL,
	[QuestIndex] [int] NOT NULL,
	[State] [varchar](3) NOT NULL,
	[LogDt] [datetime] NOT NULL,
	[Comment] [varchar](20) NOT NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblPetLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblPetLog](
	[serverindex] [char](2) NOT NULL,
	[idPlayer] [char](7) NOT NULL,
	[iSerial] [bigint] NOT NULL,
	[nType] [int] NOT NULL,
	[dwData] [int] NOT NULL,
	[nKind] [int] NOT NULL,
	[nLevel] [int] NOT NULL,
	[wLife] [int] NOT NULL,
	[wEnergy] [int] NOT NULL,
	[dwExp] [int] NOT NULL,
	[nAvailParam1] [int] NOT NULL,
	[nAvailParam2] [int] NOT NULL,
	[nAvailParam3] [int] NOT NULL,
	[nAvailParam4] [int] NOT NULL,
	[nAvailParam5] [int] NOT NULL,
	[LogDt] [datetime] NOT NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblLogExpBox]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblLogExpBox](
	[serverindex] [char](2) NULL,
	[idPlayer] [char](7) NULL,
	[objid] [bigint] NOT NULL,
	[iExp] [bigint] NOT NULL,
	[State] [char](1) NULL,
	[s_date] [datetime] NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblGuildHouseLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblGuildHouseLog](
	[SEQ] [int] IDENTITY(1,1) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_idGuild] [char](6) NOT NULL,
	[dwWorldID] [int] NULL,
	[tKeepTime] [int] NOT NULL,
	[m_szGuild] [varchar](32) NULL,
	[s_date] [datetime] NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouseLog', @level2type=N'COLUMN',@level2name=N'serverindex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouseLog', @level2type=N'COLUMN',@level2name=N'm_idGuild'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouseLog', @level2type=N'COLUMN',@level2name=N'dwWorldID'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ??? ?? ????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouseLog', @level2type=N'COLUMN',@level2name=N'tKeepTime'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ?' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouseLog', @level2type=N'COLUMN',@level2name=N'm_szGuild'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouseLog', @level2type=N'COLUMN',@level2name=N's_date'
GO
/****** Object:  Table [dbo].[tblGuildHouse_FurnitureLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblGuildHouse_FurnitureLog](
	[serverindex] [char](2) NOT NULL,
	[m_idGuild] [char](6) NOT NULL,
	[SEQ] [int] NOT NULL,
	[ItemIndex] [int] NULL,
	[bSetup] [int] NULL,
	[Del_date] [datetime] NULL,
	[s_date] [datetime] NULL,
	[set_date] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouse_FurnitureLog', @level2type=N'COLUMN',@level2name=N'serverindex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouse_FurnitureLog', @level2type=N'COLUMN',@level2name=N'm_idGuild'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouse_FurnitureLog', @level2type=N'COLUMN',@level2name=N'SEQ'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ITEM ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouse_FurnitureLog', @level2type=N'COLUMN',@level2name=N'ItemIndex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ?? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouse_FurnitureLog', @level2type=N'COLUMN',@level2name=N'bSetup'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouse_FurnitureLog', @level2type=N'COLUMN',@level2name=N'Del_date'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ????' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouse_FurnitureLog', @level2type=N'COLUMN',@level2name=N's_date'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ?? ?? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblGuildHouse_FurnitureLog', @level2type=N'COLUMN',@level2name=N'set_date'
GO
/****** Object:  Table [dbo].[tblChangeNameLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblChangeNameLog](
	[ChangeID] [int] IDENTITY(1,1) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[StartDt] [datetime] NOT NULL,
	[EndDt] [datetime] NOT NULL,
	[idPlayer] [char](7) NULL,
	[CharName] [varchar](32) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblChangeNameHistoryLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblChangeNameHistoryLog](
	[serverindex] [char](2) NOT NULL,
	[idPlayer] [char](7) NULL,
	[OldCharName] [varchar](32) NOT NULL,
	[NewCharName] [varchar](32) NOT NULL,
	[ChangeDt] [datetime] NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[tblCampusLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblCampusLog](
	[SEQ] [int] IDENTITY(1,1) NOT NULL,
	[m_idMaster] [char](7) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_idPupil] [char](7) NULL,
	[idCampus] [int] NULL,
	[chState] [char](1) NULL,
	[s_date] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampusLog', @level2type=N'COLUMN',@level2name=N'm_idMaster'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampusLog', @level2type=N'COLUMN',@level2name=N'serverindex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampusLog', @level2type=N'COLUMN',@level2name=N'm_idPupil'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampusLog', @level2type=N'COLUMN',@level2name=N'idCampus'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? (T: ??, F: ??)' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampusLog', @level2type=N'COLUMN',@level2name=N'chState'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampusLog', @level2type=N'COLUMN',@level2name=N's_date'
GO
/****** Object:  Table [dbo].[tblCampus_PointLog]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[tblCampus_PointLog](
	[SEQ] [int] IDENTITY(1,1) NOT NULL,
	[m_idPlayer] [char](7) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[chState] [char](1) NULL,
	[nPrevPoint] [int] NULL,
	[nCurrPoint] [int] NULL,
	[s_date] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???? ID' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampus_PointLog', @level2type=N'COLUMN',@level2name=N'm_idPlayer'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampus_PointLog', @level2type=N'COLUMN',@level2name=N'serverindex'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? (Q: ???, P: ????)' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampus_PointLog', @level2type=N'COLUMN',@level2name=N'chState'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ? ?? ???' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampus_PointLog', @level2type=N'COLUMN',@level2name=N'nPrevPoint'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'?? ? ?? ???(?????)' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampus_PointLog', @level2type=N'COLUMN',@level2name=N'nCurrPoint'
GO
EXEC sys.sp_addextendedproperty @name=N'MS_Description', @value=N'??? ??' , @level0type=N'SCHEMA',@level0name=N'dbo', @level1type=N'TABLE',@level1name=N'tblCampus_PointLog', @level2type=N'COLUMN',@level2name=N's_date'
GO
/****** Object:  Table [dbo].[LOG_USER_CNT_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_USER_CNT_TBL](
	[serverindex] [char](2) NOT NULL,
	[s_date] [char](14) NULL,
	[number] [int] NULL,
	[m_01] [int] NULL,
	[m_02] [int] NULL,
	[m_03] [int] NULL,
	[m_04] [int] NULL,
	[m_05] [int] NULL,
	[m_06] [int] NULL,
	[m_07] [int] NULL,
	[m_08] [int] NULL,
	[m_09] [int] NULL,
	[m_10] [int] NULL,
	[m_11] [int] NULL,
	[m_12] [int] NULL,
	[m_13] [int] NULL,
	[m_14] [int] NULL,
	[m_15] [int] NULL,
	[m_16] [int] NULL,
	[m_17] [int] NULL,
	[m_18] [int] NULL,
	[m_19] [int] NULL,
	[m_20] [int] NULL,
	[m_channel] [int] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_ITEM_SEND_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_ITEM_SEND_TBL](
	[serverindex] [char](2) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[m_nNo] [int] NULL,
	[m_szItemName] [varchar](32) NULL,
	[m_nItemNum] [int] NULL,
	[s_date] [char](14) NULL,
	[m_bItemResist] [int] NULL,
	[m_nResistAbilityOption] [int] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_ITEM_REMOVE_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_ITEM_REMOVE_TBL](
	[serverindex] [char](2) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[m_nNo] [int] NULL,
	[m_szItemName] [varchar](32) NULL,
	[m_nItemNum] [int] NULL,
	[s_date] [char](14) NULL,
	[m_bItemResist] [int] NULL,
	[m_nResistAbilityOption] [int] NULL,
	[RandomOption] [int] NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_ITEM_EVENT_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_ITEM_EVENT_TBL](
	[m_szName] [varchar](32) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_GetszName] [varchar](32) NULL,
	[dwWorldID] [int] NULL,
	[m_dwGold] [int] NULL,
	[m_nRemainGold] [int] NULL,
	[Item_UniqueNo] [int] NULL,
	[Item_Name] [varchar](32) NULL,
	[Item_durability] [int] NULL,
	[m_nAbilityOption] [int] NULL,
	[m_GetdwGold] [int] NULL,
	[Item_count] [int] NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL,
	[m_nSlot0] [int] NULL,
	[m_nSlot1] [int] NULL,
	[m_bItemResist] [int] NULL,
	[m_nResistAbilityOption] [int] NULL,
	[m_bCharged] [int] NULL,
	[m_dwKeepTime] [int] NULL,
	[m_nRandomOptItemId] [bigint] NULL,
	[nPiercedSize] [int] NULL,
	[adwItemId0] [int] NULL,
	[adwItemId1] [int] NULL,
	[adwItemId2] [int] NULL,
	[adwItemId3] [int] NULL,
	[MaxDurability] [int] NULL,
	[adwItemId4] [int] NULL,
	[nPetKind] [int] NULL,
	[nPetLevel] [int] NULL,
	[dwPetExp] [int] NULL,
	[wPetEnergy] [int] NULL,
	[wPetLife] [int] NULL,
	[nPetAL_D] [int] NULL,
	[nPetAL_C] [int] NULL,
	[nPetAL_B] [int] NULL,
	[nPetAL_A] [int] NULL,
	[nPetAL_S] [int] NULL,
	[adwItemId5] [int] NULL,
	[adwItemId6] [int] NULL,
	[adwItemId7] [int] NULL,
	[adwItemId8] [int] NULL,
	[adwItemId9] [int] NULL,
	[nUMPiercedSize] [int] NULL,
	[adwUMItemId0] [int] NULL,
	[adwUMItemId1] [int] NULL,
	[adwUMItemId2] [int] NULL,
	[adwUMItemId3] [int] NULL,
	[adwUMItemId4] [int] NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_INS_DUNGEON_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_INS_DUNGEON_TBL](
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_DungeonID] [char](7) NOT NULL,
	[m_WorldID] [int] NOT NULL,
	[m_channel] [int] NULL,
	[m_Type] [int] NULL,
	[m_State] [char](1) NULL,
	[m_Date] [datetime] NULL,
 CONSTRAINT [PK_LOG_INS_DUNGEON_TBL] PRIMARY KEY NONCLUSTERED 
(
	[SEQ] ASC
)WITH (PAD_INDEX  = OFF, STATISTICS_NORECOMPUTE  = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS  = ON, ALLOW_PAGE_LOCKS  = ON, FILLFACTOR = 90) ON [PRIMARY]
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_HONOR_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_HONOR_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NULL,
	[nHonor] [int] NULL,
	[LogDt] [datetime] NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_GUILD_WAR_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_GUILD_WAR_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[f_idGuild] [char](7) NULL,
	[m_idWar] [int] NULL,
	[m_nCurExp] [int] NULL,
	[m_nGetExp] [int] NULL,
	[m_nCurPenya] [int] NULL,
	[m_nGetPenya] [int] NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL,
	[e_date] [char](14) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_GUILD_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_GUILD_TBL](
	[m_idGuild] [char](6) NOT NULL,
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[Do_m_idPlayer] [char](7) NULL,
	[State] [char](1) NULL,
	[s_date] [char](14) NULL,
	[SEQ] [bigint] IDENTITY(1,1) NOT NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_UNIQUE_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_UNIQUE_TBL](
	[m_idPlayer] [char](7) NULL,
	[serverindex] [char](2) NOT NULL,
	[dwWorldID] [int] NULL,
	[m_vPos_x] [real] NULL,
	[m_vPos_y] [real] NULL,
	[m_vPos_z] [real] NULL,
	[Item_Name] [varchar](32) NULL,
	[Item_AddLv] [int] NULL,
	[s_date] [char](14) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  Table [dbo].[LOG_SVRDOWN_TBL]    Script Date: 04/03/2010 12:45:46 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[LOG_SVRDOWN_TBL](
	[serverindex] [char](2) NOT NULL,
	[Start_Time] [char](14) NULL,
	[End_Time] [char](14) NULL
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  StoredProcedure [dbo].[usp_Log_Ins_Dungeon_Insert]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
/*============================================================
1. ??? : ???
2. ??? : 2009.08.10
3. ???? ? : usp_Log_Ins_Dungeon_Insert
4. ???? ?? : ???? ?? ?? ??
5. ????
	@serverindex char(2),		: ?????
	@m_DungeonID char(7),		: ???? ?? ?? ID
	@m_WorldID int,				: ?? ID
	@m_channel int, 			: ? ? ??
	@m_Type int, 				: ?? ??
	@m_State char(1)			: ?? ??? ( ??, ??)
6. ??? 						: ??
7. ?? ??
    2009. 08.10 / ??? / ?? ??
8. ?? ?? ??
    EXEC usp_Log_Ins_Dungeon_Insert '01', 'TEST_01', 0000, 01, 1111, 'Y'
9. ?? ? ident ? ???
	select * from LOG_INS_DUNGEON_TBL
	delete LOG_INS_DUNGEON_TBL
	DBCC checkident(LOG_INS_DUNGEON_TBL,reseed, 0)
============================================================*/


CREATE         proc [dbo].[usp_Log_Ins_Dungeon_Insert]
@serverindex char(2),
@m_DungeonID char(7),
@m_WorldID int,
@m_channel int,
@m_Type int,
@m_State char(1)

AS
set nocount on


declare @q1 nvarchar(4000), @q2 nvarchar(4000)

set @q1 = '
			INSERT INTO LOGGING_[&serverindex&]_DBF.dbo.LOG_INS_DUNGEON_TBL(serverindex, m_DungeonID, m_WorldID, m_channel, m_Type, m_State)
			VALUES(@serverindex, @m_DungeonID, @m_WorldID, @m_channel, @m_Type, @m_State)'
set @q2 = replace(@q1, '[&serverindex&]', @serverindex)
exec sp_executesql @q2, N'@serverindex char(2), @m_DungeonID char(7), @m_WorldID int, @m_channel int, @m_Type int, @m_State char(1)', @serverindex = @serverindex, @m_DungeonID = @m_DungeonID, @m_WorldID = @m_WorldID, @m_channel = @m_channel, @m_Type = @m_Type, @m_State = @m_State

/*
			INSERT INTO LOG_INS_DUNGEON_TBL(serverindex, m_DungeonID, m_WorldID, m_channel, m_Type, m_State)
			VALUES(@serverindex, @m_DungeonID, @m_WorldID, @m_channel, @m_Type, @m_State)
*/
GO
/****** Object:  StoredProcedure [dbo].[usp_ElectionStat]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
create proc [dbo].[usp_ElectionStat]
@serverindex char(2)
as
set nocount on

declare @q1 nvarchar(4000), @q2 nvarchar(4000)

set @q1 = '
delete CHARACTER_[&serverindex&]_DBF.dbo.tblElection
where s_week = cast(datepart(yy, getdate()) as varchar(10)) + right(''00'' + cast(datepart(ww, getdate()) as varchar(30)), 2)'
set @q2 = replace(@q1, '[&serverindex&]', @serverindex)
exec sp_executesql @q2

set @q1 = '
insert into CHARACTER_[&serverindex&]_DBF.dbo.tblElection (s_week, chrcount)
select cast(datepart(yy, getdate()) as varchar(10)) + right(''00'' + cast(datepart(ww, getdate()) as varchar(30)), 2), count(distinct m_idPlayer)
from LOGGING_[&serverindex&]_DBF.dbo.LOG_LOGIN_TBL
where Start_Time >= convert(varchar(20), dateadd(m, -1, getdate()), 112) and CharLevel >= 60'
set @q2 = replace(@q1, '[&serverindex&]', @serverindex)
exec sp_executesql @q2
GO
/****** Object:  StoredProcedure [dbo].[uspTransferLoginLog]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE  PROCEDURE [dbo].[uspTransferLoginLog]
		@pserverindex		char(2),
		@debug				bit=0
AS
SET NOCOUNT ON


	IF @pserverindex<>SUBSTRING(DB_NAME(), CHARINDEX('_', DB_NAME())+1, 2) BEGIN
		RAISERROR('Wrong Database.', 16, 10)
		RETURN
	END
	
	DECLARE		@os_date CHAR(14),
				@preDate datetime

	SELECT @preDate = DATEADD(mi,-5,GETDATE())

	SELECT @os_date = CONVERT(CHAR(8),@preDate,112) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,@preDate)),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,@preDate)),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,@preDate)),2)


	/* LOG_LOGIN_TBL *********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_LOGIN_TBL
		(
			m_idPlayer,serverindex,dwWorldID,Start_Time,End_Time,TotalPlayTime,m_dwGold,remoteIP,account
		)
	SELECT
			m_idPlayer,serverindex,dwWorldID,Start_Time,End_Time,TotalPlayTime,m_dwGold,remoteIP,account
	FROM LOG_LOGIN_TBL,
				(SELECT max_date = CASE WHEN max(End_Time)  IS NULL THEN ''00000000000000'' ELSE max(End_Time) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_LOGIN_TBL  
					WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE End_Time > x.max_date
		AND End_Time <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_LOGIN_TBL WHERE End_Time <= ''' + @os_date + '''')


SET NOCOUNT OFF
RETURN
GO
/****** Object:  StoredProcedure [dbo].[uspTransferLog]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE  proc [dbo].[uspTransferLog]
		@pserverindex		char(2),
		@debug				bit=0
AS
SET NOCOUNT ON

	IF @pserverindex<>SUBSTRING(DB_NAME(), CHARINDEX('_', DB_NAME())+1, 2) BEGIN
		RAISERROR('Wrong Database.', 16, 10)
		RETURN
	END
	
	DECLARE @os_date CHAR(14),@preDate datetime
	
	SELECT @preDate = DATEADD(mi,-5,GETDATE())
	
	SELECT @os_date = CONVERT(CHAR(8),@preDate,112) 
									  + RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,@preDate)),2) 
									  + RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,@preDate)),2) 
									  + RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,@preDate)),2)
	
	
	/* LOG_DEATH_TBL*********************************************************************************/
	
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_DEATH_TBL 
		(
			m_idPlayer,serverindex,dwWorldID,killed_m_szName,m_vPos_x,m_vPos_y,m_vPos_z,
			m_nLevel,attackPower,max_HP,s_date
		)
	SELECT 
			m_idPlayer,serverindex,dwWorldID,killed_m_szName,m_vPos_x,m_vPos_y,m_vPos_z,
			m_nLevel,attackPower,max_HP,s_date
	   FROM LOG_DEATH_TBL,
				 (SELECT max_date  = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
				     FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_DEATH_TBL  
	 			  WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_DEATH_TBL WHERE s_date <= ''' + @os_date + '''')
	
	/* LOG_LOGIN_TBL*********************************************************************************/
	/*
	EXEC('
	INSERT CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_LOGIN_TBL
		(
			m_idPlayer,serverindex,dwWorldID,Start_Time,End_Time,TotalPlayTime,m_dwGold,remoteIP
		)
	SELECT
			m_idPlayer,serverindex,dwWorldID,Start_Time,End_Time,TotalPlayTime,m_dwGold,remoteIP 
	   FROM LOG_LOGIN_TBL,
				 (SELECT max_date = CASE WHEN max(End_Time)  IS NULL THEN ''00000000000000'' ELSE max(End_Time) END
					  FROM CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_LOGIN_TBL  
					WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE End_Time > x.max_date
	      AND End_Time <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_LOGIN_TBL WHERE End_Time <= ''' + @os_date + '''')
	*/
	
	
	/* LOG_QUEST_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_QUEST_TBL 
		(
			m_idPlayer,serverindex,Quest_Index,State,Start_Time,End_Time
		)
	SELECT
			m_idPlayer,serverindex,Quest_Index,State,Start_Time,End_Time
	   FROM LOG_QUEST_TBL,
				 (SELECT max_date = CASE WHEN max(End_Time)  IS NULL THEN ''00000000000000'' ELSE max(End_Time) END
	  				FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_QUEST_TBL  
				 WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE End_Time > x.max_date
	      AND End_Time <= ''' + @os_date +  '''
	IF @@ROWCOUNT > 0
	DELETE LOG_QUEST_TBL WHERE End_Time <= ''' + @os_date + '''')
	
	/* LOG_SVRDOWN_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_SVRDOWN_TBL 
		(
			serverindex,Start_Time,End_Time
		)
	SELECT
			serverindex,Start_Time,End_Time
	   FROM LOG_SVRDOWN_TBL,
				 (SELECT max_date = CASE WHEN max(End_Time)  IS NULL THEN ''00000000000000'' ELSE max(End_Time) END
				     FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_SVRDOWN_TBL 
				  WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE End_Time > x.max_date
	      AND End_Time <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_SVRDOWN_TBL WHERE End_Time <= ''' + @os_date + '''')
	
	/* LOG_UNIQUE_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_UNIQUE_TBL 
		(
			m_idPlayer,serverindex,dwWorldID,m_vPos_x,m_vPos_y,m_vPos_z,Item_Name,Item_AddLv,s_date
		)	
	SELECT
			m_idPlayer,serverindex,dwWorldID,m_vPos_x,m_vPos_y,m_vPos_z,Item_Name,Item_AddLv,s_date
	   FROM LOG_UNIQUE_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
	  				FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_UNIQUE_TBL  
				 WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_UNIQUE_TBL WHERE s_date <= ''' + @os_date + '''')
	
	/* LOG_USER_CNT_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_USER_CNT_TBL 
		(
			serverindex,s_date,number,m_01,m_02,m_03,m_04,m_05,m_06,m_07,m_08,m_09,m_10,
			m_11,m_12,m_13,m_14,m_15,m_16,m_17,m_18,m_19,m_20
		)
	SELECT
			serverindex,s_date,number,m_01,m_02,m_03,m_04,m_05,m_06,m_07,m_08,m_09,m_10,
			m_11,m_12,m_13,m_14,m_15,m_16,m_17,m_18,m_19,m_20
	   FROM LOG_USER_CNT_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
	 				FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_USER_CNT_TBL  
				 WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date +  '''
	IF @@ROWCOUNT > 0
	DELETE LOG_USER_CNT_TBL WHERE s_date <= ''' + @os_date + '''')
	
	/* LOG_LEVELUP_TBL*********************************************************************************/
	/*	EXEC('
	INSERT CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_LEVELUP_TBL
		(
			m_idPlayer,serverindex,m_nExp1,m_nLevel,m_nJob,m_nJobLv,m_nFlightLv,
			m_nStr,m_nDex,m_nInt,m_nSta,	m_nRemainGP,m_nRemainLP,m_dwGold,TotalPlayTime,State,s_date
		)
	SELECT
			m_idPlayer,serverindex,m_nExp1,m_nLevel,m_nJob,m_nJobLv,m_nFlightLv,
			m_nStr,m_nDex,m_nInt,m_nSta,	m_nRemainGP,m_nRemainLP,m_dwGold,TotalPlayTime,State,s_date
	   FROM LOG_LEVELUP_TBL,
				(SELECT max_date = CASE WHEN max(s_date) IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					FROM CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_LEVELUP_TBL  
				 WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_LEVELUP_TBL WHERE s_date  <= ''' + @os_date + '''')
	*/
	/* LOG_GAMEMASTER_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_GAMEMASTER_TBL 
		(
			serverindex,m_idPlayer,m_szWords,s_date,m_idGuild
		)
	SELECT 
			serverindex,m_idPlayer,m_szWords,s_date,m_idGuild
	   FROM LOG_GAMEMASTER_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
				     FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_GAMEMASTER_TBL  
				 WHERE serverindex = ''' + @pserverindex + ''' ) x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_GAMEMASTER_TBL WHERE s_date  <= ''' + @os_date + '''')
	
	
	/* LOG_ITEM_SEND_TBL*********************************************************************************/
	/*
	EXEC('
	INSERT CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_SEND_TBL 
		(
			serverindex,m_idPlayer,m_nNo,m_szItemName,m_nItemNum,s_date,m_bItemResist,m_nResistAbilityOption
		)
	SELECT 
			serverindex,m_idPlayer,m_nNo,m_szItemName,m_nItemNum,s_date,m_bItemResist,m_nResistAbilityOption
	   FROM LOG_ITEM_SEND_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
	  				FROM CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_SEND_TBL 
				 WHERE serverindex = ''' + @pserverindex + ''' ) x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_ITEM_SEND_TBL WHERE s_date <= ''' + @os_date + '''')
	
	
	EXEC('
	INSERT CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_REMOVE_TBL 
		(
			serverindex,m_idPlayer,m_nNo,m_szItemName,m_nItemNum,s_date,m_bItemResist,m_nResistAbilityOption
		)
	SELECT
			serverindex,m_idPlayer,m_nNo,m_szItemName,m_nItemNum,s_date,m_bItemResist,m_nResistAbilityOption
	   FROM LOG_ITEM_REMOVE_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
	 				FROM CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_REMOVE_TBL  
				 WHERE serverindex = ''' + @pserverindex + ''' ) x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_ITEM_REMOVE_TBL WHERE s_date  <= ''' + @os_date + '''')
	
	EXEC('
	INSERT CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_TBL 
		(
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
	       m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3
		)
	SELECT 
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
	       m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3
	   FROM LOG_ITEM_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					  FROM CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_TBL   
				  WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_ITEM_TBL WHERE s_date <= ''' + @os_date + '''')
	
	EXEC('
	INSERT CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_EVENT_TBL 
		(
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
	       m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3
		)
	SELECT 
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
	       m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3
	   FROM LOG_ITEM_EVENT_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					  FROM CRM'+@pserverindex+'.LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_EVENT_TBL  
					WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_ITEM_EVENT_TBL WHERE s_date  <= ''' + @os_date + '''')
	*/

	/* LOG_SKILL_FREQUENCY_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_SKILL_FREQUENCY_TBL 	
		(	
			m_nid,m_nFrequency,s_date
		)
	SELECT
			m_nid,m_nFrequency,s_date
	   FROM LOG_SKILL_FREQUENCY_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
	  				FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_SKILL_FREQUENCY_TBL 
			 --  WHERE serverindex = ''' + @pserverindex + '''
				  ) x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date +''' 
	IF @@ROWCOUNT > 0
	DELETE LOG_SKILL_FREQUENCY_TBL WHERE s_date <= ''' + @os_date + '''')
	
	/* LOG_RESPAWN_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_RESPAWN_TBL 
		(
			m_nid,m_nFrequency,s_date
		)
	SELECT
			m_nid,m_nFrequency,s_date
	   FROM LOG_RESPAWN_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					  FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_RESPAWN_TBL 
				-- WHERE serverindex = ''' + @pserverindex + '''
				  ) x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date +''' 
	IF @@ROWCOUNT > 0
	DELETE LOG_RESPAWN_TBL WHERE s_date  <= ''' + @os_date + '''')
	
	/* LOG_PK_PVP_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_PK_PVP_TBL 
		(
			serverindex,m_idPlayer,m_nLevel,m_vPos_x,m_vPos_z,killed_m_idPlayer,killed_m_nLevel,m_GetPoint,
			m_nSlaughter,m_nFame,killed_m_nSlaughter,killed_m_nFame,m_KillNum,State,s_date
		)
	SELECT
			serverindex,m_idPlayer,m_nLevel,m_vPos_x,m_vPos_z,killed_m_idPlayer,killed_m_nLevel,m_GetPoint,
			m_nSlaughter,m_nFame,killed_m_nSlaughter,killed_m_nFame,m_KillNum,State,s_date
	   FROM LOG_PK_PVP_TBL ,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					  FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_PK_PVP_TBL  
					WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date +''' 
	IF @@ROWCOUNT > 0
	DELETE LOG_PK_PVP_TBL WHERE s_date <= ''' + @os_date + '''')
	
	
	/* LOG_GUILD_BANK_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_BANK_TBL
		(
			m_idGuild,m_idPlayer,serverindex,m_nGuildGold,m_GuildBank,m_Item,m_nAbilityOption,Item_count,Item_UniqueNo,State,s_date
		)
	SELECT 
			m_idGuild,m_idPlayer,serverindex,m_nGuildGold,m_GuildBank,m_Item,m_nAbilityOption,Item_count,Item_UniqueNo,State,s_date
	  FROM LOG_GUILD_BANK_TBL,
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
				   FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_BANK_TBL  
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  s_date > x.max_date
	      AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_GUILD_BANK_TBL WHERE s_date  <= ''' + @os_date + '''')
	
	/* LOG_GUILD_DISPERSION_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_DISPERSION_TBL
		(
			m_idGuild,m_idPlayer,serverindex,State,s_date
		)
	SELECT 
			m_idGuild,m_idPlayer,serverindex,State,s_date
	  FROM LOG_GUILD_DISPERSION_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
				     FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_DISPERSION_TBL  
				  WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  s_date > x.max_date
	      AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_GUILD_DISPERSION_TBL WHERE s_date <= ''' + @os_date + '''')
	
	/* LOG_GUILD_SERVICE_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_SERVICE_TBL
		(
			m_idGuild,m_idPlayer,serverindex,m_nLevel,m_GuildLv,GuildPoint,Gold,State,s_date
		)
	SELECT 
			m_idGuild,m_idPlayer,serverindex,m_nLevel,m_GuildLv,GuildPoint,Gold,State,s_date
	  FROM LOG_GUILD_SERVICE_TBL,
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
				    FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_SERVICE_TBL  
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  s_date > x.max_date
	      AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_GUILD_SERVICE_TBL WHERE s_date  <= ''' + @os_date + '''')
	
	
	/* LOG_GUILD_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_TBL
		(
			m_idGuild,m_idPlayer,serverindex,Do_m_idPlayer,State,s_date
		)
	SELECT 
			m_idGuild,m_idPlayer,serverindex,Do_m_idPlayer,State,s_date
	  FROM LOG_GUILD_TBL,
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
				    FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_TBL  
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  s_date > x.max_date
	      AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_GUILD_TBL WHERE s_date  <= ''' + @os_date + '''')
	
	/* LOG_GUILD_WAR_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_WAR_TBL
		(
			m_idGuild,serverindex,f_idGuild,m_idWar,m_nCurExp,m_nGetExp,m_nCurPenya,m_nGetPenya,State,s_date,e_date
		)
	SELECT 
			m_idGuild,serverindex,f_idGuild,m_idWar,m_nCurExp,m_nGetExp,m_nCurPenya,m_nGetPenya,State,s_date,e_date
	  FROM LOG_GUILD_WAR_TBL,
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
				    FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_GUILD_WAR_TBL  
				WHERE serverindex = ''' + @pserverindex + ''') x
	
	WHERE  s_date > x.max_date
	      AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_GUILD_WAR_TBL WHERE s_date <= ''' + @os_date + '''')
	
	/* LOG_BILLING_ITEM_TBL*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_BILLING_ITEM_TBL 
		(
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
	       m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2, adwItemId3, adwItemId4, MaxDurability
		,nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
		)
	SELECT 
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
	       m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3, adwItemId4, MaxDurability
		,nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
	   FROM LOG_BILLING_ITEM_TBL,
				 (SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					  FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_BILLING_ITEM_TBL   
				   WHERE serverindex = ''' + @pserverindex + ''') x
	 WHERE s_date > x.max_date
	      AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_BILLING_ITEM_TBL WHERE s_date <= ''' + @os_date + '''')
	
	/* tblChangeNameHistoryLog*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.tblChangeNameHistoryLog
		(
			serverindex, idPlayer, OldCharName, NewCharName, ChangeDt
		)
	SELECT 
			serverindex, idPlayer, OldCharName, NewCharName, ChangeDt
	FROM tblChangeNameHistoryLog,
				(SELECT max_date = CASE WHEN max(ChangeDt)  IS NULL THEN ''1900-01-01'' ELSE max(ChangeDt) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.tblChangeNameHistoryLog  
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  ChangeDt > x.max_date
		AND ChangeDt <= ''' + @preDate +'''
	IF @@ROWCOUNT > 0
	DELETE tblChangeNameHistoryLog WHERE ChangeDt <= ''' + @preDate + '''')

	
	/* tblChangeNameLog*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.tblChangeNameLog
		(
			ChangeID, serverindex, StartDt, EndDt, idPlayer, CharName
		)
	SELECT 
			ChangeID, serverindex, StartDt, EndDt, idPlayer, CharName
	FROM tblChangeNameLog,
				(SELECT max_date = CASE WHEN max(StartDt)  IS NULL THEN ''1900-01-01'' ELSE max(StartDt) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.tblChangeNameLog  
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  StartDt > x.max_date
		AND StartDt <= ''' + @preDate +'''
	IF @@ROWCOUNT > 0
	DELETE tblChangeNameLog WHERE StartDt <= ''' + @preDate + '''')
	
	/* tblLogExpBox*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.tblLogExpBox
		(
			serverindex, idPlayer, objid, iExp, State, s_date
		)
	SELECT 
			serverindex, idPlayer, objid, iExp, State, s_date
	FROM tblLogExpBox, 
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''1900-01-01'' ELSE max(s_date) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.tblLogExpBox
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  s_date > x.max_date
		AND s_date <= ''' + @preDate +'''
	IF @@ROWCOUNT > 0
	DELETE tblLogExpBox WHERE s_date <= ''' + @preDate + '''')

	/* tblQuestLog*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.tblQuestLog
		(
			serverindex, idPlayer, QuestIndex, State, LogDt, Comment
		)
	SELECT 
			serverindex, idPlayer, QuestIndex, State, LogDt, Comment
	FROM tblQuestLog, 
				(SELECT max_date = CASE WHEN max(LogDt)  IS NULL THEN ''1900-01-01'' ELSE max(LogDt) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.tblQuestLog
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  LogDt > x.max_date
		AND LogDt <= ''' + @preDate +'''
	IF @@ROWCOUNT > 0
	DELETE tblQuestLog WHERE LogDt <= ''' + @preDate + '''')
	/* tblPetLog*********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.tblPetLog
		(
			serverindex, idPlayer, iSerial, nType, dwData, nKind, nLevel, wLife, wEnergy, dwExp, nAvailParam1, nAvailParam2, nAvailParam3, nAvailParam4, nAvailParam5, LogDt
		)
	SELECT 
			serverindex, idPlayer, iSerial, nType, dwData, nKind, nLevel, wLife, wEnergy, dwExp, nAvailParam1, nAvailParam2, nAvailParam3, nAvailParam4, nAvailParam5, LogDt
	FROM tblPetLog, 
				(SELECT max_date = CASE WHEN max(LogDt)  IS NULL THEN ''1900-01-01'' ELSE max(LogDt) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.tblPetLog
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE  LogDt > x.max_date
		AND LogDt <= ''' + @preDate +'''
	IF @@ROWCOUNT > 0
	DELETE tblPetLog WHERE LogDt <= ''' + @preDate + '''')

SET NOCOUNT OFF
RETURN
GO
/****** Object:  StoredProcedure [dbo].[uspTransferLevelupLog]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE  PROCEDURE [dbo].[uspTransferLevelupLog]
@pserverindex	char(2),
@debug		bit=0
AS
SET NOCOUNT ON


	IF @pserverindex<>SUBSTRING(DB_NAME(), CHARINDEX('_', DB_NAME())+1, 2) BEGIN
		RAISERROR('Wrong Database.', 16, 10)
		RETURN
	END
	

	DECLARE @os_date CHAR(14),@preDate datetime

	SELECT @preDate = DATEADD(mi,-5,GETDATE())

	SELECT @os_date = CONVERT(CHAR(8),@preDate,112) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,@preDate)),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,@preDate)),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,@preDate)),2)


	/* LOG_LEVELUP_TBL  *********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_LEVELUP_TBL
		(
			m_idPlayer,serverindex,m_nExp1,m_nLevel,m_nJob,m_nJobLv,m_nFlightLv,
			m_nStr,m_nDex,m_nInt,m_nSta,	m_nRemainGP,m_nRemainLP,m_dwGold,TotalPlayTime,State,s_date
		)
	SELECT
			m_idPlayer,serverindex,m_nExp1,m_nLevel,m_nJob,m_nJobLv,m_nFlightLv,
			m_nStr,m_nDex,m_nInt,m_nSta,	m_nRemainGP,m_nRemainLP,m_dwGold,TotalPlayTime,State,s_date
	FROM LOG_LEVELUP_TBL,
				(SELECT max_date = CASE WHEN max(s_date) IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_LEVELUP_TBL  
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE s_date > x.max_date
		AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_LEVELUP_TBL WHERE s_date  <= ''' + @os_date + '''')

SET NOCOUNT OFF
RETURN
GO
/****** Object:  StoredProcedure [dbo].[uspTransferItemLog]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE proc [dbo].[uspTransferItemLog]
@pserverindex	char(2),
@debug		bit=0

AS

SET NOCOUNT ON

	IF @pserverindex<>SUBSTRING(DB_NAME(), CHARINDEX('_', DB_NAME())+1, 2) BEGIN
		RAISERROR('Wrong Database.', 16, 10)
		RETURN
	END
	
	DECLARE @os_date CHAR(14),@preDate datetime

	SELECT @preDate = DATEADD(mi,-5,GETDATE())

	SELECT @os_date = CONVERT(CHAR(8),@preDate,112) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,@preDate)),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,@preDate)),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,@preDate)),2)

	/* LOG_ITEM_SEND_TBL *********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_SEND_TBL 
		(
			serverindex,m_idPlayer,m_nNo,m_szItemName,m_nItemNum,s_date,m_bItemResist,m_nResistAbilityOption
		)
	SELECT 
			serverindex,m_idPlayer,m_nNo,m_szItemName,m_nItemNum,s_date,m_bItemResist,m_nResistAbilityOption
	FROM LOG_ITEM_SEND_TBL,
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
  					FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_SEND_TBL 
				WHERE serverindex = ''' + @pserverindex + ''' ) x
	WHERE s_date > x.max_date
		AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_ITEM_SEND_TBL WHERE s_date <= ''' + @os_date + '''')


	/* LOG_ITEM_REMOVE_TBL *********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_REMOVE_TBL 
		(
			serverindex,m_idPlayer,m_nNo,m_szItemName,m_nItemNum,s_date,m_bItemResist,m_nResistAbilityOption
		)
	SELECT
			serverindex,m_idPlayer,m_nNo,m_szItemName,m_nItemNum,s_date,m_bItemResist,m_nResistAbilityOption
	FROM LOG_ITEM_REMOVE_TBL,
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
 					FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_REMOVE_TBL  
				WHERE serverindex = ''' + @pserverindex + ''' ) x
	WHERE s_date > x.max_date
		AND s_date <= ''' + @os_date + '''
	IF @@ROWCOUNT > 0
	DELETE LOG_ITEM_REMOVE_TBL WHERE s_date  <= ''' + @os_date + '''')

	/* LOG_ITEM_TBL *********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_TBL 
		(
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
		m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3, adwItemId4, MaxDurability
		,nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
		)
	SELECT 
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
		m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3, adwItemId4, MaxDurability
		,nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
	FROM LOG_ITEM_TBL,
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_TBL   
				WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE s_date > x.max_date
		AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_ITEM_TBL WHERE s_date <= ''' + @os_date + '''')

	/* LOG_ITEM_EVENT_TBL *********************************************************************************/
	EXEC('
	INSERT LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_EVENT_TBL 
		(
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
		m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3, adwItemId4, MaxDurability
		,nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
		)
	SELECT 
			m_szName,serverindex,m_GetszName,dwWorldID,m_dwGold,m_nRemainGold,Item_UniqueNo,
			Item_Name,Item_durability,m_nAbilityOption,m_GetdwGold,Item_count,State,s_date,
			m_nSlot0,m_nSlot1,m_bItemResist ,	m_nResistAbilityOption, 
		m_bCharged,m_dwKeepTime,m_nRandomOptItemId,nPiercedSize,adwItemId0,adwItemId1,adwItemId2,adwItemId3, adwItemId4, MaxDurability
		,nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
	FROM LOG_ITEM_EVENT_TBL,
				(SELECT max_date = CASE WHEN max(s_date)  IS NULL THEN ''00000000000000'' ELSE max(s_date) END
					FROM LOG_' + @pserverindex + '_DBF.dbo.LOG_ITEM_EVENT_TBL  
					WHERE serverindex = ''' + @pserverindex + ''') x
	WHERE s_date > x.max_date
		AND s_date <= ''' + @os_date +'''
	IF @@ROWCOUNT > 0
	DELETE LOG_ITEM_EVENT_TBL WHERE s_date  <= ''' + @os_date + '''')

SET NOCOUNT OFF
RETURN
GO
/****** Object:  StoredProcedure [dbo].[uspTransferTradeLog]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE  Procedure [dbo].[uspTransferTradeLog]
		@pserverindex		char(2),
		@debug				bit=0
AS
SET NOCOUNT ON

	IF @pserverindex<>SUBSTRING(DB_NAME(), CHARINDEX('_', DB_NAME())+1, 2) BEGIN
		RAISERROR('Wrong Database.', 16, 10)
		RETURN
	END
	
	DECLARE @TodayMidnight char(10)
	DECLARE @sql	nvarchar(4000)
	
	SET @TodayMidnight=CONVERT(char(10), GETDATE(), 102)

	--SELECT TradeID INTO #TEMP_TradeID FROM tblTradeLog WHERE TradeDt < @TodayMidnight

	SET @sql =
		'	
		INSERT INTO LOG_' + @pserverindex + '_DBF.dbo.tblTradeLog
			SELECT a.* FROM dbo.tblTradeLog a WHERE a.TradeDt<@date
		'
	
	EXEC sp_executesql @sql, N'@date char(10)', @TodayMidnight

	SET @sql=
		'
		INSERT INTO LOG_' + @pserverindex + '_DBF.dbo.tblTradeDetailLog
			SELECT	a.* 
			FROM	dbo.tblTradeDetailLog a 
					INNER JOIN dbo.tblTradeLog b 
					ON (a.TradeID=b.TradeID) 
			WHERE b.TradeDt<@date
		'
	EXEC sp_executesql @sql, N'@date char(10)', @TodayMidnight


	SET @sql=
		'	
		INSERT INTO LOG_' + @pserverindex + '_DBF.dbo.tblTradeItemLog
			SELECT	a.* 
			FROM	dbo.tblTradeItemLog a 
					INNER JOIN dbo.tblTradeLog b 
						ON (a.TradeID=b.TradeID) 
			WHERE b.TradeDt<@date
		'
	EXEC sp_executesql @sql, N'@date char(10)', @TodayMidnight
		
	DELETE dbo.tblTradeItemLog FROM dbo.tblTradeItemLog a INNER JOIN dbo.tblTradeLog b ON (a.TradeID=b.TradeID) WHERE b.TradeDt<@TodayMidnight
	DELETE dbo.tblTradeDetailLog FROM dbo.tblTradeDetailLog a INNER JOIN dbo.tblTradeLog b ON (a.TradeID=b.TradeID) WHERE b.TradeDt<@TodayMidnight
	DELETE dbo.tblTradeLog FROM dbo.tblTradeLog WHERE TradeDt<@TodayMidnight

	RETURN 
	
SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspPetLog]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
create proc [dbo].[uspPetLog]
	@serverindex	char(2),
	@idPlayer	char(7),
	@iSerial		bigint,
	@nType		int,
	@dwData	int,
	@nKind		int,
	@nLevel		int,
	@wLife		int,
	@wEnergy	int,
	@dwExp		int,
	@nAvailParam1	int,
	@nAvailParam2	int,
	@nAvailParam3	int,
	@nAvailParam4	int,
	@nAvailParam5	int

AS
SET NOCOUNT ON
	
	INSERT INTO tblPetLog(serverindex, idPlayer, iSerial, nType, dwData, nKind, nLevel, wLife, wEnergy, dwExp, nAvailParam1, nAvailParam2, nAvailParam3, nAvailParam4, nAvailParam5, LogDt)
							    VALUES (@serverindex, @idPlayer, @iSerial, @nType, @dwData, @nKind, @nLevel, @wLife, @wEnergy, @dwExp, @nAvailParam1, @nAvailParam2, @nAvailParam3, @nAvailParam4, @nAvailParam5, getdate())

	
SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspLoggingUsingSkillPoint]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE  PROCEDURE [dbo].[uspLoggingUsingSkillPoint]
	@pserverindex	char(2),
	@pPlayerID		char(7),
	@pSkillID		int,
	@pSkillLevel	int,
	@pSkillPoint		int,
	@pHoldingSkillPoint	int,
	@pTotalSkillPoint	int,
	@pSkillExp		bigint,
	@pUsingBy		int
AS
SET NOCOUNT ON

	INSERT INTO tblSkillPointLog(serverindex, PlayerID, SkillID, SkillLevel, SkillPoint, HoldingSkillPoint, TotalSkillPoint, SkillExp, UsingBy, ActionDt)
		VALUES (@pserverindex, @pPlayerID, @pSkillID, @pSkillLevel, @pSkillPoint, @pHoldingSkillPoint, @pTotalSkillPoint, @pSkillExp, @pUsingBy, getdate())
	

SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspLoggingTrade]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE   Procedure [dbo].[uspLoggingTrade]
@pFlag		int,
@pTradeID	int,
@pserverindex	char(2),
@pWorldID	int=0,
@pidPlayer	char(7)='0000000',
@pTradeGold	int=0,
@pPlayerIP	varchar(15)='',
@pLevel		int=0,
@pJob		int=0,
@pItemIndex	int=0,
@pItemSerialNum	int=0,
@pItemCnt	int=0,
@pAbilityOpt	int=0,
@pItemResist	int=0,
@pResistAbilityOpt	int=0,
@pRandomOpt	bigint=0
AS
SET NOCOUNT ON

	IF @pFlag=0 BEGIN
		INSERT INTO tblTradeLog(TradeID, serverindex, WorldID, TradeDt)
				VALUES (@pTradeID, @pserverindex, @pWorldID, getdate())
				
		IF @@ROWCOUNT=0 BEGIN
			SELECT 9001
			RETURN
		END
	END
	ELSE IF @pFlag=1 BEGIN
		INSERT INTO tblTradeDetailLog(TradeID, serverindex, idPlayer, Job, Level, TradeGold, PlayerIP)
				VALUES (@pTradeID, @pserverindex, @pidPlayer, @pJob, @pLevel, @pTradeGold, @pPlayerIP)
				
		IF @@ROWCOUNT=0 BEGIN
			SELECT 9002
			RETURN
		END
	END
	ELSE IF @pFlag=2 BEGIN
		INSERT INTO tblTradeItemLog(TradeID, serverindex, idPlayer, ItemIndex, ItemSerialNum, ItemCnt, AbilityOpt, ItemResist, ResistAbilityOpt, RandomOpt)
				VALUES (@pTradeID, @pserverindex, @pidPlayer, @pItemIndex, @pItemSerialNum, @pItemCnt, @pAbilityOpt, @pItemResist, @pResistAbilityOpt, @pRandomOpt)

		IF @@ROWCOUNT=0 BEGIN
			SELECT 9003
			RETURN
		END
	END
	ELSE BEGIN
		SELECT 9004
		RETURN
	END
	
	SELECT 1
	RETURN 

SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspLoggingQuest]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE  Procedure [dbo].[uspLoggingQuest]
		@pserverindex	char(2),
		@pidPlayer		char(7),
		@pQuestIndex	int,
		@pState			varchar(3),
		@pComment		varchar(100)=''
AS
SET NOCOUNT ON

	INSERT INTO tblQuestLog(serverindex, idPlayer, QuestIndex, State, LogDt, Comment)
			VALUES (@pserverindex, @pidPlayer, @pQuestIndex, @pState, getdate(), @pComment)
			
	IF @@ROWCOUNT=0 BEGIN
		SELECT 9001
		RETURN
	END
	
	SELECt 1
	RETURN
	
SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspLoggingLogin]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE    Procedure [dbo].[uspLoggingLogin]
		@pPlayerID		char(7),
		@pserverindex	char(2),
		@pAccount		varchar(32),
		@pWorldID		int,
		@pGold			bigint,
		@pLevel			int,
		@pJob			int,
		@pStartDt		char(14),
		@pTotalPlayTime	int,
		@pRemoteIP		varchar(16),
		@i_State tinyint = 0
		
AS
SET NOCOUNT ON
	DECLARE @os_date CHAR(14)
	SELECT @os_date = CONVERT(CHAR(8),GETDATE(),112) 
										+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,GETDATE())),2) 
										+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,GETDATE())),2) 
										+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,GETDATE())),2)


	INSERT  LOG_LOGIN_TBL 
		(
			m_idPlayer,
			serverindex,
			account,
			dwWorldID,
			m_dwGold,
			CharLevel,
			Job,
			Start_Time,
			End_Time,
			TotalPlayTime,
			remoteIP,
			State
		)
	VALUES 
		(
			@pPlayerID,
			@pserverindex,
			@pAccount,
			@pWorldID,
			@pGold,
			@pLevel,
			@pJob,
			@pStartDt,
			@os_date,
			@pTotalPlayTime,
			@pRemoteIP,
			@i_State				
		)

	RETURN



SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspLoggingAcquireSkillPoint]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE  PROCEDURE [dbo].[uspLoggingAcquireSkillPoint]
	@pserverindex	char(2),
	@pPlayerID		char(7),
	@pSkillID		int,
	@pSkillLevel	int,
	@pSkillPoint		int,
	@pHoldingSkillPoint	int,
	@pTotalSkillPoint	int,
	@pSkillExp		bigint,
	@pUsingBy		int
AS
SET NOCOUNT ON

	INSERT INTO tblSkillPointLog(serverindex, PlayerID, SkillID, SkillLevel, SkillPoint, HoldingSkillPoint, TotalSkillPoint, SkillExp, UsingBy, ActionDt)
		VALUES (@pserverindex, @pPlayerID, 0, 0, @pSkillPoint, @pHoldingSkillPoint, @pTotalSkillPoint, @pSkillExp, @pUsingBy, getdate())
	

SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspLogExpBox]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE  Procedure [dbo].[uspLogExpBox]
		@pserverindex	char(2),
		@pidPlayer		char(7),
		@pobjid		bigint,
		@piExp		bigint,
		@pState	char(1)
AS
SET NOCOUNT ON
	
	INSERT INTO tblLogExpBox(serverindex, idPlayer, objid, iExp, State, s_date)
							    VALUES (@pserverindex, @pidPlayer, @pobjid, @piExp, @pState, getdate())

	IF @@ROWCOUNT=0 BEGIN
		RETURN
	END
	
SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[uspHonorLog]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
create proc [dbo].[uspHonorLog]
@serverindex char(2),
@idPlayer char(7),
@nHonor int
as
set nocount on

insert into LOG_HONOR_TBL(serverindex, m_idPlayer, nHonor)
select @serverindex, @idPlayer, @nHonor
GO
/****** Object:  StoredProcedure [dbo].[uspChangeNameLog]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE  Procedure [dbo].[uspChangeNameLog]
		@pserverindex	char(2),
		@pidPlayer		char(7),
		@pOldName		varchar(32),
		@pNewName		varchar(32)
AS
SET NOCOUNT ON
	
	DECLARE @ChangeID int
	
	INSERT INTO tblChangeNameHistoryLog(serverindex, idPlayer, OldCharName, NewCharName, ChangeDt) 
							    VALUES (@pserverindex, @pidPlayer, @pOldName, @pNewName, getdate())

	IF @@ROWCOUNT=0 BEGIN
		RETURN
	END
	
	-- FOR LINEAR EXECUTION
	SELECT @ChangeID=ChangeID FROM tblChangeNameLog  WHERE idPlayer=@pidPlayer
	
	IF @@ROWCOUNT>0 BEGIN
		UPDATE tblChangeNameLog SET EndDt=getdate() WHERE ChangeID=@ChangeID
	END
	
	INSERT INTO tblChangeNameLog(serverindex, StartDt, EndDt, idPlayer, CharName) VALUES (@pserverindex, getdate(), DEFAULT, @pidPlayer, @pNewName)
	
SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[usp_SystemError_Insert]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
/*============================================================
1. ??? : ???
2. ??? : 2009.12.11
3. ???? ? : usp_SystemError_Insert
4. ???? ?? : ?? ? ?? ?? ?? ?? ??
5. ????
	@m_idPlayer char(7)			: ???? ID
	@serverindex char(2)		: ???
	@account varchar(32)		: ???? ??
	@nChannel int				: ?? ??
	@chType char(1)				: ?? ??
	@szError varchar(1024)		: ?? ??
6. ??? 						: ??
7. ?? ??
    2009.12.11 / ??? / ?? ??
8. ?? ?? ??
    EXEC usp_SystemError_Insert '1452294', '75', 'igen0904', 1, 'A', 'test'
9. ?? ? ident ? ???
	select * from tblSystemErrorLog
	delete tblSystemErrorLog
	DBCC checkident(tblSystemErrorLog ,reseed, 0)
============================================================*/


create proc [dbo].[usp_SystemError_Insert]
	@m_idPlayer char(7),
	@serverindex char(2),
	@account varchar(32),
	@nChannel int,
	@chType char(1), 
	@szError varchar(1024)
as
set nocount on

/*
	declare @q1 nvarchar(4000), @q2 nvarchar(4000)

	set @q1 = '
			INSERT INTO LOGGING_[&serverindex&]_DBF.dbo.tblSystemErrorLog(m_idPlayer, serverindex, account, nChannel, chType, szError)
			select @m_idPlayer, @serverindex, @account, @nChannel, @chType, @szError'
	set @q2 = replace(@q1, '[&serverindex&]', @serverindex)

	exec sp_executesql @q2, N'@m_idPlayer char(7), @serverindex char(2), @account varchar(32), @nChannel int, @chType char(1), @szError varchar(1024)', @m_idPlayer = @m_idPlayer, @serverindex = @serverindex, @account = @account, @nChannel = @nChannel, @chType = @chType, @szError = @szError

*/

	INSERT INTO tblSystemErrorLog(m_idPlayer, serverindex, account, nChannel, chType, szError)
	select @m_idPlayer, @serverindex, @account, @nChannel, @chType, @szError

RETURN
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[usp_QuizUserLog_Insert]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
/*============================================================
1. ??? : ???
2. ??? : 2009.10.12
3. ???? ? : usp_QuizUserLog_Insert
4. ???? ?? : ?? ??? ?? ?? ?? Insert
5. ????
	@m_idQuizEvent	int			: ????? ??
	@m_idPlayer		char(7)		: ???? ID 
	@serverindex	char(2)		: ???
	@m_nChannel		int			: ??? ????
6. ??? 						: ??
7. ?? ??
    2009. 09.12 / ??? / ?? ??
8. ?? ?? ??
    EXEC usp_QuizUserLog_Insert '1', '0000002', '01', 2, 4
9. ?? ? ident ? ???
	select * from tblQuizUserLog
	delete tblQuizUserLog
	DBCC checkident(tblQuizUserLog ,reseed, 0)
============================================================*/


CREATE proc [dbo].[usp_QuizUserLog_Insert]
	@m_idQuizEvent int,
	@m_idPlayer char(7),
	@serverindex char(2),
	@m_nChannel int

AS
set nocount on

/*
	declare @q1 nvarchar(4000), @q2 nvarchar(4000)

	set @q1 = '
			INSERT INTO LOGGIN_&serverindex&_DBF.dbo.tblQuizUserLog(m_idQuizEvent, m_idPlayer, serverindex, m_nChannel)
				select @m_idQuizEvent, @m_idPlayer, @serverindex, @m_nChannel '
	set @q2 = replace(@q1, '&serverindex&', @serverindex)

	exec sp_executesql @q2, N' @m_idQuizEvent int, @m_idPlayer char(7), @serverindex char(2), @m_nChannel int, @m_chState char(1)', @m_idQuizEvent = @m_idQuizEvent, @m_idPlayer = @m_idPlayer, @serverindex = @serverindex, @m_nChannel = @m_nChannel, @m_chState = @m_chState

*/

	insert into tblQuizUserLog(m_idQuizEvent, m_idPlayer, serverindex, m_nChannel)
	select @m_idQuizEvent, @m_idPlayer, @serverindex, @m_nChannel


RETURN
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[usp_QuizLog_Update]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
/*============================================================
1. ??? : ???
2. ??? : 2009.10.09
3. ???? ? : usp_QuizLog_Update
4. ???? ?? : ?? ??? ?? ?? ?? Update
5. ????
	@serverindex	char(2)			: ???
	@idQuizEvent	int				: ????? ??
	@nChannel		int				: ??? ????
	@nWinnerCount	int				: ??? ?
	@nQuizCount		int				: ??? ? ?? ?

6. ??? 							: ??
7. ?? ??
    2009. 09.09 / ??? / ?? ??
8. ?? ?? ??
    EXEC usp_QuizLog_Insert 1, '01', 6, 1
    EXEC usp_QuizLog_Update 1, '01', 6, 500, 5
9. ?? ? ident ? ???
	select * from tblQuizLog
	delete tblQuizLog
	DBCC checkident(tblQuizLog ,reseed, 0)
============================================================*/


CREATE proc [dbo].[usp_QuizLog_Update]
	@idQuizEvent	int,
	@serverindex	char(2),
	@nChannel		int,
	@nWinnerCount	int,
	@nQuizCount		int
AS
set nocount on

/*
declare @q1 nvarchar(4000), @q2 nvarchar(4000)

set @q1 = '
	if exists (select * from LOGGIN_[&serverindex&]_DBF.dbo.tblQuizLog where serverindex = @serverindex and m_nChannel = @nChannel and m_idQuizEvent = @idQuizEvent and End_Time is NULL)
		begin
			update LOGGIN_[&serverindex&]_DBF.dbo.tblQuizLog
			set End_Time = getdate(), m_nWinnerCount = @nWinnerCount, m_nQuizCount = @nQuizCount
			where serverindex = @serverindex and m_nChannel = @nChannel and m_idQuizEvent = @idQuizEvent and End_Time is NULL
		end
	else
		begin
			update LOG_[&serverindex&]_DBF.dbo.tblQuizLog
			set End_Time = getdate(), m_nWinnerCount = @nWinnerCount, m_nQuizCount = @nQuizCount
			where serverindex = @serverindex and m_nChannel = @nChannel and m_idQuizEvent = @idQuizEvent and End_Time is NULL
		end '
set @q2 = replace(@q1, '[&serverindex&]', @serverindex)

exec sp_executesql @q2, N'@serverindex char(2), @idQuizEvent int, @nChannel int, @nWinnerCount int, @nQuizCount int', @serverindex = @serverindex, @idQuizEvent = @idQuizEvent, @nChannel = @nChannel, @nWinnerCount = @nWinnerCount, @nQuizCount = @nQuizCount
*/

	if exists (select * from tblQuizLog (nolock) where serverindex = @serverindex and m_nChannel = @nChannel and m_idQuizEvent = @idQuizEvent and End_Time is NULL)
		begin
			update tblQuizLog
			set End_Time = getdate(), m_nWinnerCount = @nWinnerCount, m_nQuizCount = @nQuizCount
			where serverindex = @serverindex and m_nChannel = @nChannel and m_idQuizEvent = @idQuizEvent and End_Time is NULL
		end

RETURN
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[usp_QuizLog_Insert]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
/*============================================================
1. ??? : ???
2. ??? : 2009.10.09
3. ???? ? : usp_QuizLog_Insert
4. ???? ?? : ?? ??? ?? ?? ?? Insert
5. ????
	@serverindex	char(2)				: ???
	@idQuizEvent	int				: ????? ??
	@nChannel	int				: ??? ????
	@nQuizType	int				: ????
6. ??? 						: ??
7. ?? ??
    2009. 09.09 / ??? / ?? ??
8. ?? ?? ??
    EXEC usp_QuizLog_Insert '01', '1', 1, 1
9. ?? ? ident ? ???
	select * from tblQuizLog
	delete tblQuizLog
	DBCC checkident(tblQuizLog ,reseed, 0)
============================================================*/


CREATE proc [dbo].[usp_QuizLog_Insert]
	@idQuizEvent	int,
	@serverindex	char(2),
	@nChannel	int,
	@nQuizType	int
AS
set nocount on

/*
	declare @q1 nvarchar(4000), @q2 nvarchar(4000)

	set @q1 = '
			INSERT INTO LOGGING_[&serverindex&]_DBF.dbo.tblQuizLog(m_idQuizEvent, serverindex, m_nChannel, m_nQuizType)
			select @idQuizEvent, @serverindex, @nChannel, @nQuizType'
	set @q2 = replace(@q1, '[&serverindex&]', @serverindex)

	exec sp_executesql @q2, N'@serverindex char(2), @idQuizEvent int, @nChannel int, @nQuizType int ', @serverindex = @serverindex, @idQuizEvent = @idQuizEvent, @nChannel = @nChannel, @nQuizType = @nQuizType

*/

	INSERT INTO tblQuizLog(m_idQuizEvent, serverindex, m_nChannel, m_nQuizType)
	select @idQuizEvent, @serverindex, @nChannel, @nQuizType

RETURN
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[usp_QuizID_Select]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE PROCEDURE [dbo].[usp_QuizID_Select] 
	@serverindex char(2)

as 
set nocount on

	declare @m_idQuizEvent int
	
	select @m_idQuizEvent = isnull(max(m_idQuizEvent),0) from dbo.tblQuizLog (nolock)
	where serverindex = @serverindex 

	select QuizID = @m_idQuizEvent
GO
/****** Object:  StoredProcedure [dbo].[usp_QuizAnswerLog_Insert]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
/*============================================================
1. ??? : ???
2. ??? : 2009.10.12
3. ???? ? : usp_QuizAnswerLog_Insert
4. ???? ?? : ?? ??? ?? ?? ?? Insert
5. ????
	@m_idQuizEvent	int					????? ??
	@m_idPlayer		char (7)			???
	@serverindex	char (2)			???? ???
	@m_nChannel		int					??? ????
	@m_nQuizNum		int					?? ??
	@m_nSelect		int					??? ??? ??? ??
	@m_nAnswer		int					??? ??

6. ??? 						: ??
7. ?? ??
    2009. 09.12 / ??? / ?? ??
8. ?? ?? ??
    EXEC usp_QuizAnswerLog_Insert '1', '0000002', '01', 1, 2, 2, 2
9. ?? ? ident ? ???
	select * from tblQuizAnswerLog
	delete tblQuizAnswerLog
	DBCC checkident(tblQuizAnswerLog ,reseed, 0)
============================================================*/


CREATE proc [dbo].[usp_QuizAnswerLog_Insert]
	@m_idQuizEvent	int,
	@m_idPlayer		char (7),
	@serverindex	char (2),
	@m_nChannel		int,
	@m_nQuizNum		int,
	@m_nSelect		int,
	@m_nAnswer		int

AS
set nocount on

/*
	declare @q1 nvarchar(4000), @q2 nvarchar(4000)

	set @q1 = '
			INSERT INTO LOG_&serverindex&_DBF.dbo.tblQuizAnswerLog(m_idQuizEvent, m_idPlayer, serverindex, m_nChannel, m_nQuizNum, m_nSelect, m_nAnswer)
			select @m_idQuizEvent, @m_idPlayer, @serverindex, @m_nChannel, @m_nQuizNum, @m_nSelect, @m_nAnswer'
	set @q2 = replace(@q1, '&serverindex&', @serverindex)

	exec sp_executesql @q2, N'@serverindex char(2), @m_idQuizEvent int, @m_idPlayer char(7), @m_nChannel int, @m_nQuizNum int, @m_nSelect int, @m_nAnswer int', @serverindex = @serverindex, @m_idQuizEvent = @m_idQuizEvent, @m_idPlayer = @m_idPlayer, @m_nChannel = @m_nChannel, @m_nQuizNum = @m_nQuizNum, @m_nSelect = @m_nSelect, @m_nAnswer = @m_nAnswer
*/


	insert into tblQuizAnswerLog(m_idQuizEvent, m_idPlayer, serverindex, m_nChannel, m_nQuizNum, m_nSelect, m_nAnswer)
	select @m_idQuizEvent, @m_idPlayer, @serverindex, @m_nChannel, @m_nQuizNum, @m_nSelect, @m_nAnswer


RETURN
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[usp_CampusPointLog_Insert]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
/****** Object:  Stored Procedure dbo.usp_CampusPointLog_Insert    Script Date: 2009-12-01 ?? 3:04:25 ******/

/*============================================================
1. ??? : ???
2. ??? : 2009.11.24
3. ???? ? : usp_CampusPointLog_Insert
4. ???? ?? : ?? ???? ?? ??
5. ????
	@m_idPlayer		char(7)		: ???? ID
	@serverindex	char(2)		: ???
	@chState		char(1)		: ??? (Q: ???, P: ????)
	@nPrevPoint		int			: ?? ? ?? ???
	@nCurrPoint		int			: ?? ? ?? ???(?????)
6. ??? 						: ??
7. ?? ??
8. ?? ?? ??
    EXEC usp_CampusPointLog_Insert '0000001', '01', 'Q', 0, 10 
9. ?? ? ident ? ???
	select * from tblCampus_PointLog
	delete tblCampus_PointLog
	DBCC checkident(tblCampus_PointLog ,reseed, 0)
============================================================*/


CREATE proc [dbo].[usp_CampusPointLog_Insert]
	@m_idPlayer	char(7),
	@serverindex	char(2),
	@chState	char(1),
	@nPrevPoint	int,
	@nCurrPoint	int
AS
set nocount on

/*
	declare @q1 nvarchar(4000), @q2 nvarchar(4000)

	set @q1 = '
			INSERT INTO LOGGING_[&serverindex&]_DBF.dbo.tblCampus_PointLog(m_idPlayer, serverindex, chState, nPrevPoint, nCurrPoint)
			select @m_idPlayer, @serverindex, @chState, @nPrevPoint, @nCurrPoint'
	set @q2 = replace(@q1, '[&serverindex&]', @serverindex)

	exec sp_executesql @q2, N'@m_idPlayer char(7), @serverindex char(2), @chState char(1), @nPrevPoint int, @nCurrPoint int', @m_idPlayer = @m_idPlayer, @serverindex = @serverindex, @chState = @chState, @nPrevPoint = @nPrevPoint, @nCurrPoint = @nCurrPoint

*/

	INSERT INTO tblCampus_PointLog(m_idPlayer, serverindex, chState, nPrevPoint, nCurrPoint)
	select @m_idPlayer, @serverindex, @chState, @nPrevPoint, @nCurrPoint

RETURN
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[usp_CampusLog_Insert]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
/****** Object:  Stored Procedure dbo.usp_CampusLog_Insert    Script Date: 2009-12-01 ?? 3:04:25 ******/  
  
/*============================================================  
1. ??? : ???  
2. ??? : 2009.11.24  
3. ???? ? : usp_CampusLog_Insert  
4. ???? ?? : ?? ?? ??? ?? ??  
5. ????  
 @m_idMaster  char(7)    : ?? ID  
 @serverindex char(2)    : ???  
 @idCampus  int     : ?? ID  
 @m_idPupil  char(7)    : ??? ID  
 @chState  char(1)    : ??? (T: ??, F: ??)  
6. ???       : ??  
7. ?? ??  
8. ?? ?? ??  
    EXEC usp_CampusLog_Insert '0000005', '01', 1, '0000006', 'T'   
9. ?? ? ident ? ???  
 select * from tblCampusLog  
 delete tblCampusLog  
 DBCC checkident(tblCampusLog ,reseed, 0)  
============================================================*/  
  
  
CREATE proc [dbo].[usp_CampusLog_Insert]  
 @m_idMaster  char(7),  
 @serverindex char(2),    
 @idCampus  int,   
 @m_idPupil  char(7),  
 @chState  char(1)  
AS  
set nocount on  
  
/*  
 declare @q1 nvarchar(4000), @q2 nvarchar(4000)  
  
 set @q1 = '  
   INSERT INTO LOGGING_[&serverindex&]_DBF.dbo.tblCampusLog(m_idMaster, serverindex, m_idPupil, idCampus, chState)  
   select @m_idMaster, @serverindex, @idCampus, @m_idPupil, @chState'  
 set @q2 = replace(@q1, '[&serverindex&]', @serverindex)  
  
 exec sp_executesql @q2, N'@serverindex char(2), @m_idMaster char(7), @m_idPupil char(7), @idCampus int, @chState char(1)', @serverindex = @serverindex, @m_idMaster = @m_idMaster, @idCampus = @idCampus, @m_idPupil = @m_idPupil, @chState = @chState  
  
*/  
  
 INSERT INTO tblCampusLog(m_idMaster, serverindex, idCampus, m_idPupil, chState)  
 select @m_idMaster, @serverindex, @idCampus, @m_idPupil, @chState  
  
RETURN  
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[LOG_STR]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE PROC [dbo].[LOG_STR]
	@iGu 								CHAR(2),
	@im_idPlayer 				CHAR(7),
	@iserverindex				CHAR(2),
	--1:LOG_LEVELUP_TBL
	@im_nExp1					BIGINT 					= 0,
	@im_nLevel					INT 							= 0,
	@im_nJob						INT 							= 0,
	@im_nJobLv					INT 							= 0,
	@im_nFlightLv				INT 							= 0,
	@im_nStr						INT 							= 0,
	@im_nDex						INT 							= 0,
	@im_nInt 						INT 							= 0,
	@im_nSta						INT 							= 0,
	@im_nRemainGP			INT 							= 0,
	@im_nRemainLP			INT 							= 0,
	@iState							CHAR(1)					= '',
	--2:LOG_DEATH_TBL
	@idwWorldID					INT 							= 0,
	@ikilled_m_szName		VARCHAR(32) 		= '',
	@im_vPos_x					REAL 						= 0,
	@im_vPos_y					REAL 						= 0,
	@im_vPos_z					REAL						= 0,
	@iattackPower				INT 							= 0,
	@imax_HP						INT 							= 0,
	--3:LOG_ITEM_TBL
	@im_GetszName			VARCHAR(32) 		= '',
	@im_dwGold					INT 							= 0,
	@im_nRemainGold		INT 							= 0,
	@iItem_UniqueNo			INT 							= 0,
	@iItem_Name					VARCHAR(32) 		= '',
	@iItem_durability			INT 							= 0,
	@iItem_count					INT 							= 0,
	--4:LOG_UNIQUE_TBL
	@iItem_AddLv 				INT 							= 0,
	--5:LOG_LOGIN_TBL
	@iStart_Time					CHAR(14) 				= '',
	@iTotalPlayTime			INT 							= 0,	
	@iremoteIP						VARCHAR(16) 		= '',
	--6:LOG_QUEST_TBL
	@iQuest_Index				INT 							= 0,
	--8:LOG_SVRDOWN_TBL
	--9:LOG_USER_CNT_TBL
	--A:LOG_PVP_TBL
	@ikilled_m_idPlayer   	CHAR(7)					=''
	--B:LOG_PK_TBL


/*******************************************************
	Gu ??
   L1 : ?? ???
   L2 : ?? ??
   L3 : ?? ???
   L4 : ?? ???
   L5 : ?? ??
   L6 : ?? ??? ??
   L7 : ?? ??? ??
   L8 : ?? ????
   L9 : ?? ????

*******************************************************/
AS
set nocount on
/***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************



	LOG ?? ????
	??? : ???
	??? : 2003.10.17 



***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************/

DECLARE @os_date CHAR(14)
  SELECT @os_date = CONVERT(CHAR(8),GETDATE(),112) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,GETDATE())),2)

IF @iGu = 'L1'
	BEGIN
			/*************************************************************
			
				?? ???
				@iGu = 'L1'
			
			*************************************************************/
			

			
			INSERT LOG_LEVELUP_TBL
				(
					m_idPlayer,
					serverindex,
					m_nExp1,
					m_nLevel,
					m_nJob,
					m_nJobLv,
					m_nFlightLv,
					m_nStr,
					m_nDex,
					m_nInt,
					m_nSta,
					m_nRemainGP,
					m_nRemainLP,
					m_dwGold,
					TotalPlayTime,
					State,
					s_date
				)
			VALUES
				(
					@im_idPlayer,
					@iserverindex,
					@im_nExp1,
					@im_nLevel,
					@im_nJob,
					@im_nJobLv,
					@im_nFlightLv,
					@im_nStr,
					@im_nDex,
					@im_nInt,
					@im_nSta,
					@im_nRemainGP,
					@im_nRemainLP,
					@iattackPower,	
					@imax_HP,
					@iState,
					@os_date

			)
			RETURN
	END

/*
  	?? ???
	 ex ) 
   	LOG_STR 'L1', @im_idPlayer,@iserverindex,@im_nExp1,@im_nLevel,@im_nJob,@im_nJobLv,@im_nFlightLv,
							  @im_nStr,@im_nDex,@im_nInt,@im_nSta,@im_nRemainGP,@im_nRemainLP,@iState,
							  0,'',0,0,0,	@iattackPower	(m_dwGold),	@imax_HP			(TotalPlayTime)

   	LOG_STR 'L1', '000001','01',0,1,0,1,1,
							  15,15,15,15,0,0,'0'
							  0,'',0,0,0,0,0
*/
ELSE
IF @iGu = 'L2'
	BEGIN
			/*************************************************************
			
				?? ??
				@iGu = 'L2'
			
			*************************************************************/
			INSERT  LOG_DEATH_TBL 
				(
					m_idPlayer,
					serverindex,
					dwWorldID,		
					killed_m_szName,
					m_vPos_x,
					m_vPos_y,
					m_vPos_z,
					m_nLevel,
					attackPower,
					max_HP,
					s_date
				)
			VALUES 
				(
					@im_idPlayer,
					@iserverindex,
					@idwWorldID,		
					@ikilled_m_szName,
					@im_vPos_x,
					@im_vPos_y,
					@im_vPos_z,
					@im_nLevel,
					@iattackPower,
					@imax_HP,
					@os_date
				)
			RETURN
	END
/*
  	?? ??
	 ex ) 
   	LOG_STR 'L2', @im_idPlayer,@iserverindex,0,@im_nLevel,0,0,0,
							  0,0,0,0,0,0,'',
							  @idwWorldID,@ikilled_m_szName,@im_vPos_x,@im_vPos_y,@im_vPos_z,@iattackPower,@imax_HP

   	LOG_STR 'L2', '000001','01',0,10,0,0,0,
							  0,0,0,0,0,0,'0'
							  1,'???',0.0,0.0,0.0,1,1	
*/

ELSE
IF @iGu = 'L3'
	BEGIN
			/*************************************************************
			
				?? ???
				@iGu = 'L3'
			
			*************************************************************/
		IF @iState = 'E'
			BEGIN
					INSERT  LOG_ITEM_EVENT_TBL 
						(
							m_szName,
							serverindex,
							m_GetszName,
							dwWorldID,
							m_dwGold,
							m_nRemainGold,
							Item_UniqueNo,
							Item_Name,
							Item_durability,
							m_nAbilityOption,
							m_GetdwGold,
							Item_count,
							State,
							s_date
						)
					VALUES 
						(
							@ikilled_m_szName,
							@iserverindex,
							@im_GetszName,
							@idwWorldID,
							@im_dwGold,
							@im_nRemainGold,
							@iItem_UniqueNo,
							@iItem_Name,
							@iItem_durability,
							@iItem_AddLv ,
							@im_nExp1,
							@iItem_count,
							@iState,
							@os_date
						)
			END
		ELSE
		IF @iState in ('1','2','3','4','5','6','7','8','9','0')
			BEGIN
					INSERT  LOG_BILLING_ITEM_TBL 
						(
							m_szName,
							serverindex,
							m_GetszName,
							dwWorldID,
							m_dwGold,
							m_nRemainGold,
							Item_UniqueNo,
							Item_Name,
							Item_durability,
							m_nAbilityOption,
							m_GetdwGold,
							Item_count,
							State,
							s_date
						)
					VALUES 
						(
							@ikilled_m_szName,
							@iserverindex,
							@im_GetszName,
							@idwWorldID,
							@im_dwGold,
							@im_nRemainGold,
							@iItem_UniqueNo,
							@iItem_Name,
							@iItem_durability,
							@iItem_AddLv ,
							@im_nExp1,
							@iItem_count,
							@iState,
							@os_date
						)
			END
		ELSE
			BEGIN
					INSERT  LOG_ITEM_TBL 
						(
							m_szName,
							serverindex,
							m_GetszName,
							dwWorldID,
							m_dwGold,
							m_nRemainGold,
							Item_UniqueNo,
							Item_Name,
							Item_durability,
							m_nAbilityOption,
							m_GetdwGold,
							Item_count,
							State,
							s_date
						)
					VALUES 
						(
							@ikilled_m_szName,
							@iserverindex,
							@im_GetszName,
							@idwWorldID,
							@im_dwGold,
							@im_nRemainGold,
							@iItem_UniqueNo,
							@iItem_Name,
							@iItem_durability,
							@iItem_AddLv ,
							@im_nExp1,
							@iItem_count,
							@iState,
							@os_date
						)					
			END

			RETURN
	END

/*
  	?? ???
	 ex ) 
   	LOG_STR 'L3', @im_idPlayer,@iserverindex,0,0,0,0,0,
							  0,0,0,0,0,0,@iState,
							    @idwWorldID,@ikilled_m_szName(m_szName),0,0,0,0,0,
							  @im_GetszName,@im_dwGold,@im_nRemainGold,@iItem_UniqueNo,@iItem_Name,@iItem_durability,@iItem_count

   	LOG_STR 'L3', '000001','01',0,0,0,0,0,
							  0,0,0,0,0,0,'0'
							  0,'????',0,0,0,0,0,
							  '???',100,100,1,'????',1,1
*/
ELSE
IF @iGu = 'L4'
	BEGIN
			/*************************************************************
			
				?? ???
				@iGu = 'L4'
			
			*************************************************************/
			INSERT  LOG_UNIQUE_TBL 
				(
					m_idPlayer,
					serverindex,
					dwWorldID,
					m_vPos_x,
					m_vPos_y,
					m_vPos_z,
					Item_Name,
					Item_AddLv,
					s_date
				)
			VALUES 
				(
					@im_idPlayer,
					@iserverindex,
					@idwWorldID,
					@im_vPos_x,
					@im_vPos_y,
					@im_vPos_z,
					@iItem_Name,
					@iItem_AddLv,
					@os_date
				)
			RETURN
	END

/*
  	?? ???
	 ex ) 
   	LOG_STR 'L4', @im_idPlayer,@iserverindex,0,0,0,0,0,
								  0,0,0,0,0,0,'0',
								 @idwWorldID,'',@im_vPos_x,@im_vPos_y,@im_vPos_z,0,0,
								 '',0,0,0,@iItem_Name,0,0
								  @iItem_AddLv

   	LOG_STR 'L4', '000001','01',0,0,0,0,0,
							  	0,0,0,0,0,0,'0'
							  	0,'',0,0,0,0,0,
							  	'',0,0,0,'',0,0,
								10
*/

ELSE
IF @iGu = 'L5'
	BEGIN
			/*************************************************************
			
				?? ?? 
				@iGu = 'L5'
			
			*************************************************************/
			INSERT  LOG_LOGIN_TBL 
				(
					m_idPlayer,
					serverindex,
					dwWorldID,
					Start_Time,
					End_Time,
					TotalPlayTime,
					m_dwGold,
					remoteIP
				)
			VALUES 
				(
					@im_idPlayer,
					@iserverindex,
					@idwWorldID,
					@iStart_Time,					
					@os_date, 

					@iTotalPlayTime,
					@im_dwGold,
					@iremoteIP
				)
			RETURN
	END
/*
  	?? ??
	 ex ) 
   	LOG_STR 'L5', @im_idPlayer,@iserverindex,0,0,0,0,0,
								  0,0,0,0,0,0,'',
								  @idwWorldID,'',0,0,0,0,0,
								  '',@im_dwGold,0,0,'',0,0,
								0,
								@iStart_Time,@iTotalPlayTime,@iremoteIP

   	LOG_STR 'L5', '000001','01',0,0,0,0,0,
							  	0,0,0,0,0,0,'0'
							  	0,'',0,0,0,0,0,
							  	'',10000,0,0,'',0,0,
								0,
								'20030930123123',100,'61.33.151.12'

*/

ELSE
IF @iGu = 'L6'
	BEGIN
			/*************************************************************
			
				?? ??? ??
				@iGu = 'L6'
			
			*************************************************************/
			INSERT  LOG_QUEST_TBL 
				(
					m_idPlayer,
					serverindex,
					Quest_Index,
					State,
					Start_Time,
					End_Time
				)
			VALUES 
				(
					@im_idPlayer,
					@iserverindex,
					@iQuest_Index,
					@iState,
					@os_date,
					@iStart_Time  -- End_Time ?? 
				)
			RETURN
	END

/*
  	?? ??? ??
	 ex ) 
   	LOG_STR 'L6', @im_idPlayer,@iserverindex,0,0,0,0,0,
								  0,0,0,0,0,0,@iState,
								  0,'',0,0,0,0,0,
								  '',0,0,0,'',0,0,
								0,
								@iStart_Time,	0,'',
								@iQuest_Index

   	LOG_STR 'L6', '000001','01',0,0,0,0,0,
							  	0,0,0,0,0,0,'0'
							  	0,'',0,0,0,0,0,
							  	'',0,0,0,'',0,0,
								0,
								'20030930123123',0,'0',
								1

*/

ELSE
IF @iGu = 'L7'
	BEGIN
			/*************************************************************
			
				?? ??? ??
				@iGu = 'L7'
			
			*************************************************************/
			UPDATE  LOG_QUEST_TBL 
					SET State = 'Q',
							End_Time = @os_date
			 WHERE 	m_idPlayer = @im_idPlayer
				   AND	serverindex = @iserverindex
				   AND	Quest_Index = @iQuest_Index
			RETURN
	END
/*
  	?? ??? ??
	 ex ) 
   	LOG_STR 'L7', @im_idPlayer,@iserverindex,0,0,0,0,0,
								  0,0,0,0,0,0,'',
								  0,'',0,0,0,0,0,
								  '',0,0,0,'',0,0,
								0,
								'',	0,'',
								@iQuest_Index

   	LOG_STR 'L7', '000001','01',0,0,0,0,0,
							  	0,0,0,0,0,0,''
							  	0,'',0,0,0,0,0,
							  	'',0,0,0,'',0,0,
								0,
								'',0,'0',
								1
*/

ELSE
IF @iGu = 'L8'
	BEGIN
			/*************************************************************
			
				?? ????
				@iGu = 'L8'
			
			*************************************************************/
			INSERT  LOG_SVRDOWN_TBL 
				(
					serverindex,
					Start_Time,
					End_Time
				)
			VALUES 
				(
					@iserverindex,
					@iStart_Time,

					@os_date

				)
			RETURN
	END

/*
  	?? ????
	 ex ) 
   	LOG_STR 'L8', '',@iserverindex,0,0,0,0,0,
								  0,0,0,0,0,0,'',
								  0,'',0,0,0,0,0,
								  '',0,0,0,'',0,0,
								0,
								@iStart_Time

   	LOG_STR 'L8', ''','01',0,0,0,0,0,
							  	0,0,0,0,0,0,''
							  	0,'',0,0,0,0,0,
							  	'',0,0,0,'',0,0,
								0,
								'20030923122312'
*/

ELSE
IF @iGu = 'L9'
	BEGIN
			/*************************************************************
			
				?? ?? ??
				@iGu = 'L9'
			
			*************************************************************/
			INSERT  LOG_USER_CNT_TBL 
				(
					serverindex,
					s_date,
					number
				)
			VALUES 
				(
					@iserverindex,
					@os_date,
					@im_nExp1

				)
			RETURN
	END

/*
  	?? ?? ??
	 ex ) 
   	LOG_STR 'L9','',@iserverindex,@im_nExp1 --(number)

   	LOG_STR 'L9','',@iserverindex,234
*/


ELSE
IF @iGu = 'LA'
	BEGIN
			/*************************************************************
			
				?? PVP
				@iGu = 'LA'
			
			*************************************************************/
			INSERT  LOG_PK_PVP_TBL 
				(
					m_idPlayer,
					serverindex,
					m_nLevel,
					m_vPos_x,
					m_vPos_z,
					killed_m_idPlayer,
					killed_m_nLevel,
					m_GetPoint,
					m_nSlaughter,
					m_nFame,
					killed_m_nSlaughter,
					killed_m_nFame,
					m_KillNum,
					State,
					s_date
				)
			VALUES 
				(
					@im_idPlayer,
					@iserverindex,
					@im_nLevel,
					@im_vPos_x,
					@im_vPos_z,
					@ikilled_m_idPlayer,

					@im_nExp1, 	--killed_m_nLevel,
					@im_nJob, 	--m_GetPoint,
					@im_nJobLv, 	--m_nSlaughter,
					@im_nStr, --m_nFame,
					@im_nDex, --killed_m_nSlaughter,
					@im_nInt, --killed_m_nFame,
					@im_nFlightLv, -- m_KillNum,
					@iState, --State,
					@os_date
				)
			RETURN
	END

/*
  	?? PK, PVP
	 ex ) 
   	LOG_STR 'LA', @im_idPlayer,@iserverindex,@im_nExp1(killed_m_nLevel),@im_nLevel,@im_nJob(m_GetnSlaughter),@im_nJobLv(m_nSlaughter),@im_nFlightLv(m_KillNum),
							   @im_nStr(m_nFame),@im_nDex(killed_m_nSlaughter),@im_nInt(killed_m_nFame),0,0,0,'@iState',
							  0,'',@im_vPos_x,0,@im_vPos_z,0,0,
							  '',0,0,0,'',0,0,
							  0,
							  '',0,'',0,@ikilled_m_idPlayer


   	LOG_STR 'LA', '000001','01',15,20,10,100,200,
							   300,400,500,0,0,0,'K',
							  0,'',0.0,0,0.0,0,0,
							  '',0,0,0,'',0,0,
							  0,
							  '',0,'',0,'000002'
*/

ELSE
IF @iGu = 'LC'
	BEGIN
			INSERT  LOG_ITEM_SEND_TBL
				(
					m_idPlayer,
					serverindex,
					m_nNo,
					m_szItemName,
					m_nItemNum,
					s_date,
					m_bItemResist,
					m_nResistAbilityOption
				)
			VALUES 
				(
					@im_idPlayer,
					@iserverindex,
					@im_nExp1,
					@iItem_Name,
					@iItem_count,
					@os_date,
					@im_nStr, --m_bItemResist
					@im_nDex -- m_nResistAbilityOption
				)
			RETURN
	END

/*
	 ??? ?? ??

   	LOG_STR 'LC', @im_idPlayer,@iserverindex,@im_nExp1(m_nNo),0,0,0,0,
							   @im_nStr(m_bItemResist),@im_nDex(m_nResistAbilityOption),0,0,0,0,'',
							  0,'',0,0,0,0,0,
							  '',0,0,0,@iItem_Name,0,@iItem_count

   	LOG_STR 'LC', '000001','01',1,0,0,0,0,
							   0,0,0,0,0,0,'',
							  0,'',0,0,0,0,0,
							  '',0,0,0,'????',0,1



*/

ELSE
IF @iGu = 'LD'
	BEGIN
			INSERT  LOG_ITEM_REMOVE_TBL
				(
					m_idPlayer,
					serverindex,
					m_nNo,
					m_szItemName,
					m_nItemNum,
					s_date,
					m_bItemResist,
					m_nResistAbilityOption
				)
			VALUES 
				(
					@im_idPlayer,
					@iserverindex,
					@im_nExp1,
					@iItem_Name,
					@iItem_count,
					@os_date,
					@im_nStr, --m_bItemResist
					@im_nDex -- m_nResistAbilityOption
				)
			RETURN
	END

/*


	 ??? ?? ??

   	LOG_STR 'LD', @im_idPlayer,@iserverindex,@im_nExp1(m_nNo),0,0,0,0,
							   @im_nStr(m_bItemResist),@im_nDex(m_nResistAbilityOption),0,0,0,0,'',
							  0,'',0,0,0,0,0,
							  '',0,0,0,@iItem_Name,0,@iItem_count

   	LOG_STR 'LD', '000001','01',1,0,0,0,0,
							   0,0,0,0,0,0,'',
							  0,'',0,0,0,0,0,
							  '',0,0,0,'????',0,1
*/

ELSE
IF @iGu = 'LE'
	BEGIN
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nExp1,
					@im_nLevel,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nJob,
					@im_nJobLv,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nFlightLv,
					@im_nStr,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nDex,
					@im_nInt,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nSta,
					@im_nRemainGP,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nRemainLP,
					@idwWorldID,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@iattackPower,
					@imax_HP,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_dwGold,
					@im_nRemainGold,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@iItem_UniqueNo,
					@iItem_durability,
					@os_date
				)
			INSERT  LOG_RESPAWN_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@iItem_count,
					@iItem_AddLv,
					@os_date
				)
			RETURN
	END

/*
	 ??? ??

   	LOG_STR 'LE', 0,0,@im_nExp1,@im_nLevel,@im_nJob,@im_nJobLv,@im_nFlightLv,
							   @im_nStr,@im_nDex,@im_nInt,@im_nSta,@im_nRemainGP,@im_nRemainLP,'',
							  @idwWorldID,'',0,0,0,@iattackPower,@imax_HP,
							  '',@im_dwGold,@im_nRemainGold,@iItem_UniqueNo,'',@iItem_durability,@iItem_count,@iItem_AddLv

   	LOG_STR 'LE', '','',1,1,1,1,1,
							   1,1,1,1,1,1,'',
							  1,'',0,0,0,1,1,
							  '',1,1,1,'',1,1,1
*/

ELSE
IF @iGu = 'LF'
	BEGIN
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nExp1,
					@im_nLevel,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nJob,
					@im_nJobLv,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nFlightLv,
					@im_nStr,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nDex,
					@im_nInt,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nSta,
					@im_nRemainGP,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_nRemainLP,
					@idwWorldID,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@iattackPower,
					@imax_HP,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@im_dwGold,
					@im_nRemainGold,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@iItem_UniqueNo,
					@iItem_durability,
					@os_date
				)
			INSERT  LOG_SKILL_FREQUENCY_TBL
				(
					m_nid,
					m_nFrequency,
					s_date
				)
			VALUES 
				(
					@iItem_count,
					@iItem_AddLv,
					@os_date
				)
			RETURN
	END

/*
	 ???? ??

   	LOG_STR 'LF', 0,0,@im_nExp1,@im_nLevel,@im_nJob,@im_nJobLv,@im_nFlightLv,
							   @im_nStr,@im_nDex,@im_nInt,@im_nSta,@im_nRemainGP,@im_nRemainLP,'',
							  @idwWorldID,'',0,0,0,@iattackPower,@imax_HP,
							  '',@im_dwGold,@im_nRemainGold,@iItem_UniqueNo,'',@iItem_durability,@iItem_count,@iItem_AddLv

   	LOG_STR 'LF', '','',1,1,1,1,1,
							   1,1,1,1,1,1,'',
							  1,'',0,0,0,1,1,
							  '',1,1,1,'',1,1,1
*/

set nocount off
GO
/****** Object:  StoredProcedure [dbo].[LOG_GUILD_STR]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE    PROC [dbo].[LOG_GUILD_STR]
@iGu CHAR(2)  = 'L1',
@im_idGuild CHAR(6)  = '000001',
@im_idPlayer CHAR(7)  = '0000001',
@iserverindex CHAR(2)  = '01',
@im_nGuildGold INT = 0,
@im_nLevel INT = 0,
@im_GuildLv INT = 0,
@iGuildPoint INT = 0,
@iDo_m_idPlayer CHAR(7)  = '',
@iState CHAR(1)  = '',
@im_Item INT = 0,
@im_GuildBank TEXT = '',
@im_nAbilityOption INT = 0,
@iItem_count INT = 0,
@iItem_UniqueNo INT = 0,
@is_date char(14) = ''
AS
set nocount on

DECLARE @os_date CHAR(14)
  SELECT @os_date = CONVERT(CHAR(8),GETDATE(),112) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,GETDATE())),2)

IF @iGu = 'L1'
	BEGIN
		INSERT LOG_GUILD_TBL
			(m_idGuild,m_idPlayer,serverindex,Do_m_idPlayer,State,s_date)
		VALUES
			(@im_idGuild,@im_idPlayer,@iserverindex,@iDo_m_idPlayer,@iState,@os_date)
	RETURN
	END

/*
  	?? ??/?? ??
	 ex ) 
   	LOG_GUILD_STR 'L1', @im_idGuild,@im_idPlayer,@iserverindex,@im_nGuildGold,@im_nLevel,@im_GuildLv,@iGuildPoint,@iDo_m_idPlayer,@iState
   	LOG_GUILD_STR 'L1', '000001', '000001','01',0,0,0,0,'000002','J'

	@iState : ?? J ?? L ?? R

*/
ELSE
IF  @iGu = 'L2'
	BEGIN
		INSERT LOG_GUILD_BANK_TBL
			(m_idGuild,m_idPlayer,serverindex,m_nGuildGold,m_GuildBank,State,m_Item,m_nAbilityOption,Item_count ,Item_UniqueNo,s_date)
		VALUES
			(@im_idGuild,@im_idPlayer,@iserverindex,@im_nGuildGold,@im_GuildBank,@iState,@im_Item,@im_nAbilityOption,@iItem_count ,@iItem_UniqueNo,@os_date)
	RETURN
	END
/*
  	?? ?? ??
	 ex ) 
   	LOG_GUILD_STR 'L2', @im_idGuild,@im_idPlayer,@iserverindex,@im_nGuildGold,@im_nLevel,@im_GuildLv,@iGuildPoint,@iDo_m_idPlayer,@iState,@im_Item,@im_GuildBank,@im_nAbilityOption,@iItem_count ,@iItem_UniqueNo
   	LOG_GUILD_STR 'L2', '000001', '000001','01',0,0,0,0,'000002','A','9,9,9''$',0,0,0


	@iState : ?? A ?? D ??? I ??? O ??? L

*/
ELSE
IF  @iGu = 'L3'
	BEGIN
		INSERT LOG_GUILD_DISPERSION_TBL
			(m_idGuild,m_idPlayer,serverindex,State,s_date)
		VALUES
			(@im_idGuild,@im_idPlayer,@iserverindex,@iState,@os_date)
	RETURN
	END
/*
  	?? ?? ??
	 ex ) 
   	LOG_GUILD_STR 'L3', @im_idGuild,@im_idPlayer,@iserverindex,@im_nGuildGold,@im_nLevel,@im_GuildLv,@iGuildPoint,@iDo_m_idPlayer,@iState
   	LOG_GUILD_STR 'L3', '000001', '000001','01',0,0,0,0,'','S'

	@iState : ??? S ??? E

*/
ELSE
IF  @iGu = 'L4'
	BEGIN
		INSERT LOG_GUILD_SERVICE_TBL
			(m_idGuild,m_idPlayer,serverindex,m_nLevel,m_GuildLv,GuildPoint,Gold,State,s_date)
		VALUES
			(@im_idGuild,@im_idPlayer,@iserverindex,@im_nLevel,@im_GuildLv,@iGuildPoint,@im_nGuildGold,@iState,@os_date)
	RETURN
	END
/*
  	?? ?? ??
	 ex ) 
   	LOG_GUILD_STR 'L4', @im_idGuild,@im_idPlayer,@iserverindex,@im_nGuildGold,@im_nLevel,@im_GuildLv,@iGuildPoint,@iDo_m_idPlayer,@iState
   	LOG_GUILD_STR 'L4', '000001', '000001','01',15,3,4,0,'','G'

	@iState : G ??? P PXP??
*/
ELSE
IF  @iGu = 'L5'
	BEGIN
		INSERT LOG_GUILD_WAR_TBL
			(m_idGuild,serverindex,f_idGuild,m_idWar,m_nCurExp,m_nGetExp,m_nCurPenya,m_nGetPenya,State,s_date,e_date)
		VALUES
			(@im_idGuild,@iserverindex,@im_idPlayer,@im_Item,@im_nGuildGold,@im_nLevel,@im_GuildLv,@iGuildPoint,@iState,@is_date,@os_date)
	RETURN
	END
/*
SELECT * FROM  LOG_GUILD_WAR_TBL
   ??? ??
	 ex ) 
   	LOG_GUILD_STR 'L5', @im_idGuild,@im_idPlayer(f_idPlayer),@iserverindex,@im_nGuildGold(m_nCurExp),@im_nLevel(m_nGetExp),
											@im_GuildLv(m_nCurPenya),@iGuildPoint(m_nGetPenya),'',@iState,@im_Item(m_idWar),'',0,0,0,@is_date
   	LOG_GUILD_STR 'L5','000001', '000001','01',100,10,100,10,'','1',9,'',0,0,0,'20040717123012'

	@iState : 1 ? 2 ??? 3 ? 4 ???
*/
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[LOG_USER_CNT_STR]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE   PROC [dbo].[LOG_USER_CNT_STR]
@iserverindex  	CHAR(2),
@im_channel int,
@im_01 INT = 0,
@im_02 INT = 0,
@im_03 INT = 0,
@im_04 INT = 0,
@im_05 INT = 0,
@im_06 INT = 0,
@im_07 INT = 0,
@im_08 INT = 0,
@im_09 INT = 0,
@im_10 INT = 0,
@im_11 INT = 0,
@im_12 INT = 0,
@im_13 INT = 0,
@im_14 INT = 0,
@im_15 INT = 0,
@im_16 INT = 0,
@im_17 INT = 0,
@im_18 INT = 0,
@im_19 INT = 0,
@im_20 INT = 0
/***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************



	LOG_USER_CNT_STR ????
	??? : ???
	??? : 2003.12.19



***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************/
AS
set nocount on
DECLARE @os_date CHAR(14),@onumber INT

  SELECT @os_date = CONVERT(CHAR(8),GETDATE(),112) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,GETDATE())),2)

  SELECT @onumber = @im_01 + @im_02 + @im_03 + @im_04 + @im_05 
									 + @im_06 + @im_07 + @im_08 + @im_09 + @im_10 
									 + @im_11 + @im_12 + @im_13 + @im_14 + @im_15 
									 + @im_16 + @im_17 + @im_18 + @im_19 + @im_20

	INSERT LOG_USER_CNT_TBL
		(
			serverindex,
			s_date,
			number,
			m_channel,
			m_01,
			m_02,
			m_03,
			m_04,
			m_05,
			m_06,
			m_07,
			m_08,
			m_09,
			m_10,
			m_11,
			m_12,
			m_13,
			m_14,
			m_15,
			m_16,
			m_17,
			m_18,
			m_19,
			m_20
		)
	VALUES
		(
			@iserverindex,
			@os_date,
			@onumber,
			@im_channel,
			@im_01,
			@im_02,
			@im_03,
			@im_04,
			@im_05,
			@im_06,
			@im_07,
			@im_08,
			@im_09,
			@im_10,
			@im_11,
			@im_12,
			@im_13,
			@im_14,
			@im_15,
			@im_16,
			@im_17,
			@im_18,
			@im_19,
			@im_20
		)
RETURN
set nocount off
GO
/****** Object:  StoredProcedure [dbo].[LOG_ITEM_STR]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE proc [dbo].[LOG_ITEM_STR]
	@im_szName 				VARCHAR(32),
	@iserverindex				CHAR(2),
	@im_GetszName			VARCHAR(32) 		= '',
	@idwWorldID					INT 							= 0,
	@im_dwGold					INT 							= 0,
	@im_nRemainGold		INT 							= 0,
	@iItem_UniqueNo			INT 							= 0,
	@iItem_Name					VARCHAR(32) 		= '',
	@iItem_durability			INT 							= 0,
	@im_nAbilityOption 		INT 							= 0,	
	@Im_GetdwGold			INT 							= 0,	
	@iItem_count					INT 							= 0,
	@iState							CHAR(1)					= '',
	@im_nSlot0  					INT = 0,--: ?? ??? ???? ?????
	@im_nSlot1  					INT = 0,-- : ?? ??? ??? ?????
	@im_bItemResist   		INT = 0,-- : ?? (?> ?, ?, ??, ? )
	@im_nResistAbilityOption   INT = 0,--: m_bItemResist ???
	@im_bCharged   INT = 0,
	@im_dwKeepTime  INT = 0,
	@im_nRandomOptItemId  BIGINT = 0,
	@inPiercedSize  INT = 0,
	@iadwItemId0  INT = 0,
	@iadwItemId1  INT = 0,
	@iadwItemId2  INT = 0,
	@iadwItemId3  INT = 0,
	@iadwItemId4  INT = 0,
	@iMaxDurability INT = 0
,@inPetKind int = 0, @inPetLevel int = 0, @idwPetExp int = 0, @iwPetEnergy int = 0, @iwPetLife int = 0
,@inPetAL_D int = 0, @inPetAL_C int = 0, @inPetAL_B int = 0, @inPetAL_A int = 0, @inPetAL_S int = 0
------------ ver.12
, @iadwItemId5 int = 0, @iadwItemId6 int = 0,@iadwItemId7 int = 0, @iadwItemId8 int = 0, @iadwItemId9 int = 0
, @inUMPiercedSize int = 0, @iadwUMItemId0 int = 0, @iadwUMItemId1 int = 0, @iadwUMItemId2 int = 0, @iadwUMItemId3 int = 0, @iadwUMItemId4 int = 0

AS
set nocount on
/***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************



	LOG ?? ????
	??? : ???
	??? : 2003.10.17 



--20040908 ????
-- ALTER TABLE  LOG_ITEM_EVENT_TBL  ADD m_nSlot0  INT NULL, m_nSlot1 INT NULL, m_bItemResist  INT NULL, m_nResistAbilityOption  INT NULL
-- ALTER TABLE  LOG_BILLING_ITEM_TBL  ADD m_nSlot0  INT NULL, m_nSlot1 INT NULL, m_bItemResist  INT NULL, m_nResistAbilityOption  INT NULL
-- ALTER TABLE  LOG_ITEM_TBL  ADD m_nSlot0  INT NULL, m_nSlot1 INT NULL, m_bItemResist  INT NULL, m_nResistAbilityOption  INT NULL


***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************/

DECLARE @os_date CHAR(14)
  SELECT @os_date = CONVERT(CHAR(8),GETDATE(),112) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,GETDATE())),2)

	BEGIN
			/*************************************************************
			
				?? ???
				@iGu = 'L3'
			
			*************************************************************/
		IF @iState = 'E'
			BEGIN
					INSERT  LOG_ITEM_EVENT_TBL 
						(
							m_szName,
							serverindex,
							m_GetszName,
							dwWorldID,
							m_dwGold,
							m_nRemainGold,
							Item_UniqueNo,
							Item_Name,
							Item_durability,
							m_nAbilityOption,
							m_GetdwGold,
							Item_count,
							State,
							s_date,
							m_nSlot0,
							m_nSlot1,
							m_bItemResist ,
							m_nResistAbilityOption,
							m_bCharged,
							m_dwKeepTime,
							m_nRandomOptItemId,
							nPiercedSize,
							adwItemId0,
							adwItemId1,
							adwItemId2,
							adwItemId3,
							MaxDurability,
							adwItemId4,
							nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
							, adwItemId5, adwItemId6, adwItemId7, adwItemId8, adwItemId9
							, nUMPiercedSize, adwUMItemId0, adwUMItemId1, adwUMItemId2, adwUMItemId3, adwUMItemId4
						)
					VALUES 
						(
							@im_szName,
							@iserverindex,
							@im_GetszName,
							@idwWorldID,
							@im_dwGold,
							@im_nRemainGold,
							@iItem_UniqueNo,
							@iItem_Name,
							@iItem_durability,
							@im_nAbilityOption ,
							@Im_GetdwGold,
							@iItem_count,
							@iState,
							@os_date,
							@im_nSlot0,
							@im_nSlot1,
							@im_bItemResist ,
							@im_nResistAbilityOption,
							@im_bCharged,
							@im_dwKeepTime,
							@im_nRandomOptItemId,
							@inPiercedSize,
							@iadwItemId0,
							@iadwItemId1,
							@iadwItemId2,
							@iadwItemId3,
							@iMaxDurability,
							@iadwItemId4
							,@inPetKind, @inPetLevel, @idwPetExp, @iwPetEnergy, @iwPetLife
							,@inPetAL_D, @inPetAL_C, @inPetAL_B, @inPetAL_A, @inPetAL_S
							, @iadwItemId5, @iadwItemId6, @iadwItemId7, @iadwItemId8, @iadwItemId9
							, @inUMPiercedSize, @iadwUMItemId0, @iadwUMItemId1, @iadwUMItemId2, @iadwUMItemId3, @iadwUMItemId4
						)
			END
		ELSE
		IF @iState in ('1','2','3','4','5','6','7','8','9','0')
			BEGIN
					INSERT  LOG_BILLING_ITEM_TBL 
						(
							m_szName,
							serverindex,
							m_GetszName,
							dwWorldID,
							m_dwGold,
							m_nRemainGold,
							Item_UniqueNo,
							Item_Name,
							Item_durability,
							m_nAbilityOption,
							m_GetdwGold,
							Item_count,
							State,
							s_date,
							m_nSlot0,
							m_nSlot1,
							m_bItemResist ,
							m_nResistAbilityOption,
							m_bCharged,
							m_dwKeepTime,
							m_nRandomOptItemId,
							nPiercedSize,
							adwItemId0,
							adwItemId1,
							adwItemId2,
							adwItemId3,
							MaxDurability,
							adwItemId4,
							nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
							, adwItemId5, adwItemId6, adwItemId7, adwItemId8, adwItemId9
							, nUMPiercedSize, adwUMItemId0, adwUMItemId1, adwUMItemId2, adwUMItemId3, adwUMItemId4
						)
					VALUES 
						(
							@im_szName,
							@iserverindex,
							@im_GetszName,
							@idwWorldID,
							@im_dwGold,
							@im_nRemainGold,
							@iItem_UniqueNo,
							@iItem_Name,
							@iItem_durability,
							@im_nAbilityOption ,
							@Im_GetdwGold,
							@iItem_count,
							@iState,
							@os_date,
							@im_nSlot0,
							@im_nSlot1,
							@im_bItemResist ,
							@im_nResistAbilityOption,
							@im_bCharged,
							@im_dwKeepTime,
							@im_nRandomOptItemId,
							@inPiercedSize,
							@iadwItemId0,
							@iadwItemId1,
							@iadwItemId2,
							@iadwItemId3,
							@iMaxDurability,
							@iadwItemId4
							,@inPetKind, @inPetLevel, @idwPetExp, @iwPetEnergy, @iwPetLife
							,@inPetAL_D, @inPetAL_C, @inPetAL_B, @inPetAL_A, @inPetAL_S
							, @iadwItemId5, @iadwItemId6, @iadwItemId7, @iadwItemId8, @iadwItemId9
							, @inUMPiercedSize, @iadwUMItemId0, @iadwUMItemId1, @iadwUMItemId2, @iadwUMItemId3, @iadwUMItemId4
						)
			END
		ELSE
			BEGIN
					INSERT  LOG_ITEM_TBL 
						(
							m_szName,
							serverindex,
							m_GetszName,
							dwWorldID,
							m_dwGold,
							m_nRemainGold,
							Item_UniqueNo,
							Item_Name,
							Item_durability,
							m_nAbilityOption,
							m_GetdwGold,
							Item_count,
							State,
							s_date,
							m_nSlot0,
							m_nSlot1,
							m_bItemResist ,
							m_nResistAbilityOption,
							m_bCharged,
							m_dwKeepTime,
							m_nRandomOptItemId,
							nPiercedSize,
							adwItemId0,
							adwItemId1,
							adwItemId2,
							adwItemId3,
							MaxDurability,
							adwItemId4,
							nPetKind, nPetLevel, dwPetExp, wPetEnergy, wPetLife, nPetAL_D, nPetAL_C, nPetAL_B, nPetAL_A, nPetAL_S
							, adwItemId5, adwItemId6, adwItemId7, adwItemId8, adwItemId9
							, nUMPiercedSize, adwUMItemId0, adwUMItemId1, adwUMItemId2, adwUMItemId3, adwUMItemId4
						)
					VALUES 
						(
							@im_szName,
							@iserverindex,
							@im_GetszName,
							@idwWorldID,
							@im_dwGold,
							@im_nRemainGold,
							@iItem_UniqueNo,
							@iItem_Name,
							@iItem_durability,
							@im_nAbilityOption ,
							@Im_GetdwGold,
							@iItem_count,
							@iState,
							@os_date,
							@im_nSlot0,
							@im_nSlot1,
							@im_bItemResist ,
							@im_nResistAbilityOption,
							@im_bCharged,
							@im_dwKeepTime,
							@im_nRandomOptItemId,
							@inPiercedSize,
							@iadwItemId0,
							@iadwItemId1,
							@iadwItemId2,
							@iadwItemId3,
							@iMaxDurability,
							@iadwItemId4
							,@inPetKind, @inPetLevel, @idwPetExp, @iwPetEnergy, @iwPetLife
							,@inPetAL_D, @inPetAL_C, @inPetAL_B, @inPetAL_A, @inPetAL_S
							, @iadwItemId5, @iadwItemId6, @iadwItemId7, @iadwItemId8, @iadwItemId9
							, @inUMPiercedSize, @iadwUMItemId0, @iadwUMItemId1, @iadwUMItemId2, @iadwUMItemId3, @iadwUMItemId4
						)					
			END

			RETURN
	END

/*
  	?? ???
	 ex ) 
   	LOG_ITEM_STR 	@im_szName,
									@iserverindex	,
									@im_GetszName	,
									@idwWorldID,
									@im_dwGold,
									@im_nRemainGold,
									@iItem_UniqueNo,
									@iItem_Name		,
									@iItem_durability		,

									@im_nAbilityOption ,
									@Im_GetdwGold	,
									@iItem_count,
									@iState	,
									@im_nSlot0,
									@im_nSlot1,
									@im_bItemResist,
									@im_nResistAbilityOption
									@im_bCharged,
									@im_dwKeepTime,
									@im_nRandomOptItemId,
									@inPiercedSize,
									@iadwItemId0,
									@iadwItemId1,
									@iadwItemId2,
									@iadwItemId3

	LOG_ITEM_STR 	'???',
									'01',
									'??',
									1,
									0,
									1000,
									-12341,
									'????',
									1,
									3,
									123,
									1,
									'G',
									0,
									0,
									0,
									0,
									0,
									0,
									0,
									0,
									0,
									0,
									0,
									0
*/

set nocount off
GO
/****** Object:  StoredProcedure [dbo].[LOG_GAMEMASTER_STR]    Script Date: 04/03/2010 12:45:45 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE      PROC [dbo].[LOG_GAMEMASTER_STR]
	@im_idPlayer 				CHAR(7),
	@iserverindex				CHAR(2),
	@iszWords					VARCHAR(256) 		= '',
	@im_idGuild					CHAR(6) = ''

/***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************



	LOG_GAMEMASTER_STR ????
	??? : ???
	??? : 2004.01.20



***********************************************************************************
***********************************************************************************
***********************************************************************************
***********************************************************************************/

AS
set nocount on
DECLARE @os_date CHAR(14)

  SELECT @os_date = CONVERT(CHAR(8),GETDATE(),112) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(hh,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(mi,GETDATE())),2) 
									+ RIGHT('00' + CONVERT(VARCHAR(2),DATEPART(ss,GETDATE())),2)

	INSERT LOG_GAMEMASTER_TBL
		(
			m_idPlayer,
			serverindex,
			m_szWords,
			s_date,
			m_idGuild
		)
	VALUES
		(
			@im_idPlayer,
			@iserverindex,
			@iszWords,
			@os_date,
			@im_idGuild
		)
RETURN
set nocount off
GO
/****** Object:  Default [DF__LOG_BILLI__nPetK__43D61337]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__nPetK__43D61337]  DEFAULT ((0)) FOR [nPetKind]
GO
/****** Object:  Default [DF__LOG_BILLI__nPetL__44CA3770]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__nPetL__44CA3770]  DEFAULT ((0)) FOR [nPetLevel]
GO
/****** Object:  Default [DF__LOG_BILLI__dwPet__45BE5BA9]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__dwPet__45BE5BA9]  DEFAULT ((0)) FOR [dwPetExp]
GO
/****** Object:  Default [DF__LOG_BILLI__wPetE__46B27FE2]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__wPetE__46B27FE2]  DEFAULT ((0)) FOR [wPetEnergy]
GO
/****** Object:  Default [DF__LOG_BILLI__wPetL__47A6A41B]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__wPetL__47A6A41B]  DEFAULT ((0)) FOR [wPetLife]
GO
/****** Object:  Default [DF__LOG_BILLI__nPetA__489AC854]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__nPetA__489AC854]  DEFAULT ((0)) FOR [nPetAL_D]
GO
/****** Object:  Default [DF__LOG_BILLI__nPetA__498EEC8D]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__nPetA__498EEC8D]  DEFAULT ((0)) FOR [nPetAL_C]
GO
/****** Object:  Default [DF__LOG_BILLI__nPetA__4A8310C6]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__nPetA__4A8310C6]  DEFAULT ((0)) FOR [nPetAL_B]
GO
/****** Object:  Default [DF__LOG_BILLI__nPetA__4B7734FF]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__nPetA__4B7734FF]  DEFAULT ((0)) FOR [nPetAL_A]
GO
/****** Object:  Default [DF__LOG_BILLI__nPetA__4C6B5938]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_BILLI__nPetA__4C6B5938]  DEFAULT ((0)) FOR [nPetAL_S]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwItemId5]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwItemId5]  DEFAULT ((0)) FOR [adwItemId5]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwItemId6]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwItemId6]  DEFAULT ((0)) FOR [adwItemId6]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwItemId7]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwItemId7]  DEFAULT ((0)) FOR [adwItemId7]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwItemId8]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwItemId8]  DEFAULT ((0)) FOR [adwItemId8]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwItemId9]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwItemId9]  DEFAULT ((0)) FOR [adwItemId9]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_nUMPiercedSize]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_nUMPiercedSize]  DEFAULT ((0)) FOR [nUMPiercedSize]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwUMItemId0]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwUMItemId0]  DEFAULT ((0)) FOR [adwUMItemId0]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwUMItemId1]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwUMItemId1]  DEFAULT ((0)) FOR [adwUMItemId1]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwUMItemId2]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwUMItemId2]  DEFAULT ((0)) FOR [adwUMItemId2]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_adwUMItemId3]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_adwUMItemId3]  DEFAULT ((0)) FOR [adwUMItemId3]
GO
/****** Object:  Default [DF_LOG_BILLING_ITEM_TBL_TBL_adwUMItemId4]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_BILLING_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_BILLING_ITEM_TBL_TBL_adwUMItemId4]  DEFAULT ((0)) FOR [adwUMItemId4]
GO
/****** Object:  Default [DF_LOG_INS_DUNGEON_TBL_m_Date]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_INS_DUNGEON_TBL] ADD  CONSTRAINT [DF_LOG_INS_DUNGEON_TBL_m_Date]  DEFAULT (getdate()) FOR [m_Date]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetK__3A4CA8FD]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetK__3A4CA8FD]  DEFAULT ((0)) FOR [nPetKind]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetL__3B40CD36]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetL__3B40CD36]  DEFAULT ((0)) FOR [nPetLevel]
GO
/****** Object:  Default [DF__LOG_ITEM___dwPet__3C34F16F]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___dwPet__3C34F16F]  DEFAULT ((0)) FOR [dwPetExp]
GO
/****** Object:  Default [DF__LOG_ITEM___wPetE__3D2915A8]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___wPetE__3D2915A8]  DEFAULT ((0)) FOR [wPetEnergy]
GO
/****** Object:  Default [DF__LOG_ITEM___wPetL__3E1D39E1]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___wPetL__3E1D39E1]  DEFAULT ((0)) FOR [wPetLife]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__3F115E1A]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__3F115E1A]  DEFAULT ((0)) FOR [nPetAL_D]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__40058253]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__40058253]  DEFAULT ((0)) FOR [nPetAL_C]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__40F9A68C]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__40F9A68C]  DEFAULT ((0)) FOR [nPetAL_B]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__41EDCAC5]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__41EDCAC5]  DEFAULT ((0)) FOR [nPetAL_A]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__42E1EEFE]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__42E1EEFE]  DEFAULT ((0)) FOR [nPetAL_S]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwItemId5]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwItemId5]  DEFAULT ((0)) FOR [adwItemId5]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwItemId6]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwItemId6]  DEFAULT ((0)) FOR [adwItemId6]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwItemId7]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwItemId7]  DEFAULT ((0)) FOR [adwItemId7]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwItemId8]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwItemId8]  DEFAULT ((0)) FOR [adwItemId8]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwItemId9]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwItemId9]  DEFAULT ((0)) FOR [adwItemId9]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_nUMPiercedSize]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_nUMPiercedSize]  DEFAULT ((0)) FOR [nUMPiercedSize]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwUMItemId0]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwUMItemId0]  DEFAULT ((0)) FOR [adwUMItemId0]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwUMItemId1]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwUMItemId1]  DEFAULT ((0)) FOR [adwUMItemId1]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwUMItemId2]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwUMItemId2]  DEFAULT ((0)) FOR [adwUMItemId2]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwUMItemId3]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwUMItemId3]  DEFAULT ((0)) FOR [adwUMItemId3]
GO
/****** Object:  Default [DF_LOG_ITEM_EVENT_TBL_adwUMItemId4]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_EVENT_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_EVENT_TBL_adwUMItemId4]  DEFAULT ((0)) FOR [adwUMItemId4]
GO
/****** Object:  Default [DF_LOG_ITEM_REMOVE_TBL_RandomOption]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_REMOVE_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_REMOVE_TBL_RandomOption]  DEFAULT ((0)) FOR [RandomOption]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetK__30C33EC3]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetK__30C33EC3]  DEFAULT ((0)) FOR [nPetKind]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetL__31B762FC]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetL__31B762FC]  DEFAULT ((0)) FOR [nPetLevel]
GO
/****** Object:  Default [DF__LOG_ITEM___dwPet__32AB8735]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___dwPet__32AB8735]  DEFAULT ((0)) FOR [dwPetExp]
GO
/****** Object:  Default [DF__LOG_ITEM___wPetE__339FAB6E]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___wPetE__339FAB6E]  DEFAULT ((0)) FOR [wPetEnergy]
GO
/****** Object:  Default [DF__LOG_ITEM___wPetL__3493CFA7]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___wPetL__3493CFA7]  DEFAULT ((0)) FOR [wPetLife]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__3587F3E0]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__3587F3E0]  DEFAULT ((0)) FOR [nPetAL_D]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__367C1819]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__367C1819]  DEFAULT ((0)) FOR [nPetAL_C]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__37703C52]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__37703C52]  DEFAULT ((0)) FOR [nPetAL_B]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__3864608B]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__3864608B]  DEFAULT ((0)) FOR [nPetAL_A]
GO
/****** Object:  Default [DF__LOG_ITEM___nPetA__395884C4]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF__LOG_ITEM___nPetA__395884C4]  DEFAULT ((0)) FOR [nPetAL_S]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwItemId5]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwItemId5]  DEFAULT ((0)) FOR [adwItemId5]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwItemId6]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwItemId6]  DEFAULT ((0)) FOR [adwItemId6]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwItemId7]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwItemId7]  DEFAULT ((0)) FOR [adwItemId7]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwItemId8]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwItemId8]  DEFAULT ((0)) FOR [adwItemId8]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwItemId9]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwItemId9]  DEFAULT ((0)) FOR [adwItemId9]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_nUMPiercedSize]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_nUMPiercedSize]  DEFAULT ((0)) FOR [nUMPiercedSize]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwUMItemId0]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwUMItemId0]  DEFAULT ((0)) FOR [adwUMItemId0]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwUMItemId1]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwUMItemId1]  DEFAULT ((0)) FOR [adwUMItemId1]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwUMItemId2]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwUMItemId2]  DEFAULT ((0)) FOR [adwUMItemId2]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwUMItemId3]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwUMItemId3]  DEFAULT ((0)) FOR [adwUMItemId3]
GO
/****** Object:  Default [DF_LOG_ITEM_TBL_adwUMItemId4]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_ITEM_TBL] ADD  CONSTRAINT [DF_LOG_ITEM_TBL_adwUMItemId4]  DEFAULT ((0)) FOR [adwUMItemId4]
GO
/****** Object:  Default [DF_LOG_LOGIN_TBL_State]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[LOG_LOGIN_TBL] ADD  CONSTRAINT [DF_LOG_LOGIN_TBL_State]  DEFAULT ((0)) FOR [State]
GO
/****** Object:  Default [DF_tblCampus_PointLog_s_date]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblCampus_PointLog] ADD  CONSTRAINT [DF_tblCampus_PointLog_s_date]  DEFAULT (getdate()) FOR [s_date]
GO
/****** Object:  Default [DF_tblCampusLog_s_date]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblCampusLog] ADD  CONSTRAINT [DF_tblCampusLog_s_date]  DEFAULT (getdate()) FOR [s_date]
GO
/****** Object:  Default [DF_OldCharName]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblChangeNameHistoryLog] ADD  CONSTRAINT [DF_OldCharName]  DEFAULT ('') FOR [OldCharName]
GO
/****** Object:  Default [DF_NewCharName]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblChangeNameHistoryLog] ADD  CONSTRAINT [DF_NewCharName]  DEFAULT ('') FOR [NewCharName]
GO
/****** Object:  Default [DF_ChangeDt]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblChangeNameHistoryLog] ADD  CONSTRAINT [DF_ChangeDt]  DEFAULT (getdate()) FOR [ChangeDt]
GO
/****** Object:  Default [DF_EndDt]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblChangeNameLog] ADD  CONSTRAINT [DF_EndDt]  DEFAULT ('2099-12-31') FOR [EndDt]
GO
/****** Object:  Default [DF_CharName]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblChangeNameLog] ADD  CONSTRAINT [DF_CharName]  DEFAULT ('') FOR [CharName]
GO
/****** Object:  Default [DF_tblGuildHouse_FurnitureLog_s_date]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblGuildHouse_FurnitureLog] ADD  CONSTRAINT [DF_tblGuildHouse_FurnitureLog_s_date]  DEFAULT (getdate()) FOR [Del_date]
GO
/****** Object:  Default [DF_tblGuildHouseLog_s_date]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblGuildHouseLog] ADD  CONSTRAINT [DF_tblGuildHouseLog_s_date]  DEFAULT (getdate()) FOR [s_date]
GO
/****** Object:  Default [DF_tblQuestLog_Comment]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblQuestLog] ADD  CONSTRAINT [DF_tblQuestLog_Comment]  DEFAULT ('') FOR [Comment]
GO
/****** Object:  Default [DF_ITEM_SEND_TBL_m_bCharged]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblQuizAnswerLog] ADD  CONSTRAINT [DF_ITEM_SEND_TBL_m_bCharged]  DEFAULT (getdate()) FOR [s_date]
GO
/****** Object:  Default [DF_tblQuizLog_Start_Time]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblQuizLog] ADD  CONSTRAINT [DF_tblQuizLog_Start_Time]  DEFAULT (getdate()) FOR [Start_Time]
GO
/****** Object:  Default [DF_tblQuizUser_s_date]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblQuizUserLog] ADD  CONSTRAINT [DF_tblQuizUser_s_date]  DEFAULT (getdate()) FOR [s_date]
GO
/****** Object:  Default [DF_tblSystemErrorLog_s_date]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblSystemErrorLog] ADD  CONSTRAINT [DF_tblSystemErrorLog_s_date]  DEFAULT (getdate()) FOR [s_date]
GO
/****** Object:  Default [DF_tblTradeDetailLog_TradeGold]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblTradeDetailLog] ADD  CONSTRAINT [DF_tblTradeDetailLog_TradeGold]  DEFAULT ((0)) FOR [TradeGold]
GO
/****** Object:  Default [DF_tblTradeDetailLog_PlayerIP]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblTradeDetailLog] ADD  CONSTRAINT [DF_tblTradeDetailLog_PlayerIP]  DEFAULT ('0.0.0.0') FOR [PlayerIP]
GO
/****** Object:  Default [DF_tblTradeItemLog_AbilityOpt]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblTradeItemLog] ADD  CONSTRAINT [DF_tblTradeItemLog_AbilityOpt]  DEFAULT ((0)) FOR [AbilityOpt]
GO
/****** Object:  Default [DF_tblTradeItemLog_ItemResist]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblTradeItemLog] ADD  CONSTRAINT [DF_tblTradeItemLog_ItemResist]  DEFAULT ((0)) FOR [ItemResist]
GO
/****** Object:  Default [DF_tblTradeItemLog_ResistAbilityOpt]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblTradeItemLog] ADD  CONSTRAINT [DF_tblTradeItemLog_ResistAbilityOpt]  DEFAULT ((0)) FOR [ResistAbilityOpt]
GO
/****** Object:  Default [DF_tblTradeItemLog_RandomOpt]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblTradeItemLog] ADD  CONSTRAINT [DF_tblTradeItemLog_RandomOpt]  DEFAULT ((0)) FOR [RandomOpt]
GO
/****** Object:  Default [DF_TradeDt]    Script Date: 04/03/2010 12:45:46 ******/
ALTER TABLE [dbo].[tblTradeLog] ADD  CONSTRAINT [DF_TradeDt]  DEFAULT (getdate()) FOR [TradeDt]
GO
--RAISERROR( 'Step 14: Configure [RANKING_DBF]',0,1) WITH NOWAIT
GO

USE [RANKING_DBF]
GO
/****** Object:  Table [dbo].[RANKING_TBL]    Script Date: 04/03/2010 12:49:00 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
SET ANSI_PADDING ON
GO
CREATE TABLE [dbo].[RANKING_TBL](
	[order] [int] NULL,
	[order_all] [int] NULL,
	[Gu] [char](2) NOT NULL,
	[s_date] [char](10) NOT NULL,
	[serverindex] [char](2) NOT NULL,
	[m_dwLogo] [int] NULL,
	[m_idGuild] [char](6) NOT NULL,
	[m_szGuild] [varchar](48) NULL,
	[m_szName] [varchar](32) NULL,
	[m_nWin] [int] NULL,
	[m_nLose] [int] NULL,
	[m_nSurrender] [int] NULL,
	[m_MaximumUnity] [float] NULL,
	[m_AvgLevel] [float] NULL,
	[m_nGuildGold] [bigint] NULL,
	[m_nWinPoint] [int] NULL,
	[m_nPlayTime] [int] NULL,
	[CreateTime] [datetime] NULL,
 CONSTRAINT [PK_RANKING_TBL] PRIMARY KEY CLUSTERED 
(
	[Gu] ASC,
	[s_date] ASC,
	[serverindex] ASC,
	[m_idGuild] ASC
)WITH (PAD_INDEX  = OFF, STATISTICS_NORECOMPUTE  = OFF, IGNORE_DUP_KEY = OFF, ALLOW_ROW_LOCKS  = ON, ALLOW_PAGE_LOCKS  = ON, FILLFACTOR = 90) ON [PRIMARY]
) ON [PRIMARY]
GO
SET ANSI_PADDING OFF
GO
/****** Object:  StoredProcedure [dbo].[usp_guildbank_log_view]    Script Date: 04/03/2010 12:48:58 ******/
SET ANSI_NULLS OFF
GO
SET QUOTED_IDENTIFIER OFF
GO
CREATE  PROC [dbo].[usp_guildbank_log_view]
@iGu char(2) = 'S1',
@im_idGuild char(6) = '01',
@iserverindex CHAR(2) = ''
AS
SET NOCOUNT ON
IF @iGu = 'S1'
	BEGIN 
	SELECT TOP 100 m_idPlayer,s_date,m_Item,m_nAbilityOption,Item_count
		   FROM LOGGING_01_DBF.dbo.LOG_GUILD_BANK_TBL 
		 WHERE m_idGuild = @im_idGuild  AND serverindex = @iserverindex AND State='A'  ORDER BY s_date DESC
	END 
/*
?? A ?? D ??? I ??? O
*/
ELSE
IF @iGu = 'S2'
	BEGIN
	SELECT TOP 100 m_idPlayer,s_date,m_Item,m_nAbilityOption,Item_count
		   FROM LOGGING_01_DBF.dbo.LOG_GUILD_BANK_TBL 
		 WHERE m_idGuild = @im_idGuild  AND serverindex = @iserverindex  AND State='D'   ORDER BY s_date DESC
	END
/*
	
*/
ELSE
IF @iGu = 'S3'
	BEGIN
	SELECT TOP 100 m_idPlayer,s_date,m_Item,m_nAbilityOption,Item_count
		   FROM LOGGING_01_DBF.dbo.LOG_GUILD_BANK_TBL 
		 WHERE m_idGuild = @im_idGuild  AND serverindex = @iserverindex  AND State='I'   ORDER BY s_date DESC
	END
/*
	
*/
ELSE
IF @iGu = 'S4'
	BEGIN
	SELECT TOP 100 m_idPlayer,s_date,m_Item,m_nAbilityOption,Item_count
		   FROM LOGGING_01_DBF.dbo.LOG_GUILD_BANK_TBL 
		 WHERE m_idGuild = @im_idGuild  AND serverindex = @iserverindex AND State='O'    ORDER BY s_date DESC
	END
/*
	
*/
RETURN
SET NOCOUNT OFF
GO
/****** Object:  StoredProcedure [dbo].[RANKING_STR]    Script Date: 04/03/2010 12:48:58 ******/
SET ANSI_NULLS ON
GO
SET QUOTED_IDENTIFIER ON
GO
CREATE     PROC [dbo].[RANKING_STR]
@iGu CHAR(2) = 'R1',
@iserverindex CHAR(2) =  '01'
AS
DECLARE @os_date CHAR(10)
SELECT @os_date = MAX(s_date) FROM RANKING_TBL WHERE Gu = @iGu AND serverindex = @iserverindex

DECLARE @orderby VARCHAR(255)

--R1 : ????
--R2 : ???
--R3 : ???
--R4 : ?????
--R5 : ?????
--R6 : ????
--R7 : ????
--R8 : ?????

SELECT @orderby = CASE @iGu 	 WHEN 'R1' THEN ' ORDER BY m_nWinPoint DESC,m_nWin DESC'
	WHEN 'R2' THEN ' ORDER BY m_nWin DESC,CreateTime'
	WHEN 'R3' THEN ' ORDER BY m_nLose DESC,m_nSurrender DESC'
	WHEN 'R4' THEN ' ORDER BY m_nSurrender DESC,m_nLose DESC'
	WHEN 'R5' THEN ' ORDER BY m_MaximumUnity DESC,CreateTime'
	WHEN 'R6' THEN ' ORDER BY m_nGuildGold DESC,CreateTime'
	WHEN 'R7' THEN ' ORDER BY m_AvgLevel DESC,CreateTime'
	WHEN 'R8' THEN ' ORDER BY m_nPlayTime DESC,CreateTime' END

EXEC
(
	'SELECT TOP 20 [order],Gu,s_date,serverindex,m_dwLogo,m_idGuild,m_szGuild,m_szName,
	m_nWin,m_nLose,m_nSurrender,m_MaximumUnity,m_AvgLevel,
	m_nGuildGold,m_nWinPoint,m_nPlayTime,CreateTime
	FROM RANKING_TBL
	WHERE Gu = ''' + @iGu + '''
	AND serverindex = ''' + @iserverindex + '''
	AND s_date =  ''' + @os_date + '''' + @orderby
)
RETURN
GO
--RAISERROR( 'Step 15: Installation AiO Database SQL 2012 complete',0,1) WITH NOWAIT
GO
USE [LOGGING_01_DBF]
GO

ALTER TABLE [tblTradeItemLog] DROP CONSTRAINT [DF_tblTradeItemLog_RandomOpt]
GO

ALTER TABLE [tblTradeItemLog]
ALTER COLUMN [RandomOpt] BIGINT NOT NULL
GO

ALTER TABLE [dbo].[tblTradeItemLog] ADD  CONSTRAINT [DF_tblTradeItemLog_RandomOpt]  DEFAULT ((0)) FOR [RandomOpt]
GO
GO
