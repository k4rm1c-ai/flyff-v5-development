"""Read-only Original SQL health view using the existing local Windows DSN."""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import winreg
from pathlib import Path

DSN_NAME = "v5orig_character01"
DATABASE = "CHARACTER_01_DBF"
DATABASES = ("ACCOUNT_DBF", DATABASE, "LOGGING_01_DBF", "RANKING_DBF")
TABLES = ("SAVE_IDEMPOTENCY_V2", "INVENTORY_EXT_TBL", "INVENTORY_V1_BACKUP_88",
          "ITEM_SOCKET_V1_TBL", "ITEM_SOCKET_V2_TBL", "EXP_BOX_STATE_V1",
          "EXP_BOX_EVENT_V1", "EXP_BOX_APPLIED_V1", "PK_GROUND_FVS2_V1")
PROCEDURES = ("EXP_BOX_SAVE_GUARD_V1", "PK_FVS2_DROP_STAGE_V1", "PK_FVS2_CLAIM_STAGE_V1")
MAX_OUTPUT = 32_768


def local_dsn() -> str:
    key = rf"SOFTWARE\ODBC\ODBC.INI\{DSN_NAME}"
    with winreg.OpenKey(winreg.HKEY_CURRENT_USER, key) as handle:
        server = str(winreg.QueryValueEx(handle, "Server")[0])
        database = str(winreg.QueryValueEx(handle, "Database")[0])
    if database.casefold() != DATABASE.casefold() or not re.fullmatch(
            r"(?i)(?:lpc:)?(?:localhost|\.|127\.0\.0\.1)\\[A-Za-z0-9_]+", server):
        raise ValueError("Original local character DSN does not match the expected database")
    return server


def sql_query() -> str:
    # Fixed metadata and COUNT_BIG reads. Nothing from a browser request enters SQL.
    parts = ["SET NOCOUNT ON;",
             "SELECT 'DB', name, state_desc FROM master.sys.databases WHERE name IN (" +
             ",".join("'" + name + "'" for name in DATABASES) + ");"]
    for name in TABLES:
        parts.append("IF OBJECT_ID('dbo." + name + "','U') IS NULL "
                     "SELECT 'TABLE','" + name + "','MISSING'; ELSE "
                     "SELECT 'TABLE','" + name + "',CONVERT(varchar(24),COUNT_BIG(*)) "
                     "FROM dbo." + name + ";")
    for name in PROCEDURES:
        parts.append("IF OBJECT_ID('dbo." + name + "','P') IS NULL "
                     "SELECT 'PROC','" + name + "','MISSING',''; ELSE "
                     "SELECT 'PROC','" + name + "',COALESCE(p.name,'PRESENT')," 
                     "COALESCE(TYPE_NAME(p.user_type_id),'') "
                     "FROM sys.procedures o LEFT JOIN sys.parameters p ON p.object_id=o.object_id "
                     "WHERE o.name='" + name + "' ORDER BY p.parameter_id;")
    return "\n".join(parts)


def parse(output: str) -> dict:
    databases, tables, procedures = {}, {}, {}
    for line in output.splitlines():
        columns = [part.strip() for part in line.split("|")]
        if len(columns) < 3:
            continue
        kind, name, value = columns[:3]
        if kind == "DB" and name in DATABASES:
            databases[name] = value
        elif kind == "TABLE" and name in TABLES:
            tables[name] = None if value == "MISSING" else int(value)
        elif kind == "PROC" and name in PROCEDURES:
            procedures.setdefault(name, [])
            if value != "MISSING" and value != "PRESENT":
                procedures[name].append({"name": value, "type": columns[3] if len(columns) > 3 else ""})
            elif value == "MISSING":
                procedures[name] = None
    return {"databases": [{"name": name, "status": databases.get(name, "NOT VISIBLE")}
                          for name in DATABASES],
            "tables": [{"name": name, "rows": tables.get(name), "present": name in tables and tables[name] is not None}
                       for name in TABLES],
            "procedures": [{"name": name, "present": name in procedures and procedures[name] is not None,
                            "parameters": procedures.get(name) or []} for name in PROCEDURES]}


def snapshot(original_root: Path, *, dsn=local_dsn, runner=subprocess.run) -> dict:
    if original_root.resolve().name != "FlyffOriginalV5" or not (original_root / "Server" / "Resource").is_dir():
        raise ValueError("Database health is available only for the installed Original profile")
    server = dsn()
    executable = shutil.which("sqlcmd") or os.path.join(
        os.environ.get("ProgramFiles", r"C:\Program Files"),
        r"Microsoft SQL Server\Client SDK\ODBC\170\Tools\Binn\SQLCMD.EXE")
    command = [executable, "-S", server, "-d", DATABASE, "-E", "-b", "-W", "-h", "-1",
               "-s", "|", "-l", "3", "-t", "6", "-Q", sql_query()]
    try:
        result = runner(command, capture_output=True, text=True, timeout=12, check=True)
    except (OSError, subprocess.SubprocessError) as exc:
        raise ValueError("Read-only local SQL health query unavailable") from exc
    if len(result.stdout) > MAX_OUTPUT:
        raise ValueError("SQL health result exceeded the output limit")
    data = parse(result.stdout)
    return {"read_only": True, "dsn": DSN_NAME, "database": DATABASE, **data,
            "note": "Schema and counts are a point-in-time read. Gameplay behavior requires separate tests."}
