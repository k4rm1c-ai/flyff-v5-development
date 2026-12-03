"""Check that imported item models stay inside mdlDyna's item block.

Run from any directory. This checks the three shipped copies byte for byte.
"""

from pathlib import Path
import hashlib
import re


ROOT = Path(__file__).resolve().parents[3]
FILES = [
    ROOT / "Source/resource/mdlDyna.inc",
    ROOT / "Server/Resource/mdlDyna.inc",
    ROOT / "Client/mdlDyna.inc",
]


def verify(data: bytes, path: Path) -> None:
    text = data.decode("utf-16")
    sections = list(re.finditer(r'^"(ctrl|sfx|item|mvr|region|ship)"\s+\d+\s*$', text, re.M))
    names = [match.group(1) for match in sections]
    if names != ["ctrl", "sfx", "item", "mvr", "region", "ship"]:
        raise ValueError(f"{path}: unexpected section order: {names}")
    item_start = sections[2].end()
    item_end = sections[3].start()
    item = text[item_start:item_end]
    suffix = text[sections[-1].start():]
    if 'II_ARM_F_CHR_BEAR01GLOVES' not in item:
        raise ValueError(f"{path}: imported fashion rows are outside item block")
    if not suffix.rstrip().endswith("}") or suffix.rsplit("}", 1)[-1].strip():
        raise ValueError(f"{path}: content follows the final ship closing brace")
    if text.count('II_ARM_F_CHR_BEAR01GLOVES') != 1:
        raise ValueError(f"{path}: imported fashion model duplicated")


def main() -> None:
    blobs = []
    for path in FILES:
        blob = path.read_bytes()
        verify(blob, path)
        blobs.append(blob)
    if not (blobs[0] == blobs[1] == blobs[2]):
        raise ValueError("Source, server, and client mdlDyna.inc differ")
    pack = (ROOT / "Server/Resource/propPackItem.inc").read_bytes().decode("utf-16")
    pack_count = len(re.findall(r"^PackItem\s+", pack, re.M))
    project_header = (ROOT / "Source/Program/_Common/Project.h").read_bytes().decode("latin-1")
    capacity_match = re.search(r"^#define\s+MAX_PACKITEM\s+(\d+)", project_header, re.M)
    if not capacity_match or pack_count > int(capacity_match.group(1)):
        raise ValueError(f"pack resource has {pack_count} rows, above MAX_PACKITEM capacity")
    print("PASS: three paired model scripts; imported items inside item block; clean final brace")
    print(f"PASS: {pack_count} packs fit MAX_PACKITEM={capacity_match.group(1)}")
    print("SHA256:", hashlib.sha256(blobs[0]).hexdigest().upper())


if __name__ == "__main__":
    main()
