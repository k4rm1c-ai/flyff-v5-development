"""Exercise actual repaired trade handlers with real CAr and small game-I/O adapters.

No services, SQL, or client are started. The complete seven handler bodies are
extracted afresh; inventory/snapshot/DB boundaries are in-memory fixtures.
"""
import argparse,importlib.util,json,pathlib,shutil,subprocess,sys,time
ROOT=pathlib.Path(__file__).resolve().parents[1];SOURCE=ROOT/'Source/Program'
spec=importlib.util.spec_from_file_location('native_helpers',ROOT/'Tests/run_native_regressions.py')
helpers=importlib.util.module_from_spec(spec);spec.loader.exec_module(helpers)
HANDLERS=['OnTradePut','OnTradePull','OnTradePutGold','OnTradeClearGold','OnTradelastConfrim','OnTradeOk','OnTradeCancel']
CPP=r'''
#include "StdAfx.h"
#include "ar.h"
#include "logger.h"
#include <sstream>
#define __ITEMNUM1025
#define __OPTIMIZEMOVERITEM1203
#define MAX_TRADE 10
#define ITYPE_ITEM 0
#define IK3_QUEST 1
#define IK3_EVENTMAIN 2
#define chASSERT(x) ((void)0)
#define DPID_UNKNOWN 0
#define DPID_SERVERPLAYER 0
#define PACKETTYPE_LOG_ALLITEM 0
#define BEFORESENDDUAL(name,...) CAr name
#define GETBLOCK(ar,block,size) int size=0;LPBYTE block=ar.GetBuffer(&size)
typedef DWORD DPID;
struct CObj {virtual ~CObj(){};};
inline bool IsValidObj(CObj* o){return o!=NULL;}
static void WriteError(const char*,...){ }
struct CWorld {DWORD GetID(){return 1;}} world;
static int propertyLookups=0;
struct ItemProp {DWORD dwID=100,dwItemKind3=0,dwPackMax=100,dwEndurance=100;char szName[16]="fixture item";};
struct CItemBase {DWORD m_dwItemType=ITYPE_ITEM,m_dwObjId=0,m_dwSerialNumber=123,m_dwItemId=0;int m_nTrade=0;ItemProp prop;ItemProp* GetProp(){++propertyLookups;return &prop;}};
struct CItemElem:CItemBase {short m_nItemNum=0;int m_nHitPoint=100;int GetAbilityOption(){return 0;}};
template<class T>struct CItemContainer {
 std::vector<T> items;
 CItemContainer(DWORD=0,int size=42):items(size){}
 int GetSize(){return (int)items.size();}
 int GetCount(){int n=0;for(auto& i:items)if(i.m_dwItemId&&i.m_nItemNum>0)++n;return n;}
 bool IsEquip(DWORD){return false;}
 T* GetAtId(DWORD id){return id<items.size()&&items[id].m_dwItemId&&items[id].m_nItemNum>0?&items[id]:NULL;}
 bool Add(T* value){for(size_t id=0;id<items.size();++id)if(!items[id].m_dwItemId||items[id].m_nItemNum==0){items[id]=*value;items[id].m_dwObjId=(DWORD)id;items[id].m_nTrade=0;return true;}return false;}
 void RemoveAtId(DWORD id){items[id].m_dwItemId=0;items[id].m_nItemNum=0;items[id].m_nTrade=0;}
};
struct CMover:CObj {
 CMover* m_pTrader=NULL;bool dead=false;BOOL m_bTradeOk=FALSE,m_bTradeOkConfirm=FALSE;DWORD m_dwTradeGold=0;u_long m_idPlayer=1;int gold=100,events=0;CWorld* pWorld=&world;
 CItemBase* m_apTrade[MAX_TRADE]={0};CItemContainer<CItemElem> m_Inventory;
 CWorld* GetWorld(){return pWorld;}BOOL IsDie(){return dead;}int GetGold(){return gold;}DWORD GetId(){return m_idPlayer;}const char* GetName(){return "fixture";}void AddGold(int n,BOOL){gold+=n;}
};
struct CUser:CMover {
 CItemBase* GetItemId(BYTE type,BYTE id){return type==ITYPE_ITEM?m_Inventory.GetAtId(id):NULL;}
 template<class... A>void AddTradePut(A...){++events;} template<class... A>void AddTradePull(A...){++events;}
 template<class... A>void AddTradePutGold(A...){++events;} template<class... A>void AddTradeClearGold(A...){++events;}
 template<class... A>void AddTradeOk(A...){++events;} template<class... A>void AddTradelastConfirm(A...){++events;}
 template<class... A>void AddTradelastConfirmOk(A...){++events;} template<class... A>void AddTradeCancel(A...){++events;}
 template<class... A>void AddTradeConsent(A...){++events;} template<class... A>void AddTradePutError(A...){++events;}
};
struct Users {CUser* a=NULL;CUser* b=NULL;CUser* GetUser(DPID,DPID user){return user==1?a:user==2?b:NULL;}} g_UserMng;
struct DatabaseSink {int sends=0;void Send(LPBYTE,int,DPID){++sends;}}g_dpDBClient;
struct CDPSrvr {
@DECLARATIONS@
};
@HANDLERS@
int checks=0,cases=0;
void check(bool okay,const char* what){++checks;if(!okay){fprintf(stderr,"FAIL case %d: %s\n",cases,what);std::exit(2);}}
struct Pair {
 CUser a,b;
 Pair(){++cases;propertyLookups=0;a.m_idPlayer=1;b.m_idPlayer=2;a.m_pTrader=&b;b.m_pTrader=&a;g_UserMng.a=&a;g_UserMng.b=&b;g_dpDBClient.sends=0;
  auto& x=a.m_Inventory.items[0];x.m_dwItemId=100;x.prop.dwID=100;x.m_nItemNum=5;
  auto& y=b.m_Inventory.items[0];y.m_dwItemId=200;y.prop.dwID=200;y.m_nItemNum=7;}
};
std::string State(Pair& p){std::ostringstream s;for(CUser* u:{&p.a,&p.b}){s<<u->gold<<','<<u->m_dwTradeGold<<','<<u->m_bTradeOk<<','<<u->m_bTradeOkConfirm<<','<<(u->m_pTrader!=NULL)<<','<<u->events<<';';for(auto i:u->m_apTrade)s<<(i!=NULL)<<',';for(auto& i:u->m_Inventory.items)s<<i.m_dwItemId<<','<<i.m_nItemNum<<','<<i.m_nTrade<<';';}s<<g_dpDBClient.sends;return s.str();}
using Method=void(CDPSrvr::*)(CAr&,DPID,DPID,LPBYTE,u_long);
void Run(CDPSrvr& server,Method m,CAr& packet,DPID user=1,int shorten=0){int n=0;LPBYTE bytes=packet.GetBuffer(&n);CAr input(bytes,n-shorten);(server.*m)(input,0,user,bytes,n-shorten);}
void PutPacket(CAr& ar,short qty){ar<<(BYTE)0<<(BYTE)ITYPE_ITEM<<(BYTE)0<<qty;}
void Reserve(Pair& p){p.a.m_apTrade[0]=&p.a.m_Inventory.items[0];p.a.m_Inventory.items[0].m_nTrade=3;p.b.m_apTrade[0]=&p.b.m_Inventory.items[0];p.b.m_Inventory.items[0].m_nTrade=2;p.a.m_dwTradeGold=10;p.b.m_dwTradeGold=20;}
int Count(CUser& u,DWORD item){int total=0;for(auto& i:u.m_Inventory.items)if(i.m_dwItemId==item)total+=i.m_nItemNum;return total;}
int main(){CDPSrvr server;
 for(short q:{(short)-32768,(short)-1,(short)0}){Pair p;CAr ar;PutPacket(ar,q);auto before=State(p);Run(server,&CDPSrvr::OnTradePut,ar);check(State(p)==before,"nonpositive quantity changes nothing");check(propertyLookups==0,"nonpositive quantity rejected before property lookup");}
 for(short q:{(short)1,(short)3,(short)50}){Pair p;CAr ar;PutPacket(ar,q);Run(server,&CDPSrvr::OnTradePut,ar);check(p.a.m_apTrade[0]==&p.a.m_Inventory.items[0],"positive quantity reserved");check(p.a.m_Inventory.items[0].m_nTrade==(q>5?5:q),"positive quantity retains owned-count cap");check(p.a.events==1&&p.b.events==1,"positive offer notifies both");}
 {Pair p;CAr ar;PutPacket(ar,3);auto before=State(p);Run(server,&CDPSrvr::OnTradePut,ar,1,1);check(State(p)==before,"truncated quantity rejected by actual archive");}
 Method changes[]={&CDPSrvr::OnTradePut,&CDPSrvr::OnTradePull,&CDPSrvr::OnTradePutGold,&CDPSrvr::OnTradeClearGold,&CDPSrvr::OnTradelastConfrim,&CDPSrvr::OnTradeOk};
 for(int step=0;step<6;++step)for(int dying=0;dying<2;++dying)for(int otherReady=0;otherReady<2;++otherReady){Pair p;if(step!=0)Reserve(p);if(step==4)p.a.m_bTradeOk=p.b.m_bTradeOk=TRUE;else if(step==5)p.b.m_bTradeOk=otherReady;else p.a.m_bTradeOk=p.b.m_bTradeOk=FALSE;p.b.m_bTradeOkConfirm=otherReady;
  (dying==0?p.a:p.b).dead=true;CAr ar;if(step==0)PutPacket(ar,2);else if(step==1)ar<<(BYTE)0;else if(step==2)ar<<(DWORD)25;auto before=State(p);Run(server,changes[step],ar);check(State(p)==before,"either death blocks offer/gold/confirmation transition without changes");}
 {Pair p;Reserve(p);CAr ar;ar<<(BYTE)0;Run(server,&CDPSrvr::OnTradePull,ar);check(p.a.m_apTrade[0]==NULL&&p.a.m_Inventory.items[0].m_nTrade==0,"live pull releases reservation");check(p.a.events==1&&p.b.events==1,"live pull notification");}
 {Pair p;CAr ar;ar<<(DWORD)25;Run(server,&CDPSrvr::OnTradePutGold,ar);check(p.a.m_dwTradeGold==25,"live gold offer");CAr clear;Run(server,&CDPSrvr::OnTradeClearGold,clear);check(p.a.m_dwTradeGold==0,"live clear gold");check(p.a.events==2&&p.b.events==2,"gold notifications intact");}
 {Pair p;CAr ar;Run(server,&CDPSrvr::OnTradeOk,ar);check(p.a.m_bTradeOk&&!p.b.m_bTradeOk,"first live OK");CAr ar2;Run(server,&CDPSrvr::OnTradeOk,ar2,2);check(p.a.m_bTradeOk&&p.b.m_bTradeOk,"second live OK");check(p.a.events==2&&p.b.events==2,"live final prompt notifications");}
 {Pair p;Reserve(p);p.a.m_bTradeOk=p.b.m_bTradeOk=TRUE;CAr ar;Run(server,&CDPSrvr::OnTradelastConfrim,ar);check(p.a.m_bTradeOkConfirm&&!p.b.m_bTradeOkConfirm,"first live final confirmation");CAr ar2;Run(server,&CDPSrvr::OnTradelastConfrim,ar2,2);check(p.a.gold==110&&p.b.gold==90,"live confirmation transfers offered gold");check(Count(p.a,100)==2&&Count(p.a,200)==2&&Count(p.b,100)==3&&Count(p.b,200)==5,"live confirmation transfers reserved quantities");check(!p.a.m_pTrader&&!p.b.m_pTrader&&!p.a.m_bTradeOk&&!p.b.m_bTradeOk,"live commit clears peer and OK state");check(p.a.m_dwTradeGold==0&&p.b.m_dwTradeGold==0&&g_dpDBClient.sends==1,"live commit clears offers and emits DB log");}
 for(int dying=0;dying<3;++dying){Pair p;Reserve(p);p.a.dead=dying!=1;p.b.dead=dying!=0;p.a.m_bTradeOk=p.b.m_bTradeOk=p.a.m_bTradeOkConfirm=p.b.m_bTradeOkConfirm=TRUE;CAr ar;ar<<(int)0;Run(server,&CDPSrvr::OnTradeCancel,ar);check(!p.a.m_apTrade[0]&&!p.b.m_apTrade[0],"cancel after death releases both slots");check(!p.a.m_Inventory.items[0].m_nTrade&&!p.b.m_Inventory.items[0].m_nTrade,"cancel after death releases both item reservations");check(!p.a.m_pTrader&&!p.b.m_pTrader&&!p.a.m_dwTradeGold&&!p.b.m_dwTradeGold,"cancel after death clears both peers and gold");check(!p.a.m_bTradeOk&&!p.b.m_bTradeOk&&!p.a.m_bTradeOkConfirm&&!p.b.m_bTradeOkConfirm,"cancel after death clears both confirmation flags");check(p.a.events==1&&p.b.events==1&&g_dpDBClient.sends==0,"cancel after death notifies both without DB transfer");}
 printf("PASS: %d actual trade-handler checks across %d cases\n",checks,cases);return 0;}
'''

