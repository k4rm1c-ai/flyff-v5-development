# Runs under SysWOW64 PowerShell so DSN/driver bitness matches the x86 servers.
$ErrorActionPreference = 'Stop'
foreach ($spec in @(
  @('fv5container_login', $env:FV5_SQL_LOGIN_DB, $env:FV5_SQL_LOGIN_USER, $env:FV5_SQL_LOGIN_PASSWORD),
  @('fv5container_log', $env:FV5_SQL_LOG_DB, $env:FV5_SQL_LOG_USER, $env:FV5_SQL_LOG_PASSWORD),
  @('fv5container_character', $env:FV5_SQL_CHARACTER_DB, $env:FV5_SQL_CHARACTER_USER, $env:FV5_SQL_CHARACTER_PASSWORD)
)) {
  $connection = New-Object System.Data.Odbc.OdbcConnection("DSN=$($spec[0]);UID=$($spec[2]);PWD=$($spec[3]);Connection Timeout=5")
  try {
    $connection.Open()
    $command = $connection.CreateCommand()
    $command.CommandText = 'SELECT DB_NAME()'
    $actual = [string]$command.ExecuteScalar()
    if ($actual -cne [string]$spec[1]) { throw "Wrong database for $($spec[0])" }
    Write-Output "$($spec[0]) connected to expected database"
  } finally { $connection.Dispose() }
}
