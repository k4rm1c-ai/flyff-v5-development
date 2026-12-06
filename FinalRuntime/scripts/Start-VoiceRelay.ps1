param(
    [Parameter(Mandatory = $true)][string]$ConfigPath
)
$ErrorActionPreference = 'Stop'

$original = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $original 'Server\Resource\VoiceRelayServer.exe'
if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
    throw 'Build the Original voice relay before starting it.'
}
$configFile = (Resolve-Path -LiteralPath $ConfigPath).Path
$config = Get-Content -LiteralPath $configFile -Raw | ConvertFrom-Json
$listen = [string]$config.listenHost
$port = [int]$config.port
$pipe = [string]$config.controlPipe
if ([string]::IsNullOrWhiteSpace($listen) -or $port -lt 1 -or $port -gt 65535) {
    throw 'A listen host and valid TCP port are required.'
}
if (-not $pipe.StartsWith('\\.\pipe\') -or
    $pipe.Substring(9).Length -lt 1 -or
    $pipe.Substring(9).Contains('\') -or
    $pipe.Substring(9).Contains('/')) {
    throw 'The control pipe must be a single local Windows named-pipe name.'
}
function Resolve-VoiceFile([object]$value, [string]$label) {
    $path = [string]$value
    if (-not [IO.Path]::IsPathRooted($path)) {
        throw "$label must use an absolute path outside this example config."
    }
    return (Resolve-Path -LiteralPath $path -ErrorAction Stop).Path
}
$certificate = Resolve-VoiceFile $config.serverCertificate 'Server certificate'
$privateKey = Resolve-VoiceFile $config.serverPrivateKey 'Server private key'
$protectedKey = Resolve-VoiceFile $config.protectedControlKey 'Protected control key'
if ($certificate -eq $privateKey -or $privateKey -eq $protectedKey) {
    throw 'Certificate, TLS key, and protected control key must be separate files.'
}

$start = [Diagnostics.ProcessStartInfo]::new($exe)
$start.UseShellExecute = $false
$start.CreateNoWindow = $true
$start.WindowStyle = [Diagnostics.ProcessWindowStyle]::Hidden
$start.WorkingDirectory = Join-Path $original 'Server\Resource'
$relayArguments = @($listen, [string]$port, $pipe,
                    $certificate, $privateKey, $protectedKey)
if ($null -ne $start.PSObject.Properties['ArgumentList']) {
    foreach ($argument in $relayArguments) {
        [void]$start.ArgumentList.Add($argument)
    }
} else {
    # Windows PowerShell 5.1 uses .NET Framework, without ArgumentList.
    # These are host, port, pipe name and absolute file paths. Reject
    # ambiguous quoting rather than allowing unexpected argument parsing.
    $quotedArguments = foreach ($argument in $relayArguments) {
        if ($argument -match '["\r\n]' -or $argument.EndsWith('\')) {
            throw 'Unsupported voice relay argument quoting.'
        }
        '"' + $argument + '"'
    }
    $start.Arguments = $quotedArguments -join ' '
}
$process = [Diagnostics.Process]::Start($start)
if (-not $process) { throw 'Voice relay process did not start.' }
Start-Sleep -Milliseconds 500
if ($process.HasExited) {
    throw "Voice relay exited during startup with code $($process.ExitCode)."
}
Write-Output "Voice relay started (PID $($process.Id))."
