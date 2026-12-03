"""Generate the explicitly selected minimal starter design with native V5 serializers.

Requires the same x86 MSVC tools as native regressions. No services/SQL are run.
Default checks the canonical JSON; --write-canonical is a deliberate maintenance action.
All generated C++/EXE/intermediate JSON stays under Build/StarterProfile.
"""
import argparse,importlib.util,json,pathlib,re,subprocess,sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
SOURCE=ROOT/'StabilizationSource/Program'
RESOURCE=ROOT/'Run/Server/Resource'
spec=importlib.util.spec_from_file_location('flyff_native_tools',ROOT/'Tests/run_native_regressions.py')
native=importlib.util.module_from_spec(spec);spec.loader.exec_module(native)
read=native.read
function=native.function
COLUMNS=['g_nSex', 'm_vScale_x', 'm_dwMotion', 'm_fAngle', 'm_nHitPoint', 'm_nManaPoint', 'm_nFatiguePoint', 'm_dwRideItemIdx', 'm_dwGold', 'm_nJob', 'm_pActMover', 'm_nStr', 'm_nSta', 'm_nDex', 'm_nInt', 'm_nLevel', 'm_nExp1', 'm_nExp2', 'm_aJobSkill', 'm_aLicenseSkill', 'm_aJobLv', 'm_dwExpertLv', 'm_idMarkingWorld', 'm_vMarkingPos_x', 'm_vMarkingPos_y', 'm_vMarkingPos_z', 'm_nRemainGP', 'm_nRemainLP', 'm_nFlightLv', 'm_nFxp', 'm_nTxp', 'm_lpQuestCntArray', 'm_chAuthority', 'm_dwMode', 'blockby', 'TotalPlayTime', 'isblock', 'm_Inventory', 'm_apIndex', 'm_adwEquipment', 'm_aSlotApplet', 'm_aSlotItem', 'm_aSlotQueue', 'm_SkillBar', 'm_dwObjIndex', 'm_Card', 'm_Cube', 'm_apIndex_Card', 'm_dwObjIndex_Card', 'm_apIndex_Cube', 'm_dwObjIndex_Cube', 'm_idparty', 'm_nNumKill', 'm_idMuerderer', 'm_nSlaughter', 'm_nFame', 'm_nDeathExp', 'm_nDeathLevel', 'm_dwFlyTime', 'm_nMessengerState', 'm_Bank', 'm_apIndex_Bank', 'm_dwObjIndex_Bank', 'm_dwGoldBank']
GEAR=[['II_ARM_M_VAG_SUIT01','II_ARM_M_VAG_GAUNTLET01','II_ARM_M_VAG_BOOTS01','II_WEA_SWO_PRACTICE'],['II_ARM_F_VAG_SUIT01','II_ARM_F_VAG_GAUNTLET01','II_ARM_F_VAG_BOOTS01','II_WEA_SWO_PRACTICE']]

def item_properties():
    raw=(RESOURCE/'propItem.txt').read_bytes()
    text=raw.decode('utf-16') if raw.startswith(b'\xff\xfe') else raw.decode('cp949')
    lines=text.splitlines();header=next(l for l in lines if l.startswith('//dwID')).removeprefix('//').split('\t')
    columns={k.strip():i for i,k in enumerate(header)};wanted=set(sum(GEAR,[]));rows={}
    for line in lines:
        fields=line.split('\t')
        if fields[0] not in wanted:continue
        rows[fields[0]]={key:fields[columns[key]].strip() for key in ['dwParts','dwEndurance','dwItemKind3','dwDestParam1','dwDestParam2','nAdjParamVal1','nAdjParamVal2','dwSetItem']}
    assert set(rows)==wanted
    assert all(all(r[k]=='=' for k in ['dwDestParam1','dwDestParam2','nAdjParamVal1','nAdjParamVal2','dwSetItem']) for r in rows.values()),'Starter gear now has a stat/vital/set effect: revalidate design'
    return rows

