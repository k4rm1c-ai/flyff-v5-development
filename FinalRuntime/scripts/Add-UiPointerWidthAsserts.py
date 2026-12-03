"""Apply byte-preserving assertions to the two legacy-encoded UI headers."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
edits = (
    (
        root / "Source/Program/_Interface/WndControl.h",
        b"} LISTITEM,* LPLISTITEM;",
        b'\r\n\tstatic_assert( sizeof( DWORD_PTR ) >= sizeof( void* ), "List item pointer data must retain the full process pointer" );',
    ),
    (
        root / "Source/Program/_Interface/tooltip.h",
        b"class CToolTip\r\n{",
        b'\r\n\tstatic_assert( sizeof( DWORD_PTR ) >= sizeof( void* ), "Tooltip identity must retain the full process pointer" );',
    ),
)

for path, needle, addition in edits:
    data = path.read_bytes()
    if addition in data:
        print(f"already present: {path}")
        continue
    if data.count(needle) != 1:
        raise SystemExit(f"expected one insertion point in {path}; found {data.count(needle)}")
    path.write_bytes(data.replace(needle, needle + addition, 1))
    print(f"updated: {path}")
