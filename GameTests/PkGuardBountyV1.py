from pathlib import Path
import re
r=Path(__file__).resolve().parents[1]
s=r/'Source/Program'
def read(p):return p.read_bytes().decode('latin1')
arb=read(s/'WorldServer/AttackArbiter.cpp').split('void CAttackArbiter::OnDied()',1)[1].split('void CAttackArbiter::OnDiedSchoolEvent()',1)[0]
assert arb.index('PrepareDeathRecordV1()')<arb.index('SubPVP(')<arb.index('DoDie( m_pAttacker, m_dwMsg, deathRecordPrepared )')
m=read(s/'_Common/Mover.cpp')
assert 'if(IsPlayer() && !deathRecordPrepared)PrepareDeathRecordV1();' in m
assert 'PK_PENYA_V1' in m
a=(r/'Client/World/WdMadrigal/WdMadrigal.rgn').read_bytes()
assert a==(r/'Server/Resource/World/WdMadrigal/WdMadrigal.rgn').read_bytes()
rows=re.findall(r'(?m)^respawn3 5 667 .*$',a.decode('utf-16'))
assert len(rows)==6
assert 'if(!g_eLocal.GetState(EVE_PK))return TRUE;' in read(s/'_Common/worldfile.cpp')
c=read(s/'CoreServer/DPCoreSrvr.cpp')
assert 'void CDPCoreSrvr::UpdateWantedList()\r\n{\r\n    SendCWWantedList();' in c or 'void CDPCoreSrvr::UpdateWantedList()\n{\n    SendCWWantedList();' in c
print('PK_DEATH_ORDER_GUARDS_BOUNTY_SOURCE_PASS')
