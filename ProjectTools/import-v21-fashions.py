"""Import complete V21 fashion sets into the canonical v5 resource profile.

This deliberately uses the existing v5 173-field item schema and PackItem path.
It never edits donor files and refuses missing assets, duplicate IDs, or unmapped
nondefault fields. An existing manifest prevents a second write.
"""
from __future__ import annotations

import collections
import hashlib
import json
import re
import shutil
from pathlib import Path

ROOT = Path(r"C:\Users\jenca\FlyffOriginalV5")
V21 = Path(r"C:\Users\jenca\Downloads\FlyFF V21 Game Files")
AUDIT = Path(r"C:\Users\jenca\Documents\Codex\2026-11-25\new-chat-24\repair\RefactoringWorkspace001\RideFashionImport\next_asset_audit_b137.json")
OUT = ROOT / "Source/docs/integration/fashion-v21-import-2026-12-03.json"
SIDES = [ROOT / "Client", ROOT / "Server/Resource", ROOT / "Source/resource"]
PARTS = ("HAT", "SUIT", "GLOVES", "SHOES")


def read(path: Path) -> str:
    raw = path.read_bytes()
    return raw.decode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "cp949", errors="replace")


def encode_like(path: Path, content: str) -> bytes:
    raw = path.read_bytes()
    try:
        return content.encode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "cp949", errors="strict")
    except UnicodeEncodeError as exc:
        raise ValueError(f"cannot encode {path}: {content[exc.start:exc.end]!r}") from exc


