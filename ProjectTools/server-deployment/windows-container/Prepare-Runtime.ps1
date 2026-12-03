# Creates a disposable Docker build context from Original server files.
# -PlanOnly reports size without writing files. No database/log/journal copied.
[CmdletBinding()]
param([switch]$PlanOnly)
$ErrorActionPreference = 'Stop'
$project = [IO.Path]::GetFullPath((Split-Path (Split-Path $PSScriptRoot -Parent) -Parent))
if (-not $project.EndsWith('\FlyffOriginalV5',[StringComparison]::OrdinalIgnoreCase)) { throw 'Unexpected project root.' }
$source = Join-Path $project 'Server'
$destination = Join-Path $PSScriptRoot 'runtime\Server'
$skipDirectories = @('PendingSaves','PendingSavesV2','Backups','Backup','Diagnostics','Logs','Log')
$files = @(Get-ChildItem -LiteralPath $source -Recurse -File -Force | Where-Object {
  $relative = $_.FullName.Substring($source.Length+1)
  $parts = $relative -split '[\\/]'
  @($parts[0..([Math]::Max(0,$parts.Count-2))] | Where-Object { $_ -in $skipDirectories }).Count -eq 0 -and
  $_.Extension -notin @('.ini','.log','.dmp','.bak','.zip','.7z','.rar') -and
  $_.Name -notmatch '(^error\.|\.pre_|\.old$|\.backup$|\.bak$)'
})
if ($PlanOnly) {
  [pscustomobject]@{ Files=$files.Count; Bytes=($files | Measure-Object -Property Length -Sum).Sum; Destination=$destination }
  return
}
if ((Test-Path -LiteralPath $destination) -and @(Get-ChildItem -LiteralPath $destination -Force).Count) {
  throw "Refusing to overwrite nonempty staging folder: $destination"
}
New-Item -ItemType Directory -Path $destination -Force | Out-Null
foreach ($file in $files) {
  $relative = $file.FullName.Substring($source.Length+1)
  $target = Join-Path $destination $relative
  New-Item -ItemType Directory -Path (Split-Path $target) -Force | Out-Null
  Copy-Item -LiteralPath $file.FullName -Destination $target
}

$secretConfigs = @(
  'Program\AccountServer\AccountServer.ini',
  'Program\Certifier\Certifier.ini',
  'script\databaseserver.ini'
)
$plainConfigs = @(
  'Program\AccountServer\pmttd.ini',
  'Program\AccountServer\IPCut.ini',
  'Program\CoreServer\CoreServer.ini',
  'Program\CacheServer\CacheServer.ini',
  'Program\LoginServer\LoginServer.ini',
  'Resource\WorldServer.ini',
  'script\WorldServer.ini',
  'Resource\LoadRemoveItemList.ini',
  'script\LoadRemoveItemList.ini'
)
foreach ($relative in $secretConfigs + $plainConfigs) {
  $from = Join-Path $source $relative
  if (-not (Test-Path -LiteralPath $from -PathType Leaf)) { throw "Missing required config $relative" }
  $raw = Get-Content -LiteralPath $from -Raw
  if ($secretConfigs -contains $relative) {
    $raw = [regex]::Replace($raw,'(?m)^(\s*(?:DB_PWD_[A-Z]+|DB_ADMIN_ID_[A-Z]+|DSN_NAME_[A-Z]+)\s+)"[^"\r\n]*"', '$1"__FV5_RUNTIME_CONFIG__"')
  } else {
    if ($raw -match '(?im)^\s*(?:DB_PWD|DB_ADMIN_PASS|PASSWORD|PWD)\b') { throw "Unexpected secret key in $relative" }
  }
  if ($raw -match '(?i)v5orig_|CHARACTER_01_DBF|lpc:localhost') { throw "Live target in staged config $relative" }
  $target = Join-Path $destination $relative
  New-Item -ItemType Directory -Path (Split-Path $target) -Force | Out-Null
  [IO.File]::WriteAllText($target,$raw,[Text.Encoding]::Default)
}
Write-Output "Staged $($files.Count) server files plus sanitized configs in $destination"
