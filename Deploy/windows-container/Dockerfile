# QA candidate only. Build on a supported Windows Pro/Enterprise/Server host.
# Put the Microsoft x64 ODBC Driver 17 installer at vendor/msodbcsql17.msi.
# The x64 installer also installs the 32-bit driver used by these x86 servers.
FROM mcr.microsoft.com/windows/servercore:ltsc2022
SHELL ["powershell", "-NoProfile", "-Command"]
COPY vendor/msodbcsql17.msi C:/vendor/msodbcsql17.msi
RUN $p = Start-Process msiexec.exe -ArgumentList @('/i','C:\vendor\msodbcsql17.msi','IACCEPTMSODBCSQLLICENSETERMS=YES','/qn','/norestart') -Wait -PassThru; if ($p.ExitCode -ne 0) { throw "ODBC installer failed: $($p.ExitCode)" }; Remove-Item -LiteralPath C:\vendor\msodbcsql17.msi -Force
COPY runtime/ C:/fv5/
COPY entrypoint.ps1 C:/entrypoint.ps1
COPY probe-odbc32.ps1 C:/probe-odbc32.ps1
WORKDIR C:/fv5
EXPOSE 23000 28000 5400 32401
ENTRYPOINT ["powershell", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "C:\\entrypoint.ps1"]
