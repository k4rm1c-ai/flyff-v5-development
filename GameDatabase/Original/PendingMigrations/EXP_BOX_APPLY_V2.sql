-- Disposable restored DB only. This B175 procedure matches U1-before-claim ordering,
-- not installed into the live database. Call within the ordered ODBC save
-- transaction; do not wrap in another transaction or call from WorldServer.
CREATE OR ALTER PROCEDURE dbo.EXP_BOX_APPLY_V2
 @owner int, @event bigint, @kind tinyint, @expected_revision bigint,
 @exp_before bigint, @exp_after bigint, @amount bigint,
 @world int, @layer int, @x real, @y real, @z real
AS
BEGIN
 SET NOCOUNT ON;
 DECLARE @outcome int=3, @revision bigint, @stored_exp bigint, @applied tinyint;
 IF @owner<=0 OR @event<=0 OR @expected_revision<0 OR @amount<0 OR
    @kind NOT IN (1,2) OR @exp_before<0 OR @exp_after<0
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
  IF @exp_after>@exp_before OR @amount<>((@exp_before-@exp_after)*3)/10 OR
     NOT EXISTS(SELECT 1 FROM dbo.CHARACTER_TBL WITH (UPDLOCK,HOLDLOCK)
                WHERE m_idPlayer=@owner AND m_nExp1=@exp_after)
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
  IF @exp_after<>@exp_before+@amount OR @amount<=0 OR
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
    WHERE m_idPlayer=@owner AND m_nExp1=@exp_after)
  BEGIN SELECT 3 AS ExpBoxOutcome; RETURN; END;
  UPDATE dbo.EXP_BOX_STATE_V1 SET exp_value=@exp_after,revision=revision+1
   WHERE owner_player_id=@owner;
 END;
 INSERT dbo.EXP_BOX_APPLIED_V1(owner_player_id,event_id,operation,outcome,revision_after)
  VALUES(@owner,@event,@kind,1,@expected_revision+1);
 SELECT 1 AS ExpBoxOutcome;
END;

