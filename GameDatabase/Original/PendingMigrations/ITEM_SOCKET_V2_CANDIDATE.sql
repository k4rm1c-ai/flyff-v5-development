-- Isolated B172 proposal. Do not apply to active SQL.
-- Run only on disposable or backed-up database after both client/server codecs pass.
SET XACT_ABORT ON;
BEGIN TRANSACTION;
IF OBJECT_ID(N'dbo.ITEM_SOCKET_V2_TBL',N'U') IS NOT NULL
    THROW 51072, 'V2 table already exists; inspect migration state', 1;
IF OBJECT_ID(N'dbo.ITEM_SOCKET_V1_TBL',N'U') IS NULL
    THROW 51073, 'V1 source table missing', 1;
CREATE TABLE dbo.ITEM_SOCKET_V2_TBL (
 owner_player_id BIGINT NOT NULL,
 container_kind TINYINT NOT NULL,
 bank_slot TINYINT NOT NULL,
 item_slot SMALLINT NOT NULL,
 item_id BIGINT NOT NULL,
 item_serial BIGINT NOT NULL,
 socket_count TINYINT NOT NULL,
 card0 INT NOT NULL, card1 INT NOT NULL, card2 INT NOT NULL, card3 INT NOT NULL,
 card4 INT NOT NULL, card5 INT NOT NULL, card6 INT NOT NULL, card7 INT NOT NULL,
 schema_version TINYINT NOT NULL CONSTRAINT DF_ITEM_SOCKET_V2_VERSION DEFAULT (2),
 CONSTRAINT PK_ITEM_SOCKET_V2 PRIMARY KEY (owner_player_id,container_kind,bank_slot,item_slot),
 CONSTRAINT CK_ITEM_SOCKET_V2_VERSION CHECK (schema_version=2),
 CONSTRAINT CK_ITEM_SOCKET_V2_LOCATION CHECK (container_kind IN (0,1) AND bank_slot BETWEEN 0 AND 2 AND item_slot>=0),
 CONSTRAINT CK_ITEM_SOCKET_V2_COUNT CHECK (socket_count BETWEEN 1 AND 8),
 CONSTRAINT CK_ITEM_SOCKET_V2_CARDS CHECK (
  card0 BETWEEN 0 AND 65535 AND card1 BETWEEN 0 AND 65535 AND
  card2 BETWEEN 0 AND 65535 AND card3 BETWEEN 0 AND 65535 AND
  card4 BETWEEN 0 AND 65535 AND card5 BETWEEN 0 AND 65535 AND
  card6 BETWEEN 0 AND 65535 AND card7 BETWEEN 0 AND 65535 AND
  (socket_count >= 5 OR card4=0) AND (socket_count >= 6 OR card5=0) AND
  (socket_count >= 7 OR card6=0) AND (socket_count >= 8 OR card7=0))
);
INSERT dbo.ITEM_SOCKET_V2_TBL (
 owner_player_id,container_kind,bank_slot,item_slot,item_id,item_serial,socket_count,
 card0,card1,card2,card3,card4,card5,card6,card7,schema_version)
SELECT owner_player_id,container_kind,bank_slot,item_slot,item_id,item_serial,socket_count,
 card0,card1,card2,card3,0,0,0,0,2 FROM dbo.ITEM_SOCKET_V1_TBL;
IF (SELECT COUNT_BIG(*) FROM dbo.ITEM_SOCKET_V2_TBL) !=
   (SELECT COUNT_BIG(*) FROM dbo.ITEM_SOCKET_V1_TBL)
    THROW 51074, 'V1/V2 row count mismatch', 1;
COMMIT TRANSACTION;
-- Cutover is intentionally absent. V1 remains authoritative until paired code validates V2.
