$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$cmake = Join-Path $root 'Tools\cmake-3.31.12-windows-x86_64\bin\cmake.exe'
if (-not (Test-Path -LiteralPath $cmake -PathType Leaf)) {
    throw 'Original CMake tool is missing.'
}
$opusSource = Join-Path $root 'Source\ThirdParty\opus'
$opusBuild = Join-Path $root 'Run\opus-build'
$tlsSource = Join-Path $root 'Source\ThirdParty\mbedtls-4.1.1'
$tlsBuild = Join-Path $root 'Run\mbedtls-build'
& $cmake -S $opusSource -B $opusBuild -A Win32 '-DOPUS_STATIC_RUNTIME=ON' '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded'
if ($LASTEXITCODE -ne 0) { throw 'Original Opus configuration failed.' }
& $cmake -S $tlsSource -B $tlsBuild -A Win32 '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded' '-DCMAKE_C_FLAGS_RELEASE=/MT /O2 /Ob2 /DNDEBUG'
if ($LASTEXITCODE -ne 0) { throw 'Original Mbed TLS configuration failed.' }
& $cmake --build $opusBuild --config Release --target opus --parallel 2
if ($LASTEXITCODE -ne 0) { throw 'Original Opus build failed.' }
& $cmake --build $tlsBuild --config Release --target mbedtls --parallel 2
if ($LASTEXITCODE -ne 0) { throw 'Original Mbed TLS build failed.' }
foreach ($path in @(
    (Join-Path $opusBuild 'Release\opus.lib'),
    (Join-Path $tlsBuild 'library\Release\mbedtls.lib'),
    (Join-Path $tlsBuild 'library\Release\mbedx509.lib'),
    (Join-Path $tlsBuild 'tf-psa-crypto\core\Release\tfpsacrypto.lib')
)) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Missing Original voice library: $path"
    }
}
Write-Output 'Original voice dependencies built with the static Win32 Release runtime.'
