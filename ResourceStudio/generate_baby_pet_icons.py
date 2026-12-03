"""Stage eight Original-model Baby pet icons without touching live resources.

The staged DDS files and manifest are reviewable under ResourceStudio. Installing
them into Client/Item and updating paired propItem/JSON is a separate coordinated
resource step after the current client session has closed.
"""
from __future__ import annotations

import hashlib
import io
import json
from pathlib import Path

from PIL import Image

from o3d_portrait import render_portrait


ROOT = Path(__file__).resolve().parents[1]
OUT = Path(__file__).resolve().parent / 'GeneratedPetIcons'
FAMILIES = (
    ('II_PET_LOOT_KEAKOON', 'Mvr_SwKeakoon.o3d', 'Itm_BabyPet_SwKeakoon.dds'),
    ('II_PET_LOOT_FLBYRIGEN', 'Mvr_Flbyrigen.o3d', 'Itm_BabyPet_Flbyrigen.dds'),
    ('II_PET_LOOT_SCOPICON', 'mvr_Scopicon.o3d', 'Itm_BabyPet_Scopicon.dds'),
    ('II_PET_LOOT_ROCKEPELLER', 'Mvr_Rockepeller.o3d', 'Itm_BabyPet_Rockepeller.dds'),
    ('II_PET_LOOT_CARRIERBOMB', 'Mvr_carrierbomb.o3d', 'Itm_BabyPet_Carrierbomb.dds'),
    ('II_PET_LOOT_DU_DKKEAKOON', 'Mvr_AxKeakoon.o3d', 'Itm_BabyPet_AxKeakoon.dds'),
    ('II_PET_LOOT_DU_DKROACHFL', 'Mvr_RoachFl.o3d', 'Itm_BabyPet_RoachFl.dds'),
    ('II_PET_LOOT_DU_DKTRILLIPY', 'mvr_Trilipy.o3d', 'Itm_BabyPet_Trilipy.dds'),
)


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def stage() -> list[dict]:
    OUT.mkdir(exist_ok=True)
    rows = []
    for symbol, model_name, icon_name in FAMILIES:
        model_path = ROOT / 'Client' / 'Model' / model_name
        model_bytes = model_path.read_bytes()
        portrait = Image.open(io.BytesIO(render_portrait(
            model_path, ROOT / 'Client' / 'Model' / 'Texture'))).convert('RGBA')
        icon = portrait.resize((32, 32), Image.Resampling.LANCZOS)
        icon.save(OUT / icon_name, format='DDS', pixel_format='DXT5')
        with Image.open(OUT / icon_name) as check:
            check.load()
            if check.size != (32, 32) or not check.getbbox():
                raise ValueError(f'Invalid staged icon: {icon_name}')
        data = (OUT / icon_name).read_bytes()
        rows.append({'symbol': symbol, 'model': model_name,
                     'model_sha256': sha(model_bytes), 'icon': icon_name,
                     'icon_sha256': sha(data), 'bytes': len(data),
                     'dimensions': [32, 32], 'yaw_degrees': -160})
    (OUT / 'manifest.json').write_text(json.dumps({'kind': 'original-native-baby-pet-icons',
                                                    'installed': False, 'rows': rows}, indent=2) + '\n',
                                       encoding='utf-8')
    return rows


if __name__ == '__main__':
    print(f'Staged {len(stage())} Baby pet icons in {OUT}')
