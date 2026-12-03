param(
    [Parameter(Mandatory = $true)][string]$BackupDir
)
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..')).TrimEnd('\')
$backupRoot = [IO.Path]::GetFullPath((Join-Path $root 'Server\Backups')).TrimEnd('\')
$backup = [IO.Path]::GetFullPath($BackupDir).TrimEnd('\')
if (-not $backup.StartsWith($backupRoot + '\', [StringComparison]::OrdinalIgnoreCase) -or
    [IO.Path]::GetFileName($backup) -notlike 'inventory88-install-*' -or
    -not (Test-Path -LiteralPath $backup -PathType Container)) {
    throw 'The backup must be an existing Original inventory88-install folder.'
}
$paths = @(
    'Server\Program\AccountServer\AccountServer.exe',
    'Server\Program\Certifier\Certifier.exe',
    'Server\Resource\DatabaseServer.exe',
    'Server\Program\CoreServer\CoreServer.exe',
    'Server\Program\CacheServer\CacheServer.exe',
    'Server\Program\LoginServer\LoginServer.exe',
    'Server\Resource\WorldServer.exe',
    'Client\Neuz.exe',
    'Server\Resource\VoiceRelayServer.exe',
    'Server\Resource\VoiceKeyTool.exe'
)
$configs = @(
    'Server\Resource\VoiceRelay.ini',
    'Server\Resource\VoiceRelayService.json',
    'Client\VoiceRelay.ini'
)
$names = @($paths | ForEach-Object { [IO.Path]::GetFileName($_) })
$running = @(Get-CimInstance Win32_Process | Where-Object { $names -contains $_.Name })
if ($running.Count) { throw 'Stop all Original and copied game/voice processes before rollback.' }
foreach ($relativePath in ($paths + $configs)) {
    $old = Join-Path $backup $relativePath
    $installed = Join-Path $root $relativePath
    if (Test-Path -LiteralPath $old -PathType Leaf) {
        Copy-Item -LiteralPath $old -Destination $installed -Force
        if ((Get-FileHash -LiteralPath $old -Algorithm SHA256).Hash -cne
            (Get-FileHash -LiteralPath $installed -Algorithm SHA256).Hash) {
            throw "Rollback hash mismatch: $relativePath"
        }
    } elseif (Test-Path -LiteralPath $installed -PathType Leaf) {
        Remove-Item -LiteralPath $installed -Force
    }
}
$activation = Join-Path $root 'Server\inventory88-activation.json'
$oldActivation = Join-Path $backup 'inventory88-activation.json'
if (Test-Path -LiteralPath $oldActivation -PathType Leaf) {
    Copy-Item -LiteralPath $oldActivation -Destination $activation -Force
} else {
    '{"layout":"inactive","binaries":[]}' | Set-Content -LiteralPath $activation -Encoding utf8
}
Write-Output "Restored Original installed binaries, voice configuration, and activation from $backup"
