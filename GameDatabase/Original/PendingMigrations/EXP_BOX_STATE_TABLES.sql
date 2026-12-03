-- Isolated design contract. Run only against a disposable restored database.
-- Do not install alongside untagged CHARACTER_STR U1 saves.
CREATE TABLE dbo.EXP_BOX_STATE_V1 (
 owner_player_id int NOT NULL PRIMARY KEY,
 exp_value bigint NOT NULL CHECK (exp_value >= 0),
 revision bigint NOT NULL CHECK (revision >= 0)
);
CREATE TABLE dbo.EXP_BOX_EVENT_V1 (
 owner_player_id int NOT NULL PRIMARY KEY,
 event_id bigint NOT NULL,
 world_id int NOT NULL,
 layer_id int NOT NULL,
 pos_x real NOT NULL, pos_y real NOT NULL, pos_z real NOT NULL,
 amount bigint NOT NULL CHECK (amount > 0),
 claimed bit NOT NULL DEFAULT 0
);
CREATE TABLE dbo.EXP_BOX_APPLIED_V1 (
 owner_player_id int NOT NULL,
 event_id bigint NOT NULL,
 operation tinyint NOT NULL CHECK (operation IN (1,2)),
 outcome tinyint NOT NULL CHECK (outcome IN (1,2,3)),
 revision_after bigint NOT NULL,
 CONSTRAINT PK_EXP_BOX_APPLIED_V1 PRIMARY KEY(owner_player_id,event_id,operation)
);
-- All changes to these three tables and the legacy EXP column must happen in
-- the same ordered PLAYER_SAVE_JOB SQL transaction. Outcome 1=applied,
-- 2=duplicate/replayed, 3=stale. Claim cannot acknowledge before commit and
-- journal retirement. Replacement death must not credit an old unclaimed box.
