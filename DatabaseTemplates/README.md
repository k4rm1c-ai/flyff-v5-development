# FlyFF v5 database SQL templates

These are review copies of the `repair/Database` SQL scripts. They are **not** a database backup or a verified migration bundle. No script in this folder has been run as part of the Git import.

## Changes from the local scripts

- `1.DBSetup.sql` no longer assigns a fixed password when `uspChangePassword` receives an empty value. It rejects that request. A commented sample login containing an account name and password hash was removed; sample account credentials in comments were replaced.
- `3.Create-Logins.sql` uses SQLCMD placeholders `$(LOGIN_SQL_PASSWORD)`, `$(LOG_SQL_PASSWORD)`, and `$(CHARACTER_SQL_PASSWORD)` instead of three literal passwords. It requires SQLCMD mode and values supplied outside Git. Avoid storing real values in a script or command history.
- The remaining SQL files are byte copies of the local scripts. `5.Apply-Character-Save-Fix.sql` and `6.Apply-V5-Database-Compatibility.sql` are currently identical; both are retained to preserve the local sequence and names.

## Execution boundaries

`1.DBSetup.sql` contains `DROP DATABASE` and linked-server removal statements. Running it against a database with data would remove that data. The other scripts also change schema, stored procedures, or indexes. Treat this folder as source material for review and future migrations. Choose an isolated database, take and verify a backup, and review dependencies before any execution.

The account and SQL login names in these templates describe the legacy server configuration. They do not confer access by themselves. The local `Run/Server` configuration and database contents have not been included here.
