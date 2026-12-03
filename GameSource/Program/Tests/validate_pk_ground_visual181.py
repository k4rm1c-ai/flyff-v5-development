"""Check the existing v5 model rows used by the PK item visual fallback."""

from pathlib import Path
import re

root = Path(__file__).resolve().parents[3]
models = (
    root / "Source/resource/mdlDyna.inc",
    root / "Client/mdlDyna.inc",
    root / "Server/Resource/mdlDyna.inc",
)
for path in models:
    rows = path.read_text(encoding="utf-16").splitlines()
    symbols = {
        match.group(1)
        for line in rows
        if (match := re.search(r"\b(II_[A-Z0-9_]+)\b\s+MODELTYPE_", line))
    }
    assert "II_ARM_M_VAG_SUIT01" in symbols, path
    assert "II_WEA_SWO_WOODEN" in symbols, path
    assert "II_WEA_HAN_HAND" not in symbols, path
    assert "II_PET_LOOT_BASQUE" not in symbols, path

defines = (root / "Source/resource/defineItem.h").read_text(encoding="latin1")
for symbol, value in (
    ("II_WEA_HAN_HAND", "11"),
    ("II_ARM_M_VAG_SUIT01", "502"),
    ("II_PET_LOOT_BASQUE", "30051"),
):
    assert re.search(rf"^#define\s+{symbol}\s+{value}\b", defines, re.M), symbol

print("PK ground visual model parity PASS")
