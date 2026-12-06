-- Coordinated Original EXP Box procedure cutover. First rehearse this exact
-- file on a restored CHARACTER_01_DBF copy, then apply to live only after
-- Neuz logout, server shutdown, a verified backup, and a matched binary build.
-- SQLCMD: -S lpc:localhost\CIFRAPORTDEV -E -d <database>
--         -v TargetDatabase=<database> -i this-file.sql -b
-- This procedure runs inside the ordered ODBC save transaction; callers must
-- not wrap it in another transaction or call it from WorldServer.
:on error exit
SET XACT_ABORT ON;
IF DB_NAME() <> N'$(TargetDatabase)'
    THROW 53300, 'Wrong EXP Box procedure database', 1;
IF CONVERT(nvarchar(128), SERVERPROPERTY('InstanceName')) <> N'CIFRAPORTDEV'
    THROW 53301, 'Wrong EXP Box procedure SQL instance', 1;
IF OBJECT_ID(N'dbo.EXP_BOX_STATE_V1', N'U') IS NULL OR
   OBJECT_ID(N'dbo.EXP_BOX_EVENT_V1', N'U') IS NULL OR
   OBJECT_ID(N'dbo.EXP_BOX_APPLIED_V1', N'U') IS NULL OR
   OBJECT_ID(N'dbo.CHARACTER_TBL', N'U') IS NULL
    THROW 53302, 'EXP Box prerequisite tables are missing', 1;
GO
CREATE OR ALTER PROCEDURE dbo.EXP_BOX_APPLY_V2
 @owner int, @event bigint, @kind tinyint, @expected_revision bigint,
 @exp_before bigint, @exp_after bigint, @amount bigint,
 @world int, @layer int, @x real, @y real, @z real,
 @level_before int=0, @level_after int=0, @boundary bigint=0, @loss bigint=0,
 @admitted_filetime_ms bigint=NULL, @channel_key int=NULL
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
 IF @channel_key IS NULL OR @channel_key NOT BETWEEN 1 AND 65535
 BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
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
   (owner_player_id,event_id,world_id,layer_id,pos_x,pos_y,pos_z,amount,claimed,origin_channel_key)
   VALUES(@owner,@event,@world,@layer,@x,@y,@z,@amount,0,@channel_key);
 END
 ELSE
 BEGIN
  -- The original durable death-save timestamp is immutable. New claims
  -- use the DB publisher's FVS2 admission timestamp, retained on recovery.
  -- Direct SQL callers without that timestamp use the current SQL clock.
  -- Idempotent already-applied claims returned above before this check.
  DECLARE @death_ms bigint,@now_ms bigint;
  SET @now_ms=DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'16010101',112),SYSUTCDATETIME());
  SELECT @death_ms=DATEDIFF_BIG(MILLISECOND,CONVERT(datetime2(3),'16010101',112),i.committed_utc)
    FROM dbo.EXP_BOX_APPLIED_V1 a WITH (UPDLOCK,HOLDLOCK)
    JOIN dbo.SAVE_IDEMPOTENCY_V2 i WITH (UPDLOCK,HOLDLOCK)
      ON i.owner_player_id=a.owner_player_id AND i.revision=a.revision_after-1
    WHERE a.owner_player_id=@owner AND a.event_id=@event AND a.operation=1 AND a.outcome=1;
  SET @admitted_filetime_ms=ISNULL(@admitted_filetime_ms,@now_ms);
  IF @death_ms IS NULL OR @death_ms<=0 OR @admitted_filetime_ms<@death_ms OR
     @admitted_filetime_ms>@now_ms OR @admitted_filetime_ms>=@death_ms+1800000
  BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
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
         AND amount=@amount AND claimed=0 AND origin_channel_key=@channel_key)
  BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
  UPDATE dbo.EXP_BOX_EVENT_V1 SET claimed=1
   WHERE owner_player_id=@owner AND event_id=@event AND claimed=0 AND origin_channel_key=@channel_key;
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

