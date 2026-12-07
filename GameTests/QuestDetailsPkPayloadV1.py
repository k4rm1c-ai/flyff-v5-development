"""Actual native quest details and committed PK item decoding with isolated actors.
No game state, live SQL, or UI resources are modified by this fixture.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse,subprocess
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=ap.parse_args()
    q=(SRC/'_Interface/WndQuest.cpp').read_text(encoding='latin1')
    details=q[q.index('static CString QuestGuideNpcNames('):q.index('\n#endif\n\nvoid CWndQuest::UpdateText()')]
    assert 'QuestGuideNpcSummary(*pQuestProp)' in q
    assert q.count('QuestGuideRequirements(*pQuestProp,g_pPlayer)')==1
    assert 'QuestGuideObjectives(*pQuestProp,g_pPlayer)' in q
    w=(SRC/'_PendingPk/World/PkWorldProjection179.h').read_text(encoding='latin1')
    payload=w[w.index('inline BOOL ReadCommittedGround('):w.index('inline BOOL GroundPayload(')]
    stage=(SRC/'_PendingPk/World/PkWorldStage179.inl').read_text(encoding='latin1')
    assert stage.count('PkWorldProjection179::ReadCommittedGround(')==2
    assert stage.count('site.y+=(ground->m_pModel->m_vMax.y-ground->m_pModel->m_vMin.y)*0.5f;')==2
    fixture=r"""
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cstdlib>
#include <algorithm>
using std::min;using std::max;
#include "QuestNpcNavigationV1.h"
#include "QuestV15CompatV1.h"
#define MAX_EXPCHARACTER 256
#define MAX_JOB_LEVEL 15
using EXPINTEGER=int64_t;
#define __V050524_QUEST
#define MAX_JOB 32
#define MAX_QUEST 100
#define MAX_COMPLETE_QUEST 300
#define MAX_QUESTCONDITEM 64
#define SEX_MALE 0
#define SEX_FEMALE 1
#define ITYPE_ITEM 1
#define TRUE 1
#define FALSE 0
using BOOL=int;using DWORD=uint32_t;using WORD=uint16_t;using BYTE=uint8_t;
using LPCSTR=const char*;using LPBYTE=BYTE*;using POSITION=size_t;using u_int=unsigned int;
struct CString:std::string {
 using std::string::string;using std::string::operator=;
 CString()=default;CString(const std::string& s):std::string(s){}
 bool IsEmpty()const{return empty();}
 operator LPCSTR()const{return c_str();}
 void Format(const char* fmt,...){char b[512];va_list a;va_start(a,fmt);vsnprintf(b,sizeof(b),fmt,a);va_end(a);assign(b);}
};
struct CWordArray{std::vector<WORD> values;int GetSize(){return (int)values.size();}WORD GetAt(int i){return values.at(i);}};
struct QUEST{int m_nKillNPCNum[2]={};};
struct QuestPropItem{int m_nSex=-1,m_nType=0,m_nJobOrItem=-1,m_nItemIdx=0,m_nItemNum=0;};
struct QuestProp{
 WORD m_wId=0;char m_szTitle[64]={},m_szNpcName[32]={},m_szPatrolZoneName[64]={};
 int m_nBeginCondLevelMin=0,m_nBeginCondLevelMax=0,m_nBeginCondJobNum=0,m_nBeginCondJob[MAX_JOB]={};
 WORD m_anBeginCondPreviousQuest[6]={},m_anBeginCondExclusiveQuest[6]={};
 int m_nBeginCondPreviousQuestType=0,m_nBeginCondSex=-1,m_nBeginCondParty=0,m_nBeginCondPartyLeader=-1,m_nBeginCondPartyNum=0,m_nBeginCondPartyNumComp=0;
 int m_nBeginCondGuild=0,m_nBeginCondGuildLeader=-1,m_nBeginCondGuildNum=0,m_nBeginCondGuildNumComp=0;
 int m_nBeginCondSkillIdx=0,m_nBeginCondSkillLvl=0,m_nBeginCondKarmaPoint=0,m_nBeginCondKarmaComp=0,m_nBeginCondChaotic=0,m_nBeginCondDisguiseMoverIndex=0;
 int m_nBeginCondItemNum=0,m_nEndCondItemNum=0,m_nEndCondKillNPCIdx[2]={},m_nEndCondKillNPCNum[2]={};DWORD m_dwEndCondPatrolWorld=0;
 QuestPropItem* m_paBeginCondItem=nullptr;QuestPropItem* m_paEndCondItem=nullptr;
 int m_nEndRewardExpMin=0,m_nEndRewardExpMax=0;
};
struct ItemProp{char szName[64]={};};
using MoverProp=ItemProp;
struct SKILL{DWORD dwLevel=0;};using LPSKILL=SKILL*;
struct CMover{
 int level=20,job=1,sex=0,karma=-50;
 EXPINTEGER maxExp=1000,pxp=40,maxPxp=100;
 EXPINTEGER GetMaxExp1(){return maxExp;}EXPINTEGER GetExp2(){return pxp;}EXPINTEGER GetMaxExp2(){return maxPxp;}bool IsBaseJob(){return job==0;}
 DWORD m_nQuestSize=0,m_nCompleteQuestSize=0;
 std::map<int,int> items;SKILL skill{2};
 int GetLevel(){return level;}int GetJob(){return job;}int GetSex(){return sex;}int GetKarma(){return karma;}
 int GetItemNum(int id){return items[id];}LPSKILL GetSkill(int){return &skill;}
};
struct Character{CString m_strName;CWordArray m_awSrcQuest,m_awDstQuest;};using LPCHARACTER=Character*;
struct Map {std::vector<std::pair<CString,Character*>> values;
 POSITION GetStartPosition(){return values.empty()?0:1;}
 void GetNextAssoc(POSITION& pos,CString& key,void*& ptr){key=values.at(pos-1).first;ptr=values.at(pos-1).second;pos=pos==values.size()?0:pos+1;}
};
struct Project{
 Map m_mapCharacter;struct {std::map<int,QuestProp> rows;QuestProp* GetAt(int id){auto i=rows.find(id);return i==rows.end()?nullptr:&i->second;}}m_aPropQuest;
 struct {char szName[32];}m_aJob[MAX_JOB]{};
 std::map<int,ItemProp> items,skills,movers;
 ItemProp* GetItemProp(int id){auto i=items.find(id);return i==items.end()?nullptr:&i->second;}
 ItemProp* GetSkillProp(int id){auto i=skills.find(id);return i==skills.end()?nullptr:&i->second;}
 MoverProp* GetMoverProp(int id){auto i=movers.find(id);return i==movers.end()?nullptr:&i->second;}
}prj;
""" + details + r"""
namespace PkGroundWire160{constexpr size_t kMaxItemPayload=16384;}
struct CAr {
 bool storing=true,bad=false;size_t pos=0;std::vector<BYTE> bytes;
 CAr()=default;CAr(BYTE* p,u_int n):storing(false),bytes(p,p+n){}
 bool IsOverrun(){return bad;}size_t GetRemaining(){return bytes.size()-pos;}
 LPBYTE GetBuffer(int* n){*n=(int)bytes.size();return bytes.data();}
 template<class T>void Field(T& v){
   if(storing){auto p=(BYTE*)&v;bytes.insert(bytes.end(),p,p+sizeof(T));}
   else if(GetRemaining()<sizeof(T))bad=true;
   else {memcpy(&v,bytes.data()+pos,sizeof(T));pos+=sizeof(T);}
 }
};
struct CItemElem{
 DWORD m_dwObjId=0xffffffffu,m_dwItemId=0,m_dwSerialNumber=0,m_dwItemType=ITYPE_ITEM;
 BYTE m_bEquip=0;short m_nTrade=0,m_nItemNum=1;
 // The old native assignment omits m_dwObjId and m_nTrade.
 CItemElem& operator=(const CItemElem& v){m_dwItemId=v.m_dwItemId;m_dwSerialNumber=v.m_dwSerialNumber;m_dwItemType=v.m_dwItemType;m_bEquip=v.m_bEquip;m_nItemNum=v.m_nItemNum;return *this;}
 ItemProp* GetProp(){return prj.GetItemProp(m_dwItemId);}
 void Serialize(CAr& ar){ar.Field(m_dwObjId);ar.Field(m_dwItemId);ar.Field(m_dwSerialNumber);ar.Field(m_dwItemType);ar.Field(m_bEquip);ar.Field(m_nTrade);ar.Field(m_nItemNum);}
};
""" + payload + r"""
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static bool Contains(const CString& a,const char* b){return a.find(b)!=std::string::npos;}
static std::vector<BYTE> Wire(CItemElem& i){CAr a;i.Serialize(a);return a.bytes;}
int main(){
 QuestProp q;q.m_wId=10;CMover player;
 Character a,b,c;a.m_strName="Boboko";a.m_awSrcQuest.values={10,10};b.m_strName="Luda";b.m_awDstQuest.values={10};c.m_strName="Boboko";c.m_awSrcQuest.values={10};
 prj.m_mapCharacter.values={{"A",&a},{"B",&b},{"C",&c},{"unused",nullptr}};
 CHECK(QuestGuideNpcNames(q,false)=="Boboko"&&QuestGuideNpcNames(q,true)=="Luda");
 CHECK(Contains(QuestGuideNpcSummary(q),"Start NPC: Boboko (location not listed)")&&Contains(QuestGuideNpcSummary(q),"Finish NPC: Luda (location not listed)"));
 CHECK(Contains(QuestGuideRequirements(q,&player),"No additional start requirements."));
 q.m_nEndRewardExpMin=q.m_nEndRewardExpMax=260;
 CHECK(Contains(QuestGuideExpReward(q,&player),"Lv. 20 equivalent: +20.00%"));
 player.level=21;player.maxExp=2000;CHECK(Contains(QuestGuideExpReward(q,&player),"Lv. 21 equivalent: +10.00%"));
 player.pxp=100;CHECK(Contains(QuestGuideExpReward(q,&player),"+13.00%"));
 player.level=20;player.maxExp=1000;player.pxp=40;
 q.m_wId=11;strcpy_s(q.m_szNpcName,"Fallback NPC");CHECK(QuestGuideNpcNames(q,false)=="Fallback NPC");
 q.m_wId=10;a.m_strName="";c.m_strName="";CHECK(Contains(QuestGuideNpcNames(q,false),"NPC key: A"));
 q.m_nBeginCondLevelMin=15;q.m_nBeginCondLevelMax=30;q.m_nBeginCondJobNum=1;q.m_nBeginCondJob[0]=1;strcpy_s(prj.m_aJob[1].szName,"Mercenary");
 q.m_anBeginCondPreviousQuest[0]=20;q.m_nBeginCondPreviousQuestType=1;strcpy_s(prj.m_aPropQuest.rows[20].m_szTitle,"First Trial");
 q.m_anBeginCondExclusiveQuest[0]=21;q.m_nBeginCondParty=2;q.m_nBeginCondPartyLeader=1;q.m_nBeginCondPartyNum=3;q.m_nBeginCondPartyNumComp=1;
 q.m_nBeginCondGuild=1;q.m_nBeginCondSex=1;q.m_nBeginCondSkillIdx=50;q.m_nBeginCondSkillLvl=3;strcpy_s(prj.skills[50].szName,"Protection");
 q.m_nBeginCondKarmaPoint=-100;q.m_nBeginCondKarmaComp=-1;q.m_nBeginCondDisguiseMoverIndex=60;strcpy_s(prj.movers[60].szName,"Aibatt");
 QuestPropItem begin;begin.m_nItemIdx=70;begin.m_nItemNum=5;player.items[70]=2;strcpy_s(prj.items[70].szName,"Krasec");
 q.m_paBeginCondItem=&begin;q.m_nBeginCondItemNum=1;
 CString req=QuestGuideRequirements(q,&player);
 CHECK(Contains(req,"Level 15-30 (you: 20)")&&Contains(req,"Job: Mercenary"));
 CHECK(Contains(req,"Complete: First Trial")&&Contains(req,"Quest #21"));
 CHECK(Contains(req,"Party required (leader)")&&Contains(req,"Party members >= 3"));
 CHECK(Contains(req,"No Guild membership")&&Contains(req,"Female character required"));
 CHECK(Contains(req,"Protection Lv. 3 (you: 2)")&&Contains(req,"Karma < -100"));
 CHECK(Contains(req,"Disguise: Aibatt")&&Contains(req,"Krasec: 2/5"));
 player.m_nQuestSize=100;CHECK(Contains(QuestGuideRequirements(q,&player),"Quest diary full"));
 q.m_nEndCondKillNPCIdx[0]=60;q.m_nEndCondKillNPCNum[0]=10;q.m_paEndCondItem=&begin;q.m_nEndCondItemNum=1;
 q.m_dwEndCondPatrolWorld=1;strcpy_s(q.m_szPatrolZoneName,"Flaris");
 CString obj=QuestGuideObjectives(q,&player);
 CHECK(Contains(obj,"Aibatt (0/10)")&&Contains(obj,"Krasec (2/5)")&&Contains(obj,"Visit: Flaris"));
 QUEST live;live.m_nKillNPCNum[0]=7;CHECK(Contains(QuestGuideObjectives(q,&player,&live),"Aibatt (7/10)"));
 // Actual committed-item helper with an archive actor preserving native
 // serialized object identity and the old assignment omission.
 for(DWORD slot=0;slot<119;++slot){
  CItemElem original;original.m_dwObjId=slot;original.m_dwItemId=70;original.m_dwSerialNumber=1234;original.m_nTrade=(short)(slot%4);original.m_nItemNum=(short)(slot+1);
  auto bytes=Wire(original);
  CItemElem old;old=original;CHECK(Wire(old)!=bytes);
  CItemElem actual;CHECK(ReadCommittedGround(bytes,actual,70,1234));
  CHECK(Wire(actual)==bytes&&actual.m_dwObjId==slot&&actual.m_nTrade==original.m_nTrade);
  CHECK(!ReadCommittedGround(bytes,actual,71,1234)&&!ReadCommittedGround(bytes,actual,70,1235));
  for(size_t n=0;n<bytes.size();++n){
   CItemElem partial;std::vector<BYTE> shortBytes(bytes.begin(),bytes.begin()+n);
   CHECK(!ReadCommittedGround(shortBytes,partial,70,1234));
  }
  auto extra=bytes;extra.push_back(0);CHECK(!ReadCommittedGround(extra,actual,70,1234));
 }
 CItemElem bad;bad.m_dwItemId=70;bad.m_dwSerialNumber=1234;bad.m_bEquip=1;
 CItemElem output;CHECK(!ReadCommittedGround(Wire(bad),output,70,1234));
 printf("PASS %u checks; actual quest text and committed ground payload helper; simulated actors\n",checks);return 0;
}
"""
    def run(arch):
        with TemporaryDirectory(prefix='fv5-quest-details-pk-') as td:
            p=Path(td);(p/'fixture.cpp').write_text(fixture.encode('ascii','backslashreplace').decode('ascii'),encoding='ascii')
            cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
            (p/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=p,capture_output=True,text=True,timeout=90)
            print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
            if x.returncode:raise RuntimeError('Quest details/payload regression failed')
    with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
