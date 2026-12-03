"""Check the paired NPC menus and client/server route for NPC-only upgrades."""
from pathlib import Path
import hashlib
import re

root = Path(__file__).resolve().parents[3]
if (root / "Source/Program").is_dir():
    program = root / "Source/Program"
    menus = [root / path for path in (
        "Source/resource/character.inc", "Client/character.inc", "Server/Resource/character.inc")]
elif (root / "GameSource/Program").is_dir():
    program = root / "GameSource/Program"
    menus = [root / path for path in (
        "GameSource/resource/character.inc", "RuntimeOverlay/current/Client/character.inc",
        "RuntimeOverlay/current/Server/Resource/character.inc")]
else:
    raise SystemExit("Unsupported Original/Git checkout layout")
raw = [path.read_bytes() for path in menus]
assert len(set(raw)) == 1, "paired NPC menus differ"
text = raw[0].decode("utf-16")
for name in ("MaFl_Boboku", "MaSa_Bulrox", "MaDa_Remine", "MaDa_Kablloc"):
    block = re.search(rf"\b{name}\s*\{{(.*?)\n\}}", text, re.S)
    assert block, f"missing NPC: {name}"
    for menu in ("MMI_PIERCING", "MMI_UPGRADE", "MMI_CHANGEELEM"):
        assert len(re.findall(rf"^\s*AddMenu\(\s*{menu}\s*\);", block[1], re.M)) == 1, (name, menu)

server = (program / "WorldServer/DPSrvr.cpp").read_bytes().decode("latin1")
client = (program / "_Interface/WndWorld.cpp").read_bytes().decode("latin1")
for handler, mode in (("OnUpgradeBase", 1), ("OnPiercingSize", 2), ("OnPiercing", 2), ("OnCommercialElem", 3)):
    block = server.split(f"void CDPSrvr::{handler}(", 1)[1].split("\nvoid CDPSrvr::", 1)[0]
    assert f"UpgradeNpcSessionValid(pUser,{mode})" in block, handler
for menu, mode in (("MMI_UPGRADE", 1), ("MMI_PIERCING", 2), ("MMI_CHANGEELEM", 3)):
    block = client.split(f"case {menu}:", 1)[1].split("\n\t\tcase ", 1)[0]
    assert f"SendUpgradeNpcOpen(pFocusMover->GetId(),{mode})" in block, menu
for header in ("_Network2/MsgHdr.h", "_Network/MsgHdr.h"):
    body = (program / header).read_bytes().decode("latin1")
    assert body.count("PACKETTYPE_UPGRADE_NPC_OPEN_V1 (DWORD)0x00ff0328") == 1, header
assert "character->m_abMoverMenu[mode==1 ? MMI_UPGRADE : mode==2 ? MMI_PIERCING : MMI_CHANGEELEM]" in server
assert "D3DXVec3LengthSq(&delta)<=20.0f*20.0f" in server
print("PASS paired NPC menus and upgrade/piercing/element client-server route")
print("character.inc SHA256", hashlib.sha256(raw[0]).hexdigest().upper())
