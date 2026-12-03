param(
    [string]$Run = 'C:\Users\jenca\FlyffOriginalV5\Run',
    [string]$Pipe = '\\.\pipe\FlyffVoiceOriginalQA',
    [string]$Port = '44999'
)
$ErrorActionPreference = 'Stop'
$cert = Join-Path $Run 'voice-qa-certs'
$key = Join-Path $Run 'voice-qa-key.dpapi'
$tokenA = Join-Path $Run 'voice-qa-token-a.bin'
$tokenB = Join-Path $Run 'voice-qa-token-b.bin'
if (-not (Test-Path -LiteralPath $key)) { throw 'Protected QA key missing' }
$processes = @()
function Start-VoiceFixture([string]$exe, [string[]]$arguments, [bool]$capture) {
    $info = [System.Diagnostics.ProcessStartInfo]::new($exe)
    foreach ($argument in $arguments) { $info.ArgumentList.Add($argument) }
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardOutput = $capture
    $info.RedirectStandardError = $capture
    return [System.Diagnostics.Process]::Start($info)
}
try {
    $relay = Start-VoiceFixture (Join-Path $Run 'VoiceRelayServer.exe') @(
        '127.0.0.1', $Port, $Pipe, (Join-Path $cert 'server.crt'),
        (Join-Path $cert 'server.key'), $key) $false
    $processes += $relay
    $ready = $false
    for ($attempt = 0; $attempt -lt 100; $attempt++) {
        if ($relay.HasExited) { throw "Relay exited $($relay.ExitCode)" }
        if (Get-NetTCPConnection -LocalPort ([int]$Port) -State Listen -ErrorAction SilentlyContinue |
            Where-Object OwningProcess -eq $relay.Id) { $ready = $true; break }
        Start-Sleep -Milliseconds 20
    }
    if (-not $ready) { throw 'Relay did not listen' }
    $before = if (Test-Path -LiteralPath $tokenA) { (Get-Item -LiteralPath $tokenA).LastWriteTimeUtc } else { [datetime]::MinValue }
    $world = Start-VoiceFixture (Join-Path $Run 'VoiceConnectedWorld.exe') @($key,$Pipe,$tokenA,$tokenB) $false
    $processes += $world
    $ready = $false
    for ($attempt = 0; $attempt -lt 100; $attempt++) {
        if ($world.HasExited) { throw "World producer exited $($world.ExitCode)" }
        if ((Test-Path -LiteralPath $tokenA) -and
            (Get-Item -LiteralPath $tokenA).LastWriteTimeUtc -gt $before) { $ready = $true; break }
        Start-Sleep -Milliseconds 20
    }
    if (-not $ready) { throw 'World tokens were not delivered' }
    $receiver = Start-VoiceFixture (Join-Path $Run 'VoiceConnectedClient.exe') @(
        '127.0.0.1',$Port,(Join-Path $cert 'ca.crt'),'43',$tokenB,'receive') $true
    $processes += $receiver
    Start-Sleep -Milliseconds 500
    $sender = Start-VoiceFixture (Join-Path $Run 'VoiceConnectedClient.exe') @(
        '127.0.0.1',$Port,(Join-Path $cert 'ca.crt'),'42',$tokenA,'send') $true
    $processes += $sender
    if (-not $sender.WaitForExit(8000) -or -not $receiver.WaitForExit(8000)) {
        throw 'Voice client timed out'
    }
    $senderText = $sender.StandardOutput.ReadToEnd() + $sender.StandardError.ReadToEnd()
    $receiverText = $receiver.StandardOutput.ReadToEnd() + $receiver.StandardError.ReadToEnd()
    if ($sender.ExitCode -ne 0 -or $receiver.ExitCode -ne 0) {
        throw "Voice exchange failed sender=$($sender.ExitCode) receiver=$($receiver.ExitCode): $senderText $receiverText"
    }
    Write-Output $senderText.Trim()
    Write-Output $receiverText.Trim()
    Write-Output 'PASS: protected key, World control, two one-use binds, verified TLS, relayed Opus'
} finally {
    foreach ($process in $processes) {
        if ($process -and -not $process.HasExited) { $process.Kill(); $process.WaitForExit(2000) | Out-Null }
        if ($process) { $process.Dispose() }
    }
}