CPP=r'''
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cassert>
#include <map>
#include <string>
#include <vector>
#define __DBSERVER
#define __KOREA__
#include "@COMPILE@"
#include "@VERSION@"
#include "@DEFINE_NEUZ@"
#include "@DEFINE_JOB@"
#include "@DEFINE_ITEM@"
#include "@DEFINE_SKILL@"
#include "@DEFINE_KIND@"
#undef NULL_ID
#define NULL_ID 0xffffffffUL
// MAX_INVENTORY/BANK below are extracted from the shared real ProjectCmn.h.
@LIMITS@
typedef DWORD OBJID;
typedef unsigned long u_long;
struct ItemProp {DWORD dwID,dwParts,dwEndurance,dwItemKind3;};
struct Project {std::map<DWORD,ItemProp> items; ItemProp* GetItemProp(DWORD id){auto i=items.find(id);return i==items.end()?NULL:&i->second;}} prj;
struct CItemElem {
 DWORD m_dwItemId=0,m_dwObjId=NULL_ID,m_dwObjIndex=NULL_ID,m_dwItemType=0,m_dwSerialNumber=0,m_idGuild=0;
 BOOL m_bEquip=FALSE; int m_nTrade=0,m_nItemNum=1,m_nRepairNumber=0,m_nHitPoint=-1,m_nMaxHitPoint=0,m_nMaterial=0,m_bStolenGoods=0,m_bItemResist=0,m_nResistAbilityOption=0,m_nResistSMItemId=0,option=0;
 char m_szItemText[32]={0};
 BOOL IsEmpty(){return m_dwItemId?FALSE:TRUE;}
 void Empty(){m_dwItemId=0;m_dwItemType=0;m_nTrade=0;m_bEquip=FALSE;m_szItemText[0]=0;}
 int GetOption(){return option;} void SetOption(int v){option=v;}
};
template<class T> class CItemContainer {
public: DWORD m_dwItemType=0,m_dwIndexNum=0,m_dwItemMax=0; T* m_apItem=NULL; DWORD* m_apIndex=NULL;
 void Clear();void SetItemContainer(DWORD,DWORD,DWORD=NULL_ID);BOOL DoEquip(DWORD,DWORD);
 ~CItemContainer(){delete[]m_apItem;delete[]m_apIndex;}
};
@CLEAR@
@SET@
@EQUIP@
@GETINT@
@GETSTR@
@GETINTPA@
@GETSTRPA@
struct SKILL {DWORD dwExp=0,dwLevel=0,dwSkill=0;BOOL bStop=FALSE;};
typedef SKILL* LPSKILL;
class CDbManager {public:int GetOneItem(CItemElem*,char*,int*);void GetOneSkill(SKILL*,char*,int*);BOOL SaveContainerChecked(CItemContainer<CItemElem>&,char*,size_t,char*,size_t,char*,size_t);};
@GETITEM@
@GETSKILL@
@CHECKEDWRITER@
template<size_t N> BOOL AppendSaveText(char (&dst)[N],const char* text){if(strlen(dst)+strlen(text)>=N)return FALSE;strcat(dst,text);return TRUE;}
void Error(const char*,...){assert(!"Unexpected item property lookup failure");}
struct Action {DWORD m_dwState=0,m_dwStateFlag=0;};
struct Holder {CItemContainer<CItemElem> m_Inventory;char m_szName[32]={0};SKILL m_aJobSkill[MAX_JOB_SKILL+MAX_EXPERT_SKILL+MAX_PRO_SKILL],m_aLicenseSkill[MAX_JOB_SKILL+MAX_EXPERT_SKILL+MAX_PRO_SKILL];int m_aJobLv[MAX_JOB]={0};Action action;Action* m_pActMover=&action;};
bool WriteSkills(Holder* pMover,std::map<std::string,std::string>& result){const char NullStr[]="$";
@WRITESKILLS@
result["m_aJobSkill"]=JobSkill;result["m_aLicenseSkill"]=LicenseSkill;result["m_aJobLv"]=JobLv;result["m_pActMover"]=cActMover;return true;}
bool WriteInventory(Holder* pMover,std::map<std::string,std::string>& result){const char NullStr[]="$";
@WRITE@
result["m_Inventory"]=Inven;result["m_apIndex"]=m_apIndex;result["m_dwObjIndex"]=sadwObjIndex;return true;
}
int checks=0;
void check(bool c){++checks;if(!c){fprintf(stderr,"Assertion %d failed\n",checks);std::exit(2);}}
std::vector<int> ReadIndices(const std::string& s){auto a=std::vector<char>(s.begin(),s.end());a.push_back(0);int pos=0;std::vector<int> out;while(a[pos]!='$'){check(pos<(int)s.size());out.push_back(GetIntFromStr(a.data(),&pos));}return out;}
void Emit(int sex,const char* key,const std::string& value){printf("%d\t%s\t%s\n",sex,key,value.c_str());}
std::string Slash(const std::vector<int>& values){std::string s;for(int v:values)s+=std::to_string(v)+"/";return s+"$";}
int main(){
@VITALS@
@PROPS@
 DWORD gear[2][4]=@GEAR@;
 printf("META\tparts\t%d\nMETA\tinventory\t%d\nMETA\tbank\t%d\nMETA\tskills\t%d\nMETA\tjobs\t%d\n",MAX_HUMAN_PARTS,MAX_INVENTORY+MAX_HUMAN_PARTS,MAX_BANK,MAX_JOB_SKILL+MAX_EXPERT_SKILL+MAX_PRO_SKILL,MAX_JOB);
 for(int sex=0;sex<2;++sex){
  Holder holder;holder.m_aJobLv[JOB_VAGRANT]=1;holder.m_Inventory.SetItemContainer(0,MAX_INVENTORY,MAX_HUMAN_PARTS);
  auto& inv=holder.m_Inventory;std::vector<int> eq(MAX_HUMAN_PARTS,-1);
  for(int i=0;i<4;++i){auto& e=inv.m_apItem[i];auto p=prj.GetItemProp(gear[sex][i]);check(p!=NULL);e.m_dwItemId=p->dwID;e.m_nItemNum=1;e.m_nHitPoint=p->dwEndurance;e.m_dwSerialNumber=(DWORD)(-1001-i);check(inv.DoEquip(i,p->dwParts));eq[p->dwParts]=e.m_dwItemId;}
  std::map<std::string,std::string> values;check(WriteInventory(&holder,values));
  auto ix=ReadIndices(values["m_apIndex"]);auto ox=ReadIndices(values["m_dwObjIndex"]);check(ix.size()==inv.m_dwItemMax);check(ox.size()==inv.m_dwItemMax);
  for(size_t i=0;i<ix.size();++i)if(ix[i]>=0){check(ix[i]<(int)ox.size());check(ox[ix[i]]==(int)i);}
  auto text=std::vector<char>(values["m_Inventory"].begin(),values["m_Inventory"].end());text.push_back(0);int pos=0;CDbManager db;
  for(int i=0;i<4;++i){CItemElem loaded;check(db.GetOneItem(&loaded,text.data(),&pos)==i);check(loaded.m_dwItemId==gear[sex][i]);check(loaded.m_nItemNum==1);check(loaded.m_nHitPoint==(int)prj.GetItemProp(gear[sex][i])->dwEndurance);check((int)loaded.m_dwSerialNumber==-1001-i);check(ox[i]==MAX_INVENTORY+(int)prj.GetItemProp(gear[sex][i])->dwParts);}
  check(text[pos]=='$');
  values["m_adwEquipment"]=Slash(eq);
  values["m_Bank"]="$";std::vector<int> bank(MAX_BANK);for(int i=0;i<MAX_BANK;++i)bank[i]=i;values["m_apIndex_Bank"]=Slash(bank);values["m_dwObjIndex_Bank"]=Slash(bank);
  int ids[3]={SI_VAG_ONE_CLEANHIT,SI_VAG_ONE_BRANDISH,SI_VAG_ONE_OVERCUTTER};
  for(int i=0;i<MAX_JOB_SKILL+MAX_EXPERT_SKILL+MAX_PRO_SKILL;++i){holder.m_aJobSkill[i].dwLevel=1;holder.m_aJobSkill[i].dwSkill=i<3?ids[i]:NULL_ID;}
  check(WriteSkills(&holder,values));
  for(const char* key:{"m_aJobSkill","m_aLicenseSkill"}){auto text=std::vector<char>(values[key].begin(),values[key].end());text.push_back(0);int at=0;for(int i=0;i<MAX_JOB_SKILL+MAX_EXPERT_SKILL+MAX_PRO_SKILL;++i){SKILL skill;db.GetOneSkill(&skill,text.data(),&at);bool job=strcmp(key,"m_aJobSkill")==0;check(skill.dwExp==0);check(skill.dwLevel==(job?1:0));check(skill.dwSkill==(job?(i<3?(DWORD)ids[i]:NULL_ID):0));check(!skill.bStop);}check(text[at]=='$');}
  auto jobLevels=ReadIndices(values["m_aJobLv"]);check(jobLevels.size()==MAX_JOB);check(jobLevels[JOB_VAGRANT]==1);
  for(auto& pair:values)Emit(sex,pair.first.c_str(),pair.second);
 }
 // Deterministic new-profile serial namespace: distinct for gear, character and shard.
 std::map<int,bool> serials;
 for(int shard: {0,1,99})for(int player:{1,2,999999})for(int gear=0;gear<4;++gear){int sn=(shard*1000000+player)*4+gear;check(sn>0&&sn<=399999999);check(!serials[sn]);serials[sn]=true;}
 fprintf(stderr,"PASS: %d native starter serialization checks\n",checks);
}
'''

