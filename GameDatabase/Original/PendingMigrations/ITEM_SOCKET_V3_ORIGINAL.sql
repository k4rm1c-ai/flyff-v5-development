-- Required when creating procedures that modify a table with a filtered index.
SET ANSI_NULLS ON;
SET QUOTED_IDENTIFIER ON;
SET ANSI_WARNINGS ON;
SET ANSI_PADDING ON;
SET ARITHABORT ON;
SET CONCAT_NULL_YIELDS_NULL ON;
SET NUMERIC_ROUNDABORT OFF;
SET XACT_ABORT ON;
IF DB_NAME()<>'CHARACTER_01_DBF' OR CONVERT(varchar(128),SERVERPROPERTY('InstanceName'))<>'CIFRAPORTDEV'
 THROW 51971,'Original socket migration requires CHARACTER_01_DBF',1;
BEGIN TRANSACTION;
IF COL_LENGTH('dbo.ITEM_SOCKET_V2_TBL','card8') IS NOT NULL OR COL_LENGTH('dbo.PK_GROUND_FVS2_V1','card8') IS NOT NULL
 THROW 51970,'V3 column already exists; inspect migration',1;
ALTER TABLE dbo.ITEM_SOCKET_V2_TBL ADD card8 int NOT NULL CONSTRAINT DF_ITEM_SOCKET_V3_CARD8 DEFAULT(0),card9 int NOT NULL CONSTRAINT DF_ITEM_SOCKET_V3_CARD9 DEFAULT(0);
ALTER TABLE dbo.PK_GROUND_FVS2_V1 ADD card8 int NOT NULL CONSTRAINT DF_PK_FVS2_CARD8 DEFAULT(0),card9 int NOT NULL CONSTRAINT DF_PK_FVS2_CARD9 DEFAULT(0);
ALTER TABLE dbo.ITEM_SOCKET_V2_TBL DROP CONSTRAINT CK_ITEM_SOCKET_V2_CARDS,CK_ITEM_SOCKET_V2_COUNT,CK_ITEM_SOCKET_V2_VERSION;
ALTER TABLE dbo.PK_GROUND_FVS2_V1 DROP CONSTRAINT CK_PK_FVS2_PAYLOAD,CK_PK_FVS2_SOCKETS;
EXEC(N'ALTER TABLE dbo.ITEM_SOCKET_V2_TBL WITH CHECK ADD CONSTRAINT CK_ITEM_SOCKET_V3_VERSION CHECK(schema_version IN(2,3)), CONSTRAINT CK_ITEM_SOCKET_V3_COUNT CHECK(socket_count BETWEEN 1 AND CASE WHEN schema_version=3 THEN 10 ELSE 8 END), CONSTRAINT CK_ITEM_SOCKET_V3_CARDS CHECK(card0 BETWEEN 0 AND 65535 AND (socket_count>=1 OR card0=0) AND card1 BETWEEN 0 AND 65535 AND (socket_count>=2 OR card1=0) AND card2 BETWEEN 0 AND 65535 AND (socket_count>=3 OR card2=0) AND card3 BETWEEN 0 AND 65535 AND (socket_count>=4 OR card3=0) AND card4 BETWEEN 0 AND 65535 AND (socket_count>=5 OR card4=0) AND card5 BETWEEN 0 AND 65535 AND (socket_count>=6 OR card5=0) AND card6 BETWEEN 0 AND 65535 AND (socket_count>=7 OR card6=0) AND card7 BETWEEN 0 AND 65535 AND (socket_count>=8 OR card7=0) AND card8 BETWEEN 0 AND 65535 AND (socket_count>=9 OR card8=0) AND card9 BETWEEN 0 AND 65535 AND (socket_count>=10 OR card9=0))');
EXEC(N'ALTER TABLE dbo.PK_GROUND_FVS2_V1 WITH CHECK ADD CONSTRAINT CK_PK_FVS2_PAYLOAD CHECK(payload_version IN(1,2,3) AND DATALENGTH(item_payload) BETWEEN 1 AND 16384), CONSTRAINT CK_PK_FVS2_SOCKETS CHECK(socket_count<=CASE WHEN payload_version=3 THEN 10 WHEN payload_version=2 THEN 8 ELSE 4 END), CONSTRAINT CK_PK_FVS2_CARDS_V3 CHECK(card0 BETWEEN 0 AND 65535 AND (socket_count>=1 OR card0=0) AND card1 BETWEEN 0 AND 65535 AND (socket_count>=2 OR card1=0) AND card2 BETWEEN 0 AND 65535 AND (socket_count>=3 OR card2=0) AND card3 BETWEEN 0 AND 65535 AND (socket_count>=4 OR card3=0) AND card4 BETWEEN 0 AND 65535 AND (socket_count>=5 OR card4=0) AND card5 BETWEEN 0 AND 65535 AND (socket_count>=6 OR card5=0) AND card6 BETWEEN 0 AND 65535 AND (socket_count>=7 OR card6=0) AND card7 BETWEEN 0 AND 65535 AND (socket_count>=8 OR card7=0) AND card8 BETWEEN 0 AND 65535 AND (socket_count>=9 OR card8=0) AND card9 BETWEEN 0 AND 65535 AND (socket_count>=10 OR card9=0))');

