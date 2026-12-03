# Compatibility entry point for the Original Stop Servers launcher.
# It requires a normally closed client and never force-kills game servers.
& (Join-Path $PSScriptRoot 'Stop-OriginalGracefully.ps1') @args
if (-not $?) { exit 1 }
