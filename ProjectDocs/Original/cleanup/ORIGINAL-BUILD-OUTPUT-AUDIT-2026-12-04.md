# Original build output audit — 2026-12-04

This is a read-only inventory. No files were deleted. The following seven folders contain only compiler intermediates, debug symbols, or older executable outputs. Current installed Original executables exist and differ by SHA-256 from the sampled QA copies. No running process uses these folders.

| Exact folder | Size |
| --- | ---: |
| `C:\Users\jenca\FlyffOriginalV5\Build\Inventory88QA\obj` | 346.0 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\Inventory88QA\bin` | 239.2 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\ExpBoxQA\obj` | 158.9 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\ExpBoxQA\bin` | 10.9 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\ResizeQA\Intermediate` | 119.5 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\ResizeQA\Client` | 63.5 MiB |
| `C:\Users\jenca\FlyffOriginalV5\Build\StatusQA\CoreServer` | 40.0 MiB |

Total: approximately **978 MiB**. Remove these only after the current Original runtime and build are accepted.

`Build\Inventory88QA\Runtime` is a separate 1,648.8 MiB candidate. Of 27,451 files, 27,417 (1,569.13 MiB) are byte-identical to the current Original Client/Server. Thirty are older binaries/resources/configuration/log files and four are small QA-only probe/configuration files. Preserve the four unique files if their diagnostic record matters; remove this runtime copy only after inventory and resource acceptance.

Keep `Build\Logs`, `Build\Checks`, QA SQL/probe scripts, and `Build\ExpBoxQA` source snapshots and backups until they are archived. Normal `Build\{program}\Release` directories are active compiler caches and will regenerate. The separate Git checkout does not currently contain the QA diagnostics.