def main():
 build=ROOT/'Build/TradeRegression';build.mkdir(parents=True,exist_ok=True)
 (build/'StdAfx.h').write_text(helpers.STDAFX);(build/'HeapMng.h').write_text(helpers.HEAP);(build/'D3DX9Math.h').write_text(helpers.DIRECTX)
 shutil.copyfile(SOURCE/'_Network/Misc/Include/ar.h',build/'ar.h');shutil.copyfile(SOURCE/'_Network/Misc/Include/chassert.h',build/'logger.h')
 source=helpers.read(SOURCE/'WorldServer/DPSrvr.cpp');functions=[helpers.function(source,'void CDPSrvr::'+name+'(') for name in HANDLERS]
 declarations='\n'.join(f.split('{',1)[0].strip()+';' for f in functions)
 cpp=build/'trade_regressions.cpp';cpp.write_bytes(CPP.replace('@DECLARATIONS@',declarations).replace('@HANDLERS@','\n'.join(functions)).encode('latin1'))
 cl,env=helpers.toolchain();exe=build/'trade_regressions.exe';start=time.monotonic()
 command=[str(cl),'/nologo','/std:c++14','/EHsc','/MT','/W3','/DNDEBUG','/D_CRT_SECURE_NO_WARNINGS','/I'+str(build),str(cpp),str(SOURCE/'_Network/Misc/Src/ar.cpp'),'/Fe:'+str(exe),'/Fo'+str(build)+'\\']
 compile=subprocess.run(command,cwd=build,env=env,capture_output=True,timeout=90);(build/'compile.log').write_bytes(compile.stdout+compile.stderr)
 result={'source_handlers':HANDLERS,'archive':'actual _Network CAr implementation','adapters':'in-memory inventory, user lookup, snapshots and DB log sink','compile_exit':compile.returncode,'command':command}
 if compile.returncode:print((compile.stdout+compile.stderr).decode(errors='replace'))
 else:
  test=subprocess.run([str(exe)],cwd=build,env=env,capture_output=True,timeout=30);result.update(test_exit=test.returncode,stdout=test.stdout.decode(errors='replace'),stderr=test.stderr.decode(errors='replace'));print(result['stdout']+result['stderr'])
 result['seconds']=round(time.monotonic()-start,3);(build/'results.json').write_text(json.dumps(result,indent=2));return result.get('test_exit',compile.returncode or 1)
if __name__=='__main__':sys.exit(main())