def clean_header(value: str) -> str:
    value = value.strip().strip('"')
    return "dwUseMotion" if value.startswith("dwUseMotion(") else value


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main() -> None:
    assets = json.loads(AUDIT.read_text(encoding="utf-8"))["items"]
    groups: dict[str, list[tuple[str, dict]]] = collections.defaultdict(list)
    for symbol, info in assets.items():
        if info.get("kind") == "fashion":
            groups[info["key"]].append((symbol, info))
    candidates = {key: value for key, value in groups.items()
                  if len(value) == 8 and all(not info["blockers"] for _, info in value)}

    client = SIDES[0]
    defines = read(client / "defineItem.h")
    current = {m[1]: int(m[2]) for m in re.finditer(r"^\s*#define\s+(II_\w+)\s+(\d+)", defines, re.M)}
    taken = {number: symbol for symbol, number in current.items()}
    chosen: dict[str, list[tuple[str, dict]]] = {}
    for key, items in sorted(candidates.items()):
        absent = [(symbol, info) for symbol, info in items if symbol not in current]
        if not absent:
            continue
        if len(absent) != 8:
            raise ValueError(f"partial existing set requires manual reconciliation: {key}")
        for symbol, info in absent:
            if info["id"] in taken:
                raise ValueError(f"item ID collision {info['id']}: {symbol} vs {taken[info['id']]}")
        chosen[key] = sorted(absent)

    donor_root = V21 / "Data/Resource"
    donor_lines = read(donor_root / "propItem.txt").splitlines()
    donor_header = [clean_header(x) for x in donor_lines[1].split("\t")]
    donor_rows = {m[1]: line.split("\t") for line in donor_lines
                  if (m := re.match(r"\d+\t(II_\w+)\t", line))}
    donor_text = (donor_root / "propItem.txt.txt").read_text(encoding="utf-8-sig", errors="replace")
    text_rows = {line.split("\t", 1)[0]: line.split("\t", 1)[1]
                 for line in donor_text.splitlines() if "\t" in line}
    donor_models = {}
    for line in read(donor_root / "mdlDyna.inc").splitlines():
        m = re.search(r"\b(II_ARM_[MF]_CHR_\w+)\b", line)
        if m:
            donor_models.setdefault(m[1], line)

    translated: dict[str, str] = {}
    model_rows: dict[str, str] = {}
    labels: dict[str, str] = {}
    for key, entries in chosen.items():
        for symbol, info in entries:
            if symbol not in donor_rows or symbol not in donor_models:
                raise ValueError(f"missing donor prop/model: {symbol}")
            row = donor_rows[symbol]
            if len(row) != 124:
                raise ValueError(f"donor width {symbol}: {len(row)}")
            keys = [token for token in row if token.startswith("IDS_PROPITEM_TXT_")]
            if len(keys) < 2 or any(k not in text_rows for k in keys):
                raise ValueError(f"missing donor text: {symbol}")
            name, description = text_rows[keys[0]], text_rows[keys[1]]
            name = name.replace("Traditional Native American ", "Native American ")
            name = name.replace("Traditional Philippines ", "Philippine ")
            if any(c in name + description for c in ('"', "\t", "\r", "\n")):
                raise ValueError(f"unsafe donor text: {symbol}")
            labels[symbol] = name
            model_rows[symbol] = donor_models[symbol]

    box_manifest: list[dict] = []
    next_box = 31032
    for key, entries in chosen.items():
        family = key.split("/")[1]
        for sex in "MF":
            part_symbols = [f"II_ARM_{sex}_CHR_{family.upper()}{part}" for part in PARTS]
            if not all(part in translated or any(part == symbol for symbol, _ in entries)
                       for part in part_symbols):
                raise ValueError(f"incomplete {key}/{sex}")
            suit_name = labels[part_symbols[1]]
            pretty = re.sub(r"\s*(Suit|Costume|Clothes|Clothing|Dress|Outfit)\s*(\([MF]\))?$", "", suit_name, flags=re.I).strip()
            if not pretty or pretty == suit_name:
                pretty = re.sub(r"\d+$", "", family).replace("_", " ").title()
            if family in ("casual01", "casual02"):
                pretty = "Casual " + ("1" if family == "casual01" else "2")
            if family == "german01":
                pretty = "German"
            if family == "indian01":
                pretty = "Native American"
            if family == "philippines01":
                pretty = "Philippine"
            if family == "thailand01":
                pretty = "Thai"
            label = f"{pretty} Set ({sex}) (v21)"
            box = f"II_SYS_SYS_SCR_BX{sex}{family.upper()}CHR"
            if box in current or next_box in taken:
                raise ValueError(f"box identity collision: {box}/{next_box}")
            box_manifest.append({"id": next_box, "symbol": box, "label": label,
                                 "family": family, "sex": sex, "parts": part_symbols,
                                 "part_ids": [dict(entries)[part]["id"] for part in part_symbols]})
            taken[next_box] = box
            next_box += 1

    # Validate every source asset before any write.
    asset_copies: dict[Path, Path] = {}
    for entries in chosen.values():
        for symbol, info in entries:
            for asset in info["assets"]:
                src = Path(asset["path"])
                if not src.is_file() or sha(src) != asset["sha256"]:
                    raise ValueError(f"missing or changed asset: {src}")
                rel = src.relative_to(V21 / "Client")
                dst = client / rel
                if dst.exists() and sha(dst) != asset["sha256"]:
                    raise ValueError(f"existing asset mismatch: {dst}")
                asset_copies[dst] = src

    results: dict[Path, bytes] = {}
    for side in SIDES:
        define_path = side / "defineItem.h"
        prop_path = side / "propItem.txt"
        model_path = side / "mdlDyna.inc"
        pack_path = side / "propPackItem.inc"
        define = read(define_path)
        prop = read(prop_path)
        model = read(model_path)
        packs = read(pack_path)
        existing = {m[1] for m in re.finditer(r"^\s*#define\s+(II_\w+)\s+\d+", define, re.M)}
        if any(symbol in existing for entries in chosen.values() for symbol, _ in entries):
            raise ValueError(f"partial import on {side}")
        header = [clean_header(x) for x in prop.splitlines()[1].split("\t")]
        if len(header) != 173 or len(donor_header) != 124:
            raise ValueError("prop schema width changed")
        by_symbol = {line.split("\t", 1)[0]: line.split("\t")
                     for line in prop.splitlines() if line.startswith("II_")}
        additions = []
        model_additions = []
        for entries in chosen.values():
            for symbol, info in entries:
                m = re.fullmatch(r"II_ARM_([MF])_CHR_(.+?)(HAT|SUIT|GLOVES|SHOES)", symbol)
                assert m
                template_key = f"II_ARM_{m[1]}_CHR_SANTA{m[3]}"
                template = by_symbol[template_key].copy()
                donor = donor_rows[symbol]
                template[0] = symbol
                for i in range(1, 7):
                    template[i] = f'"""{labels[symbol]}"""'
                for i, field in enumerate(donor_header):
                    if i < 3:
                        continue
                    if field in header and header.count(field) == 1:
                        value = donor[i]
                        if re.fullmatch(r'"[\d,]+"', value):
                            value = value.strip('"').replace(',', '')
                        template[header.index(field)] = value
                    elif donor[i] not in ("=", "", "0"):
                        raise ValueError(f"unmapped donor field {symbol} {field}={donor[i]}")
                keys = [token for token in donor if token.startswith("IDS_PROPITEM_TXT_")]
                description = text_rows[keys[1]]
                for comment_name in ("szComment", "szComment1", "szComment2", "szComment3", "szComment4", "szComment5"):
                    if comment_name in header:
                        template[header.index(comment_name)] = f'"""{description}"""'
                if len(template) != 173:
                    raise ValueError(f"result width: {symbol}")
                additions.append("\t".join(template))
                model_additions.append(model_rows[symbol])
        box_template = by_symbol["II_SYS_SYS_SCR_BXMRUDOLF"]
        for box in box_manifest:
            fields = box_template.copy()
            fields[0] = box["symbol"]
            for i in range(1, 7):
                fields[i] = f'"""{box["label"]}"""'
            for i in range(167, 173):
                fields[i] = f'"""Contains the complete {box["label"]}."""'
            additions.append("\t".join(fields))
            model_additions.append(f'  "SysSysScrBxCom" {box["symbol"]}\tMODELTYPE_MESH "" 0 MD_NEAR 0 1.0f 0 1 ATEX_NONE 1')
        if any(symbol in prop for entries in chosen.values() for symbol, _ in entries):
            raise ValueError(f"item already in prop side {side}")
        if "#endif" not in define:
            raise ValueError(f"missing guard on {side}")
        def_lines = [f"#define {symbol}\t{info['id']}" for entries in chosen.values() for symbol, info in entries]
        def_lines += [f"#define {box['symbol']}\t{box['id']}" for box in box_manifest]
        pos = define.rfind("#endif")
        define = define[:pos] + "\r\n".join(def_lines) + "\r\n" + define[pos:]
        prop = prop.rstrip("\r\n") + "\r\n" + "\r\n".join(additions) + "\r\n"
        model = model.rstrip("\r\n") + "\r\n" + "\r\n".join(model_additions) + "\r\n"
        blocks = []
        for box in box_manifest:
            blocks.append(f"// {box['symbol']} ({box['label']})\r\nPackItem\t{box['id']}\t0\r\n{{\r\n" +
                          "\r\n".join(f"\t{part}\t0\t1" for part in box["parts"]) + "\r\n}")
        packs = packs.rstrip("\r\n") + "\r\n" + "\r\n\r\n".join(blocks) + "\r\n"
        for path, content in ((define_path, define), (prop_path, prop),
                              (model_path, model), (pack_path, packs)):
            results[path] = encode_like(path, content)

    # Backups preserve the exact pre-import Original resources; assets are add-only.
    backup = ROOT / "Source/docs/integration/backups/fashion-v21-2026-12-03"
    if backup.exists() or OUT.exists():
        raise FileExistsError("fashion import output already exists")
    for path, data in results.items():
        dest = backup / path.relative_to(ROOT)
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, dest)
    for path, src in asset_copies.items():
        if not path.exists():
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, path)
        if sha(path) != sha(src):
            raise ValueError(f"asset copy mismatch: {path}")
    for path, data in results.items():
        path.write_bytes(data)
        if path.read_bytes() != data:
            raise ValueError(f"resource write mismatch: {path}")

    summary = {"source": "V21", "full_pair_sets_available": len(candidates),
               "new_full_pair_sets": len(chosen),
               "new_clothing_rows": sum(len(x) for x in chosen.values()),
               "new_boxes": len(box_manifest), "boxes": box_manifest,
               "donor_assets": [{"path": str(dst.relative_to(ROOT)), "sha256": sha(dst)}
                                for dst in sorted(asset_copies)],
               "resource_hashes": {str(path.relative_to(ROOT)): sha(path) for path in results},
               "backup_root": str(backup)}
    OUT.write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")
    print(f"Imported {len(chosen)} V21 full male/female sets, {summary['new_clothing_rows']} parts, {len(box_manifest)} boxes, {len(asset_copies)} assets")


if __name__ == "__main__":
    main()
