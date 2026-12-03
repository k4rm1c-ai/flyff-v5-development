"""Bounded, read-only symbol and reference map for the Original source tree.

This is a navigation aid. Regex matches are candidates, not a C++/SQL parse or
proof that a declaration is compiled in the current build profile.
"""
from __future__ import annotations

import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
ORIGINAL = HERE.parent
PROGRAM = ORIGINAL / "Source" / "Program"
MIGRATIONS = ORIGINAL / "Database" / "PendingMigrations"
MAX_FILES = 6000
MAX_BYTES = 2_000_000
MAX_QUERY = 80
MAX_RESULTS = 80
IDENTIFIER = re.compile(r"[A-Za-z_][A-Za-z_0-9]{1,79}\Z")
METHOD = re.compile(r"^\s*(?:(?:inline|static|virtual|extern|const|unsigned)\s+)*"
                    r"[\w:*&<>]+(?:\s+[\w:*&<>]+){0,3}\s+"
                    r"((?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)\s*\(")
PACKET = re.compile(r"^\s*#\s*define\s+(PACKETTYPE_[A-Za-z_0-9]+)\b")
SQL_PROC = re.compile(r"^\s*(?:CREATE|ALTER)\s+(?:OR\s+ALTER\s+)?"
                      r"(?:PROC|PROCEDURE)\s+(?:\[?dbo\]?\.)?\[?([A-Za-z_]\w*)\]?", re.I)
SKIP_PARTS = {"Build", "Run", "Debug", "Release", "ThirdParty", "__pycache__", "backups"}


def _files(original: Path):
    program = original / "Source" / "Program"
    if not program.is_dir():
        program = original / "GameSource" / "Program"
    migrations = original / "Database" / "PendingMigrations"
    if not migrations.is_dir():
        migrations = original / "GameDatabase" / "Original" / "PendingMigrations"
    roots = ((program, {".cpp", ".h"}), (migrations, {".sql"}))
    count = 0
    for root, suffixes in roots:
        if not root.is_dir():
            continue
        for path in sorted(root.rglob("*")):
            if not path.is_file() or path.suffix.lower() not in suffixes:
                continue
            if any(part in SKIP_PARTS for part in path.relative_to(root).parts[:-1]):
                continue
            if path.stat().st_size > MAX_BYTES:
                continue
            count += 1
            if count > MAX_FILES:
                raise ValueError("Source index file limit reached")
            yield path


def _lines(path: Path):
    raw = path.read_bytes()
    # Existing v5 C++ mixes legacy encodings. Keep ASCII identifiers intact.
    return raw.decode("cp1252", errors="replace").splitlines()


def _owner(path: Path, original: Path) -> str:
    rel = path.relative_to(original)
    if rel.parts[:2] in (("Source", "Program"), ("GameSource", "Program")) and len(rel.parts) > 3:
        return rel.parts[2]
    return "Database migrations"


def _row(path: Path, original: Path, line: int, kind: str, name: str, preview: str) -> dict:
    return {"name": name, "kind": kind, "owner": _owner(path, original),
            "path": path.relative_to(original).as_posix(), "line": line,
            "preview": preview.strip()[:220]}


def declarations(query: str, original: Path = ORIGINAL) -> dict:
    query = query.strip()
    if len(query) > MAX_QUERY:
        raise ValueError("Search is too long")
    if len(query) < 2:
        return {"query": query, "results": [], "truncated": False,
                "note": "Enter at least two letters. Results are source candidates, not active-build proof."}
    needle = query.casefold()
    rows = []
    for path in _files(original):
        for number, line in enumerate(_lines(path), 1):
            if needle not in line.casefold() or len(line) > 1000:
                continue
            for kind, pattern in (("packet", PACKET), ("sql procedure", SQL_PROC), ("function", METHOD)):
                match = pattern.match(line)
                if match and needle in match.group(1).casefold():
                    rows.append(_row(path, original, number, kind, match.group(1), line))
                    break
            if len(rows) > MAX_RESULTS:
                return {"query": query, "results": rows[:MAX_RESULTS], "truncated": True,
                        "note": "Results are source candidates, not active-build proof."}
    return {"query": query, "results": rows, "truncated": False,
            "note": "Results are source candidates, not active-build proof."}


def references(symbol: str, original: Path = ORIGINAL) -> dict:
    if not IDENTIFIER.fullmatch(symbol):
        raise ValueError("Use one C++ or SQL identifier")
    pattern = re.compile(r"\b" + re.escape(symbol) + r"\b")
    rows = []
    for path in _files(original):
        for number, line in enumerate(_lines(path), 1):
            if len(line) <= 1000 and pattern.search(line):
                rows.append(_row(path, original, number, "reference", symbol, line))
                if len(rows) > MAX_RESULTS:
                    return {"symbol": symbol, "results": rows[:MAX_RESULTS], "truncated": True}
    return {"symbol": symbol, "results": rows, "truncated": False}
