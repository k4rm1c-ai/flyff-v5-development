# Disposable Windows-container startup candidate. Fails before server launch on
# wrong SQL target, missing x86 driver, missing resources or a stale process.
$ErrorActionPreference = 'Stop'
# The current Original WorldServer and DatabaseServer binaries enforce the
# Original absolute path, local DSN, and live database profile. Never launch
# them in a container, even if disposable SQL credentials are supplied.
$profilePath = 'C:\fv5\Server\Resource\container-qa-profile.json'
if (-not (Test-Path -LiteralPath $profilePath -PathType Leaf)) {
  throw 'Container QA profile is missing. Rebuild WorldServer and DatabaseServer for disposable TCP SQL before launch.'
}
$profile = Get-Content -LiteralPath $profilePath -Raw | ConvertFrom-Json
if ($profile.profile -cne 'FV5_CONTAINER_QA_V1' -or
    $profile.characterDsn -cne 'fv5container_character' -or
    $profile.databaseName -cne $env:FV5_SQL_CHARACTER_DB) {
  throw 'Container QA profile does not match the requested disposable character database.'
}
foreach ($name in @('WorldServer','DatabaseServer')) {
  $exe = "C:\fv5\Server\Resource\$name.exe"
  $expected = $profile.("${name}Sha256")
  if ($expected -cnotmatch '^[A-Fa-f0-9]{64}$' -or
      (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -cne $expected.ToUpperInvariant()) {
    throw "Container QA profile hash mismatch for $name."
  }
}
if ($env:FV5_CONTAINER_QA_ENABLE -cne 'DISPOSABLE_QA_ONLY') { throw 'Disposable QA enable marker is required.' }
$sqlHost = $env:FV5_SQL_HOST
if ([string]::IsNullOrWhiteSpace($sqlHost) -or $sqlHost -match '^(localhost|127\.0\.0\.1|\.|lpc:)' -or $sqlHost -match '[\\/]') {
  throw 'FV5_SQL_HOST must be a reachable TCP hostname, not a local SQL instance.'
}
if ($env:FV5_SQL_PORT -notmatch '^\d{1,5}$' -or [int]$env:FV5_SQL_PORT -lt 1 -or [int]$env:FV5_SQL_PORT -gt 65535) {
  throw 'FV5_SQL_PORT must be 1..65535.'
}
$dbs = @($env:FV5_SQL_LOGIN_DB, $env:FV5_SQL_LOG_DB, $env:FV5_SQL_CHARACTER_DB)
if (@($dbs | Where-Object { $_ -cnotmatch '^FV5_CONTAINER_QA_[A-Z0-9_]+$' }).Count -ne 0 -or
    @($dbs | Select-Object -Unique).Count -ne 3) {
  throw 'Three distinct FV5_CONTAINER_QA_* databases are required.'
}
foreach ($name in @('FV5_SQL_LOGIN_USER','FV5_SQL_LOG_USER','FV5_SQL_CHARACTER_USER',
                   'FV5_SQL_LOGIN_PASSWORD','FV5_SQL_LOG_PASSWORD','FV5_SQL_CHARACTER_PASSWORD')) {
  if ([string]::IsNullOrWhiteSpace([Environment]::GetEnvironmentVariable($name))) { throw "Missing $name" }
}
if (-not (Test-Path 'C:\Windows\SysWOW64\WindowsPowerShell\v1.0\powershell.exe')) { throw '32-bit PowerShell is missing.' }
$driver = Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\WOW6432Node\ODBC\ODBCINST.INI\ODBC Drivers' -ErrorAction Stop
if ($driver.'ODBC Driver 17 for SQL Server' -cne 'Installed') { throw '32-bit ODBC Driver 17 is missing.' }

$specs = @(
  @('fv5container_login',$env:FV5_SQL_LOGIN_DB),
  @('fv5container_log',$env:FV5_SQL_LOG_DB),
  @('fv5container_character',$env:FV5_SQL_CHARACTER_DB)
)
foreach ($spec in $specs) {
  Add-OdbcDsn -Name $spec[0] -DriverName 'ODBC Driver 17 for SQL Server' -Platform '32-bit' -SetPropertyValue @(
    "Server=tcp:$sqlHost,$($env:FV5_SQL_PORT)", "Database=$($spec[1])"
  ) -ErrorAction Stop | Out-Null
}
& 'C:\Windows\SysWOW64\WindowsPowerShell\v1.0\powershell.exe' -NoProfile -ExecutionPolicy Bypass -File C:\probe-odbc32.ps1
if ($LASTEXITCODE -ne 0) { throw '32-bit ODBC probe failed.' }

function Set-ConfigValue([string]$path, [string]$key, [string]$value) {
  if ($value -match '[\r\n"]') { throw "Invalid value for $key" }
  $raw = Get-Content -LiteralPath $path -Raw
  $pattern = '(?m)^\s*' + [regex]::Escape($key) + '\s+"[^"\r\n]*"\s*$'
  if ([regex]::Matches($raw,$pattern).Count -ne 1) { throw "Expected exactly one $key in $path" }
  $raw = [regex]::Replace($raw,$pattern,($key + " `"" + $value + "`""))
  [IO.File]::WriteAllText($path,$raw,[Text.Encoding]::Default)
}
$account='C:\fv5\Server\Program\AccountServer\AccountServer.ini'
$cert='C:\fv5\Server\Program\Certifier\Certifier.ini'
$database='C:\fv5\Server\script\databaseserver.ini'
foreach ($path in @($account,$cert,$database)) {
  if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing config $path" }
}
Set-ConfigValue $account 'DSN_NAME_LOGIN' 'fv5container_login'
Set-ConfigValue $account 'DSN_NAME_LOG' 'fv5container_log'
Set-ConfigValue $account 'DB_ADMIN_ID_LOGIN' $env:FV5_SQL_LOGIN_USER
Set-ConfigValue $account 'DB_ADMIN_ID_LOG' $env:FV5_SQL_LOG_USER
Set-ConfigValue $account 'DB_PWD_LOGIN' $env:FV5_SQL_LOGIN_PASSWORD
Set-ConfigValue $account 'DB_PWD_LOG' $env:FV5_SQL_LOG_PASSWORD
Set-ConfigValue $cert 'DSN_NAME_LOGIN' 'fv5container_login'
Set-ConfigValue $cert 'DB_ADMIN_ID_LOGIN' $env:FV5_SQL_LOGIN_USER
Set-ConfigValue $cert 'DB_PWD_LOGIN' $env:FV5_SQL_LOGIN_PASSWORD
Set-ConfigValue $database 'DSN_NAME_CHARACTER' 'fv5container_character'
Set-ConfigValue $database 'DSN_NAME_LOG' 'fv5container_log'
Set-ConfigValue $database 'DB_ADMIN_ID_CHARACTER' $env:FV5_SQL_CHARACTER_USER
Set-ConfigValue $database 'DB_ADMIN_ID_LOG' $env:FV5_SQL_LOG_USER
Set-ConfigValue $database 'DB_PWD_CHARACTER' $env:FV5_SQL_CHARACTER_PASSWORD
Set-ConfigValue $database 'DB_PWD_LOG' $env:FV5_SQL_LOG_PASSWORD

$servers = @(
  'Server\Program\AccountServer\AccountServer.exe',
  'Server\Program\Certifier\Certifier.exe',
  'Server\Resource\DatabaseServer.exe',
  'Server\Program\CoreServer\CoreServer.exe',
  'Server\Program\CacheServer\CacheServer.exe',
  'Server\Program\LoginServer\LoginServer.exe',
  'Server\Resource\WorldServer.exe'
)
foreach ($relative in $servers) {
  $exe = Join-Path 'C:\fv5' $relative
  if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing $relative" }
}
if (-not (Test-Path 'C:\fv5\Server\Resource\Masquerade.prj')) { throw 'Missing WorldServer project resources.' }

$started = @()
foreach ($relative in $servers) {
  $exe = Join-Path 'C:\fv5' $relative
  $process = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -WindowStyle Hidden -PassThru
  Start-Sleep -Seconds 6
  $process.Refresh()
  if ($process.HasExited) { throw "$relative exited during startup ($($process.ExitCode))" }
  $started += $process
  Write-Output "$relative started PID=$($process.Id)"
}
while ($true) {
  Start-Sleep -Seconds 5
  foreach ($process in $started) {
    $process.Refresh()
    if ($process.HasExited) { throw "$($process.ProcessName) exited ($($process.ExitCode))" }
  }
}
