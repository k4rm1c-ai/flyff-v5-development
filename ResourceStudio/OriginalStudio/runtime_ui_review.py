"""Review-only position editing for one pinned runtime-generated C++ window.

CLI: python runtime_ui_review.py --root CHECKOUT --sha256 CURRENT_HASH
     --control text --x 10 --y 76
Prints a JSON review with the exact source diff; never writes source, builds,
installs, or touches deployed resources. Use GameSource, not the runtime
Source tree. Any source revision or ambiguous anchor requires new review.
"""
from __future__ import annotations

import argparse
import difflib
import hashlib
import json
from pathlib import Path

SOURCE = "GameSource/Program/_Interface/WndElementChangeV1.h"
SUPPORTED_LF_SHA = "6b2c4d811030c3c60dc2fb7d51fd1ba4d6aa8b24b752fc3c483f73f5fd88f819"
WINDOW = (304, 288)
CONTROLS = {
    "text": (b'AddNativeControl(app,WIDC_TEXT1,WTYPE_TEXT,0x20020000,TRUE,',
             (8, 74, 290, 172), b',"WndEditTile00.tga","");'),
    "confirm": (b'AddNativeControl(app,WIDC_OK,WTYPE_BUTTON,0x220010,FALSE,',
                (114, 228, 186, 248), b',"ButOk2.bmp","OK");'),
}
# Reserve the shared gear draw/hit-test and five attribute icon rectangles,
# including the conditional native marker records.
RESERVED = [(132, 24, 164, 56)] + [
    (28 + i * 54, 188, 52 + i * 54, 212) for i in range(5)
]


def sha(raw: bytes) -> str:
    return hashlib.sha256(raw).hexdigest()


def rect_token(rect: tuple[int, int, int, int]) -> bytes:
    return ("CRect(" + ",".join(map(str, rect)) + ")").encode("ascii")


def overlaps(a, b):
    return a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]


def read_checkout(root: Path) -> bytes:
    root = root.resolve(strict=True)
    source = root / SOURCE
    if source.resolve(strict=True) != source:
        raise ValueError("Expected the real checkout source path, not a link")
    if not source.is_file() or source.stat().st_size > 100_000:
        raise ValueError("Unsupported checkout source file")
    return source.read_bytes()


def review(raw: bytes, expected_sha256: str, control: str, x: int, y: int):
    """Return (candidate bytes, JSON-ready review); no filesystem writes."""
    if sha(raw) != expected_sha256:
        raise ValueError("Source hash changed; reload before review")
    if sha(raw.replace(b"\r\n", b"\n")) != SUPPORTED_LF_SHA:
        raise ValueError("Source revision not supported; manual review required")
    if control not in CONTROLS or type(x) is not int or type(y) is not int:
        raise ValueError("Select a supported control and integer coordinates")
    prefix, old, suffix = CONTROLS[control]
    new = (x, y, x + old[2] - old[0], y + old[3] - old[1])
    if not (0 <= x < new[2] <= WINDOW[0] and 0 <= y < new[3] <= WINDOW[1]):
        raise ValueError("Moved control must stay inside the window")
    if new == old:
        raise ValueError("No changed position")
    others = RESERVED + [row[1] for name, row in CONTROLS.items() if name != control]
    if any(overlaps(new, other) for other in others):
        raise ValueError("Moved control overlaps another control or reserved hit area")
    anchor = prefix + rect_token(old) + suffix
    if raw.count(anchor) != 1:
        raise ValueError("Source anchor is not unique")
    start = raw.index(anchor) + len(prefix)
    end = start + len(rect_token(old))
    candidate = raw[:start] + rect_token(new) + raw[end:]
    # ASCII source is pinned; splitlines only for display, not for the splice.
    diff = "\n".join(difflib.unified_diff(
        raw.decode("ascii").splitlines(), candidate.decode("ascii").splitlines(),
        fromfile="a/" + SOURCE, tofile="b/" + SOURCE, lineterm=""
    )) + "\n"
    result = {
        "kind": "Runtime-generated UI source review",
        "window": "Element Change", "source": SOURCE, "control": control,
        "source_sha256": expected_sha256, "candidate_sha256": sha(candidate),
        "window_size": list(WINDOW), "old_rect": list(old), "new_rect": list(new),
        "candidate_bytes_changed": True, "deployment_supported": False,
        "native_engine_verified": False, "diff": diff,
        "note": "Position-only review. Requires source reconciliation, native build and owner acceptance separately."
    }
    return candidate, result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, required=True)
    parser.add_argument("--sha256", required=True)
    parser.add_argument("--control", choices=sorted(CONTROLS), required=True)
    parser.add_argument("--x", type=int, required=True)
    parser.add_argument("--y", type=int, required=True)
    args = parser.parse_args()
    try:
        _, result = review(read_checkout(args.root), args.sha256, args.control, args.x, args.y)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