def native_source():
    item=read(SOURCE/'_Common/Item.h');db=read(SOURCE/'_Database/DbManager.cpp');fun=read(SOURCE/'_Database/DbManagerFun.cpp');cmn=read(SOURCE/'_Network/CmnHdr.h')
    props=item_properties()
    src=CPP
    replacements={'VERSION':SOURCE/'_Common/VersionCommon.h','COMPILE':SOURCE/'DatabaseServer/Compile.h','DEFINE_NEUZ':ROOT/'StabilizationSource/resource/defineNeuz.h','DEFINE_JOB':ROOT/'StabilizationSource/resource/defineJob.h','DEFINE_ITEM':ROOT/'StabilizationSource/resource/defineItem.h','DEFINE_SKILL':ROOT/'StabilizationSource/resource/defineSkill.h','DEFINE_KIND':ROOT/'StabilizationSource/resource/defineItemKind.h'}
    for key,value in replacements.items():src=src.replace('@'+key+'@',value.as_posix())
    project=read(SOURCE/'_Common/ProjectCmn.h')
    src=src.replace('@LIMITS@','\n'.join(next(l for l in project.splitlines() if re.match(r'#define\s+'+k+r'\s',l)) for k in ['MAX_INVENTORY','MAX_BANK']))
    for key,sig in [('CLEAR','template <class T> void CItemContainer<T>::Clear()'),('SET','template <class T> void CItemContainer<T>::SetItemContainer('),('EQUIP','template <class T> BOOL CItemContainer<T>::DoEquip(')]:src=src.replace('@'+key+'@',function(item,sig))
    for key,sig in [('GETINT','inline int GetIntFromStr('),('GETSTR','inline void GetStrFromStr('),('GETINTPA','inline int GetIntPaFromStr('),('GETSTRPA','inline void GetStrPaFromStr(')]:src=src.replace('@'+key+'@',function(cmn,sig))
    src=src.replace('@GETITEM@',function(fun,'int CDbManager::GetOneItem(')).replace('@GETSKILL@',function(fun,'void CDbManager::GetOneSkill('))
    src=src.replace('@CHECKEDWRITER@','\n'.join(function(fun,sig) for sig in ['static bool AppendContainerText(','static bool WriteContainerText(','BOOL CDbManager::SaveContainerChecked(']))
    save=function(db,'BOOL CDbManager::BuildPlayerSave(')
    write=save[save.index('\tchar Inven[12000]'):save.index('\n#ifdef __S0105_ACCOUNT_CACHE',save.index('\tchar Inven[12000]'))]
    src=src.replace('@WRITE@','CDbManager writer;\n'+write.replace('SaveContainerChecked(','writer.SaveContainerChecked('))
    skills=save[save.index('\tchar cActMover[50]'):save.index('\n#ifdef __V050322_CACHEQUEST',save.index('\tchar cActMover[50]'))]
    src=src.replace('@WRITESKILLS@',skills)
    src=src.replace('@PROPS@','\n'.join(f'prj.items[{name}]={{{name},{row["dwParts"]},{row["dwEndurance"]},{row["dwItemKind3"]}}};' for name,row in props.items()))
    src=src.replace('@GEAR@','{'+','.join('{'+','.join(g)+'}' for g in GEAR)+'}')
    param=read(SOURCE/'_Common/MoverParam.cpp')
    hp=re.search(r'float a = .*?return \(int\)maxHP;',param,re.S)[0].replace('return (int)maxHP;','int hp=(int)maxHP;')
    mp=re.search(r'int nMaxMP = .*?;',param)[0]
    fp=re.search(r'int nMaxFP = .*?;',param)[0]
    job=next(l for l in read(RESOURCE/'propJob.inc').splitlines() if l.startswith('JOB_VAGRANT')).split()
    vital='#ifndef __NEWATTACK0922\n#error Starter formula build changed\n#endif\nstruct JobVital {float fFactorMaxHP,fFactorMaxMP,fFactorMaxFP;} vital={'+','.join(x+'f' for x in job[2:5])+'}; auto pProperty=&vital;int m_nLevel=1,nSta=15,nInt=15;\n'+hp+'\nint nMaxMP,nMaxFP; {float factor=vital.fFactorMaxMP;'+mp.replace('int nMaxMP','nMaxMP')+'}{float factor=vital.fFactorMaxFP;'+fp.replace('int nMaxFP','nMaxFP')+'}\ncheck(hp==230&&nMaxMP==63&&nMaxFP==32);printf("META\\thp\\t%d\\nMETA\\tmp\\t%d\\nMETA\\tfp\\t%d\\n",hp,nMaxMP,nMaxFP);'
    src=src.replace('@VITALS@',vital)
    assert not re.search(r'@[A-Z_]+@',src)
    return src,props

