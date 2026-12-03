@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /Fo:"%~dp0..\..\..\Run\VoiceRouteTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceRouteTest.exe" "%~dp0test_state.cpp" bcrypt.lib
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceRouteTest.exe"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /Fo:"%~dp0..\..\..\Run\VoiceBindTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceBindTest.exe" "%~dp0test_bind.cpp" bcrypt.lib
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceBindTest.exe"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /Fo:"%~dp0..\..\..\Run\VoiceTransportTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceTransportTest.exe" "%~dp0test_transport.cpp" bcrypt.lib advapi32.lib
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceTransportTest.exe"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /Fo:"%~dp0..\..\..\Run\VoiceCodecTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceCodecTest.exe" "%~dp0test_codec.cpp" "%~dp0..\..\..\Run\opus-build\Release\opus.lib"
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceCodecTest.exe"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /Fo:"%~dp0..\..\..\Run\VoiceAudioTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceAudioTest.exe" "%~dp0test_audio.cpp" "%~dp0..\..\..\Run\opus-build\Release\opus.lib" winmm.lib
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceAudioTest.exe"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /Fo:"%~dp0..\..\..\Run\VoiceKeyTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceKeyTest.exe" "%~dp0test_key.cpp" crypt32.lib bcrypt.lib
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceKeyTest.exe"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /I"%~dp0..\..\ThirdParty\mbedtls-4.1.1\include" /I"%~dp0..\..\ThirdParty\mbedtls-4.1.1\tf-psa-crypto\include" /I"%~dp0..\..\ThirdParty\mbedtls-4.1.1\tf-psa-crypto\drivers\builtin\include" /I"%~dp0..\..\..\Run\mbedtls-build\tf-psa-crypto\include" /Fo:"%~dp0..\..\..\Run\VoiceTlsTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceTlsTest.exe" "%~dp0test_tls.cpp" "%~dp0..\..\..\Run\mbedtls-build\library\Release\mbedtls.lib" "%~dp0..\..\..\Run\mbedtls-build\library\Release\mbedx509.lib" "%~dp0..\..\..\Run\mbedtls-build\tf-psa-crypto\core\Release\tfpsacrypto.lib" "%~dp0..\..\..\Run\opus-build\Release\opus.lib" ws2_32.lib bcrypt.lib winmm.lib
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceTlsTest.exe"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /EHsc /std:c++17 /W4 /MT /Fo:"%~dp0..\..\..\Run\VoiceJitterTest.obj" /Fe:"%~dp0..\..\..\Run\VoiceJitterTest.exe" "%~dp0test_jitter.cpp"
if errorlevel 1 exit /b %errorlevel%
"%~dp0..\..\..\Run\VoiceJitterTest.exe"
exit /b %errorlevel%
