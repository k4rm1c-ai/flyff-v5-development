# Project identity and lineage

Native Windows MMORPG source distribution with Neuz, 7 server applications and separate tooling. Consistent with early FlyFF-era code with regional variants and later repairs. Exact release provenance not independently established.

Evidence: Program/Neuz/WinMain.rc:63-89 declares FILEVERSION 3,8,22,1, PRODUCTVERSION 1,0,0,1, product Masquerade, file description Neuz. Program/Neuz/NeuzVersion.h:158 defines __VERSION 0x0200 (conditional context matters). Program/_Common/VersionCommon.h contains 2005-dated feature names/comments. Modern VS manifests, durable journal and request validation code indicate later engineering work. Working label V5 is not independent release certification.
