"""Exercise actual V5 quest eligibility, native tree population/color and NPC confirmation
with isolated synthetic actors. No game connection, resource edits or reward grants.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
def main():
    s=(SRC/'_Common/ScriptLib.cpp').read_text(encoding='latin1')
    eligibility=s[s.index('int __IsBeginQuestCondition( CMover*'):s.index('int IsBeginQuestCondition( CScript*')]
    confirm=s[s.index('void __QuestBeginYes( CScript*'):s.index('void __QuestBeginNo(')]
    w=(SRC/'_Interface/WndQuest.cpp').read_text(encoding='latin1')
    helper=w[w.index('static bool IsQuestGuideLeaf('):w.index('static CWndQuestDetailV15* FindQuestDetailV15()')]
    update=w[w.index('void CWndQuest::Update( int nNewQuestId )'):w.index('\n#else\n//{{AFX\nvoid CWndQuest::Update()')]
    assert 'APP_QUEST' in w and 'CategoryFor(id,head)' in update and 'Include(m_v15Group,active,completed,available)' in update
    assert 'Send' not in update and 'SetQuest(' not in update
    fixture=r"""
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <set>
#include <map>
#include <vector>
#include <string>
#include <cstdarg>
#include <algorithm>
#include <memory>
#include "QuestV15CompatV1.h"
#include "QuestContentPolicyV2.h"
#include "QuestNpcNavigationV1.h"
#define __NPP_050308
#define __NEWGUILD
#define __V050524_QUEST
#define MAX_JOB 32
#define MAX_QUEST 100
#define MAX_COMPLETE_QUEST 300
#define MAX_QUESTCONDITEM 64
#define TRUE 1
#define FALSE 0
#define AUTH_GAMEMASTER 'L'
#define WIDC_TREECTRL1 1
#define QSAY_BEGIN_YES 1
#define theLineFile 0
using BOOL=int;using DWORD=uint32_t;using WORD=uint16_t;using POSITION=size_t;
using LPCSTR=const char*;
struct CString:std::string{
 using std::string::string;using std::string::operator=;
 CString()=default;
 operator const char*()const{return c_str();}
 void Format(const char* f,...){char buf[256];va_list args;va_start(args,f);vsnprintf(buf,sizeof(buf),f,args);va_end(args);assign(buf);}
};
struct Array{
 std::vector<int> v;
 int GetSize(){return (int)v.size();}
 int GetAt(int i){return v.at(i);}
 void Add(int i){v.push_back(i);}
};
struct Lock{int depth=0;void Enter(int){++depth;}void Leave(int){--depth;}};
struct CMclAutoLock{Lock& l;CMclAutoLock(Lock& a):l(a){l.Enter(0);}~CMclAutoLock(){l.Leave(0);}};
struct QuestState{char m_szDesc[64]="Quest details";};
struct QuestPropItem{int m_nSex=-1,m_nType=0,m_nJobOrItem=-1,m_nItemIdx=0,m_nItemNum=0;};
struct QuestProp{
 WORD m_wId=0,m_nHeadQuest=0;bool m_bRepeat=false;
 char m_szTitle[64]="Quest";
 QuestState* m_questState[16]{};
 int m_nBeginCondJobNum=0,m_nBeginCondItemNum=0,m_nBeginCondPreviousQuestType=0;
 WORD m_anBeginCondPreviousQuest[6]{},m_anBeginCondExclusiveQuest[6]{};
 int m_nBeginCondJob[MAX_JOB]{},m_nBeginCondLevelMin=0,m_nBeginCondLevelMax=0;
 int m_nBeginCondParty=0,m_nBeginCondPartyLeader=-1,m_nBeginCondPartyNum=0,m_nBeginCondPartyNumComp=0;
 int m_nBeginCondGuild=0,m_nBeginCondGuildLeader=-1,m_nBeginCondGuildNum=0,m_nBeginCondGuildNumComp=0;
 int m_nBeginCondSex=-1,m_nBeginCondSkillIdx=0,m_nBeginCondSkillLvl=0,m_nBeginCondKarmaPoint=0,m_nBeginCondKarmaComp=0,m_nBeginCondChaotic=0,m_nBeginCondDisguiseMoverIndex=0;
 QuestPropItem* m_paBeginCondItem=nullptr;
};
struct QUEST{WORD m_wId=0;int m_nState=0;};using LPQUEST=QUEST*;
struct SKILL{unsigned dwLevel=0;};using LPSKILL=SKILL*;
struct D3DXVECTOR3{float x,y,z;D3DXVECTOR3 operator-(const D3DXVECTOR3& o)const{return{x-o.x,y-o.y,z-o.z};}};
static float D3DXVec3LengthSq(const D3DXVECTOR3* p){return p->x*p->x+p->y*p->y+p->z*p->z;}
struct CScript{DWORD GetPcId(){return 1;}DWORD GetNpcId(){return 2;}};
struct Character{Array m_awSrcQuest;};using LPCHARACTER=Character*;
unsigned runs=0,says=0,dialogs=0;
struct NpcProperty{void RunDialog(const char*,void*,int,DWORD,DWORD,int){++dialogs;}};
struct CMover{
 DWORD m_idPlayer=1,m_idparty=0,m_idGuild=0;
 int level=1,job=0,sex=0,karma=0,index=0;
 bool chaotic=false,disguise=false,dead=false,fly=false,npc=false,valid=true;
 void* world=(void*)1;D3DXVECTOR3 pos{0,0,0};
 Character* character=nullptr;NpcProperty* m_pNpcProperty=nullptr;
 QUEST questStorage[100]{};WORD completeStorage[300]{};
 LPQUEST m_aQuest=questStorage;WORD* m_aCompleteQuest=completeStorage;
 unsigned m_nQuestSize=0,m_nCompleteQuestSize=0;
 std::map<int,int> items;std::map<int,SKILL> skills;unsigned notices=0;
 LPQUEST GetQuest(int id){for(unsigned i=0;i<m_nQuestSize&&i<100;++i)if(m_aQuest&&m_aQuest[i].m_wId==id)return &m_aQuest[i];return nullptr;}
 BOOL IsCompleteQuest(int id){for(unsigned i=0;i<m_nCompleteQuestSize&&i<300;++i)if(m_aCompleteQuest&&m_aCompleteQuest[i]==id)return TRUE;return FALSE;}
 BOOL MakeCompleteQuest(int id,LPQUEST q){if(!IsCompleteQuest(id))return FALSE;*q={(WORD)id,15};return TRUE;}
 int GetLevel(){return level;}int GetJob(){return job;}int GetSex(){return sex;}int GetKarma(){return karma;}int GetIndex(){return index;}
 BOOL IsChaotic(){return chaotic;}BOOL IsDisguise(){return disguise;}
 int GetItemNum(int id){auto it=items.find(id);return it==items.end()?0:it->second;}
 LPSKILL GetSkill(int id){auto it=skills.find(id);return it==skills.end()?nullptr:&it->second;}
 BOOL CheckSkill(int id){return GetSkill(id)!=nullptr;}
 BOOL IsAuthHigher(unsigned){return FALSE;}
 BOOL IsNPC(){return npc;}BOOL IsDie(){return dead;}BOOL IsFly(){return fly;}
 void* GetWorld(){return world;}D3DXVECTOR3 GetPos(){return pos;}
 LPCHARACTER GetCharacter(){return character;}
 void AddText(const char*){++notices;}
};
using CUser=CMover;
static bool IsValidObj(CMover* p){return p&&p->valid;}
CMover player,npc;
CMover* g_pPlayer=&player;
struct CParty{
 bool member=false,leader=false;int size=0;
 BOOL IsMember(DWORD id){return id==1&&member;}
 BOOL IsLeader(DWORD id){return id==1&&leader;}
 int GetSizeofMember(){return size;}
}g_Party;
struct PartyManager{Lock m_AddRemoveLock;CParty* GetParty(DWORD id){return id==7?&g_Party:nullptr;}}g_PartyMng;
struct CGuild{
 bool member=false,master=false;int size=0;
 BOOL IsMember(DWORD id){return id==1&&member;}
 BOOL IsMaster(DWORD id){return id==1&&master;}
 int GetSize(){return size;}
}guild;
struct GuildManager{Lock m_AddRemoveLock;CGuild* GetGuild(DWORD id){return id==9?&guild:nullptr;}}g_GuildMng;
struct Props{std::map<int,QuestProp> rows;QuestProp* GetAt(DWORD id){auto it=rows.find((int)id);return it==rows.end()?nullptr:&it->second;}}props;
struct CharacterMap{
 std::vector<Character*> values;
 POSITION GetStartPosition(){return values.empty()?0:1;}
 void GetNextAssoc(POSITION& pos,CString& key,void*& v){key=pos==1?"MaFl_Jeff":"MaFl_Tommy";v=values.at(pos-1);pos=pos==values.size()?0:pos+1;}
};
struct Project{
 Props& m_aPropQuest=props;CharacterMap m_mapCharacter;
 CUser* GetUser(DWORD id){return id==1?&player:nullptr;}
 CMover* GetMover(DWORD id){return id==2?&npc:nullptr;}
}prj;
struct {bool m_bOperator=false;}g_Option;
static DWORD GetTickCount(){return 1234;}
struct TREEELEM;
struct NodeArray{std::vector<TREEELEM*> v;int GetSize(){return (int)v.size();}};
struct TREEELEM{NodeArray m_ptrArray;DWORD m_dwData=0,m_dwColor=0;BOOL m_bOpen=FALSE;TREEELEM* m_lpParent=nullptr;CString m_strKeyword;};
using LPTREEELEM=TREEELEM*;
struct CWndTreeCtrl{
 TREEELEM root;std::vector<std::unique_ptr<TREEELEM>> store;LPTREEELEM focus=nullptr;DWORD m_nFontColor=0xff000000;
 void DeleteAllItems(){store.clear();root.m_ptrArray.v.clear();focus=nullptr;}
 LPTREEELEM GetRootElem(){return &root;}
 LPTREEELEM GetNextElem(LPTREEELEM e,int& i){return i<e->m_ptrArray.GetSize()?e->m_ptrArray.v[i++]:nullptr;}
 LPTREEELEM GetCurSel(){return focus;}
 LPTREEELEM InsertItem(LPTREEELEM p,const char* s,DWORD id){
  store.push_back(std::make_unique<TREEELEM>());auto e=store.back().get();e->m_dwData=id;e->m_lpParent=p;e->m_strKeyword=s;
  e->m_dwColor=m_nFontColor;(p?p:&root)->m_ptrArray.v.push_back(e);return e;
 }
 LPTREEELEM Find(DWORD id){for(auto& e:store)if(e->m_dwData==id)return e.get();return nullptr;}
};
struct CWndQuest{
 std::set<int> m_availableQuestIds;
 CWndTreeCtrl trees[4];int selected=1,m_v15Group=0,m_idSelQuest=-1;Array m_aOpenTree;DWORD m_dwGuideRefresh=0;unsigned updates=0;
 CWndTreeCtrl* QuestTree(){return &trees[selected];}
 CWndTreeCtrl* TreeForCategory(int n){return &trees[n];}
 void SelectCategory(int n){selected=n;}
 void TreeOpen(){for(auto& tree:trees)tree.focus=tree.Find((DWORD)m_idSelQuest);}
 void UpdateText(){++updates;}
 void Update(int);
};
static void __SayQuest(CScript*,int,int){++says;}
static int __RunQuest(CScript*,int id){++runs;player.questStorage[player.m_nQuestSize++]={(WORD)id,0};return TRUE;}
""" + eligibility + "\n" + helper + "\n" + update + "\n" + confirm + r"""
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static QuestState start;
static QuestProp Make(int id,int min=0,int max=0){QuestProp q;q.m_wId=id;q.m_nHeadQuest=100;q.m_questState[0]=&start;q.m_nBeginCondLevelMin=min;q.m_nBeginCondLevelMax=max;return q;}
static bool eligible(int id=10){return __IsBeginQuestCondition(&player,id)!=0;}
int main(){
 props.rows[10]=Make(10,15,60);
 CHECK(!eligible());player.level=15;CHECK(eligible());player.level=60;CHECK(eligible());player.level=61;CHECK(!eligible());player.level=20;
 auto& q=props.rows[10];
 CHECK(!__IsBeginQuestCondition(nullptr,10)&&!eligible(0)&&!eligible(65535)&&!eligible(999));
 q.m_nBeginCondJobNum=1;q.m_nBeginCondJob[0]=3;CHECK(!eligible());player.job=3;CHECK(eligible());
 q.m_nBeginCondJobNum=MAX_JOB+1;CHECK(!eligible());q.m_nBeginCondJobNum=0;
 q.m_anBeginCondPreviousQuest[0]=11;q.m_nBeginCondPreviousQuestType=1;CHECK(!eligible());
 player.completeStorage[0]=11;player.m_nCompleteQuestSize=1;CHECK(eligible());
 q.m_anBeginCondExclusiveQuest[0]=11;CHECK(!eligible());q.m_anBeginCondExclusiveQuest[0]=0;
 q.m_nBeginCondPreviousQuestType=2;CHECK(!eligible());player.m_nCompleteQuestSize=0;player.questStorage[0]={11,0};player.m_nQuestSize=1;CHECK(eligible());
 q.m_anBeginCondPreviousQuest[0]=0;player.m_nQuestSize=0;
 q.m_nBeginCondParty=2;q.m_nBeginCondPartyLeader=1;q.m_nBeginCondPartyNum=2;q.m_nBeginCondPartyNumComp=1;
 player.m_idparty=7;CHECK(!eligible());g_Party.member=true;g_Party.size=2;CHECK(!eligible());g_Party.leader=true;CHECK(eligible());g_Party.size=1;CHECK(!eligible());
 g_Party.member=false;q.m_nBeginCondParty=1;CHECK(!eligible());player.m_idparty=0;CHECK(eligible());q.m_nBeginCondParty=0;
 q.m_nBeginCondGuild=2;q.m_nBeginCondGuildLeader=1;q.m_nBeginCondGuildNum=2;q.m_nBeginCondGuildNumComp=0;player.m_idGuild=9;
 CHECK(!eligible());guild.member=true;guild.size=2;CHECK(!eligible());guild.master=true;CHECK(eligible());guild.size=3;CHECK(!eligible());
 q.m_nBeginCondGuild=1;guild.member=false;CHECK(!eligible());player.m_idGuild=0;CHECK(eligible());q.m_nBeginCondGuild=0;
 q.m_nBeginCondSex=1;CHECK(!eligible());player.sex=1;CHECK(eligible());q.m_nBeginCondSex=-1;
 q.m_nBeginCondSkillIdx=99;q.m_nBeginCondSkillLvl=3;CHECK(!eligible());player.skills[99].dwLevel=2;CHECK(!eligible());player.skills[99].dwLevel=3;CHECK(eligible());q.m_nBeginCondSkillIdx=0;
 q.m_nBeginCondKarmaPoint=-100;q.m_nBeginCondKarmaComp=-1;player.karma=-100;CHECK(!eligible());player.karma=-101;CHECK(eligible());q.m_nBeginCondKarmaPoint=0;
 q.m_nBeginCondChaotic=1;CHECK(!eligible());player.chaotic=true;CHECK(eligible());q.m_nBeginCondChaotic=0;
 q.m_nBeginCondDisguiseMoverIndex=44;CHECK(!eligible());player.index=44;CHECK(eligible());q.m_nBeginCondDisguiseMoverIndex=0;
 QuestPropItem item;item.m_nItemIdx=500;item.m_nItemNum=3;q.m_nBeginCondItemNum=1;q.m_paBeginCondItem=&item;CHECK(!eligible());player.items[500]=3;CHECK(eligible());
 q.m_paBeginCondItem=nullptr;CHECK(!eligible());q.m_nBeginCondItemNum=0;
 player.m_nQuestSize=100;CHECK(!eligible());player.m_nQuestSize=0;
 player.m_nCompleteQuestSize=255;CHECK(!eligible());player.m_nCompleteQuestSize=0;
 player.m_aQuest=nullptr;CHECK(!eligible());player.m_aQuest=player.questStorage;
 player.m_aCompleteQuest=nullptr;CHECK(!eligible());player.m_aCompleteQuest=player.completeStorage;
 CHECK(g_PartyMng.m_AddRemoveLock.depth==0&&g_GuildMng.m_AddRemoveLock.depth==0);
 // Native tree population: deduplicate bindings and preserve existing groups.
 props.rows[100]=Make(100);props.rows[100].m_questState[0]=nullptr;
 props.rows[11]=Make(11,40,60);props.rows[12]=Make(12);props.rows[13]=Make(13);
 props.rows[14]=Make(14);props.rows[14].m_szTitle[0]=0;
 props.rows[15]=Make(15);props.rows[15].m_questState[0]=nullptr;
 props.rows[16]=Make(16);props.rows[16].m_nHeadQuest=0;
 props.rows[17]=Make(17); // not bound and not in progress: excluded
 Character a,b;a.m_awSrcQuest.v={10,11,12,14,15,16,100,65535};b.m_awSrcQuest.v={10,13,16};
 prj.m_mapCharacter.values={&a,&b,nullptr};
 player.questStorage[0]={12,0};player.m_nQuestSize=1;player.completeStorage[0]=13;player.m_nCompleteQuestSize=1;
 CWndQuest wnd;wnd.Update(12);
 auto& tree=wnd.trees[1];
 CHECK(tree.store.size()==5&&tree.Find(100)->m_ptrArray.GetSize()==3);
 CHECK(tree.Find(10)&&tree.Find(16)&&!tree.Find(11)&&!tree.Find(17));
 CHECK(wnd.m_availableQuestIds==std::set<int>({10,16}));
 CHECK(tree.Find(10)->m_dwColor==0xff167044&&tree.Find(16)->m_strKeyword.find("+ ")==0);
 CHECK(tree.Find(12)->m_dwColor==tree.m_nFontColor);
 CHECK(tree.Find(13)->m_dwColor==0xffc0c0c0);
 CHECK(tree.GetCurSel()==tree.Find(12)&&tree.Find(100)->m_bOpen);
 CHECK(!IsQuestGuideLeaf(tree.Find(100))&&IsQuestGuideLeaf(tree.Find(12)));
 wnd.m_v15Group=1;wnd.Update(12);CHECK(tree.Find(12)&&!tree.Find(13)&&!tree.Find(10)&&!tree.Find(16));
 wnd.m_v15Group=2;wnd.Update(13);CHECK(!tree.Find(12)&&tree.Find(13)&&!tree.Find(10)&&!tree.Find(16));
 wnd.m_v15Group=3;wnd.Update(10);CHECK(tree.Find(10)&&tree.Find(16)&&!tree.Find(12)&&!tree.Find(13));
 player.level=45;wnd.Update(11);CHECK(tree.Find(11));player.level=20;wnd.Update(10);CHECK(!tree.Find(11));
 wnd.m_v15Group=0;wnd.Update(12);
 using namespace QuestV15CompatV1;
 CHECK(CategoryFor(2000,1999)==Request&&CategoryFor(500,505)==Request);
 CHECK(CategoryFor(1000,995)==Scenario&&CategoryFor(47,1997)==Event);
 CHECK(CategoryFor(4000,1998)==Normal&&CategoryFor(7,1997)==Normal);
 CHECK(Tracked().Toggle(12,true));wnd.Update(12);CHECK(tree.Find(12)->m_strKeyword.find("[x] ")==0);
 CHECK(!Tracked().Toggle(13,false));CHECK(Tracked().Toggle(12,true));
 CHECK(player.m_nQuestSize==1&&player.m_nCompleteQuestSize==1&&runs==0);
 // Existing NPC confirmation must recheck binding and eligibility.
 NpcProperty np;npc.npc=true;npc.character=&a;npc.m_pNpcProperty=&np;
 CScript sc;
#ifdef __WORLDSERVER
 player.level=10;__QuestBeginYes(&sc,10);CHECK(!runs&&!says&&!dialogs&&player.notices==1);
 player.level=20;npc.pos.x=30;__QuestBeginYes(&sc,10);CHECK(!runs);
 npc.pos.x=0;npc.world=(void*)2;__QuestBeginYes(&sc,10);CHECK(!runs);
 npc.world=player.world;player.dead=true;__QuestBeginYes(&sc,10);CHECK(!runs);
 player.dead=false;__QuestBeginYes(&sc,17);CHECK(!runs);
 __QuestBeginYes(&sc,10);CHECK(runs==1&&says==1&&dialogs==1&&player.GetQuest(10));
 __QuestBeginYes(&sc,10);CHECK(runs==1&&says==1&&dialogs==1);
#endif
 player.m_nQuestSize=0;player.m_nCompleteQuestSize=0;
 for(int lo=1;lo<=150;++lo){
  q.m_nBeginCondLevelMin=lo;q.m_nBeginCondLevelMax=lo+20;
  for(int level=1;level<=200;++level){player.level=level;CHECK(eligible()==(level>=lo&&level<=lo+20));}
 }
 printf("PASS %u checks; actual eligibility, V15 filtered tree population and color; isolated actors\n",checks);return 0;
}
"""
    common=SRC/"_Common"
    vcvars=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat')
    def run(job):
        arch,profile=job
        with TemporaryDirectory(prefix='fv5-quest-guide-') as td:
            p=Path(td);(p/'fixture.cpp').write_text(fixture.encode('ascii','backslashreplace').decode('ascii'),encoding='ascii')
            flag='/D__WORLDSERVER' if profile=='world' else '/D__CLIENT'
            command=f'call "{vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 {flag} /I"{common}" fixture.cpp /Fe:fixture.exe && fixture.exe'
            (p/'run.cmd').write_text('@echo off\n'+command+'\nexit /b %errorlevel%\n',encoding='ascii')
            x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=p,capture_output=True,text=True,timeout=90)
            print(arch,profile,x.stdout.strip(),x.stderr.strip(),flush=True)
            if x.returncode:raise RuntimeError('Quest catalog regression failed')
    with ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(run,[(a,p) for a in ('x86','x64') for p in ('world','client')]))
if __name__=='__main__':main()
