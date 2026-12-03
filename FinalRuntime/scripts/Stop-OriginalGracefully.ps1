param(
    [switch]$PreflightOnly,
    [ValidateRange(1,60)][int]$WaitSeconds = 15
)

$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Split-Path $PSScriptRoot -Parent)).TrimEnd('\')
if (-not [string]::Equals($root, 'C:\Users\jenca\FlyffOriginalV5', [StringComparison]::OrdinalIgnoreCase)) {
    throw 'This shutdown script must run from the canonical Original folder.'
}

function OriginalProcess([string]$name) {
    $matches = @(Get-Process -Name $name -ErrorAction SilentlyContinue)
    foreach ($process in $matches) {
        $path = $process.Path
        if (-not $path -or -not $path.StartsWith($root + '\', [StringComparison]::OrdinalIgnoreCase)) {
            throw "Refusing to act on $name outside Original: PID $($process.Id)"
        }
    }
    return $matches
}

if (@(OriginalProcess 'Neuz').Count) {
    throw 'A Neuz client is still open. Log out normally and close it before server shutdown.'
}

$order = @('WorldServer','LoginServer','CacheServer','CoreServer','DatabaseServer','Certifier','AccountServer')
foreach ($name in $order) { [void](OriginalProcess $name) }
[void](OriginalProcess 'VoiceRelayServer')
if ($PreflightOnly) {
    Write-Output 'Original client is closed and all matching server processes belong to Original.'
    return
}

foreach ($name in $order) {
    foreach ($process in @(OriginalProcess $name)) {
        if (-not $process.CloseMainWindow()) {
            throw "$name PID $($process.Id) has no closable window; no forced shutdown was attempted."
        }
        if (-not $process.WaitForExit($WaitSeconds * 1000)) {
            throw "$name PID $($process.Id) did not exit within $WaitSeconds seconds; no forced shutdown was attempted."
        }
        Write-Output "$name PID $($process.Id) closed normally."
    }
}

# The voice relay holds no character saves and has no GUI close message.
foreach ($process in @(OriginalProcess 'VoiceRelayServer')) {
    Stop-Process -Id $process.Id -ErrorAction Stop
    Write-Output "VoiceRelayServer PID $($process.Id) stopped after the game servers."
}
