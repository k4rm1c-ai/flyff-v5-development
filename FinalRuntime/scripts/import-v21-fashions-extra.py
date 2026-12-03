"""Import remaining complete four-part V21 fashion groups into Original v5.

The first V21 import handled complete male/female pairs. This pass handles a
complete single-sex group even when its partner is absent in the donor.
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
SOURCE = V21 / "Data/Resource"
CLIENT = V21 / "Client"
SIDES = (ROOT / "Client", ROOT / "Server/Resource", ROOT / "Source/resource")
OUT = ROOT / "Source/docs/integration/fashion-v21-extra-2026-12-03.json"
BACKUP = ROOT / "Source/docs/integration/backups/fashion-v21-extra-2026-12-03"
PARTS = ("HAT", "SUIT", "GLOVES", "SHOES")


def raw_text(path: Path) -> str:
    raw = path.read_bytes()
    return raw.decode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "cp949", errors="replace")


def encoded_like(path: Path, text: str) -> bytes:
    raw = path.read_bytes()
    return text.encode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "cp949")


def sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def field(value: str) -> str:
    value = value.strip().strip('"')
    return "dwUseMotion" if value.startswith("dwUseMotion(") else value


def main() -> None:
    if OUT.exists() or BACKUP.exists():
        raise FileExistsError("V21 extra pass already recorded")
    donor_def = {m[1]: int(m[2]) for m in re.finditer(
        r"^\s*#define\s+(II_ARM_[MF]_CHR_\w+)\s+(\d+)", raw_text(SOURCE / "defineItem.h"), re.M)}
    current_def = {m[1]: int(m[2]) for m in re.finditer(
        r"^\s*#define\s+(II_\w+)\s+(\d+)", raw_text(SIDES[0] / "defineItem.h"), re.M)}
    used = set(current_def.values())
    groups = collections.defaultdict(set)
    for symbol in donor_def:
        m = re.fullmatch(r"II_ARM_([MF])_CHR_(.+?)(HAT|SUIT|GLOVES|SHOES)", symbol)
        if m:
            groups[(m[1], m[2])].add(m[3])
    donor_lines = raw_text(SOURCE / "propItem.txt").splitlines()
    donor_header = [field(v) for v in donor_lines[1].split("\t")]
    donor_rows = {m[1]: line.split("\t") for line in donor_lines
                  if (m := re.match(r"\d+\t(II_ARM_[MF]_CHR_\w+)\t", line))}
    donor_models = {}
    for line in raw_text(SOURCE / "mdlDyna.inc").splitlines():
        m = re.search(r"\b(II_ARM_[MF]_CHR_\w+)\b", line)
        if m:
            donor_models[m[1]] = line
    text = (SOURCE / "propItem.txt.txt").read_text(encoding="utf-8-sig", errors="replace")
    donor_text = {line.split("\t", 1)[0]: line.split("\t", 1)[1]
                  for line in text.splitlines() if "\t" in line}
    asset_index = {sub: {p.name.lower(): p for p in (CLIENT / sub).iterdir() if p.is_file()}
                   for sub in ("Item", "Model", "Model/Texture")}
    selected = []
    for (sex, family), parts in sorted(groups.items()):
        if set(PARTS) != parts:
            continue
        symbols = [f"II_ARM_{sex}_CHR_{family}{part}" for part in PARTS]
        if all(s in current_def for s in symbols):
            continue
        if any(s in current_def for s in symbols):
            raise ValueError(f"Partial group: {sex}/{family}")
        if any(s not in donor_rows or s not in donor_models for s in symbols):
            continue
        entries = []
        for symbol in symbols:
            row = donor_rows[symbol]
            if len(row) != 124:
                raise ValueError(f"Donor width: {symbol}")
            icon = re.search(r"(?i)[A-Za-z0-9_]+\.(?:dds|png|tga)", "\t".join(row))
            mesh = re.search(r'MODELTYPE_MESH\s+"([^"]+)"', donor_models[symbol])
            if not icon or not mesh:
                entries = []
                break
            paths = [asset_index["Item"].get(icon[0].lower()),
                     asset_index["Model"].get(("Part_" + mesh[1] + ".o3d").lower())]
            if any(p is None for p in paths):
                entries = []
                break
            textures = {x.decode("latin1").split("/")[-1].split("\\")[-1].lower()
                        for x in re.findall(rb"[A-Za-z0-9_./\\-]+\.(?:dds|tga|bmp|png)", paths[1].read_bytes(), re.I)}
            if not textures or any(x not in asset_index["Model/Texture"] for x in textures):
                entries = []
                break
            paths += [asset_index["Model/Texture"][x] for x in sorted(textures)]
            keys = [token for token in row if token.startswith("IDS_PROPITEM_TXT_")]
            if len(keys) < 2 or any(k not in donor_text for k in keys[:2]):
                entries = []
                break
            if donor_def[symbol] in used:
                raise ValueError(f"ID collision: {symbol}/{donor_def[symbol]}")
            entries.append({"symbol": symbol, "id": donor_def[symbol], "row": row,
                            "model": donor_models[symbol], "assets": paths,
                            "name": donor_text[keys[0]], "description": donor_text[keys[1]]})
        if len(entries) == 4:
            selected.append((sex, family, entries))
    if len(selected) != 26:
        raise ValueError(f"Expected 26 newly complete groups, got {len(selected)}")

    assets = {}
    for _, _, entries in selected:
        for entry in entries:
            for src in entry["assets"]:
                rel = src.relative_to(CLIENT)
                dst = ROOT / "Client" / rel
                digest = sha(src)
                if dst.exists() and sha(dst) != digest:
                    raise ValueError(f"Existing asset differs: {dst}")
                assets[dst] = (src, digest)
    boxes = []
    box_id = 31167
    for sex, family, entries in selected:
        suit = next(e["name"] for e in entries if e["symbol"].endswith("SUIT"))
        pretty = re.sub(r"\s*(Suit|Costume|Clothes|Clothing|Dress|Outfit)\s*(\([MF]\))?$", "", suit, flags=re.I).strip()
        if not pretty or pretty == suit:
            pretty = re.sub(r"\d+$", "", family).replace("_", " ").title()
        label = f"{pretty} Set ({sex}) (v21)"
        if len(label.encode("cp949")) >= 32:
            label = f"{family.strip('_')} Set ({sex}) (v21)"
        if len(label.encode("cp949")) >= 32:
            raise ValueError(f"Box label too long: {family}")
        symbol = f"II_SYS_SYS_SCR_BX{sex}{family.strip('_')}V21"
        if symbol in current_def or box_id in used:
            raise ValueError(f"Box collision: {symbol}/{box_id}")
        used.add(box_id)
        boxes.append({"symbol": symbol, "id": box_id, "name": label,
                      "sex": sex, "family": family,
                      "parts": [e["symbol"] for e in entries]})
        box_id += 1

    output = {}
    for side in SIDES:
        defs_path, prop_path = side / "defineItem.h", side / "propItem.txt"
        model_path, pack_path = side / "mdlDyna.inc", side / "propPackItem.inc"
        defs, prop = raw_text(defs_path), raw_text(prop_path)
        model, packs = raw_text(model_path), raw_text(pack_path)
        header = [field(v) for v in prop.splitlines()[1].split("\t")]
        if len(header) != 173 or len(donor_header) != 124:
            raise ValueError("Schema width changed")
        current_rows = {l.split("\t", 1)[0]: l.split("\t")
                        for l in prop.splitlines() if l.startswith("II_")}
        add_defs, add_rows, add_models, add_packs = [], [], [], []
        for sex, family, entries in selected:
            for entry in entries:
                symbol = entry["symbol"]
                part = next(p for p in PARTS if symbol.endswith(p))
                row = current_rows[f"II_ARM_{sex}_CHR_SANTA{part}"].copy()
                row[0] = symbol
                name = entry["name"]
                name = name.replace("Traditional Native American ", "Native American ")
                name = name.replace("Traditional Philippines ", "Philippine ")
                if len(name.encode("cp949")) >= 32:
                    name = f"{family.strip('_')} {part.title()} ({sex})"
                if len(name.encode("cp949")) >= 32 or any(c in name for c in ('"', "\t", "\r", "\n")):
                    raise ValueError(f"Item name capacity: {symbol}")
                for i in range(1, 7):
                    row[i] = f'"""{name}"""'
                donor = entry["row"]
                for i, fld in enumerate(donor_header):
                    if i < 3:
                        continue
                    if fld in header and header.count(fld) == 1:
                        value = donor[i]
                        if re.fullmatch(r'"[\d,]+"', value):
                            value = value.strip('"').replace(',', '')
                        row[header.index(fld)] = value
                    elif donor[i] not in ("=", "", "0"):
                        raise ValueError(f"Unmapped field: {symbol}/{fld}={donor[i]}")
                description = entry["description"]
                if any(c in description for c in ('"', "\t", "\r", "\n")):
                    raise ValueError(f"Unsafe description: {symbol}")
                row[header.index("szComment")] = f'"""{description}"""'
                if len(row) != 173:
                    raise ValueError(f"Translated width: {symbol}")
                add_defs.append(f"#define {symbol}\t{entry['id']}")
                add_rows.append("\t".join(row))
                add_models.append(entry["model"])
        box_template = current_rows["II_SYS_SYS_SCR_BXMRUDOLF"]
        for box in boxes:
            row = box_template.copy()
            row[0] = box["symbol"]
            for i in range(1, 7):
                row[i] = f'"""{box["name"]}"""'
            for i in range(167, 173):
                row[i] = f'"""Contains the complete {box["name"]}."""'
            add_defs.append(f"#define {box['symbol']}\t{box['id']}")
            add_rows.append("\t".join(row))
            add_models.append(f'  "SysSysScrBxCom" {box["symbol"]}\tMODELTYPE_MESH "" 0 MD_NEAR 0 1.0f 0 1 ATEX_NONE 1')
            add_packs.append(f"// {box['symbol']} ({box['name']})\r\nPackItem\t{box['id']}\t0\r\n{{\r\n" +
                             "\r\n".join(f"\t{x}\t0\t1" for x in box["parts"]) + "\r\n}")
        end = defs.rfind("#endif")
        if end < 0:
            raise ValueError(f"No define guard on {side}")
        defs = defs[:end] + "\r\n".join(add_defs) + "\r\n" + defs[end:]
        prop = prop.rstrip("\r\n") + "\r\n" + "\r\n".join(add_rows) + "\r\n"
        model = model.rstrip("\r\n") + "\r\n" + "\r\n".join(add_models) + "\r\n"
        packs = packs.rstrip("\r\n") + "\r\n" + "\r\n\r\n".join(add_packs) + "\r\n"
        for path, text in ((defs_path, defs), (prop_path, prop),
                           (model_path, model), (pack_path, packs)):
            output[path] = encoded_like(path, text)

    for path in output:
        target = BACKUP / path.relative_to(ROOT)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, target)
    for path, (src, digest) in assets.items():
        if not path.exists():
            path.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, path)
        if sha(path) != digest:
            raise ValueError(f"Asset copy mismatch: {path}")
    for path, data in output.items():
        path.write_bytes(data)
        if path.read_bytes() != data:
            raise ValueError(f"Resource write mismatch: {path}")
    OUT.write_text(json.dumps({"source": "V21", "groups": 26,
                               "parts": 104, "boxes": boxes,
                               "asset_hashes": {str(path.relative_to(ROOT)): digest
                                                for path, (_, digest) in assets.items()},
                               "resource_hashes": {str(path.relative_to(ROOT)): hashlib.sha256(data).hexdigest()
                                                   for path, data in output.items()},
                               "status": "installed_resources_corejson_build_pending",
                               "backup": str(BACKUP)}, indent=2) + "\n")
    print(f"Imported 26 complete V21 groups, 104 parts, 26 boxes, {len(assets)} exact assets")


if __name__ == "__main__":
    main()
