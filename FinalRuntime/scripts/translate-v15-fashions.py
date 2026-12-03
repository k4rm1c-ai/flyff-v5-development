"""Translate staged V15 four-part fashion into the v5 item schema.

Default mode writes a review candidate only. --install updates the three
canonical resource sides after peer builds release the shared files.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import hashlib
from pathlib import Path

ROOT = Path(r"C:\Users\jenca\FlyffOriginalV5")
V15 = Path(r"C:\Users\jenca\Downloads\FlyFF V15 Game Files\FlyFF V15\Resource")
STAGE = ROOT / "Source/docs/integration/fashion-v15-staged-2026-12-03.json"
OUT = ROOT / "Source/docs/integration/fashion-v15-translation-2026-12-03.json"
PARTS = ("HAT", "SUIT", "GLOVES", "SHOES")
PRETTY = {
    "BDRAGON2": "Black Dragon", "BF": "BF", "BOGDAN": "Bogdan",
    "CPANDA": "Panda", "CRYSTALCO": "Crystal", "DMISTOLE": "Dark Mistole",
    "DRBURGER": "Dr Burger", "DYETTI": "Dark Yeti", "ELFKING": "Elf King",
    "GETSUGA": "Getsuga", "GKNG": "King", "HEIERDUO": "Heier Duo",
    "INSANITY_01_": "Insanity 1", "INSANITY_02_": "Insanity 2",
    "JNXODD": "Odd", "KYUBI": "Kyubi", "LANCER": "Lancer",
    "LDEVIL": "Little Devil", "MODDANCER": "Modern Dancer",
    "PIKA": "Pika", "RAINGIRL": "Rain Girl", "SORA": "Sora",
    "YAMAI": "Yamai", "YOUNGSAS": "Young Sas",
}


def clean(value: str) -> str:
    value = value.strip().strip('"').lstrip("/")
    return "dwUseMotion" if value.startswith("dwUseMotion(") else value


def read(path: Path) -> str:
    raw = path.read_bytes()
    return raw.decode("utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "cp949", errors="replace")


def build() -> dict:
    stage = json.loads(STAGE.read_text(encoding="utf-8"))
    header15 = [clean(x) for x in read(V15 / "propItem.csv").splitlines()[0].split("\t")]
    original = ROOT / "Client"
    prop = read(original / "propItem.txt")
    header5 = [clean(x) for x in prop.splitlines()[1].split("\t")]
    if len(header15) != 133 or len(header5) != 173:
        raise ValueError("Unexpected resource schema")
    current = {line.split("\t", 1)[0]: line.split("\t")
               for line in prop.splitlines() if line.startswith("II_")}
    defs = {m[1]: int(m[2]) for m in re.finditer(
        r"^\s*#define\s+(II_\w+)\s+(\d+)", read(original / "defineItem.h"), re.M)}
    used = set(defs.values())
    model = read(original / "mdlDyna.inc")
    packs = read(original / "propPackItem.inc")
    rows, boxes, blocked, adaptations = [], [], [], []
    box_id = 31114
    for group in stage["groups"]:
        sex, family = group["sex"], group["family"]
        pretty = PRETTY.get(family, re.sub(r"(?<=\D)(\d+)$", r" \1", family).replace("_", " ").title()).strip()
        names = {}
        for part in group["parts"]:
            symbol = part["symbol"]
            suffix = next((p for p in PARTS if symbol.endswith(p)), None)
            if not suffix or symbol in defs:
                raise ValueError(f"Invalid/duplicate part {symbol}")
            number = int(part["target_id_provisional"])
            if number in used:
                raise ValueError(f"Part ID collision {number}")
            used.add(number)
            donor = part["donor_prop_133"]
            if len(donor) != 133 or donor[1] != symbol:
                raise ValueError(f"Donor row mismatch {symbol}")
            template_key = f"II_ARM_{sex}_CHR_SANTA{suffix}"
            template = current[template_key].copy()
            template[0] = symbol
            name = f"{pretty} {suffix.title()} ({sex})"
            if len(name.encode("cp949")) >= 32:
                name = f"{family.strip('_')} {suffix.title()} ({sex})"
            if len(name.encode("cp949")) >= 32:
                blocked.append({"symbol": symbol, "reason": "name capacity", "name": name})
            for i in range(1, 7):
                template[i] = f'"""{name}"""'
            for i, field in enumerate(header15):
                if i < 3 or field in {"dwQuestId", "szCommand", "fGearScore"}:
                    continue
                if field in header5 and header5.count(field) == 1:
                    value = donor[i]
                    if re.fullmatch(r'"[\d,]+"', value):
                        value = value.strip('"').replace(',', '')
                    # V15 custom-job symbols cannot be resolved by the v5 source.
                    if value.startswith("JOB_") and value not in defs:
                        adaptations.append({"symbol": symbol, "reason": "V15-only job restriction replaced by v5 fashion template", "value": value})
                        continue
                    if value == "ARMOR_SET":
                        adaptations.append({"symbol": symbol, "reason": "V15-only set marker replaced by v5 fashion template"})
                        continue
                    template[header5.index(field)] = value
                elif field == "dwSndAttack2/szIcon" and re.search(r"\.(?:dds|png|tga)", donor[i], re.I):
                    adaptations.append({"symbol": symbol, "reason": "V15 combined sound/icon column split into v5 szIcon"})
                elif donor[i] not in ("=", "", "0", '""', "1", "180", "0.0"):
                    blocked.append({"symbol": symbol, "reason": "donor-only field", "field": field, "value": donor[i]})
            icons = re.findall(r"[A-Za-z0-9_]+\.(?:dds|png|tga)", " ".join(donor), re.I)
            if len(icons) != 1:
                blocked.append({"symbol": symbol, "reason": "icon ambiguity", "icons": icons})
            else:
                template[header5.index("szIcon")] = f'"""{icons[0]}"""'
            template[header5.index("szComment")] = f'"""{name} fashion item."""'
            if len(template) != 173:
                raise ValueError(f"Translated width {symbol}")
            names[suffix] = symbol
            rows.append({"symbol": symbol, "id": number, "name": name,
                         "fields": template, "model": part["donor_model_row"]})
        if set(names) != set(PARTS):
            raise ValueError(f"Incomplete {family}/{sex}")
        label = f"{pretty} Set ({sex}) (v15)"
        if len(label.encode("cp949")) >= 32:
            label = f"{family.strip('_')} Set ({sex}) (v15)"
        if len(label.encode("cp949")) >= 32:
            blocked.append({"family": family, "sex": sex, "reason": "box name capacity", "name": label})
        box_symbol = f"II_SYS_SYS_SCR_BX{sex}{family.strip('_')}V15"
        if box_symbol in defs or box_id in used:
            raise ValueError(f"Box identity collision {box_symbol}/{box_id}")
        used.add(box_id)
        template = current["II_SYS_SYS_SCR_BXMRUDOLF"].copy()
        template[0] = box_symbol
        for i in range(1, 7):
            template[i] = f'"""{label}"""'
        for i in range(167, 173):
            template[i] = f'"""Contains the complete {label}."""'
        boxes.append({"symbol": box_symbol, "id": box_id, "name": label,
                      "parts": [names[p] for p in PARTS], "fields": template,
                      "model": f'  "SysSysScrBxCom" {box_symbol}\tMODELTYPE_MESH "" 0 MD_NEAR 0 1.0f 0 1 ATEX_NONE 1'})
        box_id += 1
    return {"source": "V15", "parts": rows, "boxes": boxes, "blockers": blocked,
            "adaptations": adaptations,
            "stage": str(STAGE), "status": "translation_candidate_uninstalled",
            "note": "Fields absent from v5 use the corresponding v5 Santa fashion template."}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--install", action="store_true")
    args = parser.parse_args()
    result = build()
    OUT.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"translated {len(result['parts'])} parts, {len(result['boxes'])} boxes, "
          f"{len(result['blockers'])} field blockers; candidate only")
    if args.install:
        if result["blockers"]:
            raise ValueError("Translation has unresolved field blockers")
        install(result)


def install(result: dict) -> None:
    backup = ROOT / "Source/docs/integration/backups/fashion-v15-2026-12-03"
    if backup.exists():
        raise FileExistsError("V15 fashion backup already exists")
    updates: dict[Path, bytes] = {}
    defs = result["parts"] + result["boxes"]
    for side in (ROOT / "Client", ROOT / "Server/Resource", ROOT / "Source/resource"):
        define_path = side / "defineItem.h"
        prop_path = side / "propItem.txt"
        model_path = side / "mdlDyna.inc"
        pack_path = side / "propPackItem.inc"
        define = read(define_path)
        prop = read(prop_path)
        model = read(model_path)
        packs = read(pack_path)
        existing = {m[1]: int(m[2]) for m in re.finditer(
            r"^\s*#define\s+(II_\w+)\s+(\d+)", define, re.M)}
        assigned = set(existing.values())
        for item in defs:
            if item["symbol"] in existing or item["id"] in assigned:
                raise ValueError(f"Identity collision on {side}: {item['symbol']}/{item['id']}")
            assigned.add(item["id"])
        if "#endif" not in define:
            raise ValueError(f"Missing include guard on {side}")
        pos = define.rfind("#endif")
        define = define[:pos] + "\r\n".join(
            f"#define {x['symbol']}\t{x['id']}" for x in defs) + "\r\n" + define[pos:]
        prop = prop.rstrip("\r\n") + "\r\n" + "\r\n".join(
            "\t".join(x["fields"]) for x in defs) + "\r\n"
        model = model.rstrip("\r\n") + "\r\n" + "\r\n".join(
            x["model"] for x in defs) + "\r\n"
        blocks = []
        for box in result["boxes"]:
            blocks.append(f"// {box['symbol']} ({box['name']})\r\n"
                          f"PackItem\t{box['id']}\t0\r\n{{\r\n" +
                          "\r\n".join(f"\t{part}\t0\t1" for part in box["parts"]) + "\r\n}")
        packs = packs.rstrip("\r\n") + "\r\n" + "\r\n\r\n".join(blocks) + "\r\n"
        for path, content in ((define_path, define), (prop_path, prop),
                              (model_path, model), (pack_path, packs)):
            raw = path.read_bytes()
            encoding = "utf-16" if raw.startswith((b"\xff\xfe", b"\xfe\xff")) else "cp949"
            updates[path] = content.encode(encoding)
    # All twelve resources have been prepared before the first write.
    for path in updates:
        dest = backup / path.relative_to(ROOT)
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, dest)
    for path, content in updates.items():
        path.write_bytes(content)
        if path.read_bytes() != content:
            raise ValueError(f"Write verification failed: {path}")
    result["status"] = "installed_resources_corejson_build_pending"
    result["backup_root"] = str(backup)
    result["resource_hashes"] = {
        str(path.relative_to(ROOT)): hashlib.sha256(content).hexdigest()
        for path, content in updates.items()
    }
    OUT.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print("Installed V15 fashion definitions on all three sides; CoreJson/build/gameplay still pending")


if __name__ == "__main__":
    main()
