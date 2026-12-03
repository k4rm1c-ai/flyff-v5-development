/* ============================================================================
   Creates/repairs the SQL logins + DB users the servers log in with.
   Run AFTER 1.DBSetup.sql and 2.Character_str.sql

   The passwords below MUST match the DB_PWD_* keys in the server inis:
     login       -> Run/Server/Program/AccountServer/AccountServer.ini  DB_PWD_LOGIN
                    Run/Server/Program/Certifier/Certifier.ini          DB_PWD_LOGIN
     log01       -> AccountServer.ini DB_PWD_LOG,  Run/Server/script/databaseserver.ini DB_PWD_LOG
     character01 -> databaseserver.ini DB_PWD_CHARACTER
   ============================================================================ */
-- SQLCMD mode required. Supply LOGIN_SQL_PASSWORD, LOG_SQL_PASSWORD, and CHARACTER_SQL_PASSWORD securely.
SET NOCOUNT ON;
USE [master];
GO

IF DB_ID(N'ACCOUNT_DBF') IS NULL OR DB_ID(N'CHARACTER_01_DBF') IS NULL
   OR DB_ID(N'LOGGING_01_DBF') IS NULL OR DB_ID(N'RANKING_DBF') IS NULL
    RAISERROR('Game databases missing - run 1.DBSetup.sql (and 2.Character_str.sql) first.', 20, 1) WITH LOG;
GO

/* ---- 1. Logins (create, or reset password + enable) ---------------------- */
DECLARE @logins TABLE (name sysname, pwd nvarchar(128), defdb sysname);
INSERT @logins VALUES
    (N'login',       N'$(LOGIN_SQL_PASSWORD)', N'ACCOUNT_DBF'),       -- AccountServer + Certifier, DSN login
    (N'log01',       N'$(LOG_SQL_PASSWORD)', N'LOGGING_01_DBF'),    -- AccountServer + DatabaseServer, DSN log01
    (N'character01', N'$(CHARACTER_SQL_PASSWORD)', N'CHARACTER_01_DBF');  -- DatabaseServer, DSN character01

DECLARE @n sysname, @p nvarchar(128), @d sysname, @sql nvarchar(max);
DECLARE c CURSOR LOCAL FAST_FORWARD FOR SELECT name, pwd, defdb FROM @logins;
OPEN c; FETCH NEXT FROM c INTO @n, @p, @d;
WHILE @@FETCH_STATUS = 0
BEGIN
    IF NOT EXISTS (SELECT 1 FROM sys.server_principals WHERE name = @n)
        SET @sql = N'CREATE LOGIN ' + QUOTENAME(@n) + N' WITH PASSWORD = ' + QUOTENAME(@p, '''')
                 + N', DEFAULT_DATABASE = ' + QUOTENAME(@d) + N', CHECK_EXPIRATION = OFF, CHECK_POLICY = OFF;';
    ELSE
        SET @sql = N'ALTER LOGIN ' + QUOTENAME(@n) + N' WITH CHECK_EXPIRATION = OFF, CHECK_POLICY = OFF;'
                 + N'ALTER LOGIN ' + QUOTENAME(@n) + N' WITH PASSWORD = ' + QUOTENAME(@p, '''')
                 + N', DEFAULT_DATABASE = ' + QUOTENAME(@d) + N';'
                 + N'ALTER LOGIN ' + QUOTENAME(@n) + N' ENABLE;';
    EXEC (@sql);
    PRINT N'login ok: ' + @n;
    FETCH NEXT FROM c INTO @n, @p, @d;
END
CLOSE c; DEALLOCATE c;
GO

/* ---- 2. Users + db_owner in every game DB --------------------------------- */
DECLARE @db sysname, @n sysname, @sql nvarchar(max);
DECLARE d CURSOR LOCAL FAST_FORWARD FOR
    SELECT db, lg FROM (VALUES (N'ACCOUNT_DBF'),(N'CHARACTER_01_DBF'),(N'LOGGING_01_DBF'),(N'RANKING_DBF')) a(db)
    CROSS JOIN (VALUES (N'login'),(N'log01'),(N'character01')) b(lg);
OPEN d; FETCH NEXT FROM d INTO @db, @n;
WHILE @@FETCH_STATUS = 0
BEGIN
    SET @sql = N'USE ' + QUOTENAME(@db) + N';
IF EXISTS (SELECT 1 FROM sys.database_principals WHERE name = @n)
    ALTER USER ' + QUOTENAME(@n) + N' WITH LOGIN = ' + QUOTENAME(@n) + N', DEFAULT_SCHEMA = dbo;
ELSE
    CREATE USER ' + QUOTENAME(@n) + N' FOR LOGIN ' + QUOTENAME(@n) + N' WITH DEFAULT_SCHEMA = dbo;
IF IS_ROLEMEMBER(N''db_owner'', @n) = 0 OR IS_ROLEMEMBER(N''db_owner'', @n) IS NULL
    ALTER ROLE db_owner ADD MEMBER ' + QUOTENAME(@n) + N';';
    EXEC sp_executesql @sql, N'@n sysname', @n = @n;
    PRINT N'user ok: ' + @db + N'.' + @n;
    FETCH NEXT FROM d INTO @db, @n;
END
CLOSE d; DEALLOCATE d;
GO

PRINT N'Create-Logins.sql done.';
GO
