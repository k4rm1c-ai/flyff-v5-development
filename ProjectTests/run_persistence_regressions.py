"""Build/run native tests of the production ODBC wrapper and save journal.

Requires Windows, Visual Studio C++ Build Tools, and a Windows SDK.
No SQL Server connection, migration, game process, or existing save file is used.
"""
from pathlib import Path
import json
import os
import subprocess
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]


def main():
    started = time.monotonic()
    program_files = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"))
    roots = {program_files, Path(os.environ.get("ProgramW6432", r"C:\Program Files")),
             Path(os.environ.get("ProgramFiles", r"C:\Program Files"))}
    candidates = [p for base in roots for p in (base / "Microsoft Visual Studio").glob("*/*/VC/Tools/MSVC/*")]
    candidates = [p for p in candidates if (p / "bin/Hostx64/x86/cl.exe").is_file()]
    explicit = os.environ.get("VCToolsInstallDir")
    if explicit and (Path(explicit) / "bin/Hostx64/x86/cl.exe").is_file():
        candidates.append(Path(explicit))
    if not candidates:
        raise SystemExit("Visual Studio C++ tools with Hostx64/x86 compiler are required.")
    tools = sorted(candidates, key=lambda p: tuple(int(x) for x in p.name.split(".")))[-1]
    kits = program_files / "Windows Kits/10"
    sdks = [p for p in (kits / "Include").glob("*") if (p / "um/windows.h").is_file()]
    if not sdks:
        raise SystemExit("Windows 10/11 SDK is required.")
    sdk = sorted(sdks, key=lambda p: tuple(int(x) for x in p.name.split(".")))[-1]
    environment = dict(os.environ)
    environment["INCLUDE"] = ";".join(str(p) for p in [tools / "include", sdk / "ucrt", sdk / "shared", sdk / "um"])
    results = []
    with tempfile.TemporaryDirectory(prefix="flyff-persistence-tests-") as directory:
        build = Path(directory)
        for name, arch, extra in [("save_journal_tests", "x64", []), ("query_failure_tests", "x86", ["/link", "odbc32.lib"])]:
            environment["LIB"] = ";".join(str(p) for p in [tools / "lib" / arch, kits / "Lib" / sdk.name / "ucrt" / arch, kits / "Lib" / sdk.name / "um" / arch])
            executable = build / (name + ".exe")
            compiler = tools / "bin" / "Hostx64" / arch / "cl.exe"
            command = [str(compiler), "/nologo", "/EHsc", "/std:c++17", "/W3", "/D_CRT_SECURE_NO_WARNINGS",
                       "/I" + str(ROOT / "Tests/Persistence"), str(ROOT / "Tests/Persistence" / (name + ".cpp")),
                       "/Fo" + str(build / (name + ".obj")), "/Fe" + str(executable), *extra]
            compiled = subprocess.run(command, env=environment, cwd=build, capture_output=True, text=True)
            if compiled.returncode:
                print(compiled.stdout + compiled.stderr)
                raise SystemExit(compiled.returncode)
            case_dir = build / name
            case_dir.mkdir()
            tested = subprocess.run([str(executable)], cwd=case_dir, capture_output=True, text=True, timeout=30)
            print(tested.stdout, end="")
            if tested.returncode:
                print(tested.stderr)
                raise SystemExit(tested.returncode)
            results.append({"test": name, "architecture": arch, "result": tested.stdout.strip()})
    print(json.dumps({"status": "passed", "seconds": round(time.monotonic() - started, 2), "native_tests": results,
                      "sql_server_connections": 0, "game_processes_started": 0}, indent=2))


if __name__ == "__main__":
    main()
