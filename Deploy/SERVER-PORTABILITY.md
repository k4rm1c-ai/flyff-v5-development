# V5 server portability checkpoint

This is a deployment audit for the seven executables in `FlyffOriginalV5\Server`. It does not claim that a Linux or container build runs yet. Run the read-only `Inspect-ServerDeployment.ps1` to refresh host and binary facts.

## Current implementation

All seven installed servers are Windows PE programs built from Visual C++ projects. Their build and startup paths use Win32 APIs, window/message loops, the existing network layer, and 32-bit ODBC DSNs. WorldServer also uses shared D3DX vector/model types. The current Original launcher connects through `lpc:localhost\CIFRAPORTDEV` and a current-user Windows ODBC DSN. That loopback/instance route is local to the Windows host and is not a container network endpoint.

| Target | Feasibility today | Work required |
| --- | --- | --- |
| Current Windows host | Supported by the existing launcher, with current database and resource preflight. | Complete the pending gameplay/save QA and source/runtime promotion. |
| Windows container on a suitable Windows Pro/Enterprise/Server host | Plausible as a separate deployment target, untested. | Verify compatible Windows Server Core image and runtime DLLs; install 32-bit ODBC driver and DSNs inside image; configure reachable SQL TCP endpoint and credentials; adapt console/window startup, logs, health checks, ordered shutdown, ports, and persistent save journal; full seven-server/client QA. |
| Linux container or native Linux server | The current Windows PE binaries and Win32 code cannot be launched as native Linux processes. | Port platform, network, threading, time, filesystem, service lifecycle, D3DX math, and database adapters; make Linux builds for all seven and run protocol/database regression tests. A compatibility layer would be a separate experimental target, not a verified Linux port. |
| SQL Server in a Linux container | Database engine can be containerized separately. | Export/restore test databases and verify stored procedures, collation, ODBC connection, authentication, transaction behavior and backup/recovery. This alone does not move game servers to Linux. |

## Host evidence on 2026-12-04

The local Windows edition reports `CoreSingleLanguage` (Home), build 26300. Docker CLI is installed but its Linux engine pipe is unavailable. Windows containers require Windows Pro/Enterprise or Server support on the host. Therefore this machine cannot currently run a verified Windows-container deployment of these executables. No Docker service was started and no running game process or database was modified by this audit.

## Next portable milestone

First make the seven-server process and database boundaries explicit: configuration without hardcoded local DSNs, TCP SQL route, health/status endpoint, orderly shutdown, and deterministic resource bundle. Validate those on a disposable Windows VM with the same Original binaries and restored databases. Then build a Windows Server Core image on a supported host. Linux-native work follows only after those interfaces and protocol tests are stable. Preserve the current Windows runtime until a candidate passes world entry, ordinary save/rejoin, interrupted-save recovery, and a fresh database restore.

## Platform references

- [Microsoft Windows container requirements](https://learn.microsoft.com/en-us/virtualization/windowscontainers/deploy-containers/system-requirements)
- [Microsoft Windows container host/image compatibility](https://learn.microsoft.com/en-us/virtualization/windowscontainers/deploy-containers/version-compatibility)
- [Microsoft SQL Server on Linux](https://learn.microsoft.com/sql/linux/sql-server-linux-overview)
