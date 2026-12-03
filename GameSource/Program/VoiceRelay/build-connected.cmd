@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /Fo:"%~dp0..\..\..\Run\VoiceConnectedWorld.obj" /Fe:"%~dp0..\..\..\Run\VoiceConnectedWorld.exe" "%~dp0test_connected_world.cpp" bcrypt.lib crypt32.lib
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /I"%~dp0..\..\ThirdParty\mbedtls-4.1.1\include" /I"%~dp0..\..\ThirdParty\mbedtls-4.1.1\tf-psa-crypto\include" /I"%~dp0..\..\ThirdParty\mbedtls-4.1.1\tf-psa-crypto\drivers\builtin\include" /I"%~dp0..\..\..\Run\mbedtls-build\tf-psa-crypto\include" /Fo:"%~dp0..\..\..\Run\VoiceConnectedClient.obj" /Fe:"%~dp0..\..\..\Run\VoiceConnectedClient.exe" "%~dp0test_connected_client.cpp" "%~dp0..\..\..\Run\mbedtls-build\library\Release\mbedtls.lib" "%~dp0..\..\..\Run\mbedtls-build\library\Release\mbedx509.lib" "%~dp0..\..\..\Run\mbedtls-build\tf-psa-crypto\core\Release\tfpsacrypto.lib" "%~dp0..\..\..\Run\opus-build\Release\opus.lib" ws2_32.lib bcrypt.lib
exit /b %errorlevel%