def run(write=False):
    build=ROOT/'Build/StarterProfile';build.mkdir(parents=True,exist_ok=True)
    source,properties=native_source();cpp=build/'starter_profile_native.cpp';cpp.write_bytes(source.encode('latin1'))
    cl,env=native.toolchain();exe=build/'starter_profile_native.exe'
    result=subprocess.run([str(cl),'/nologo','/EHsc','/std:c++17','/W3','/wd4005','/wd4819',str(cpp),'/Fe:'+str(exe),'/Fo:'+str(build/'starter.obj')],env=env,capture_output=True,timeout=120)
    (build/'compile.log').write_bytes(result.stdout+result.stderr)
    if result.returncode:raise RuntimeError((result.stdout+result.stderr).decode(errors='replace'))
    result=subprocess.run([str(exe)],capture_output=True,timeout=30)
    (build/'native.log').write_bytes(result.stdout+result.stderr)
    if result.returncode:raise RuntimeError(result.stderr.decode(errors='replace'))
    world_source=source.replace('#define __DBSERVER','#define __WORLDSERVER').replace('/DatabaseServer/Compile.h','/WorldServer/Compile.h')
    world_cpp=build/'world_profile_native.cpp';world_cpp.write_bytes(world_source.encode('latin1'));world_exe=build/'world_profile_native.exe'
    world=subprocess.run([str(cl),'/nologo','/EHsc','/std:c++17','/W3','/wd4005','/wd4819',str(world_cpp),'/Fe:'+str(world_exe),'/Fo:'+str(build/'world_starter.obj')],env=env,capture_output=True,timeout=120)
    (build/'world-compile.log').write_bytes(world.stdout+world.stderr)
    if world.returncode:raise RuntimeError((world.stdout+world.stderr).decode(errors='replace'))
    world=subprocess.run([str(world_exe)],capture_output=True,timeout=30);(build/'world-native.log').write_bytes(world.stdout+world.stderr)
    assert world.returncode==0 and world.stdout==result.stdout,'World and Database constants or serialized starter data disagree'
    emitted=[{},{}];metadata={}
    for line in result.stdout.decode().splitlines():
        sex,key,value=line.split('\t',2)
        if sex=='META':metadata[key]=int(value)
        else:emitted[int(sex)][key]=value
    schema=read(ROOT/'Database/1.DBSetup.sql')
    table=re.search(r'CREATE TABLE \[dbo\]\.\[BASE_VALUE_TBL\]\((.*?)\n\)',schema,re.S)[1]
    actual=re.findall(r'^\s*\[(\w+)\]\s+\[',table,re.M)
    assert set(actual)==set(COLUMNS) and len(actual)==64,'BASE_VALUE schema changed; review generator'
    templates=[]
    for sex in range(2):
        values={col:0 for col in COLUMNS};values.update({col:'$' for col in COLUMNS if col.startswith(('m_aSlot','m_apIndex_','m_dwObjIndex_')) or col in ['m_lpQuestCntArray','m_Card','m_Cube']})
        values.update(g_nSex=str(sex),m_vScale_x=1.0,m_nHitPoint=metadata['hp'],m_nManaPoint=metadata['mp'],m_nFatiguePoint=metadata['fp'],m_nStr=15,m_nSta=15,m_nDex=15,m_nInt=15,m_nLevel=1,m_nJob=0,m_pActMover='0,0',m_idMarkingWorld=-1,m_chAuthority='F',isblock='F',blockby='')
        values.update(emitted[sex]);assert set(values)==set(COLUMNS)
        templates.append(values)
    data={'profile_name':'New minimal V5 starter design','design':'User-selected new profile, not a recovered original database template; no food, quests, taskbar shortcuts or admin modes.','metadata':metadata,'gear_symbols':GEAR,'gear_properties':properties,'serial_policy':'Markers -1001..-1004 are template-only; I1 assigns distinct positive new-profile serials from shard, character and gear ordinal before storage.','templates':templates}
    generated=build/'minimal-starter-profile.json';serialized=json.dumps(data,indent=2,sort_keys=True)+'\n';generated.write_text(serialized,encoding='utf8')
    canonical=ROOT/'Tools/minimal-starter-profile.json'
    if write:canonical.write_text(serialized,encoding='utf8')
    else:assert canonical.read_text(encoding='utf8')==serialized,'Canonical starter profile differs from source-generated output; review design then explicitly regenerate.'
    print(result.stderr.decode().strip());print(world.stderr.decode().strip()+' (World role)');print('PASS: two profiles cover all64 columns; native generated output matches canonical JSON')
    return data

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--write-canonical',action='store_true');args=p.parse_args();run(args.write_canonical)
