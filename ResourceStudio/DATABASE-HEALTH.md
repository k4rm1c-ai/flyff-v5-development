# Original Database Control Center health view

The Studio Database Center now shows a read-only snapshot of the current local Original SQL instance: the four expected database names/statuses, selected inventory/socket/EXP Box/PK/save tables with row counts, and exact parameter names/types for the EXP save guard and PK drop/claim procedures.

The connection is limited to the existing `v5orig_character01` Windows user DSN. Its target must be a local named SQL instance and `CHARACTER_01_DBF`; otherwise the view refuses the query. `sqlcmd` is invoked with Windows integrated authentication (`-E`), a fixed SQL string containing only metadata SELECTs and COUNT_BIG reads, short timeouts, and a bounded response. The browser cannot supply a SQL expression, database name, path, username, or password. Missing objects are shown as missing; the page never creates or migrates them.

The view is available only from the installed `FlyffOriginalV5` Studio profile on loopback. It does not establish gameplay correctness, save durability, or a backup/restore pass. Use connected game QA and the recovery procedure for those gates.

Checks: `python test_database_health.py`, Python compile for `database_health.py` and `server.py`, JavaScript syntax check for `server-db.html`, and a live read-only snapshot showing four databases online, four inventory extension rows, four EXP state rows, and no current save/PK/EXP claim receipts before gameplay QA.
