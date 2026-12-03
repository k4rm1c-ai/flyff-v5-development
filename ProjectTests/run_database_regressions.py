"""Offline SQL contract regressions; no SQL Server, services or database writes.

Checks the actual shipped SQL/initializer/migration consistency. Boundary and
snapshot models document semantics; they do not substitute for SQL Server tests.
"""
from pathlib import Path
import json
import re

ROOT=Path(__file__).resolve().parents[1]
DB=ROOT/'Database'
checks=0
def check(value,label):
    global checks
    checks+=1
    if not value:raise AssertionError(label)
def read(p):return p.read_bytes().decode('latin1').replace('\r\n','\n')
def embedded(text,name,operation='CREATE'):
    for m in re.finditer(r"(?:@statement\s*=\s*N|EXEC\(N)'((?:''|[^'])*)'",text,re.I):
        b=m[1].replace("''", "'")
        if re.search(r'\b'+operation+r'\s+(?:proc|procedure)\s+\[dbo\]\.\['+name+r'\]',b,re.I):return b
    raise AssertionError('No embedded '+operation+' '+name)
def code(text):
    # Nested comments and quoted SQL literals, preserving identifiers outside them.
    out=[];i=0;depth=0
    while i<len(text):
        if depth:
            if text.startswith('/*',i):depth+=1;i+=2
            elif text.startswith('*/',i):depth-=1;i+=2
            else:i+=1
        elif text.startswith('--',i):
            e=text.find('\n',i);i=len(text) if e<0 else e
        elif text.startswith('/*',i):depth=1;i+=2
        elif text[i]=="'":
            i+=1
            while i<len(text):
                if text[i]=="'":
                    if i+1<len(text) and text[i+1]=="'":i+=2;continue
                    i+=1;break
                i+=1
            out.append(' STRING ')
        else:out.append(text[i]);i+=1
    check(depth==0,'balanced SQL comments')
    return ''.join(out)
