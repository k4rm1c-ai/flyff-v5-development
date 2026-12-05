# Generates Neuz\Neuz.AntiCheatQA.vcxproj from the current Neuz\Neuz.vcxproj, so the
# QA client always builds exactly what the normal client builds, plus the
# anti-cheat QA tools (Neuz\AntiCheatQA.cpp, __ANTICHEAT_QA).
#
#   powershell -ExecutionPolicy Bypass -File Make-AntiCheatQAProject.ps1 -Neuz <...\Source\Program\Neuz>
#
# Writes only Neuz.AntiCheatQA.vcxproj. Neuz.vcxproj is read, never changed.
# Release|Win32 output: <root>\Build\AntiCheatQA\Client\Neuz_ACQA.exe (never Run\Client).
param([Parameter(Mandatory=$true)][string]$Neuz)
$ErrorActionPreference = 'Stop'
$src = Join-Path $Neuz 'Neuz.vcxproj'
$dst = Join-Path $Neuz 'Neuz.AntiCheatQA.vcxproj'
if (-not (Test-Path (Join-Path $Neuz 'AntiCheatQA.cpp'))) { throw 'AntiCheatQA.cpp is missing from the Neuz folder' }
$bytes = [IO.File]::ReadAllBytes($src)
$bom = $bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF
$x = [Text.Encoding]::UTF8.GetString($bytes)
if ($bom) { $x = $x.Substring(1) }

function Need([string]$text, [string]$what) { if (-not $x.Contains($text)) { throw "Neuz.vcxproj no longer contains $what; update this script" } }
Need 'IsolatedProfiles\Neuz\' 'the isolated build folders'
Need '<OutDir>$(ProjectDir)..\..\..\Run\Client\</OutDir>' 'the Release output folder'
Need '..\..\..\Run\Client\Neuz.exe' 'the Release output file'
Need '__FV5_ISOLATED_PORTS;' 'the shared preprocessor definitions'
Need '<ProjectGuid>' 'a project GUID'

$x = $x.Replace('IsolatedProfiles\Neuz\', 'IsolatedProfiles\Neuz.AntiCheatQA\')
$x = $x.Replace('<OutDir>$(ProjectDir)..\..\..\Run\Client\</OutDir>', '<OutDir>$(ProjectDir)..\..\..\Build\AntiCheatQA\Client\</OutDir>')
$x = $x.Replace('..\..\..\Run\Client\Neuz.exe', '..\..\..\Build\AntiCheatQA\Client\Neuz_ACQA.exe')
$x = $x.Replace('<TargetName>Neuz</TargetName>', '<TargetName>Neuz_ACQA</TargetName>')
$x = $x.Replace('__FV5_ISOLATED_PORTS;', '__ANTICHEAT_QA;__FV5_ISOLATED_PORTS;')
$x = [regex]::Replace($x, '<ProjectGuid>\{[^}]+\}</ProjectGuid>', '<ProjectGuid>{5D1E7C2A-AC0A-4A11-9E51-0A7C0A11C0DE}</ProjectGuid>')
$i = $x.IndexOf('    <ClCompile Include=')
if ($i -lt 0) { throw 'no ClCompile items found' }
$nl = if ($x.Contains("`r`n")) { "`r`n" } else { "`n" }
$x = $x.Insert($i, '    <ClCompile Include="AntiCheatQA.cpp" />' + $nl)
if ($x.Contains('Run\Client\Neuz.exe')) { throw 'output would still point at Run\Client' }

$out = [Text.Encoding]::UTF8.GetBytes($x)
if ($bom) { $out = [byte[]](0xEF, 0xBB, 0xBF) + $out }
[IO.File]::WriteAllBytes($dst, $out)
"Wrote $dst"
