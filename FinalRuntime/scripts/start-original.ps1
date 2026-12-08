# Start the final Original V5 servers in order, then optionally the client.
# -PreflightOnly checks paths, SQL, and running servers without launching anything.
param([switch]$NoClient, [switch]$PreflightOnly, [switch]$CollectionGmQa)

$ErrorActionPreference = 'Stop'
$expectedRoot = 'C:\Users\jenca\FlyffOriginalV5'
$root = [IO.Path]::GetFullPath((Split-Path $PSScriptRoot -Parent)).TrimEnd('\')
if (-not [string]::Equals($root, $expectedRoot, [StringComparison]::OrdinalIgnoreCase)) {
  throw "This launcher must run from $expectedRoot. Actual root: $root"
}
$activationPath = Join-Path $root 'Server\inventory88-activation.json'
if (-not (Test-Path -LiteralPath $activationPath -PathType Leaf)) { throw 'Original binary activation record is missing.' }
$activation = Get-Content -LiteralPath $activationPath -Raw | ConvertFrom-Json
switch ($activation.layout) {
  'inventory88-v2' { $expectedInventoryVersion = 2; $expectedInventoryGuard = 'Inventory 88 row version required' }
  'inventory88-fashion31-v3' { $expectedInventoryVersion = 3; $expectedInventoryGuard = 'Inventory 88+31 row version required' }
  default { throw 'Unknown Original inventory binary activation layout.' }
}
$cacheIni = Join-Path $root 'Server\Program\CacheServer\CacheServer.ini'
if (-not (Test-Path -LiteralPath $cacheIni -PathType Leaf)) {
  throw "Missing Original CacheServer configuration: $cacheIni"
}
$cachePortLines = @(Get-Content -LiteralPath $cacheIni | Where-Object { $_ -match '^\s*Port(?:\s|$)' })
if ($cachePortLines.Count -ne 1 -or $cachePortLines[0] -notmatch '^\s*Port\s+32107\s*$') {
  throw 'Original CacheServer.ini must contain exactly one active Port 32107 line to match Neuz.'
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
  (SELECT COUNT(*) FROM sys.sql_modules WHERE object_id IN(
     OBJECT_ID(N'dbo.PK_FVS2_DROP_STAGE_V1'), OBJECT_ID(N'dbo.PK_FVS2_CLAIM_STAGE_V1'))
     AND uses_quoted_identifier=1 AND uses_ansi_nulls=1)=2
  AND (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.PK_FVS2_DROP_STAGE_V1'))=26
  AND (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.PK_FVS2_CLAIM_STAGE_V1'))=7
  AND (SELECT COUNT(*) FROM sys.parameters WHERE object_id IN(
     OBJECT_ID(N'dbo.PK_FVS2_DROP_STAGE_V1'),OBJECT_ID(N'dbo.PK_FVS2_CLAIM_STAGE_V1'))
     AND name=N'@admitted_filetime_ms' AND TYPE_NAME(user_type_id)=N'bigint')=2
THEN 1 ELSE 0 END
'@
  if ([int]$command.ExecuteScalar() -ne 1) {
    throw 'PK admission-time migration required. Recovery journals retained; do not start or install until SQL acceptance.'
  }
  $command.CommandText = @'
SELECT CASE WHEN
  COL_LENGTH(N'dbo.INVENTORY_TBL', N'inventory_format_version') IS NOT NULL AND
  CHARINDEX(N'DATALENGTH(@im_Inventory) > 32767', OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P'))) > 0 AND
  CHARINDEX(N'$expectedInventoryGuard', OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR', N'P'))) > 0
THEN 1 ELSE 0 END
'@
  $command.CommandText = $command.CommandText.Replace('$expectedInventoryGuard', $expectedInventoryGuard)
  if ([int]$command.ExecuteScalar() -ne 1) {
    throw 'Original character database has not completed the 88-slot inventory procedure cutover.'
  }
  $command.CommandText = "SELECT COUNT(*) FROM dbo.INVENTORY_TBL WHERE inventory_format_version<>$expectedInventoryVersion"
  if ([int]$command.ExecuteScalar() -ne 0) {
    throw 'Original character database contains inventory rows from an older slot layout.'
  }
  if ($expectedInventoryVersion -eq 3) {
    $command.CommandText = @'
SELECT CASE WHEN
    (SELECT COUNT(*) FROM dbo.BASE_VALUE_TBL WHERE g_nSex='0')=1 AND
    (SELECT COUNT(*) FROM dbo.BASE_VALUE_TBL WHERE g_nSex='1')=1 AND
    (SELECT COUNT(*) FROM dbo.BASE_VALUE_TBL)=2 AND
    NOT EXISTS (SELECT 1 FROM dbo.BASE_VALUE_TBL WHERE
       m_Inventory IS NULL OR m_apIndex IS NULL OR m_dwObjIndex IS NULL OR m_adwEquipment IS NULL OR
       RIGHT(m_Inventory,1)<>'$' OR RIGHT(m_apIndex,1)<>'$' OR RIGHT(m_dwObjIndex,1)<>'$' OR RIGHT(m_adwEquipment,1)<>'$' OR
       LEN(m_apIndex)-LEN(REPLACE(m_apIndex,'/',''))<>119 OR LEN(m_dwObjIndex)-LEN(REPLACE(m_dwObjIndex,'/',''))<>119 OR LEN(m_adwEquipment)-LEN(REPLACE(m_adwEquipment,'/',''))<>31) AND
    NOT EXISTS (SELECT 1 FROM dbo.INVENTORY_TBL WHERE
       inventory_format_version IS NULL OR inventory_format_version<>3 OR m_Inventory IS NULL OR m_apIndex IS NULL OR m_dwObjIndex IS NULL OR m_adwEquipment IS NULL OR
       RIGHT(m_Inventory,1)<>'$' OR RIGHT(m_apIndex,1)<>'$' OR RIGHT(m_dwObjIndex,1)<>'$' OR RIGHT(m_adwEquipment,1)<>'$' OR
       LEN(m_apIndex)-LEN(REPLACE(m_apIndex,'/',''))<>119 OR LEN(m_dwObjIndex)-LEN(REPLACE(m_dwObjIndex,'/',''))<>119 OR LEN(m_adwEquipment)-LEN(REPLACE(m_adwEquipment,'/',''))<>31) AND
    (SELECT COUNT(*) FROM sys.check_constraints WHERE name IN (N'CK_ORIGINAL_STARTER119_V1',N'CK_ORIGINAL_INVENTORY119_V1') AND is_disabled=0 AND is_not_trusted=0)=2 AND
    CHARINDEX(N'STARTER119_CREATION_GUARD_V1',OBJECT_DEFINITION(OBJECT_ID(N'dbo.CHARACTER_STR',N'P')))>0
THEN 1 ELSE 0 END
'@
    if ([int]$command.ExecuteScalar() -ne 1) {
      throw 'Original starter or character inventory layout is not verified as 88+31; apply the reviewed starter119 repair before startup.'
    }
  }
  $command.CommandText = @'
SELECT CASE WHEN
  (SELECT compatibility_level FROM sys.databases WHERE name=DB_NAME())=100 AND
  OBJECT_ID(N'dbo.GUILD_REJOIN_RECEIPT_V2', N'U') IS NOT NULL AND
  OBJECT_ID(N'dbo.GUILD_RENAME_RECEIPT_V1', N'U') IS NOT NULL AND
  COL_LENGTH(N'dbo.GUILD_RENAME_RECEIPT_V1',N'publication_id') IS NOT NULL AND
  (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.GUILD_REJOIN_RESET_V1',N'P'))=4 AND
  (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.GUILD_REJOIN_DECIDE_V2',N'P'))=8 AND
  (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.GUILD_RENAME_DECIDE_V1',N'P'))=10 AND
  (SELECT COUNT(*) FROM sys.parameters WHERE object_id=OBJECT_ID(N'dbo.GUILD_INITIAL_NAME_V1',N'P'))=4
THEN 1 ELSE 0 END
'@
  if ([int]$command.ExecuteScalar() -ne 1) { throw 'Guild scroll and initial-name migration required. Do not install or launch this candidate against an unmatched database.' }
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
if ($activation.voice -cne 'voice-control-v1') {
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
# Verify the exact three-channel routing layout before opening any server.
$channelProfile = @(
    [pscustomobject]@{Name='Bubble'; Key=101; Port=32401; PK=0; Config='WorldServer.Bubble.ini'},
    [pscustomobject]@{Name='Shade'; Key=201; Port=32501; PK=0; Config='WorldServer.Shade.ini'},
    [pscustomobject]@{Name='Iblis'; Key=301; Port=32601; PK=1; Config='WorldServer.ini'}
)
$accountConfig=Join-Path $root 'Server\Program\AccountServer\AccountServer.ini'
$coreConfig=Join-Path $root 'Server\Program\CoreServer\CoreServer.ini'
$accountRows=@(Get-Content -LiteralPath $accountConfig | Where-Object { $_ -cmatch '^\s*AddTail\(\s*1\s*,' })
if($accountRows.Count -ne 3){throw 'Expected exactly three Original channel descriptors.'}
$coreText=Get-Content -LiteralPath $coreConfig -Raw
$worldFolder=Join-Path $root 'Server\Resource'
$worlds=@()
$worldJurisdiction=$null
foreach($c in $channelProfile){
    $channelId=[int][math]::Floor($c.Key/100)
    $pattern='^\s*AddTail\(\s*1\s*,\s*'+$channelId+'\s*,\s*"'+$c.Name+'"\s*,\s*"127\.0\.0\.1"\s*,\s*1\s*,\s*1\s*,\s*1200\s*,\s*'+$c.PK+'\s*\)\s*;\s*$'
    if(@($accountRows | Where-Object {$_ -cmatch $pattern}).Count -ne 1){throw "Invalid AccountServer descriptor for $($c.Name)"}
    $keyText=$c.Key.ToString('0000')
    $matchesForKey=[regex]::Matches($coreText,'(?m)^\s*'+$keyText+'\s*\r?\n\{([\s\S]*?)^\}')
    if($matchesForKey.Count -ne 1){throw "Invalid CoreServer jurisdiction for $($c.Name)"}
    $body=$matchesForKey[0].Groups[1].Value
    if($null -eq $worldJurisdiction){$worldJurisdiction=$body}
    elseif($worldJurisdiction -cne $body){throw 'Channel world jurisdictions do not match.'}
    $cfg=Join-Path $worldFolder $c.Config
    $lines=@(Get-Content -LiteralPath $cfg)
    if(@($lines|Where-Object {$_ -cmatch ('^\s*Key\s+'+$keyText+'\s*$')}).Count -ne 1 -or
       @($lines|Where-Object {$_ -match '^\s*Key(?:\s|$)'}).Count -ne 1){throw "Wrong channel key: $cfg"}
    if(@($lines|Where-Object {$_ -cmatch '^\s*ResourceFolder\s+"\."\s*$'}).Count -ne 1){throw "Wrong resource root: $cfg"}
    foreach($switch in @('PK','PKCOST')){
        $flag=@($lines|Where-Object {$_ -match ('^\s*'+$switch+'(?:\s|$)')})
        if($flag.Count -ne $c.PK -or ($c.PK -eq 1 -and $flag[0] -cnotmatch ('^\s*'+$switch+'\s+1\s*$'))){throw "Wrong $switch switch in $cfg"}
    }
    if(@($lines|Where-Object {$_ -cmatch '^\s*18\s*$'}).Count -ne 1){throw "Missing legacy PvP/duel mode in $cfg"}
}
Write-Output 'Original paths, DSN, SQL target, schema, resource parity, voice configuration, process and three-channel routing checks passed.'
if ($PreflightOnly) { return }

& (Join-Path $root 'scripts\Start-VoiceRelay.ps1') -ConfigPath $voiceServiceConfig
if (-not $?) { throw 'Voice relay did not start.' }
# Start one shared infrastructure and three instances of the SAME canonical
# WorldServer executable. Iblis first retains the authenticated voice pipe.
$launchPlan=@()
foreach($relativePath in $servers){
  if($relativePath -notlike '*\WorldServer.exe'){
    $launchPlan += [pscustomobject]@{Path=$relativePath; Channel=$null}
  }else{
    foreach($channel in @('Iblis','Bubble','Shade')){
      $launchPlan += [pscustomobject]@{Path=$relativePath; Channel=$channel}
    }
  }
}
$coreLog=Join-Path $root 'Server\Program\CoreServer\error.log'
$coreLogBefore=if(Test-Path -LiteralPath $coreLog){(Get-Item -LiteralPath $coreLog).Length}else{0}
$channelEnv='FV5_ORIGINAL_CHANNEL'
foreach ($entry in $launchPlan) {
  $relativePath=$entry.Path
  $exe = Join-Path $root $relativePath
  $name = [IO.Path]::GetFileNameWithoutExtension($exe)
  $savedProfile = [Environment]::GetEnvironmentVariable($profileName, 'Process')
  $savedChannel = [Environment]::GetEnvironmentVariable($channelEnv,'Process')
  $savedCollectionQa = [Environment]::GetEnvironmentVariable('FV5_COLLECTION_GM_QA','Process')
  try {
    [Environment]::SetEnvironmentVariable($channelEnv,$entry.Channel,'Process')
    $collectionQaValue=if($name -eq 'WorldServer' -and $CollectionGmQa){'1'}else{$null}
    [Environment]::SetEnvironmentVariable('FV5_COLLECTION_GM_QA',$collectionQaValue,'Process')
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
    [Environment]::SetEnvironmentVariable($channelEnv,$savedChannel,'Process')
    [Environment]::SetEnvironmentVariable('FV5_COLLECTION_GM_QA',$savedCollectionQa,'Process')
  }
  if($entry.Channel){$worlds += [pscustomobject]@{Name=$entry.Channel; Process=$started}}
  Start-Sleep -Seconds 6
  $started.Refresh()
  if ($started.HasExited) {
    throw "$name exited during startup (exit code $($started.ExitCode)). Leave the other server windows open for diagnosis."
  }
  Write-Output "$name $($entry.Channel) started (PID $($started.Id))"
}
# Require each process to own its actual port and register its matching key
# with Core after this startup, not a stale line from a prior session.
$deadline=(Get-Date).AddSeconds(100)
do {
  $ready=0
  $registrationText=''
  if(Test-Path -LiteralPath $coreLog){
    $stream=[IO.File]::Open($coreLog,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
    try{
      if($stream.Length -lt $coreLogBefore){throw 'Core log was truncated during startup.'}
      $stream.Position=$coreLogBefore
      $reader=New-Object IO.StreamReader($stream)
      $registrationText=$reader.ReadToEnd()
    }finally{$stream.Dispose()}
  }
  foreach($w in $worlds){
    $w.Process.Refresh()
    if($w.Process.HasExited){throw "$($w.Name) WorldServer exited during startup."}
    $profile=@($channelProfile|Where-Object Name -ceq $w.Name)[0]
    $listen=@(Get-NetTCPConnection -State Listen -LocalPort $profile.Port -ErrorAction SilentlyContinue |
        Where-Object OwningProcess -eq $w.Process.Id)
    if($listen.Count -and $registrationText -match ('CHANNEL_REGISTER_V1 key='+$profile.Key+'(?:\s|$)')){$ready++}
  }
  if($ready -ne 3){Start-Sleep -Seconds 2}
}while($ready -ne 3 -and (Get-Date) -lt $deadline)
if($ready -ne 3){throw 'Not all three WorldServers registered and own their expected listeners. Client not launched.'}
Write-Output 'All three Original channels registered with CoreServer and own their expected listeners.' 
if (-not $NoClient) {
  Start-Process -FilePath (Join-Path $client 'Neuz.exe') -ArgumentList 'sunkist' -WorkingDirectory $client -WindowStyle Normal
  Write-Output 'Original client started.'
}