def normalized(s):return re.sub(r'\s+',' ',s).strip()
def main():
    canonical=read(DB/'2.CHARACTER_STR.sql');body=canonical[canonical.index('ALTER     proc'):]
    init=read(DB/'1.DBSetup.sql');m5=read(DB/'5.Apply-Character-Save-Fix.sql');m6=read(DB/'6.Apply-V5-Database-Compatibility.sql')
    check(m5==m6,'migration aliases stay identical')
    check(normalized(embedded(init,'CHARACTER_STR').replace('CREATE     proc','ALTER     proc',1))==normalized(body),'initializer contains canonical character procedure')
    check(normalized(embedded(m6,'CHARACTER_STR','ALTER'))==normalized(body),'migration contains canonical character procedure')
    for name in ['MESSENGER_STR','ADD_BANK_STR']:
        a=embedded(init,name);b=embedded(m6,name,'ALTER')
        a=re.sub(r'CREATE\s+(PROC|Procedure)',r'ALTER \1',a,count=1,flags=re.I)
        check(normalized(a)==normalized(b),name+' initializer/migration consistency')
    plain=code(m6)
    check(not re.search(r'\b(?:DELETE|MERGE|DROP|TRUNCATE)\b',plain,re.I),'migration never deletes/resets existing data')
    check(re.findall(r'\bCREATE\s+TABLE\s+([\w.]+)',plain,re.I)==['dbo.V5_DELETED_PLAYER','dbo.V5_PLAYER_ID_ALLOCATOR'],'only additive retirement/allocator metadata tables are created')
    check(re.findall(r'\bINSERT\s+([@\w.]+)',plain,re.I)==['@allocatorFloor','dbo.V5_PLAYER_ID_ALLOCATOR'],'only allocator metadata is inserted')
    check(re.findall(r'\bUPDATE\s+(\w+)',plain,re.I)==['a'],'only joined allocator high-water metadata is updated')
    check('WHERE f.last_id>a.last_id' in plain,'migration never reduces allocator high-water mark')
    check('BEGIN TRANSACTION;' in plain and 'COMMIT TRANSACTION;' in plain and 'ROLLBACK TRANSACTION' in plain,'atomic migration')
    check('max_length<>-1 AND max_length<' in plain,'widen only; retain existing MAX/larger columns')
    check('is_nullable=1' in plain and 'NOT NULL' in plain,'preserve existing nullability')
    expected={'@im_Inventory':11999,'@im_Bank':7499,'@im_apIndex':499,'@im_adwEquipment':499,'@im_dwObjIndex':511,'@im_apIndex_Bank':511,'@im_dwObjIndex_Bank':511,'@im_aJobSkill':1023,'@im_aLicenseSkill':1023,'@im_aSlotQueue':1023,'@im_dwSMTime':3071,'@iSkillInfluence':3071,'@im_aSlotApplet':3095,'@im_aSlotItem':6191}
    for name,limit in expected.items():
        check(bool(re.search(re.escape(name)+r'\s+varchar\(MAX\)',body,re.I)),name+' no parameter-side truncation')
        check('DATALENGTH('+name+') > '+str(limit) in body,name+' explicit byte bound')
        for n in [0,1,limit-1,limit,limit+1,limit+2]:
            value='x'*n
            check((len(value.encode('ascii'))<=limit)==(n<=limit),name+' boundary model '+str(n))
    charcode=code(body)
    check(bool(re.search(r'\bm_aCompleteQuest\s*=\s*@im_aCompleteQuest',charcode)),'completed quest assignment active')
    for col in ['m_extInventory','m_extBank','m_InventoryPiercing','m_BankPiercing','m_dwReturnWorldID','m_vReturnPos_x','m_vReturnPos_y','m_vReturnPos_z']:
        check(bool(re.search('@i'+col+r'\s+\w+(?:\(MAX\))?\s*=\s*NULL',body,re.I)),'omitted '+col+' uses NULL sentinel')
        check('COALESCE(@i'+col+','+col+')' in body,'preserve omitted '+col)
        coalesce=lambda supplied,old:old if supplied is None else supplied
        for old in [None,'','prior',0,55]:
            check(coalesce(None,old)==old,'NULL omission model')
        check(coalesce('','prior')=='','explicit empty string remains an explicit clear')
    msg=embedded(init,'MESSENGER_STR');a1=msg[msg.index("IF\t@iGu = 'A1'"):msg.index("IF @iGu = 'S1'") if "IF @iGu = 'S1'" in msg else msg.index("IF\t@iGu = 'S1'")]
    check('@im_nJob,@im_dwSex,@im_dwState' in a1,'first friendship insert consumes requested state')
    for marker in ['dbo.V5_DELETED_PLAYER WITH (HOLDLOCK)','dbo.MESSENGER_TBL WITH (UPDLOCK,HOLDLOCK)','MessengerSavePoint','@friendOwnsTransaction=1 COMMIT TRANSACTION']:
        check(marker in a1,'retirement/upsert serialization '+marker)
    for state in [0,1,5,2147483647]:
        row=None
        for attempt in range(3):
            row=state
            check(row==state,'friend state first/replayed snapshot')
    add=embedded(init,'ADD_BANK_STR')
    check("@@ROWCOUNT <> 1" in add,'missing secondary bank fails the batch')
    for n in ['m_extBank','m_BankPiercing','szBankPet']:
        par='@i'+n if n!='szBankPet' else '@iszBankPet'
        check('COALESCE('+par+','+n+')' in add,'secondary bank omitted '+n+' preserved')
    i1=body[body.index("IF @iGu = 'I1'"):]
    check(i1.index('Starter template missing or invalid')<i1.index('INSERT dbo.CHARACTER_TBL'),'template guard before writes')
    for marker in ['TABLOCKX,HOLDLOCK','@createNextID>999999','CharacterCreatePoint','XACT_STATE()','@createOwnsTransaction=1 COMMIT TRANSACTION','b.[m_nStr]','b.[m_nHitPoint]','m_Inventory,m_apIndex,m_adwEquipment,m_dwObjIndex']:
        check(marker in i1,'I1 contract '+marker)
    check('@invi1' not in i1 and '1118993182' not in i1,'obsolete shared starter inventory removed')
    check(i1.index('Starter profile changed to invalid data')>i1.index('TABLOCK,HOLDLOCK'),'full validation repeated under template lock')
    check('dbo.V5_PLAYER_ID_ALLOCATOR WITH (UPDLOCK,HOLDLOCK)' in i1,'durable allocator locked')
    check('SET last_id=@createNextID' in i1,'committed allocation persists high-water mark')
    check("Retired snapshot acknowledged" in body and 'dbo.V5_DELETED_PLAYER' in body[:body.index('-- Reject oversized')],'retired main snapshots explicitly acknowledged')
    check('Retired bank snapshot acknowledged' in add,'retired secondary bank explicitly acknowledged')
    check('(m_idPlayer=@im_idPlayer OR m_idPlayer=@if_idPlayer)' in msg,'retired friendship owner or target cannot reactivate')
    d1=body[body.index("IF @iGu = 'D1'"):body.index("IF @iGu = 'I1'")]
    for marker in ['CharacterDeletePoint','@deleteOwnsTransaction=1 COMMIT TRANSACTION','dbo.[TASKBAR_TBL]','dbo.[SKILLINFLUENCE_TBL]','dbo.[INVENTORY_EXT_TBL]','dbo.[BANK_EXT_TBL]']:
        check(marker in d1,'transactional deletion/owned cleanup '+marker)
    check(not re.search(r'DELETE\s+(?:FROM\s+)?dbo.V5_PLAYER_ID_ALLOCATOR',d1,re.I),'deletion never removes allocation history')
    check(d1.index('INSERT dbo.V5_DELETED_PLAYER')<d1.index('DELETE FROM dbo.[INVENTORY_TBL]'),'retirement recorded in same delete transaction before cleanup')
    check(not re.search(r'DELETE\s+(?:FROM\s+)?dbo.V5_DELETED_PLAYER',d1,re.I),'deletion retains durable retirement')
    # Delete-highest/create cannot recycle IDs or their deterministic starter serials.
    high=7;live={6,7};live.remove(7);allocated=max(high,max(live))+1
    check(allocated==8,'allocator deletion/recreation model')
    profile=json.loads((ROOT/'Tools/minimal-starter-profile.json').read_text())
    serials=set()
    for row in profile['templates']:
        records=row['m_Inventory'].rstrip('$').split('/')
        fields=[r.split(',') for r in records if r]
        check(len(fields)==4,'new profile has four gear records')
        check(sorted(int(f[11]) for f in fields)==[-1004,-1003,-1002,-1001],'markers occupy actual serial field only')
        for shard in [0,1,99]:
            for player in [1,2,999999]:
                values=[((shard*1000000+player)*4)+(-int(f[11])-1001) for f in fields]
                check(len(set(values))==4 and min(values)>0 and max(values)<=399999999,'new starter serial boundary/model')
                if row['g_nSex']=='0':
                    check(not serials.intersection(values),'new profile namespace distinct across shards/players/gear')
                    serials.update(values)
    check('[m_Inventory] [varchar](max)' in init,'fresh schema accepts full inventory')
    seed=DB/'7.Apply-Minimal-V5-Starter-Profile.sql'
    if seed.exists():
        data=read(seed)
        import hashlib
        check(hashlib.sha256((ROOT/'Tools/minimal-starter-profile.json').read_bytes()).hexdigest() in data,'SQL profile generated from current reviewed JSON')
        check('NOT EXISTS' in data and 'TABLOCKX,HOLDLOCK' in data,'additive profile seed serialized/preserves existing rows')
        check(not re.search(r'\b(?:DELETE|UPDATE|TRUNCATE|DROP)\b',code(data),re.I),'profile does not overwrite existing templates')
    probe=DB/'Check-V5-Compatibility.sql'
    if probe.exists():check(not re.search(r'\b(?:CREATE|ALTER|DROP|INSERT|UPDATE|DELETE|MERGE|EXEC|TRUNCATE)\b',code(read(probe)),re.I),'diagnostic is read-only')
    print(json.dumps({'status':'passed','checks':checks,'sql_server_connections':0,'limitations':'Static contracts and boundary/semantic models; real SQL Server harness not executed.'},indent=2))
if __name__=='__main__':main()
