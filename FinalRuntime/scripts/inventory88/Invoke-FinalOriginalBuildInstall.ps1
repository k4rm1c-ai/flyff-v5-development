# Build the eight normal Original programs, then install the same hashed set.
# BuildOnly writes only to Original Run and may run while installed programs are active.
# AuditOnly and Install require every game program to be stopped.
param(
    [switch]$AuditOnly,
    [switch]$BuildOnly,
    [switch]$Install,
    [switch]$Incremental
)
$ErrorActionPreference = 'Stop'
if ($Incremental -and -not $BuildOnly) { throw '-Incremental is valid only with -BuildOnly.' }
if ([int]$AuditOnly.IsPresent + [int]$BuildOnly.IsPresent + [int]$Install.IsPresent -ne 1) {
    throw 'Specify exactly one of -AuditOnly, -BuildOnly, or -Install.'
}
$root = 'C:\Users\jenca\FlyffOriginalV5'
$resolved = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..'))
if (-not [string]::Equals($resolved.TrimEnd('\'),$root,[StringComparison]::OrdinalIgnoreCase)) {
    throw 'This script must run from the canonical Original folder.'
}
$msbuild = 'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\MSBuild\Current\Bin\MSBuild.exe'
$manifestPath = Join-Path $root 'Source\docs\integration\inventory88-final-build-manifest.json'
$activationPath = Join-Path $root 'Server\inventory88-activation.json'
$programs = @(
    @{name='AccountServer'; run='Run\Server\Program\AccountServer\AccountServer.exe'; installed='Server\Program\AccountServer\AccountServer.exe'},
    @{name='Certifier'; run='Run\Server\Program\Certifier\Certifier.exe'; installed='Server\Program\Certifier\Certifier.exe'},
    @{name='DatabaseServer'; run='Run\Server\Resource\DatabaseServer.exe'; installed='Server\Resource\DatabaseServer.exe'},
    @{name='CoreServer'; run='Run\Server\Program\CoreServer\CoreServer.exe'; installed='Server\Program\CoreServer\CoreServer.exe'},
    @{name='CacheServer'; run='Run\Server\Program\CacheServer\CacheServer.exe'; installed='Server\Program\CacheServer\CacheServer.exe'},
    @{name='LoginServer'; run='Run\Server\Program\LoginServer\LoginServer.exe'; installed='Server\Program\LoginServer\LoginServer.exe'},
    @{name='WorldServer'; run='Run\Server\Resource\WorldServer.exe'; installed='Server\Resource\WorldServer.exe'},
    @{name='Neuz'; run='Run\Client\Neuz.exe'; installed='Client\Neuz.exe'}
)
$voicePrograms = @(
    @{name='VoiceRelayServer'; run='Run\VoiceRelayServer.exe'; installed='Server\Resource\VoiceRelayServer.exe'},
    @{name='VoiceKeyTool'; run='Run\VoiceKeyTool.exe'; installed='Server\Resource\VoiceKeyTool.exe'}
)
$installedPrograms = @($programs + $voicePrograms)
$voiceConfigPaths = @('Server\Resource\VoiceRelay.ini','Server\Resource\VoiceRelayService.json','Client\VoiceRelay.ini')
function Hash([string]$path) { return (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash }
function Check-Projects {
    foreach ($p in $programs) {
        $project = Join-Path $root "Source\Program\$($p.name)\$($p.name).vcxproj"
        [xml]$xml = Get-Content -LiteralPath $project
        $group = @($xml.Project.ItemDefinitionGroup | Where-Object {
            $_.Condition -eq "'`$(Configuration)|`$(Platform)'=='Release|Win32'"
        })
        if ($group.Count -ne 1) { throw "Missing normal Release|Win32 profile: $project" }
        $defs = @($group[0].ClCompile.PreprocessorDefinitions,
                  $group[0].ResourceCompile.PreprocessorDefinitions,
                  $group[0].Midl.PreprocessorDefinitions) | Where-Object { $_ }
        if ($defs.Count -ne 3 -or @($defs | Where-Object {
            $_ -notmatch '(?:^|;)__INVENTORY_88_SLOTS(?:;|$)' -or
            $_ -notmatch '(?:^|;)__SOCKET_V2_LAYOUT(?:;|$)' -or
            $_ -notmatch '(?:^|;)__SOCKET_V2_GAMEPLAY_READY(?:;|$)' -or
            $_ -notmatch '(?:^|;)__FV5_ISOLATED_PORTS(?:;|$)'
        }).Count) { throw "88-slot, socket V2, or isolated-port definition missing: $project" }
        if ($p.name -in @('DatabaseServer','WorldServer') -and
            $group[0].ClCompile.PreprocessorDefinitions -notlike '*__FV5_FINAL_FVS2*') {
            throw "Final FVS2 profile missing: $project"
        }
        if ($p.name -in @('WorldServer','Neuz') -and @($defs | Where-Object {
            $_ -notmatch '(?:^|;)__VOICE_CONTROL_V1(?:;|$)'
        }).Count) { throw "Paired voice control profile missing: $project" }
    }
}
function Source-Fingerprint {
    $source = Join-Path $root 'Source\Program'
    $files = @(Get-ChildItem -LiteralPath $source -Recurse -File | Where-Object {
        $_.Extension -in @('.cpp','.c','.h','.hpp','.inc','.rc','.def','.vcxproj')
    } | Sort-Object FullName)
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        foreach ($file in $files) {
            $relative = $file.FullName.Substring($source.Length + 1).ToLowerInvariant()
            $line = "$relative|$(Hash $file.FullName)`n"
            $bytes = [Text.Encoding]::UTF8.GetBytes($line)
            [void]$sha.TransformBlock($bytes,0,$bytes.Length,$bytes,0)
        }
        [void]$sha.TransformFinalBlock([byte[]]::new(0),0,0)
        return [BitConverter]::ToString($sha.Hash).Replace('-','')
    } finally { $sha.Dispose() }
}
function Check-Processes {
    $names = @($installedPrograms | ForEach-Object { "$($_.name).exe" })
    $running = @(Get-CimInstance Win32_Process | Where-Object { $names -contains $_.Name })
    if ($running.Count) {
        throw "Game programs are running: $(($running | ForEach-Object { "$($_.Name) PID=$($_.ProcessId)" }) -join ', ')"
    }
}
Check-Projects
if (-not $BuildOnly) { Check-Processes }
if ($AuditOnly) {
    Write-Output "Eight normal Original Release|Win32 project profiles and stopped-process gate passed. Source fingerprint: $(Source-Fingerprint)"
    return
}
if ($BuildOnly) {
    if (-not (Test-Path -LiteralPath $msbuild -PathType Leaf)) { throw 'MSBuild is missing.' }
    & (Join-Path $root 'scripts\Build-VoiceDependencies.ps1')
    if (-not $?) { throw 'Original voice dependency build failed.' }
    foreach ($p in $programs) {
        $project = Join-Path $root "Source\Program\$($p.name)\$($p.name).vcxproj"
        $target=if($Incremental){'/t:Build'}else{'/t:Rebuild'}
        & $msbuild $project $target '/p:Configuration=Release' '/p:Platform=Win32' '/m:1' '/v:minimal'
        if ($LASTEXITCODE -ne 0) { throw "Normal Original build failed: $($p.name)" }
    }
    & (Join-Path $root 'Source\Program\VoiceRelay\build-relay.cmd')
    if ($LASTEXITCODE -ne 0) { throw 'Normal Original voice relay build failed.' }
    $entries = @($installedPrograms | ForEach-Object {
        $output = Join-Path $root $_.run
        if (-not (Test-Path -LiteralPath $output -PathType Leaf)) { throw "Missing build output: $output" }
        [ordered]@{name=$_.name; path=$_.installed; runPath=$_.run; sha256=(Hash $output); bytes=(Get-Item -LiteralPath $output).Length}
    })
    $configEntries = @($voiceConfigPaths | ForEach-Object {
        $config = Join-Path $root $_
        if (-not (Test-Path -LiteralPath $config -PathType Leaf)) { throw "Missing voice config: $config" }
        [ordered]@{path=$_;sha256=(Hash $config)}
    })
    $manifest = [ordered]@{kind='inventory88-final-original-build';layout='inventory88-fashion31-v3';socketLayout='socket-v2';voice='voice-control-v1';builtUtc=[DateTime]::UtcNow.ToString('o');sourceFingerprint=(Source-Fingerprint);binaries=$entries;voiceConfigs=$configEntries}
    $manifest | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $manifestPath -Encoding utf8
    Write-Output "Built eight game programs and two voice tools in Original. Manifest: $manifestPath"
    return
}

if (-not (Test-Path -LiteralPath $manifestPath -PathType Leaf)) { throw 'Final build manifest is missing.' }
$manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
if ($manifest.kind -cne 'inventory88-final-original-build' -or $manifest.layout -cne 'inventory88-fashion31-v3' -or
    $manifest.socketLayout -cne 'socket-v2' -or $manifest.voice -cne 'voice-control-v1' -or
    @($manifest.binaries).Count -ne $installedPrograms.Count -or
    @($manifest.voiceConfigs).Count -ne $voiceConfigPaths.Count -or
    $manifest.sourceFingerprint -cne (Source-Fingerprint)) {
    throw 'Final build manifest is stale or incomplete.'
}
foreach ($p in $installedPrograms) {
    $entry = @($manifest.binaries | Where-Object { $_.name -ceq $p.name -and $_.path -ceq $p.installed -and $_.runPath -ceq $p.run })
    if ($entry.Count -ne 1 -or (Hash (Join-Path $root $p.run)) -cne $entry[0].sha256) {
        throw "Final build output differs from manifest: $($p.name)"
    }
}
foreach ($relativePath in $voiceConfigPaths) {
    $entry = @($manifest.voiceConfigs | Where-Object { $_.path -ceq $relativePath })
    if ($entry.Count -ne 1 -or (Hash (Join-Path $root $relativePath)) -cne $entry[0].sha256) {
        throw "Voice configuration changed since final build: $relativePath"
    }
}
$connection = New-Object Data.SqlClient.SqlConnection('Server=lpc:localhost\CIFRAPORTDEV;Database=CHARACTER_01_DBF;Integrated Security=SSPI;Connect Timeout=5;Application Name=Inventory88 final install gate')
try {
    $connection.Open(); $command = $connection.CreateCommand()
    $command.CommandText = "SELECT CASE WHEN COL_LENGTH('dbo.INVENTORY_TBL','inventory_format_version') IS NOT NULL THEN 1 ELSE 0 END"
    if ([int]$command.ExecuteScalar() -ne 1) { throw 'Inventory format column is missing.' }
    $command.CommandText = 'SELECT COUNT(*) FROM dbo.INVENTORY_TBL WHERE inventory_format_version<>3'
    if ([int]$command.ExecuteScalar() -ne 0) { throw 'Legacy inventory rows remain.' }
    $command.CommandText = @'
SELECT CASE WHEN OBJECT_ID(N'dbo.ITEM_SOCKET_V1_TBL',N'U') IS NOT NULL
              AND OBJECT_ID(N'dbo.ITEM_SOCKET_V2_TBL',N'U') IS NOT NULL
              AND COL_LENGTH(N'dbo.ITEM_SOCKET_V2_TBL',N'card7') IS NOT NULL
              AND COL_LENGTH(N'dbo.ITEM_SOCKET_V2_TBL',N'schema_version') IS NOT NULL
            THEN 1 ELSE 0 END
'@
    if ([int]$command.ExecuteScalar() -ne 1) { throw 'Paired socket V1/V2 tables or eight-card V2 columns are missing.' }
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
SELECT COUNT_BIG(*) FROM (
    SELECT owner_player_id,container_kind,bank_slot,item_slot,item_id,item_serial,
           socket_count,card0,card1,card2,card3
    FROM dbo.ITEM_SOCKET_V1_TBL
    EXCEPT
    SELECT owner_player_id,container_kind,bank_slot,item_slot,item_id,item_serial,
           socket_count,card0,card1,card2,card3
    FROM dbo.ITEM_SOCKET_V2_TBL
) AS missing_v2
'@
    if ([long]$command.ExecuteScalar() -ne 0) { throw 'Socket V1 rows have not all migrated to V2.' }
    $command.CommandText = 'SELECT COUNT_BIG(*) FROM dbo.ITEM_SOCKET_V2_TBL WHERE schema_version<>2 OR socket_count NOT BETWEEN 1 AND 8'
    if ([long]$command.ExecuteScalar() -ne 0) { throw 'Socket V2 contains incompatible rows.' }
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

$backupDir = Join-Path $root ('Server\Backups\inventory88-install-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
if (Test-Path -LiteralPath $backupDir) { throw 'Binary backup folder already exists.' }
[void](New-Item -ItemType Directory -Path $backupDir)
$previousExists = @{}
foreach ($p in $installedPrograms) {
    $source = Join-Path $root $p.installed
    $target = Join-Path $backupDir $p.installed
    $previousExists[$p.installed] = Test-Path -LiteralPath $source -PathType Leaf
    if (-not $previousExists[$p.installed]) { continue }
    [void](New-Item -ItemType Directory -Path (Split-Path $target -Parent) -Force)
    Copy-Item -LiteralPath $source -Destination $target -ErrorAction Stop
    if ((Hash $source) -cne (Hash $target)) { throw "Binary backup failed: $source" }
}
$configPreviouslyExists = @{}
foreach ($relativePath in $voiceConfigPaths) {
    $source = Join-Path $root $relativePath
    $configPreviouslyExists[$relativePath] = Test-Path -LiteralPath $source -PathType Leaf
    if ($configPreviouslyExists[$relativePath]) {
        $target = Join-Path $backupDir $relativePath
        [void](New-Item -ItemType Directory -Path (Split-Path $target -Parent) -Force)
        Copy-Item -LiteralPath $source -Destination $target -ErrorAction Stop
        if ((Hash $source) -cne (Hash $target)) { throw "Voice configuration backup failed: $source" }
    }
}
$oldActivation = Join-Path $backupDir 'inventory88-activation.json'
if (Test-Path -LiteralPath $activationPath) { Copy-Item -LiteralPath $activationPath -Destination $oldActivation }
try {
    foreach ($p in $installedPrograms) {
        Copy-Item -LiteralPath (Join-Path $root $p.run) -Destination (Join-Path $root $p.installed) -Force
        if ((Hash (Join-Path $root $p.installed)) -cne (Hash (Join-Path $root $p.run))) {
            throw "Installed binary hash mismatch: $($p.name)"
        }
    }
    $activation = [ordered]@{layout='inventory88-fashion31-v3';socketLayout='socket-v2';voice='voice-control-v1';builtUtc=$manifest.builtUtc;binaries=@($manifest.binaries | ForEach-Object { [ordered]@{path=$_.path;sha256=$_.sha256} });voiceConfigs=$manifest.voiceConfigs}
    $activation | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $activationPath -Encoding utf8
    & (Join-Path $root 'scripts\start-original.ps1') -PreflightOnly -NoClient
    if (-not $?) { throw 'Original launcher preflight failed after install.' }
    Write-Output "Installed eight game programs and two voice tools. Binary backup: $backupDir"
} catch {
    $reason = $_
    foreach ($p in $installedPrograms) {
        $installed = Join-Path $root $p.installed
        if ($previousExists[$p.installed]) {
            Copy-Item -LiteralPath (Join-Path $backupDir $p.installed) -Destination $installed -Force
        } elseif (Test-Path -LiteralPath $installed -PathType Leaf) {
            Remove-Item -LiteralPath $installed -Force
        }
    }
    foreach ($relativePath in $voiceConfigPaths) {
        $oldConfig = Join-Path $backupDir $relativePath
        if (Test-Path -LiteralPath $oldConfig -PathType Leaf) {
            Copy-Item -LiteralPath $oldConfig -Destination (Join-Path $root $relativePath) -Force
        } elseif (-not $configPreviouslyExists[$relativePath] -and
                  (Test-Path -LiteralPath (Join-Path $root $relativePath) -PathType Leaf)) {
            Remove-Item -LiteralPath (Join-Path $root $relativePath) -Force
        }
    }
    if (Test-Path -LiteralPath $oldActivation) {
        Copy-Item -LiteralPath $oldActivation -Destination $activationPath -Force
    } else {
        '{"layout":"inactive","binaries":[]}' | Set-Content -LiteralPath $activationPath -Encoding utf8
    }
    throw "Final install failed; installed binaries restored from $backupDir. Cause: $reason"
}
