SET XACT_ABORT ON;
IF DB_NAME()<>'CHARACTER_01_DBF' OR CONVERT(varchar(128),SERVERPROPERTY('InstanceName'))<>'CIFRAPORTDEV'
 THROW 52000,'Original collection migration requires CHARACTER_01_DBF',1;
BEGIN TRANSACTION;
IF OBJECT_ID('dbo.MONSTER_COLLECTION_PROGRESS_V1','U') IS NOT NULL
 THROW 52001,'Collection table already exists; inspect migration',1;
IF OBJECT_ID('dbo.EXP_BOX_STATE_V1','U') IS NULL
 THROW 52002,'Native character save revision missing',1;
CREATE TABLE dbo.MONSTER_COLLECTION_PROGRESS_V1(
 owner_player_id int NOT NULL,stage smallint NOT NULL,
 small_kills int NOT NULL,normal_kills int NOT NULL,captain_kills int NOT NULL,giant_kills int NOT NULL,
 unlocked bit NOT NULL,last_save_revision bigint NOT NULL,
 CONSTRAINT PK_MONSTER_COLLECTION_V1 PRIMARY KEY(owner_player_id,stage),
 CONSTRAINT CK_MONSTER_COLLECTION_V1_STAGE CHECK(owner_player_id>0 AND stage BETWEEN 1 AND 78 AND last_save_revision>0),
 CONSTRAINT CK_MONSTER_COLLECTION_V1_COUNTS CHECK(small_kills>=0 AND normal_kills>=0 AND captain_kills>=0 AND giant_kills>=0),
 CONSTRAINT CK_MONSTER_COLLECTION_V1_AIBATT CHECK(stage<>1 OR
   (small_kills<=50 AND normal_kills<=30 AND captain_kills<=20 AND giant_kills<=25 AND
    unlocked=CASE WHEN (small_kills=50 AND normal_kills=30 AND captain_kills=20) OR giant_kills=25 THEN 1 ELSE 0 END))
);

EXEC(N'CREATE OR ALTER PROCEDURE dbo.MONSTER_COLLECTION_SAVE_V1
 @owner int,@revision bigint,@small int,@normal int,@captain int,@giant int,@unlocked int
AS
BEGIN
 SET NOCOUNT ON;
 IF @@TRANCOUNT=0 OR @owner IS NULL OR @owner<=0 OR @revision IS NULL OR
    @revision<0 OR @revision>=9223372036854775807 OR
    @small IS NULL OR @normal IS NULL OR @captain IS NULL OR @giant IS NULL OR @unlocked IS NULL OR
    @small NOT BETWEEN 0 AND 50 OR @normal NOT BETWEEN 0 AND 30 OR
    @captain NOT BETWEEN 0 AND 20 OR @giant NOT BETWEEN 0 AND 25 OR
    @unlocked<>CASE WHEN (@small=50 AND @normal=30 AND @captain=20) OR @giant=25 THEN 1 ELSE 0 END
 BEGIN SELECT 3 AS CollectionOutcome;RETURN;END;
 IF NOT EXISTS(SELECT 1 FROM dbo.EXP_BOX_STATE_V1 WITH(UPDLOCK,HOLDLOCK)
  WHERE owner_player_id=@owner AND revision=@revision)
 BEGIN SELECT 3 AS CollectionOutcome;RETURN;END;
 DECLARE @oldsmall int,@oldnormal int,@oldcaptain int,@oldgiant int,@oldunlocked int,@oldrev bigint;
 SELECT @oldsmall=small_kills,@oldnormal=normal_kills,@oldcaptain=captain_kills,
  @oldgiant=giant_kills,@oldunlocked=unlocked,@oldrev=last_save_revision
 FROM dbo.MONSTER_COLLECTION_PROGRESS_V1 WITH(UPDLOCK,HOLDLOCK) WHERE owner_player_id=@owner AND stage=1;
 IF @oldrev IS NULL
 BEGIN
  IF @small<>0 OR @normal<>0 OR @captain<>0 OR @giant<>0
   INSERT dbo.MONSTER_COLLECTION_PROGRESS_V1(owner_player_id,stage,small_kills,normal_kills,captain_kills,giant_kills,unlocked,last_save_revision)
    VALUES(@owner,1,@small,@normal,@captain,@giant,@unlocked,@revision+1);
 END
 ELSE
 BEGIN
  IF @oldrev>@revision OR @small<@oldsmall OR @normal<@oldnormal OR @captain<@oldcaptain OR @giant<@oldgiant OR
     @unlocked<@oldunlocked OR (@oldunlocked=1 AND
        (@small<>@oldsmall OR @normal<>@oldnormal OR @captain<>@oldcaptain OR @giant<>@oldgiant))
  BEGIN SELECT 3 AS CollectionOutcome;RETURN;END;
  IF @small<>@oldsmall OR @normal<>@oldnormal OR @captain<>@oldcaptain OR @giant<>@oldgiant
   UPDATE dbo.MONSTER_COLLECTION_PROGRESS_V1 SET small_kills=@small,normal_kills=@normal,
    captain_kills=@captain,giant_kills=@giant,unlocked=@unlocked,last_save_revision=@revision+1
    WHERE owner_player_id=@owner AND stage=1;
 END;
 SELECT 1 AS CollectionOutcome;
END;
');
COMMIT TRANSACTION;
