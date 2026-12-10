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
import io
import json
import stat
import zipfile
from pathlib import Path

SOURCE = "GameSource/Program/_Interface/WndElementChangeV1.h"
SUPPORTED_LF_SHA = "6b2c4d811030c3c60dc2fb7d51fd1ba4d6aa8b24b752fc3c483f73f5fd88f819"
RUNTIME_SOURCE = SOURCE.replace("GameSource/", "Source/", 1)
RUNTIME_LF_SHA = "dbc1b721c66a934948a227948c06ba30bae7bedf96c540dcacbca91f27c71a9e"
WINDOW = (304, 288)
CONTROLS = {
    "text": (b'AddNativeControl(app,WIDC_TEXT1,WTYPE_TEXT,0x20020000,TRUE,',
             (8, 74, 290, 172), b',"WndEditTile00.tga","");'),
    "confirm": (b'AddNativeControl(app,WIDC_OK,WTYPE_BUTTON,0x220010,FALSE,',
                (114, 228, 186, 248), b',"ButOk2.bmp","OK");'),
}
# Distinct installed-source revision creates the children directly.
DIRECT_CONTROLS = {
    "text": (b'm_text.Create(WBS_NODRAWFRAME,', (8, 74, 290, 172), b',this,Text);'),
    "confirm": (b'm_ok.Create("OK",0,', (114, 228, 186, 248), b',this,Confirm);'),
}
VARIANTS = {
    SUPPORTED_LF_SHA: ("native-applet factory", CONTROLS),
    RUNTIME_LF_SHA: ("direct child creation", DIRECT_CONTROLS),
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


def _review(raw: bytes, expected_sha256: str, control: str, x: int, y: int, *,
            source: str, controls, supported_sha: str):
    """Return exact candidate and review; no filesystem writes."""
    if sha(raw) != expected_sha256:
        raise ValueError("Source hash changed; reload before review")
    if sha(raw.replace(b"\r\n", b"\n")) != supported_sha:
        raise ValueError("Source revision not supported; manual review required")
    if not isinstance(control, str) or control not in controls or type(x) is not int or type(y) is not int:
        raise ValueError("Select a supported control and integer coordinates")
    prefix, old, suffix = controls[control]
    new = (x, y, x + old[2] - old[0], y + old[3] - old[1])
    if not (0 <= x < new[2] <= WINDOW[0] and 0 <= y < new[3] <= WINDOW[1]):
        raise ValueError("Moved control must stay inside the window")
    if new == old:
        raise ValueError("No changed position")
    others = RESERVED + [row[1] for name, row in controls.items() if name != control]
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
        fromfile="a/" + source, tofile="b/" + source, lineterm=""
    )) + "\n"
    result = {
        "kind": "Runtime-generated UI source review",
        "window": "Element Change", "source": source, "control": control,
        "source_sha256": expected_sha256, "candidate_sha256": sha(candidate),
        "window_size": list(WINDOW), "old_rect": list(old), "new_rect": list(new),
        "candidate_bytes_changed": True, "deployment_supported": False,
        "native_engine_verified": False, "diff": diff,
        "note": "Position-only review. Requires source reconciliation, native build and owner acceptance separately."
    }
    return candidate, result


def review(raw: bytes, expected_sha256: str, control: str, x: int, y: int):
    """Preserve the pinned checkout CLI contract."""
    return _review(raw, expected_sha256, control, x, y, source=SOURCE,
                   controls=CONTROLS, supported_sha=SUPPORTED_LF_SHA)


def read_runtime(root: Path) -> bytes:
    """Read only the fixed, real runtime Source path. No caller-selected paths."""
    root = Path(root).resolve(strict=True)
    source = root / RUNTIME_SOURCE
    if source.resolve(strict=True) != source:
        raise ValueError("Linked runtime source path")
    for part in (source, *source.parents):
        if not part.is_relative_to(root):
            break
        if part.is_symlink() or getattr(part.lstat(), "st_file_attributes", 0) & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 1024):
            raise ValueError("Linked runtime source path")
    if not source.is_file() or not 0 < source.stat().st_size <= 100_000:
        raise ValueError("Unsupported runtime source file")
    return source.read_bytes()


def variant(raw):
    digest = sha(raw.replace(b"\r\n", b"\n"))
    if digest not in VARIANTS:
        raise ValueError("Source revision not supported; manual review required")
    revision, controls = VARIANTS[digest]
    for prefix, rect, suffix in controls.values():
        if raw.count(prefix + rect_token(rect) + suffix) != 1:
            raise ValueError("Source anchor is not unique")
    return digest, revision, controls


def describe(raw):
    _, revision, controls = variant(raw)
    return {"window": "Element Change", "source": RUNTIME_SOURCE,
            "source_sha256": sha(raw), "source_revision": revision,
            "window_size": list(WINDOW),
            "controls": [{"id": key, "name": "Text panel" if key == "text" else "Confirm button",
                          "rect": list(value[1])} for key, value in controls.items()],
            "reserved": [{"name": "Gear slot" if i == 0 else "Element " + str(i),
                          "rect": list(rect)} for i, rect in enumerate(RESERVED)],
            "deployment_supported": False, "native_engine_verified": False,
            "note": "Source-coordinate schematic only. It is not a native pixel preview or a proof of installed binary/source equivalence."}


def inspect_runtime(root):
    return describe(read_runtime(root))


def runtime_plan(root, data):
    if not isinstance(data, dict) or set(data) != {"sha256", "control", "x", "y"}:
        raise ValueError("Invalid runtime UI review request")
    raw = read_runtime(root)
    digest, revision, controls = variant(raw)
    candidate, result = _review(raw, data["sha256"], data["control"], data["x"], data["y"],
                                 source=RUNTIME_SOURCE, controls=controls, supported_sha=digest)
    result.update({"source_revision": revision, "runtime_modified": False,
                   "note": "Position-only source proposal. Checkout/runtime reconciliation, native build and owner acceptance remain required. Do not copy candidate into active source.",
                   "request": dict(data)})
    result["review_sha256"] = sha(json.dumps(result, sort_keys=True, separators=(",", ":"), allow_nan=False).encode())
    if read_runtime(root) != raw:
        raise ValueError("Source changed during review; reload")
    return candidate, result


def preview_runtime(root, data):
    return runtime_plan(root, data)[1]


def archive_runtime(root, data):
    if not isinstance(data, dict) or set(data) != {"request", "review_sha256"}:
        raise ValueError("Invalid runtime UI archive request")
    candidate, result = runtime_plan(root, data["request"])
    if result["review_sha256"] != data["review_sha256"]:
        raise ValueError("Runtime UI review changed; preview again")
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w", compression=zipfile.ZIP_DEFLATED) as z:
        z.writestr("manifest.json", json.dumps(result, indent=2) + "\n")
        z.writestr("source-review.diff", result["diff"])
        z.writestr("candidate/" + RUNTIME_SOURCE, candidate)
        z.writestr("REVIEW-ONLY.txt", result["note"] + "\n")
    return out.getvalue()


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
