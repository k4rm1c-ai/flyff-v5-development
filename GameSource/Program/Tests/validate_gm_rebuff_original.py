from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
interface = (root / '_Interface/FuncTextCmd.cpp').read_bytes().decode('cp1252')
core = (root / 'CoreServer/DPCoreSrvr.cpp').read_bytes().decode('cp1252')
world = (root / 'WorldServer/DPCoreClient.cpp').read_bytes().decode('cp1252')
add = (root.parent / 'resource/propSkillAdd.csv').read_bytes().decode('cp1252')

for name in ('rb', 'rball', 'rmb', 'rmba'):
    assert re.search(r'ON_TEXTCMDFUNC\([^\n]+_T\("' + name + r'"\)', interface), name
assert 'actor->m_dwAuthorization<AUTH_GAMEMASTER' in world
assert 'actor->m_commandSession<=0' in world
assert 'CPlayer* actor=GMActor(this,actorId,auth,session,handoff,source);' in core
assert 'target->m_commandRoute.session << (target->m_commandRoute.revision-1) << rebuff' in core
assert 'target->m_commandSession!=session' in world
assert 'rebuff>1' in core and 'rebuff>1' in world

skills = re.findall(r'\{(SI_(?:ASS|RIN)_[A-Z_]+),(\d+)\}', world)
assert len(skills) == len(set(skills)) == 12
for skill, level in skills:
    assert re.search(r',' + skill + r',' + level + r',', add), (skill, level)
assert 'target->m_SkillState.HasSkill(0,buffs[i].skill)' in world
assert 'target->GetSkillProp(&prop,&add,buffs[i].skill,buffs[i].level' in world
print('PASS: rebuff route, authority/session checks, and 12 native skill levels')
