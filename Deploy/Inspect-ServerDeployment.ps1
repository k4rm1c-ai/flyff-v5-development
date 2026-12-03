# Read-only prerequisites for moving the seven Original V5 servers to another host.
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Split-Path $PSScriptRoot -Parent))
$names = @('AccountServer','Certifier','DatabaseServer','CoreServer','CacheServer','LoginServer','WorldServer')
$paths = @{
  AccountServer='Server\Program\AccountServer\AccountServer.exe'
  Certifier='Server\Program\Certifier\Certifier.exe'
  DatabaseServer='Server\Resource\DatabaseServer.exe'
  CoreServer='Server\Program\CoreServer\CoreServer.exe'
  CacheServer='Server\Program\CacheServer\CacheServer.exe'
  LoginServer='Server\Program\LoginServer\LoginServer.exe'
  WorldServer='Server\Resource\WorldServer.exe'
}

function Get-PeMachine([string]$path) {
  $stream = [IO.File]::OpenRead($path)
  try {
    $reader = [IO.BinaryReader]::new($stream)
    if ($reader.ReadUInt16() -ne 0x5A4D) { return 'not PE' }
    $stream.Position = 0x3C
    $offset = $reader.ReadInt32()
    if ($offset -lt 0 -or $offset -gt $stream.Length - 6) { return 'invalid PE' }
    $stream.Position = $offset
    if ($reader.ReadUInt32() -ne 0x4550) { return 'invalid PE' }
    switch ($reader.ReadUInt16()) {
      0x014C { return 'x86' }
      0x8664 { return 'x64' }
      default { return 'other' }
    }
  } finally { $stream.Dispose() }
}

$cv = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
$servers = foreach ($name in $names) {
  $path = Join-Path $root $paths[$name]
  [pscustomobject]@{
    Name = $name
    Present = Test-Path -LiteralPath $path -PathType Leaf
    Architecture = if (Test-Path -LiteralPath $path -PathType Leaf) { Get-PeMachine $path } else { 'missing' }
    RelativePath = $paths[$name]
  }
}

$docker = Get-Command docker -ErrorAction SilentlyContinue
$dockerEngine = 'unavailable'
if ($docker) {
  $output = & $docker.Source info --format '{{.OSType}}' 2>$null
  if ($LASTEXITCODE -eq 0 -and $output) { $dockerEngine = ($output | Select-Object -First 1).Trim() }
}

[pscustomobject]@{
  Root = $root
  HostEdition = $cv.EditionID
  HostBuild = $cv.CurrentBuild
  DockerCliPresent = [bool]$docker
  DockerEngine = $dockerEngine
  Servers = @($servers)
} | ConvertTo-Json -Depth 4
