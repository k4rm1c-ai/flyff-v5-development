"""Exercise the real native party lifecycle and guild snapshot functions."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse,subprocess,re
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
def extract(text,signature):
 start=text.index(signature);p=text.index('{',start);depth=1;i=p+1
 while depth:
  c=text[i];depth+=(c=='{')-(c=='}');i+=1
 return text[start:i]+'\n'
PRELUDE=r"""
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <array>
#include <map>
#include <list>
#include <memory>
#include <algorithm>
#include <string>
#include "PartyGuildLifecycleV1.h"
#include "GameNamePolicyV1.h"
#include "PartyScrollPortV1.h"
#include "MonsterCollectionViewV1.h"
#define TRUE 1
#define FALSE 0
#define NULL 0
#define __CLIENT 1
#define __CORESERVER 1
#define __GUILDWAR 1
#define __GUILDQUEST0826 1
#define __ADDNEWGUILD 1
#define __H0621_GUILDRANK__ 1
#define TRACE(...) ((void)0)
#define ASSERT(...) ((void)0)
#define ZeroMemory(p,n) memset(p,0,n)
#define _countof(a) (sizeof(a)/sizeof((a)[0]))
using namespace std;
using BOOL=int;using BYTE=uint8_t;using DWORD=uint32_t;using LONG=int32_t;
using WORD=uint16_t;using TCHAR=char;using u_long=uint32_t;using LPSTR=char*;
const int MAX_PTMEMBER_SIZE=15,MAX_PARTYMODE=5,PARTY_PARSKILL_MODE=4,MAX_GUILD_LEVEL=50,MAX_GM_LEVEL=5,MAX_GM_SIZE=128,MAX_VOTE_ENTRY=20;
struct CTime{int64_t t=0;static int64_t clock;static CTime GetCurrentTime(){return CTime{clock};}int64_t GetTime()const{return t;}};
int64_t CTime::clock=1000;
DWORD testTick=100;DWORD GetTickCount(){return testTick;}
struct D3DXVECTOR3{float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}};
int lstrlen(const char* s){return (int)strlen(s);}
void lstrcpy(char* a,const char* b){strcpy(a,b);}
void lstrcpyn(char* a,const char* b,size_t n){if(n){strncpy(a,b,n-1);a[n-1]=0;}}
struct CAr{
 bool store=true,bad=false;size_t at=0;vector<unsigned char> bytes;
 CAr()=default;CAr(const vector<unsigned char>& b):store(false),bytes(b){}
 bool IsStoring(){return store;}bool IsOverrun(){return bad;}size_t GetRemaining(){return bytes.size()-at;}
 void OnOverrun(void*,unsigned){bad=true;}
 void Write(const void* p,size_t n){const auto* q=(const unsigned char*)p;bytes.insert(bytes.end(),q,q+n);}
 void Read(void* p,size_t n){if(bad||n>bytes.size()-at){bad=true;memset(p,0,n);return;}memcpy(p,bytes.data()+at,n);at+=n;}
 template<class T>CAr& operator<<(const T& x){Write(&x,sizeof(T));return *this;}
 template<class T>CAr& operator>>(T& x){Read(&x,sizeof(T));return *this;}
 void WriteString(const char* s){uint32_t n=(uint32_t)strlen(s);*this<<n;Write(s,n);}
 void ReadString(char* p,size_t cap){uint32_t n=0;*this>>n;if(bad||!cap||n>=cap||n>bytes.size()-at){bad=true;if(cap)*p=0;return;}Read(p,n);p[n]=0;}
 template<size_t N>void ReadString(char (&p)[N]){ReadString(p,N);}
};
struct PartyMember{u_long m_uPlayerId=0;CTime m_tTime=CTime::GetCurrentTime();BOOL m_bRemove=FALSE;LONG m_nLevel=0,m_nJob=0;BYTE m_nSex=0;TCHAR m_szName[20]={};D3DXVECTOR3 m_vPos;};
struct CParty {
 u_long m_uPartyId=0;TCHAR m_sParty[33]={};PartyMember m_aMember[MAX_PTMEMBER_SIZE];
 int m_nSizeofMember=0;LONG m_nLevel=1,m_nExp=0,m_nPoint=0;int m_nTroupsShareExp=0,m_nTroupeShareItem=0;
 int m_nKindTroup=0,m_nReferens=0,m_nModeTime[MAX_PARTYMODE]={},m_nGetItemPlayerId=0;u_long m_idDuelParty=0;DWORD m_dwRangeObservedTick=0;
 DWORD RangeRemaining()const{return PartyScrollPortV1::RangeRemaining((unsigned)m_nModeTime[PARTY_PARSKILL_MODE],m_dwRangeObservedTick,GetTickCount());}
 int FindMember(u_long);BOOL IsMember(u_long id){return FindMember(id)>=0;}
 int GetSizeofMember(){return m_nSizeofMember;}u_long GetPlayerId(int i){return PartyGuildLifecycleV1::Index(i,m_nSizeofMember,MAX_PTMEMBER_SIZE)?m_aMember[i].m_uPlayerId:0;}
 void InitParty();BOOL NewMember(u_long,LONG,LONG,BYTE,LPSTR);BOOL DeleteMember(u_long);void ChangeLeader(u_long);void SwapPartyMember(int,int);void RecountDisconnected();bool SetMemberConnection(u_long,bool);void Serialize(CAr&);void SetPartyMode(int,DWORD);
};
struct CPlayer{u_long m_uPartyId=0;};
struct Players{map<u_long,CPlayer> actors;CPlayer* GetPlayer(u_long id){auto i=actors.find(id);return i==actors.end()?nullptr:&i->second;}}g_PlayerMng;
struct Core{vector<u_long> removed;void SendRemoveParty(u_long,u_long,u_long id){removed.push_back(id);}}g_dpCoreSrvr;
using LPCSTR=const char*;
struct CPartyMng{
 CParty* active=nullptr;map<u_long,CParty*> m_2PartyPtr;map<u_long,string> m_2PartyNameLongPtr;
 bool ExpireDisconnected(CParty*,const CTime&);
 CParty* GetParty(u_long id){auto i=m_2PartyPtr.find(id);return i==m_2PartyPtr.end()?nullptr:i->second;}
 BOOL NativeDeleteParty(u_long);
 BOOL DeleteParty(u_long id){if(active&&active->m_uPartyId==id){delete active;active=nullptr;return TRUE;}return NativeDeleteParty(id);}
 BOOL IsPartyName(const char*);bool CanReservePartyName(const char*,u_long);
 LPCSTR GetPartyString(u_long);u_long GetPartyID(const char*);
 void AddPartyName(u_long,const char*);void RemovePartyName(u_long,const char*);
};
struct GUILDQUEST{int nId=0,nState=0;};
struct CGuildMember {
 u_long m_idPlayer=0;int m_nPay=0,m_nGiveGold=0;DWORD m_dwGivePxpCount=0;int m_nWin=0,m_nLose=0;BYTE m_nMemberLv=0;
 DWORD m_dwSex=0;LONG m_nJob=0,m_nLevel=0;int m_nLogin=0,m_nMultiNo=100;u_long m_idSelectedVote=0;int m_nSurrender=0,m_nClass=0;char m_szAlias[48]={};
 void Serialize(CAr&);
};
struct CGuildVote{u_long m_idVote=0;bool m_bCompleted=false;char m_szTitle[26]={},m_szQuestion[171]={};struct Select{char szString[21]={};BYTE cbCount=0;}m_selects[4];void Serialize(CAr&);void Cast(BYTE);u_long GetID(){return m_idVote;}};
enum CONTRIBUTION_RESULT{CONTRIBUTION_OK,CONTRIBUTION_FAIL_INVALID_CONDITION,CONTRIBUTION_FAIL_MAXLEVEL,CONTRIBUTION_FAIL_GUILD_OVERFLOW_PXP,CONTRIBUTION_FAIL_GUILD_OVERFLOW_PENYA,CONTRIBUTION_FAIL_OVERFLOW_PXP,CONTRIBUTION_FAIL_OVERFLOW_PENYA};
struct CGuildTable{int GetMaxLevel(){return 50;}static CGuildTable& GetInstance(){static CGuildTable t;return t;}};
struct CGuild {
 u_long m_idGuild=0,m_idMaster=0;int m_nLevel=1;char m_szGuild[48]={},m_szNotice[128]={};DWORD m_dwLogo=0,m_nGoldGuild=0;
 int m_nWin=0,m_nLose=0,m_nSurrender=0;DWORD m_adwPower[5]={},m_adwPenya[5]={},m_dwContributionPxp=0;
 u_long m_idEnemyGuild=0;map<u_long,CGuildMember*> m_mapPMember;list<CGuildVote*> m_votes;BYTE m_nQuestSize=0;GUILDQUEST m_aQuest[256]={};GUILDQUEST* m_pQuest=nullptr;
 int bankSentinel=0;
 ~CGuild(){for(auto& x:m_mapPMember)delete x.second;for(auto* x:m_votes)delete x;}
 int GetSize(){return (int)m_mapPMember.size();}CGuildMember* GetMember(u_long id){auto i=m_mapPMember.find(id);return i==m_mapPMember.end()?nullptr:i->second;}
 CGuildVote* FindVote(u_long id){for(auto* v:m_votes)if(v->GetID()==id)return v;return nullptr;}
 BOOL AddMember(CGuildMember*);void Serialize(CAr&,BOOL);void ApplySnapshot(CGuild&,BOOL);CONTRIBUTION_RESULT CanContribute(DWORD,DWORD,u_long);
};
struct CGuildMng{
 u_long m_id=0;map<u_long,CGuild*> m_mapPGuild;map<string,CGuild*> m_mapPGuild2;
 ~CGuildMng(){for(auto& e:m_mapPGuild)delete e.second;}
 int GetSize(){return (int)m_mapPGuild.size();}
 CGuild* GetGuild(u_long);CGuild* GetGuild(const char*);
 BOOL SetName(CGuild*,const char*);u_long AddGuild(CGuild*);BOOL RemoveGuild(u_long);void Serialize(CAr&,BOOL);CGuild* ReadGuild(CAr&,u_long);
};
const int MAX_RANK_LIST=20,theLineFile=0;
struct RankLock{void Enter(int){}void Leave(int){}};
struct CGuildRank{
 enum {R1=0,RANK_END=8};
 struct GUILD_RANKING{int logo;char m_szGuild[17];char m_szName[33];int win,lose,surrender;float level;int point;};
 DWORD m_Version=0;int m_Total[RANK_END]={};GUILD_RANKING m_Ranking[RANK_END][MAX_RANK_LIST]={};RankLock m_Lock;
 static CGuildRank* Instance(){static CGuildRank rank;return &rank;}
 RANK_SERIALIZE
};
"""
MAIN=r"""
unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(){
 using namespace PartyGuildLifecycleV1;
 for(int i=-2;i<20;i++)for(int c=-1;c<17;c++)CHECK(Index(i,c,15)==(c>=0&&c<=15&&i>=0&&i<c));
 for(int level=0;level<150;++level)for(int kind=-1;kind<=2;++kind)CHECK(AdvancedAllowed(kind,level)==(kind==0&&level>=10));
 char name[]="Test";
 CParty p;p.m_uPartyId=5;
 CHECK(!p.NewMember(0,20,1,0,name)&&!p.NewMember(UINT32_MAX,20,1,0,name));
 for(unsigned i=1;i<=15;i++)CHECK(p.NewMember(i,20,1,0,name));
 CHECK(!p.NewMember(16,20,1,0,name)&&!p.NewMember(2,20,1,0,name));
 for(unsigned i=0;i<15;i++){p.m_aMember[i].m_vPos.x=float(10+i);p.m_aMember[i].m_tTime.t=100+i;}
 CHECK(p.SetMemberConnection(2,true)&&p.m_nReferens==1);
 CTime::clock=1010;CHECK(!p.SetMemberConnection(2,true)&&p.m_aMember[1].m_tTime.t==1000&&p.m_nReferens==1);
 p.ChangeLeader(2);CHECK(p.GetPlayerId(0)==1);
 CHECK(p.SetMemberConnection(2,false)&&!p.SetMemberConnection(2,false)&&p.m_nReferens==0);
 p.SetPartyMode(PARTY_PARSKILL_MODE,6000);
 p.ChangeLeader(3);CHECK(p.GetPlayerId(0)==3&&p.RangeRemaining()==0);
 p.m_nKindTroup=1;testTick=100;p.SetPartyMode(PARTY_PARSKILL_MODE,6000);
 CHECK(p.RangeRemaining()==6000);testTick=1100;CHECK(p.RangeRemaining()==5000);
 CParty mirror;mirror.m_uPartyId=5;for(unsigned i=1;i<=15;i++){CHECK(mirror.NewMember(i,20,1,0,name));mirror.m_aMember[i-1].m_vPos.x=float(i*100);}
 CAr archive;p.Serialize(archive);CAr read(archive.bytes);mirror.Serialize(read);
 CHECK(!read.bad&&mirror.GetPlayerId(0)==3&&mirror.m_aMember[0].m_vPos.x==300&&mirror.RangeRemaining()==5000);
 testTick=6100;CHECK(!mirror.RangeRemaining());testTick=1100;
 for(unsigned age=0;age<=7000;++age){
  CHECK(PartyScrollPortV1::RangeRemaining(6000,0xffffff00u,0xffffff00u+age)==(age<6000?6000-age:0));
 }
 for(int range=0;range<=1;++range)for(int local=0;local<=1;++local)for(int near=0;near<=1;++near){
  bool ok=range||(local&&near);
  CHECK(PartyScrollPortV1::SkillArea(range,local,near)==ok);
  CHECK(PartyScrollPortV1::RecoveryPercent(ok,true)==(ok?180:100));
  CHECK(PartyScrollPortV1::RecoveryPercent(ok,false)==(ok?150:100));
 }
 CHECK(PartyScrollPortV1::RangeReport(6000,0,false)&&PartyScrollPortV1::RangeReport(0,0,false));
 CHECK(!PartyScrollPortV1::RangeReport(6001,0,false)&&!PartyScrollPortV1::RangeReport(6000,1,false)&&!PartyScrollPortV1::RangeReport(6000,0,true));

 CHECK(mirror.m_aMember[mirror.FindMember(1)].m_vPos.x==100);
 for(size_t len=0;len<archive.bytes.size();++len){CAr broken(vector<unsigned char>(archive.bytes.begin(),archive.bytes.begin()+len));mirror.Serialize(broken);CHECK(broken.bad&&mirror.GetPlayerId(0)==3&&mirror.GetSizeofMember()==15&&mirror.m_aMember[0].m_vPos.x==300);}
 p.m_aMember[1].m_uPlayerId=p.m_aMember[0].m_uPlayerId;CAr duplicate;p.Serialize(duplicate);CAr dr(duplicate.bytes);mirror.Serialize(dr);CHECK(dr.bad&&mirror.GetSizeofMember()==15);
 mirror.m_nGetItemPlayerId=5;CHECK(mirror.DeleteMember(5)&&mirror.m_nGetItemPlayerId==(int)mirror.GetPlayerId(0));
 mirror.SetPartyMode(0,1000);mirror.m_idDuelParty=4;mirror.InitParty();CHECK(mirror.GetSizeofMember()==0&&mirror.m_nModeTime[0]==0&&mirror.m_idDuelParty==0&&mirror.m_nGetItemPlayerId==0);
 // Actual core prune method, including adjacent expired entries and disband.
 CPartyMng mgr;mgr.active=new CParty;auto* q=mgr.active;q->m_uPartyId=77;
 for(unsigned id=1;id<=4;++id){CHECK(q->NewMember(id,20,1,0,name));g_PlayerMng.actors[id].m_uPartyId=77;}
 CTime::clock=1000;for(unsigned id=2;id<=4;++id)CHECK(q->SetMemberConnection(id,true));
 CHECK(mgr.ExpireDisconnected(q,CTime{1600})&&q->GetSizeofMember()==4);
 CHECK(!mgr.ExpireDisconnected(q,CTime{1601})&&mgr.active==nullptr);
 CHECK(g_dpCoreSrvr.removed==vector<u_long>({2,3,4}));
 for(unsigned id=1;id<=4;++id)CHECK(g_PlayerMng.actors[id].m_uPartyId==0);
 CGuild guild;guild.m_idGuild=10;guild.m_idMaster=1;guild.m_nLevel=50;strcpy(guild.m_szGuild,"Test guild");guild.m_nGoldGuild=500;
 auto* member=new CGuildMember;member->m_idPlayer=1;member->m_nMemberLv=0;member->m_nGiveGold=INT32_MAX-1;CHECK(guild.AddMember(member));
 CHECK(guild.CanContribute(0,1,1)==CONTRIBUTION_OK&&guild.CanContribute(0,2,1)==CONTRIBUTION_FAIL_OVERFLOW_PENYA);
 CGuildMember invalid;invalid.m_idPlayer=3;invalid.m_nMemberLv=5;CHECK(!guild.AddMember(&invalid));
 auto* vote=new CGuildVote;vote->m_idVote=42;vote->m_selects[0].cbCount=254;vote->Cast(0);vote->Cast(0);vote->Cast(4);CHECK(vote->m_selects[0].cbCount==255);guild.m_votes.push_back(vote);
 guild.m_nQuestSize=1;guild.m_aQuest[0].nId=7;guild.m_adwPenya[2]=1000;
 CAr ga;guild.Serialize(ga,FALSE);CGuild target;CAr gr(ga.bytes);target.Serialize(gr,FALSE);
 CHECK(!gr.bad&&target.m_idGuild==10&&target.GetSize()==1&&target.FindVote(42)&&target.m_aQuest[0].nId==7&&target.m_adwPenya[2]==1000);
 for(size_t len=0;len<ga.bytes.size();++len){CAr broken(vector<unsigned char>(ga.bytes.begin(),ga.bytes.begin()+len));target.Serialize(broken,FALSE);CHECK(broken.bad&&target.m_idGuild==10&&target.GetSize()==1&&target.FindVote(42)&&target.m_nGoldGuild==500);}
 member->m_nMemberLv=8;CAr invalidGa;guild.Serialize(invalidGa,FALSE);CAr invalidGr(invalidGa.bytes);target.Serialize(invalidGr,FALSE);CHECK(invalidGr.bad&&target.GetMember(1)->m_nMemberLv==0);member->m_nMemberLv=0;
 // Manager preserves both indexes on malformed full snapshots and
 // preserves the existing bank object when receiving a detail update.
 CPartyMng names;
 names.AddPartyName(12,"7th Heaven");names.AddPartyName(13,"7th Heaven");
 CHECK(names.CanReservePartyName("7th Heaven",21)&&!names.IsPartyName("7th Heaven"));
 auto* aParty=new CParty;auto* bParty=new CParty;
 aParty->m_uPartyId=21;bParty->m_uPartyId=22;
 CHECK(aParty->NewMember(12,20,1,0,name)&&aParty->NewMember(14,20,1,0,name));
 CHECK(bParty->NewMember(13,20,1,0,name)&&bParty->NewMember(15,20,1,0,name));
 aParty->m_nKindTroup=1;strcpy(aParty->m_sParty,"7th Heaven");
 names.m_2PartyPtr[21]=aParty;names.m_2PartyPtr[22]=bParty;
 CHECK(names.IsPartyName("7TH HEAVEN")&&names.GetPartyID("7th heaven")==12);
 CHECK(!names.CanReservePartyName("7TH HEAVEN",22)&&names.CanReservePartyName("7th Heaven",21));
 CHECK(!names.CanReservePartyName("Bad  Name",21));
 aParty->m_aMember[1].m_bRemove=FALSE;
 aParty->ChangeLeader(14);
 CHECK(!names.CanReservePartyName("7th Heaven",22));
 CHECK(names.GetPartyID("7th Heaven")==14);
 strcpy(aParty->m_sParty,"2 Fast 2 Furious");
 CHECK(names.CanReservePartyName("7th Heaven",22)&&!names.CanReservePartyName("2 FAST 2 FURIOUS",22));
 bParty->m_nKindTroup=1;strcpy(bParty->m_sParty,"7th Heaven");
 CHECK(names.NativeDeleteParty(21)&&names.CanReservePartyName("2 Fast 2 Furious",23));
 CHECK(!names.CanReservePartyName("7th Heaven",23)&&names.NativeDeleteParty(22));
 CHECK(names.CanReservePartyName("7TH HEAVEN",23)&&!names.IsPartyName("7th Heaven"));
 CHECK(!strcmp(names.GetPartyString(12),"7th Heaven")&&!strcmp(names.GetPartyString(13),"7th Heaven"));
 CGuildMng manager;auto* g1=new CGuild;g1->m_idGuild=30;strcpy(g1->m_szGuild,"Alpha");
 g1->m_idMaster=1;CHECK(manager.AddGuild(g1)==30);g1->bankSentinel=77;
 auto* g2=new CGuild;g2->m_idGuild=10;strcpy(g2->m_szGuild,"Beta");g2->m_idMaster=2;
 CHECK(manager.AddGuild(g2)==10&&manager.m_id==30);
 auto* badName=new CGuild;strcpy(badName->m_szGuild,"Alpha");CHECK(!manager.AddGuild(badName)&&manager.m_id==30);delete badName;
 auto* g3=new CGuild;g3->m_idMaster=3;CHECK(manager.AddGuild(g3)==31);
 CHECK(manager.SetName(g3,"Gamma")&&!manager.SetName(g3,"Alpha"));
 CHECK(manager.GetGuild("Gamma")==g3&&manager.GetGuild("Alpha")==g1);
 CHECK(manager.GetGuild("aLPHA")==g1&&!manager.SetName(g3,"ALPHA"));
 CAr all;manager.Serialize(all,TRUE);
 CGuildMng receiver;auto* keep=new CGuild;keep->m_idGuild=99;strcpy(keep->m_szGuild,"Keep");CHECK(receiver.AddGuild(keep)==99);
 for(size_t n=0;n<all.bytes.size();++n){CAr shortAll(vector<unsigned char>(all.bytes.begin(),all.bytes.begin()+n));receiver.Serialize(shortAll,TRUE);CHECK(shortAll.bad&&receiver.GetGuild("Keep")==keep&&receiver.GetSize()==1);}
 CAr full(all.bytes);receiver.Serialize(full,TRUE);CHECK(!full.bad&&receiver.GetSize()==3&&receiver.GetGuild("Alpha")->m_idGuild==30&&receiver.m_id==31);
 CAr duplicateGuilds;duplicateGuilds<<u_long(31)<<int(2);g1->Serialize(duplicateGuilds,TRUE);g1->Serialize(duplicateGuilds,TRUE);CGuildRank::Instance()->Serialize(duplicateGuilds);
 CAr duplicates(duplicateGuilds.bytes);receiver.Serialize(duplicates,TRUE);CHECK(duplicates.bad&&receiver.GetSize()==3);
 CGuild detail;detail.m_idGuild=30;detail.m_idMaster=1;strcpy(detail.m_szGuild,"NewAlpha");
 CAr de;detail.Serialize(de,FALSE);CAr badId(de.bytes);CHECK(!manager.ReadGuild(badId,10)&&badId.bad&&manager.GetGuild("Alpha")==g1);
 CAr goodDetail(de.bytes);CHECK(manager.ReadGuild(goodDetail,30)==g1&&!goodDetail.bad&&g1->bankSentinel==77&&manager.GetGuild("NewAlpha")==g1&&!manager.GetGuild("Alpha"));
 strcpy(detail.m_szGuild,"Beta");CAr colliding;detail.Serialize(colliding,FALSE);CAr colRead(colliding.bytes);
 CHECK(!manager.ReadGuild(colRead,30)&&colRead.bad&&manager.GetGuild("NewAlpha")==g1&&manager.GetGuild("Beta")==g2);
 auto* ranks=CGuildRank::Instance();ranks->m_Version=7;ranks->m_Total[0]=1;
 strcpy(ranks->m_Ranking[0][0].m_szGuild,"NewAlpha");strcpy(ranks->m_Ranking[0][0].m_szName,"Master");
 CAr rankPacket;ranks->Serialize(rankPacket);CAr rankRead(rankPacket.bytes);ranks->Serialize(rankRead);CHECK(!rankRead.bad&&ranks->m_Version==7&&ranks->m_Total[0]==1);
 CAr malformedRank;int invalidTotals[8]={21};malformedRank<<DWORD(8);malformedRank.Write(invalidTotals,sizeof(invalidTotals));
 CAr mr(malformedRank.bytes);ranks->Serialize(mr);CHECK(mr.bad&&ranks->m_Version==7&&ranks->m_Total[0]==1);
 CHECK(manager.RemoveGuild(31)&&manager.m_id==31&&!manager.GetGuild("Gamma"));
 for(int rank=-1;rank<8;++rank)for(unsigned amount: {0u,999999u,1000000u,UINT32_MAX})CHECK(GuildSalary(rank,amount)==(rank>=0&&rank<5&&amount<1000000));
 using namespace MonsterCollectionV1;
 for(unsigned stage=0;stage<=100;++stage){unsigned first=PageFirst(stage);CHECK(first==1||first==25||first==49||first==73);CHECK(PageStep(stage,-1)>=1&&PageStep(stage,1)<=TotalStages);}
 CHECK(PageStep(1,1)==25&&PageStep(25,1)==49&&PageStep(49,1)==73&&PageStep(78,1)==73&&PageStep(73,-1)==49);
 State c=Empty(123);CHECK(Valid(c,123)&&Project(MakeStatus(c,0,0),123,2,true).state==RulePending);
 for(int i=0;i<50;++i)Count(c,123,20,1,NaturalRegion);
 for(int i=0;i<30;++i)Count(c,123,21,1,NaturalRegion);
 for(int i=0;i<20;++i)Count(c,123,22,1,NaturalRegion);
 CHECK(c.unlocked==1&&Valid(c,123)&&CommittedPet(c,123)->stage==1);
 const auto unlocked=MakeStatus(c,0,0),active=MakeStatus(c,200,1),initial=MakeStatus(Empty(123),0,0);
 CHECK(AcceptStatus(initial,unlocked,123)&&AcceptStatus(unlocked,active,123)&&AcceptStatus(active,unlocked,123));
 CHECK(!AcceptStatus(active,initial,123)&&!AcceptStatus(active,MakeStatus(Empty(124),0,0),123));
 CHECK(AcceptStatus(MakeStatus(Empty(0),0,0),active,123));
 for(unsigned selected=1;selected<=TotalStages;++selected){
  auto v=Project(active,123,selected,true);
  CHECK(v.canDismiss&&!v.canSummon);
  CHECK(!Project(unlocked,123,selected,true).canDismiss);
  CHECK(!Project(active,124,selected,true).canDismiss);
 }
 CHECK(ActiveBonus(c,123,100,123,100,21001,721,200,200,true,true,true,true)==1);
 CHECK(ActiveBonus(c,123,100,123,100,21001,721,200,201,true,true,true,true)==0);
 printf("PASS %u native lifecycle checks: party roster/reconnect, guild snapshot and collection navigation\n",checks);
}
"""
def main():
 ap=argparse.ArgumentParser(description=__doc__)
 ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
 a=ap.parse_args()
 def rd(n):return (SRC/n).read_text(encoding='latin1')
 p=rd('_Common/party.cpp');g=rd('_Common/guild.cpp')
 signatures=['void CParty::InitParty()','int CParty::FindMember(','BOOL CParty::NewMember(','BOOL CParty::DeleteMember(','void CParty::ChangeLeader(','void CParty::RecountDisconnected()','bool CParty::SetMemberConnection(','void CParty::Serialize(','void CParty::SwapPartyMember(','void CParty::SetPartyMode(','bool CPartyMng::ExpireDisconnected(']
 signatures+=['BOOL CPartyMng::IsPartyName(','bool CPartyMng::CanReservePartyName(','LPCSTR CPartyMng::GetPartyString(','u_long CPartyMng::GetPartyID(','void CPartyMng::AddPartyName(','void CPartyMng::RemovePartyName(']
 guilds=['void CGuildMember::Serialize(','void CGuildVote::Serialize(','void CGuildVote::Cast(','BOOL CGuild::AddMember(','void CGuild::Serialize(','CONTRIBUTION_RESULT CGuild::CanContribute(']
 guilds+=['void CGuild::ApplySnapshot(','BOOL CGuildMng::SetName(','u_long CGuildMng::AddGuild(','BOOL CGuildMng::RemoveGuild(','CGuild* CGuildMng::GetGuild( u_long','CGuild* CGuildMng::GetGuild( const char*','void CGuildMng::Serialize(','CGuild* CGuildMng::ReadGuild(']
 h=rd('_Common/guild.h');rank=extract(h[h.index('class CGuildRank'):],'void Serialize( CAr & ar )')
 fixture=PRELUDE.replace('RANK_SERIALIZE',rank)+'\n'.join(extract(p,s) for s in signatures)+extract(p,'BOOL CPartyMng::DeleteParty(').replace('CPartyMng::DeleteParty(','CPartyMng::NativeDeleteParty(',1)+'\n'.join(extract(g,s) for s in guilds)+MAIN
 assert 'if(!ExpireDisconnected(pParty,timeCurr))continue;' in p
 assert p.index('CloseWorkers();',p.index('void CPartyMng::Clear('))<p.index('m_AddRemoveLock.Enter',p.index('void CPartyMng::Clear('))
 core=rd('CoreServer/DPCacheSrvr.cpp')
 for name,actor in [('OnPartyChangeLeader','pLeader'),('OnRemovePartyMember','pLeader'),('OnPartyChangeName','pPlayer'),('OnPartyChangeItemMode','pPlayer'),('OnPartyChangeExpMode','pPlayer'),('OnPartyChangeTroup','pPlayer'),('OnDestroyGuild','pMaster'),('OnAddGuildMember','pPlayer'),('OnRemoveGuildMember','pMaster'),('OnGuildMemberLv','pMaster'),('OnGuildSetName','pPlayer'),('OnGuildPenya','pPlayer'),('OnGuildClass','pMaster')]:
  f=extract(core,'void CDPCacheSrvr::'+name+'(')
  assert 'g_PlayerMng.GetPlayer(dpidCache,dpidUser)!='+actor in f and 'ar.GetRemaining()!=0' in f,name
 convert=extract(core,'void CDPCacheSrvr::OnPartyChangeTroup(')
 assert 'AdvancedAllowed(' in convert and 'g_Party.m_sParty' not in convert
 assert 'CanReservePartyName(szPartyName,pParty->m_uPartyId)' in convert
 assert 'CanReservePartyName(sParty,pParty->m_uPartyId)' in extract(core,'void CDPCacheSrvr::OnPartyChangeName(')
 assert 'ClearLeaderModes()' in extract(core,'void CDPCacheSrvr::OnPartyChangeLeader(')
 nick=extract(core,'void CDPCacheSrvr::OnGuildNickName(')
 assert 'g_PlayerMng.GetPlayer(dpidCache,dpidUser)!=pMaster' in nick and 'if(!pMember2)return;' in nick
 assert 'pMember1->m_nMemberLv>=pMember2->m_nMemberLv' in extract(core,'void CDPCacheSrvr::OnGuildClass(')
 assert 'g_GuildMng.ReadGuild(ar,idGuild)' in rd('Neuz/DPClient.cpp')
 assert 'PartyGuildLifecycleV1::GuildSalary(dwType,dwPenya)' in extract(core,'void CDPCacheSrvr::OnGuildPenya(')
 mode=extract(rd('CoreServer/DPCoreSrvr.cpp'),'void CDPCoreSrvr::OnPartySkillUse(')
 assert 'MessengerActor(uidPlayer,auth,session,handoff,source)' in mode and 'actor->m_uPartyId!=partyId' in mode
 assert 'RangeReport(dwSkillTime,nRemovePoint,stack!=FALSE)' in mode
 assert 'TickPartyRangeScroll(now)' in rd('WorldServer/User.cpp')
 assert 'if(nMode==PARTY_PARSKILL_MODE)return;' in rd('Neuz/DPClient.cpp')
 assert rd('_Common/Mover.cpp').count('PartyScrollPortV1::SkillArea(')==2
 def run(arch):
  with TemporaryDirectory(prefix='fv5-party-guild-') as td:
   w=Path(td);(w/'fixture.cpp').write_text(fixture,encoding='latin1')
   cmd=f'call "{a.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
   (w/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
   x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=w,capture_output=True,text=True,timeout=120)
   print(arch,x.stdout.strip(),x.stderr.strip(),flush=True)
   if x.returncode:raise RuntimeError('Native party/guild lifecycle regression failed')
 with ThreadPoolExecutor(max_workers=2) as pool:list(pool.map(run,('x86','x64')))
if __name__=='__main__':main()
