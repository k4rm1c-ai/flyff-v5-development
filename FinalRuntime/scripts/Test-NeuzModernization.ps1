# Read-only readiness inventory for the canonical Neuz graphics/x64 port.
param([string]$Root = 'C:\Users\jenca\FlyffOriginalV5')
$ErrorActionPreference = 'Stop'
$rootPath = [IO.Path]::GetFullPath($Root).TrimEnd('\')
$project = Join-Path $rootPath 'Source\Program\Neuz\Neuz.vcxproj'
if (-not (Test-Path -LiteralPath $project -PathType Leaf)) { throw "Missing Neuz project: $project" }
[xml]$xml = Get-Content -LiteralPath $project
$release64 = @($xml.Project.ItemDefinitionGroup | Where-Object { $_.Condition -match "=='Release\|x64'" })
$release32 = @($xml.Project.ItemDefinitionGroup | Where-Object { $_.Condition -match "=='Release\|Win32'" })
$vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) { throw 'Visual Studio discovery tool is missing.' }
$vs = (& $vswhere -latest -products '*' -property installationPath | Select-Object -First 1)
if (-not $vs) { throw 'Visual Studio is not installed.' }
$link = Get-ChildItem -LiteralPath (Join-Path $vs 'VC\Tools\MSVC') -Recurse -File -Filter link.exe |
    Where-Object { $_.FullName -like '*\bin\Hostx64\x64\link.exe' } | Sort-Object FullName -Descending | Select-Object -First 1
if (-not $link) { throw 'x64 linker is missing.' }
$libDirs = @(
    (Join-Path $rootPath 'Source\Program\_Lib'),
    (Join-Path $rootPath 'Source\Program\Neuz')
)
$libraries = foreach ($dir in $libDirs) {
    Get-ChildItem -LiteralPath $dir -File -Filter '*.lib' | ForEach-Object {
        $machine = (& $link.FullName /dump /headers $_.FullName 2>$null |
            Select-String -Pattern 'machine \(' | Select-Object -First 1).Line
        [pscustomobject]@{ path = $_.FullName; machine = ($machine -replace '^\s+', '').Trim() }
    }
}
$direct3d9 = Select-String -LiteralPath (Join-Path $rootPath 'Source\Program\_DirectX\d3dapp.cpp') -Pattern 'Direct3DCreate9' -SimpleMatch
$result = [pscustomobject]@{
    project = $project
    currentRenderer = if ($direct3d9) { 'Direct3D 9' } else { 'unknown' }
    releaseWin32Configured = ($release32.Count -eq 1 -and $null -ne $release32[0].ClCompile -and $null -ne $release32[0].Link)
    releaseX64Configured = ($release64.Count -eq 1 -and $null -ne $release64[0].ClCompile -and $null -ne $release64[0].Link)
    bundledLibraries = @($libraries)
    bundledX86Count = @($libraries | Where-Object { $_.machine -match 'x86' }).Count
    bundledX64Count = @($libraries | Where-Object { $_.machine -match 'x64' }).Count
}
$result | ConvertTo-Json -Depth 4
