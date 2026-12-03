# System architecture
Program/Neurospace.sln contains 8 primary applications; ResourceTool is separate. Shared code is compiled directly into multiple applications.
| Application | Role | Entry |
|---|---|---|
| AccountServer | Accounts | Program/AccountServer/AccountServer.cpp:43 |
| Certifier | Certification | Program/Certifier/certifier.cpp:35 |
| LoginServer | Character list, pre-join | Program/LoginServer/LoginServer.cpp:42 |
| CacheServer | Connection and routing | Program/CacheServer/CacheServer.cpp:38 |
| CoreServer | Player, party, guild coordination | Program/CoreServer/CoreServer.cpp:69 |
| DatabaseServer | Persistence, SQL | Program/DatabaseServer/DatabaseServer.cpp:57 |
| WorldServer | Authoritative gameplay | Program/WorldServer/WorldServer.cpp:63 |
| Neuz | Native client | Program/Neuz/NeuzMsgProc.cpp:89 |
World saves through DatabaseServer, not direct SQL. Login and Cache connect Core; World and Core connect Database; Certifier connects Account.
## Modules
_Common: gameplay, data, resources, world, models, scripts. _Interface: GUI. _AIInterface: actions and AI. _Network: transport/archive (Net and Net2 variants). _Network2: historical separate tree. _Database: ODBC and persistence. _DirectX: D3D framework. _DirectX_SDK: headers. _Multimedia: audio/video. _Lib: libraries. _UnhandledException: diagnostics. __AMX: interpreter code, usage unverified. _patch, Accumulator, BetaPatchClient2, MakeMap, MergeMaster, Updater: support/historical. ResourceTool: separate modern project.
CObj -> CCtrl -> CMover -> CUser; CCtrl -> CItem; CItemBase -> CItemElem. CProject (prj) is a shared hub. CWorld manages deferred object queues. CWndBase -> CWndMgr and CWndNeuz -> CWndWorld.
Prior aggregate include scan: 72 cross-module edges, 12-module strongly connected group. Conditional branches aggregated, not active build graph.
