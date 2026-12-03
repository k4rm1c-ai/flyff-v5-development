# Start the final Original V5 servers in order, then optionally the client.
# -PreflightOnly checks paths, SQL, and running servers without launching anything.
param([switch]$NoClient, [switch]$PreflightOnly)

$ErrorActionPreference = 'Stop'
$expectedRoot = 'C:\Users\jenca\FlyffOriginalV5'
$root = [IO.Path]::GetFullPath((Split-Path $PSScriptRoot -Parent)).TrimEnd('\')
if (-not [string]::Equals($root, $expectedRoot, [StringComparison]::OrdinalIgnoreCase)) {
  throw "This launcher must run from $expectedRoot. Actual root: $root"
}
$servers = @(
  'Server\Program\AccountServer\AccountServer.exe',
  'Server\Program\Certifier\Certifier.exe',
  'Server\Resource\DatabaseServer.exe',
  'Server\Program\CoreServer\CoreServer.exe',
  'Server\Program\CacheServer\CacheServer.exe',
  'Server\Program\LoginServer\LoginServer.exe',
  'Server\Resource\WorldServer.exe'
)
$voiceBinaries = @('Server\Resource\VoiceRelayServer.exe','Server\Resource\VoiceKeyTool.exe')
$profileName = 'FV5_FVS2_ORIGINAL_PROFILE'
$profileValue = 'CHARACTER_01_DBF'
$dsnPath = 'HKCU:\Software\ODBC\ODBC.INI\v5orig_character01'
if (-not (Test-Path -LiteralPath $dsnPath)) { throw "Missing current-user DSN: $dsnPath" }
$dsn = Get-ItemProperty -LiteralPath $dsnPath
if ($dsn.Database -cne 'CHARACTER_01_DBF' -or $dsn.Server -cne 'lpc:localhost\CIFRAPORTDEV') {
  throw 'The current-user v5orig_character01 DSN does not target the Original character database.'
}

# A read-only connection proves which SQL database and instance this user reaches.
$connection = New-Object System.Data.SqlClient.SqlConnection(
  'Server=lpc:localhost\CIFRAPORTDEV;Database=CHARACTER_01_DBF;Integrated Security=SSPI;Connect Timeout=5;Application Name=FV5 Original launcher preflight')
try {
  $connection.Open()
  $command = $connection.CreateCommand()
  $command.CommandText = "SELECT DB_NAME(), CONVERT(nvarchar(128), SERVERPROPERTY('InstanceName'))"
  $reader = $command.ExecuteReader()
  try {
    if (-not $reader.Read() -or $reader.GetString(0) -cne 'CHARACTER_01_DBF' -or
        $reader.GetString(1) -cne 'CIFRAPORTDEV') {
      throw 'Connected SQL target is not the Original character database and instance.'
    }
  } finally { $reader.Close() }
  $command.CommandText = @'
SELECT CASE WHEN
  OBJECT_ID(N'dbo.SAVE_IDEMPOTENCY_V2', N'U') IS NOT NULL AND
  OBJECT_ID(N'dbo.ITEM_SOCKET_V1_TBL', N'U') IS NOT NULL AND
  OBJECT_ID(N'dbo.SAVE_ID_BEGIN_V2', N'P') IS NOT NULL AND
  OBJECT_ID(N'dbo.EXP_BOX_STATE_V1', N'U') IS NOT NULL AND
  OBJECT_ID(N'dbo.EXP_BOX_EVENT_V1', N'U') IS NOT NULL AND
  OBJECT_ID(N'dbo.EXP_BOX_APPLIED_V1', N'U') IS NOT NULL AND
  OBJECT_ID(N'dbo.EXP_BOX_APPLY_V2', N'P') IS NOT NULL AND
  OBJECT_ID(N'dbo.EXP_BOX_SAVE_GUARD_V1', N'P') IS NOT NULL AND
  (SELECT COUNT(*) FROM sys.parameters WHERE object_id = OBJECT_ID(N'dbo.EXP_BOX_SAVE_GUARD_V1', N'P')) = 4 AND
  CHARINDEX(N'B.m_dwObjIndex_Bank,', OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P'))) > 0 AND
  CHARINDEX(N'B.m_dwGoldBank,', OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P'))) > 0 AND
  CHARINDEX(N'C.m_aLicenseSkill,', OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P'))) > 0
THEN 1 ELSE 0 END
'@
  if ([int]$command.ExecuteScalar() -ne 1) {
    throw 'Original character database is missing required socket, save, or EXP Box schema objects.'
  }
  $command.CommandText = @'
SELECT CASE WHEN
  COL_LENGTH(N'dbo.INVENTORY_TBL', N'inventory_format_version') IS NOT NULL AND
  CHARINDEX(N'DATALENGTH(@im_Inventory) > 32767', OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P'))) > 0 AND
  CHARINDEX(N'Inventory 88 row version required', OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P'))) > 0
THEN 1 ELSE 0 END
'@
  if ([int]$command.ExecuteScalar() -ne 1) {
    throw 'Original character database has not completed the 88-slot inventory procedure cutover.'
  }
  $command.CommandText = 'SELECT COUNT(*) FROM dbo.INVENTORY_TBL WHERE inventory_format_version<>2'
  if ([int]$command.ExecuteScalar() -ne 0) {
    throw 'Original character database contains inventory rows from an older slot layout.'
  }
} finally { $connection.Dispose() }

foreach ($relativePath in $servers) {
  $exe = Join-Path $root $relativePath
  if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing Original server binary: $exe" }
}
$sharedResources = @('defineItem.h', 'defineText.h', 'mdlDyna.inc', 'propItem.txt', 'propPackItem.inc', 'textClient.inc')
foreach ($name in $sharedResources) {
  $copies = @('Client', 'Server\Resource', 'Source\resource') | ForEach-Object { Join-Path (Join-Path $root $_) $name }
  foreach ($copy in $copies) {
    if (-not (Test-Path -LiteralPath $copy -PathType Leaf)) { throw "Missing Original resource: $copy" }
  }
  $hashes = @($copies | ForEach-Object { (Get-FileHash -LiteralPath $_ -Algorithm SHA256).Hash })
  if (@($hashes | Select-Object -Unique).Count -ne 1) { throw "Original resource copies differ: $name" }
}
$clientUi = Join-Path $root 'Client\resdata.inc'
$sourceUi = Join-Path $root 'Source\resource\resdata.inc'
if (-not (Test-Path -LiteralPath $clientUi -PathType Leaf) -or
    -not (Test-Path -LiteralPath $sourceUi -PathType Leaf) -or
    (Get-FileHash -LiteralPath $clientUi -Algorithm SHA256).Hash -cne
      (Get-FileHash -LiteralPath $sourceUi -Algorithm SHA256).Hash) {
  throw 'Original Client and Source resdata.inc copies differ or are missing.'
}
$client = Join-Path $root 'Client'
if (-not $NoClient -and -not (Test-Path -LiteralPath (Join-Path $client 'Neuz.exe') -PathType Leaf)) {
  throw "Missing Original client binary: $(Join-Path $client 'Neuz.exe')"
}

# This schema now stores 88 bag slots. The old installed executables still
# interpret equipped item positions as bag slots, so refuse startup until the
# coordinated install records and verifies every server/client binary hash.
$activationPath = Join-Path $root 'Server\inventory88-activation.json'
if (-not (Test-Path -LiteralPath $activationPath -PathType Leaf)) {
  throw '88-slot inventory database is active, but the coordinated Original binary install has not been recorded.'
}
$activation = Get-Content -LiteralPath $activationPath -Raw | ConvertFrom-Json
if ($activation.layout -cne 'inventory88-v2' -or $activation.voice -cne 'voice-control-v1') {
  throw 'Original binary activation layout or voice profile does not match the database and source.'
}
$expectedBinaries = @($servers + 'Client\Neuz.exe' + $voiceBinaries)
if (@($activation.binaries).Count -ne $expectedBinaries.Count) {
  throw 'Original binary activation manifest has an incomplete program set.'
}

$voiceServiceConfig = Join-Path $root 'Server\Resource\VoiceRelayService.json'
$voiceWorldConfig = Join-Path $root 'Server\Resource\VoiceRelay.ini'
$voiceClientConfig = Join-Path $root 'Client\VoiceRelay.ini'
foreach ($file in @($voiceServiceConfig,$voiceWorldConfig,$voiceClientConfig)) {
  if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing paired voice configuration: $file" }
}
$voiceConfigPaths = @('Server\Resource\VoiceRelay.ini','Server\Resource\VoiceRelayService.json','Client\VoiceRelay.ini')
if (@($activation.voiceConfigs).Count -ne $voiceConfigPaths.Count) {
  throw 'Original voice configuration activation manifest is incomplete.'
}
foreach ($relativePath in $voiceConfigPaths) {
  $entries = @($activation.voiceConfigs | Where-Object { $_.path -ceq $relativePath })
  if ($entries.Count -ne 1 -or
      (Get-FileHash -LiteralPath (Join-Path $root $relativePath) -Algorithm SHA256).Hash -cne
        [string]$entries[0].sha256) {
    throw "Original voice configuration changed since activation: $relativePath"
  }
}
$voice = Get-Content -LiteralPath $voiceServiceConfig -Raw | ConvertFrom-Json
function Read-VoiceIni([string]$file,[string]$name) {
  $lines = @(Get-Content -LiteralPath $file | Where-Object { $_ -match "^$name=(.*)$" })
  if ($lines.Count -ne 1) { throw "Missing or duplicate $name in $file" }
  return $lines[0].Substring($name.Length + 1).Trim()
}
if ($voice.controlPipe -cne (Read-VoiceIni $voiceWorldConfig 'ControlPipe') -or
    $voice.protectedControlKey -cne (Read-VoiceIni $voiceWorldConfig 'ProtectedKeyFile') -or
    [string]$voice.port -cne (Read-VoiceIni $voiceClientConfig 'Port') -or
    [string]::IsNullOrWhiteSpace((Read-VoiceIni $voiceClientConfig 'Host')) -or
    [string]::IsNullOrWhiteSpace((Read-VoiceIni $voiceClientConfig 'ServerName'))) {
  throw 'Voice relay, World, and Neuz configuration values are not paired.'
}
foreach ($file in @($voice.serverCertificate,$voice.serverPrivateKey,$voice.protectedControlKey,
                    (Read-VoiceIni $voiceClientConfig 'CaFile'))) {
  if (-not [IO.Path]::IsPathRooted([string]$file) -or
      -not (Test-Path -LiteralPath ([string]$file) -PathType Leaf)) {
    throw "Voice certificate or protected key file is missing: $file"
  }
}
foreach ($relativePath in $expectedBinaries) {
  $entries = @($activation.binaries | Where-Object { $_.path -ceq $relativePath })
  if ($entries.Count -ne 1 -or [string]$entries[0].sha256 -cnotmatch '^[A-Fa-f0-9]{64}$') {
    throw "Original binary activation manifest is missing or duplicates $relativePath."
  }
  $installed = Join-Path $root $relativePath
  if (-not (Test-Path -LiteralPath $installed -PathType Leaf) -or
      (Get-FileHash -LiteralPath $installed -Algorithm SHA256).Hash -cne $entries[0].sha256.ToUpperInvariant()) {
    throw "Original binary differs from coordinated 88-slot release: $relativePath"
  }
}

# Never skip a running server. A copied server with the same process name is also
# a conflict, and mixing it with the Original pair would invalidate the save test.
$names = @(($servers + $voiceBinaries) | ForEach-Object { [IO.Path]::GetFileNameWithoutExtension($_) })
$running = @(Get-CimInstance Win32_Process | Where-Object {
  $names -contains [IO.Path]::GetFileNameWithoutExtension($_.Name)
})
if ($running.Count -gt 0) {
  $details = ($running | ForEach-Object { "$($_.Name) PID=$($_.ProcessId) $($_.ExecutablePath)" }) -join '; '
  throw "Server processes are already running. Stop them cleanly before starting Original: $details"
}
Write-Output 'Original paths, DSN, SQL target, schema, resource parity, voice configuration, and process checks passed.'
if ($PreflightOnly) { return }

& (Join-Path $root 'scripts\Start-VoiceRelay.ps1') -ConfigPath $voiceServiceConfig
if (-not $?) { throw 'Voice relay did not start.' }
foreach ($relativePath in $servers) {
  $exe = Join-Path $root $relativePath
  $name = [IO.Path]::GetFileNameWithoutExtension($exe)
  $savedProfile = [Environment]::GetEnvironmentVariable($profileName, 'Process')
  try {
    # Start-Process inherits this environment. Scope the final save profile
    # to WorldServer and DatabaseServer only.
    if ($name -in @('DatabaseServer', 'WorldServer')) {
      [Environment]::SetEnvironmentVariable($profileName, $profileValue, 'Process')
    } else {
      [Environment]::SetEnvironmentVariable($profileName, $null, 'Process')
    }
    $started = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe) -WindowStyle Normal -PassThru
  } finally {
    [Environment]::SetEnvironmentVariable($profileName, $savedProfile, 'Process')
  }
  Start-Sleep -Seconds 6
  $started.Refresh()
  if ($started.HasExited) {
    throw "$name exited during startup (exit code $($started.ExitCode)). Leave the other server windows open for diagnosis."
  }
  Write-Output "$name started (PID $($started.Id))"
}
Write-Output 'Waiting for WorldServer to load (about 30 seconds)...'
Start-Sleep -Seconds 30
$started.Refresh()
if ($started.HasExited) { throw "WorldServer exited during load (exit code $($started.ExitCode))." }
if (-not $NoClient) {
  Start-Process -FilePath (Join-Path $client 'Neuz.exe') -ArgumentList 'sunkist' -WorkingDirectory $client -WindowStyle Normal
  Write-Output 'Original client started.'
}