EXEC(N'CREATE OR ALTER PROCEDURE dbo.PK_FVS2_DROP_STAGE_V1
 @event uniqueidentifier,@owner int,@revision bigint,@item int,@serial bigint,
 @payload_version tinyint,@payload varbinary(max),@snapshot_hash binary(32),
 @sockets tinyint,@card0 int,@card1 int,@card2 int,@card3 int,
 @card4 int,@card5 int,@card6 int,@card7 int,
 @world int,@layer int,@x real,@y real,@z real,@expires datetime2(3),
 @card8 int=0,@card9 int=0
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @event IS NULL OR @owner<=0 OR @revision<0 OR
    @item<=0 OR @serial<0 OR @payload IS NULL OR DATALENGTH(@payload) NOT BETWEEN 1 AND 16384 OR
    @payload_version NOT IN (1,2,3) OR @sockets>CASE WHEN @payload_version=3 THEN 10 WHEN @payload_version=2 THEN 8 ELSE 4 END OR
    @world<=0 OR @layer<0 OR @expires<=SYSUTCDATETIME() OR
    @expires>DATEADD(MINUTE,10,SYSUTCDATETIME()) OR @snapshot_hash IS NULL OR
    @card0 NOT BETWEEN 0 AND 65535 OR @card1 NOT BETWEEN 0 AND 65535 OR
    @card2 NOT BETWEEN 0 AND 65535 OR @card3 NOT BETWEEN 0 AND 65535 OR
    @card4 NOT BETWEEN 0 AND 65535 OR @card5 NOT BETWEEN 0 AND 65535 OR
    @card6 NOT BETWEEN 0 AND 65535 OR @card7 NOT BETWEEN 0 AND 65535 OR
    @card8 IS NULL OR @card9 IS NULL OR @card8 NOT BETWEEN 0 AND 65535 OR @card9 NOT BETWEEN 0 AND 65535 OR
    (@sockets<1 AND @card0<>0) OR (@sockets<2 AND @card1<>0) OR (@sockets<3 AND @card2<>0) OR
    (@sockets<4 AND @card3<>0) OR (@sockets<5 AND @card4<>0) OR (@sockets<6 AND @card5<>0) OR
    (@sockets<7 AND @card6<>0) OR (@sockets<8 AND @card7<>0) OR (@sockets<9 AND @card8<>0) OR (@sockets<10 AND @card9<>0)
 BEGIN SELECT 3 AS PkOutcome; RETURN; END;
 DECLARE @hash binary(32)=HASHBYTES(''SHA2_256'',@payload),@actual bigint;
 SELECT @actual=revision FROM dbo.EXP_BOX_STATE_V1 WITH(UPDLOCK,HOLDLOCK) WHERE owner_player_id=@owner;
 IF EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1 WITH(UPDLOCK,HOLDLOCK) WHERE event_id=@event)
 BEGIN
  SELECT CASE WHEN EXISTS(SELECT 1 FROM dbo.PK_GROUND_FVS2_V1
   WHERE event_id=@event AND owner_player_id=@owner AND owner_revision_before=@revision
    AND item_id=@item AND item_serial=@serial AND payload_version=@payload_version
    AND payload_sha256=@hash AND item_payload=@payload AND owner_snapshot_sha256=@snapshot_hash
    AND socket_count=@sockets AND card0=@card0 AND card1=@card1 AND card2=@card2 AND card3=@card3
    AND card4=@card4 AND card5=@card5 AND card6=@card6 AND card7=@card7
    AND card8=@card8 AND card9=@card9
    AND world_id=@world AND world_layer=@layer AND pos_x=@x AND pos_y=@y AND pos_z=@z
    AND expires_utc=@expires AND state IN(1,2)) AND @actual>=@revision+1
   THEN 2 ELSE 3 END AS PkOutcome;RETURN;
 END;
 IF @actual<>@revision BEGIN SELECT 3 AS PkOutcome;RETURN;END;
 INSERT dbo.PK_GROUND_FVS2_V1
 (event_id,owner_player_id,owner_revision_before,item_id,item_serial,payload_version,item_payload,payload_sha256,owner_snapshot_sha256,
  socket_count,card0,card1,card2,card3,card4,card5,card6,card7,card8,card9,world_id,world_layer,pos_x,pos_y,pos_z,expires_utc,state)
 VALUES(@event,@owner,@revision,@item,@serial,@payload_version,@payload,@hash,@snapshot_hash,
  @sockets,@card0,@card1,@card2,@card3,@card4,@card5,@card6,@card7,@card8,@card9,
  @world,@layer,@x,@y,@z,@expires,1);
 SELECT 1 AS PkOutcome;
END;');
IF (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID('dbo.PK_FVS2_DROP_STAGE_V1'))<>25 THROW 51972,'V3 procedure signature mismatch',1;
COMMIT TRANSACTION;
