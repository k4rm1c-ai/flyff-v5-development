"""Build a reviewable migration from the recorded Original procedure and SQL contracts.

This writes SQL text only. It never connects to or modifies a database.
"""

from pathlib import Path
import hashlib
import re

ROOT = Path(__file__).resolve().parents[1]
ORIGINAL = ROOT / "Diagnostics" / "CHARACTER_STR.original.sql"
PENDING = ROOT / "PendingMigrations"
OUTPUT = PENDING / "FINAL_CHARACTER_SCHEMA_CANDIDATE.sql"
EXPECTED_SOURCE_SHA = "95F23F3413CD9531DDD855D0F2B9C86EACE46B454748E62C73925ADB3D45708A"
EXPECTED_SQL_SHA = "7640B8942A604B652418596F37C6DA377D58FFDB728E8DAA3418320F34E3E157"

source_bytes = ORIGINAL.read_bytes()
assert hashlib.sha256(source_bytes).hexdigest().upper() == EXPECTED_SOURCE_SHA
procedure = source_bytes.decode("utf-8")
procedure, count = re.subn(r"(?im)^CREATE\s+proc\s+\[dbo\]\.\[CHARACTER_STR\]", "CREATE OR ALTER PROCEDURE [dbo].[CHARACTER_STR]", procedure, count=1)
assert count == 1
anchor = "        IF @createOwnsTransaction=1 COMMIT TRANSACTION;"
assert procedure.count(anchor) == 1
assert "INSERT dbo.EXP_BOX_STATE_V1" not in procedure
procedure = procedure.replace(anchor, "        INSERT dbo.EXP_BOX_STATE_V1(owner_player_id,exp_value,revision)\n            VALUES(@createNextID,0,0);\n" + anchor)

save_id = (PENDING / "SAVE_ID_BEGIN_V2.sql").read_text(encoding="utf-8")
tables = (PENDING / "EXP_BOX_STATE_TABLES.sql").read_text(encoding="utf-8")
for name in ("EXP_BOX_STATE_V1", "EXP_BOX_EVENT_V1", "EXP_BOX_APPLIED_V1"):
    needle = f"CREATE TABLE dbo.{name} ("
    assert tables.count(needle) == 1
    tables = tables.replace(needle, f"IF OBJECT_ID(N'dbo.{name}',N'U') IS NULL\nBEGIN\n{needle}", 1)
    start = tables.index(needle)
    end = tables.index("\n);", start) + len("\n);")
    tables = tables[:end] + "\nEND;\nGO" + tables[end:]

guard = (PENDING / "EXP_BOX_SAVE_PROCS.sql").read_text(encoding="utf-8")
apply = (PENDING / "EXP_BOX_APPLY_V2.sql").read_text(encoding="utf-8")

header = f"""-- Candidate migration generated from the recorded Original CHARACTER_STR and existing save/EXP contracts.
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
    AND (CONVERT(varchar(64),HASHBYTES('SHA2_256',CONVERT(varbinary(max),definition)),2) = '{EXPECTED_SQL_SHA}'
         OR definition LIKE '%INSERT dbo.EXP_BOX_STATE_V1(owner_player_id,exp_value,revision)%'))
    THROW 52004, 'CHARACTER_STR changed since this candidate was prepared', 1;
GO
"""
seed = """BEGIN TRANSACTION;
INSERT dbo.EXP_BOX_STATE_V1(owner_player_id,exp_value,revision)
SELECT CONVERT(int,c.m_idPlayer),c.m_nExp1,0
  FROM dbo.CHARACTER_TBL AS c
 WHERE NOT EXISTS (SELECT 1 FROM dbo.EXP_BOX_STATE_V1 AS s WITH (UPDLOCK,HOLDLOCK)
                   WHERE s.owner_player_id=CONVERT(int,c.m_idPlayer));
COMMIT TRANSACTION;
GO
"""
output = "\n".join((header, save_id, tables, seed, guard, "GO", apply, "GO", procedure, "GO"))
OUTPUT.write_text(output, encoding="utf-8", newline="\n")
print(f"{OUTPUT} bytes={OUTPUT.stat().st_size} sha256={hashlib.sha256(OUTPUT.read_bytes()).hexdigest().upper()}")
