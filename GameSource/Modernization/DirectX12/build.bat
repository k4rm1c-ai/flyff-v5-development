@echo off
rem Builds the FlyffRender backend, tests and benchmark for Win32 and x64.
rem Output goes only to %OUT% (default: %TEMP%\flyff-dx12-out). Nothing in the game tree is touched.
rem   build.bat            build Win32 + x64 (Release)
rem   build.bat test       build, then run tests (hardware + WARP) and benchmarks
setlocal enabledelayedexpansion
set SRC=%~dp0
if "%OUT%"=="" set OUT=%TEMP%\flyff-dx12-out
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath`) do set VS=%%i
if not exist "%VS%\VC\Auxiliary\Build\vcvarsall.bat" (echo Visual Studio C++ tools not found & exit /b 1)

set FILES="%SRC%D3D12Backend.cpp" "%SRC%D3D9Backend.cpp"
set FLAGS=/nologo /EHsc /std:c++17 /O2 /MT /W4 /WX /permissive- /DUNICODE /D_UNICODE /MP
set LIBS=user32.lib gdi32.lib
set FAILED=0

for %%A in (x86 x64) do (
    set ARCHOUT=%OUT%\%%A
    if not exist "!ARCHOUT!" mkdir "!ARCHOUT!"
    call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" %%A >nul || (echo vcvarsall %%A failed & exit /b 1)
    echo === %%A ===
    cl %FLAGS% /Fo"!ARCHOUT!\\" /Fe"!ARCHOUT!\test_backend.exe" "%SRC%tests\test_backend.cpp" %FILES% %LIBS% || set FAILED=1
    cl %FLAGS% /Fo"!ARCHOUT!\\" /Fe"!ARCHOUT!\bench_2d.exe" "%SRC%tests\bench_2d.cpp" %FILES% %LIBS% || set FAILED=1
    cl %FLAGS% /Fo"!ARCHOUT!\\" /Fe"!ARCHOUT!\test_2d_bridge.exe" "%SRC%tests\test_2d_bridge.cpp" "%SRC%neuz\Render2DBridge.cpp" "%SRC%neuz\D3D9Interop.cpp" %FILES% %LIBS% || set FAILED=1
    cl %FLAGS% /Fo"!ARCHOUT!\\" /Fe"!ARCHOUT!\test_lifecycle.exe" "%SRC%tests\test_lifecycle.cpp" "%SRC%neuz\Render2DBridge.cpp" "%SRC%neuz\D3D9Interop.cpp" %FILES% %LIBS% || set FAILED=1
    cl %FLAGS% /Fo"!ARCHOUT!\\" /Fe"!ARCHOUT!\bench_handoff.exe" "%SRC%tests\bench_handoff.cpp" "%SRC%neuz\Render2DBridge.cpp" "%SRC%neuz\D3D9Interop.cpp" %FILES% %LIBS% || set FAILED=1
    rem Original foundation test, unchanged. /U NDEBUG keeps its asserts active in this optimized build.
    cl /nologo /EHsc /std:c++17 /O2 /MT /U NDEBUG /DUNICODE /D_UNICODE /Fo"!ARCHOUT!\\" /Fe"!ARCHOUT!\test_offscreen.exe" "%SRC%test_offscreen.cpp" d3d12.lib dxgi.lib d3dcompiler.lib || set FAILED=1
)
if %FAILED%==1 (echo BUILD FAILED & exit /b 1)
echo BUILD OK: %OUT%
if /i not "%1"=="test" exit /b 0

set RESULTS=%OUT%\results
if not exist "%RESULTS%" mkdir "%RESULTS%"
set TFAIL=0
for %%A in (x86 x64) do (
    echo === tests %%A hardware ===
    "%OUT%\%%A\test_backend.exe" --validation --json "%RESULTS%\tests-%%A-hardware.json" || set TFAIL=1
    echo === tests %%A WARP ===
    "%OUT%\%%A\test_backend.exe" --warp --validation --json "%RESULTS%\tests-%%A-warp.json" || set TFAIL=1
    echo === 2D bridge test %%A ===
    "%OUT%\%%A\test_2d_bridge.exe" --json "%RESULTS%\bridge-%%A.json" || set TFAIL=1
    echo === lifecycle test %%A hardware ===
    "%OUT%\%%A\test_lifecycle.exe" --json "%RESULTS%\lifecycle-%%A-hardware.json" || set TFAIL=1
    echo === lifecycle test %%A WARP ===
    "%OUT%\%%A\test_lifecycle.exe" --warp --json "%RESULTS%\lifecycle-%%A-warp.json" || set TFAIL=1
    echo === foundation test %%A ===
    "%OUT%\%%A\test_offscreen.exe" || set TFAIL=1
    "%OUT%\%%A\test_offscreen.exe" --warp || set TFAIL=1
)
echo === benchmark x86 hardware ===
"%OUT%\x86\bench_2d.exe" --json "%RESULTS%\bench-x86-hardware.json" || set TFAIL=1
echo === benchmark x64 hardware ===
"%OUT%\x64\bench_2d.exe" --json "%RESULTS%\bench-x64-hardware.json" || set TFAIL=1
echo === benchmark x64 WARP ===
"%OUT%\x64\bench_2d.exe" --warp --frames 200 --json "%RESULTS%\bench-x64-warp.json" || set TFAIL=1
echo === handoff benchmark x64 hardware (D3D9 to D3D12, immediate vs deferred readback) ===
"%OUT%\x64\bench_handoff.exe" --frames 120 --reps 1 --json "%RESULTS%\handoff-x64-hardware.json" || set TFAIL=1
if %TFAIL%==1 (echo SOME TESTS FAILED & exit /b 1)
echo ALL TESTS PASSED. Results: %RESULTS%
