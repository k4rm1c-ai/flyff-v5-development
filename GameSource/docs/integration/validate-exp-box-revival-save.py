"""Static integration gate for every revival path's deferred EXP Box save."""
from pathlib import Path

root = Path(__file__).resolve().parents[3]
program = root / ("Source/Program" if (root / "Source/Program").is_dir() else "GameSource/Program")
mover = (program / "_Common/Mover.cpp").read_bytes().decode("latin1")
user = (program / "WorldServer/User.cpp").read_bytes().decode("latin1")
server = (program / "WorldServer/DPSrvr.cpp").read_bytes().decode("latin1")
start = mover.index("float CMover::SubDieDecExp(")
end = mover.index("\n}", start)
death = mover[start:end]
assert death.count("ExpBoxDeath170::Resolve(") == 2, "normal and PK resolve paths required"
assert death.count("m_dwTimeout4Save=1;") == 2, "both death paths must schedule a save"
assert "g_dpDBClient.SavePlayer" not in death, "saving inside revival would capture unfinished state"
assert server.count("SubDieDecExp(") >= 5, "server revival routes changed"
assert user.count("SubDieDecExp(") >= 2, "user revival routes changed"
save = user.split("void CUserMng::SavePlayerSeparately(", 1)[1].split("\n}", 1)[0]
assert "--pUser->m_dwTimeout4Save == 0" in save
assert "g_dpDBClient.SavePlayer( pUser, pWorld->GetID(), pUser->GetPos() )" in save
assert "RetryPendingSave(pUser)" in save
print("PASS both resolved death paths schedule the next stable save tick")
