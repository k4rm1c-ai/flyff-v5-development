"""Compile and run repaired C++ implementations against small platform/game stubs.

Requires Visual Studio 2022 C++ x86 tools and Windows SDK. No game processes or
databases are started. Source implementations are read afresh on every run.
"""
import argparse,json,os,pathlib,re,shutil,subprocess,sys,time

ROOT=pathlib.Path(__file__).resolve().parents[1]
SOURCE=ROOT/'Source/Program'

def read(p):
    return p.read_bytes().decode('latin1').replace('\r\n','\n')

def function(s, signature):
    start=s.index(signature);opening=s.index('{',start);depth=0
    tokens=re.finditer(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]',s[opening:],re.S)
    for t in tokens:
        if t[0]=='{':depth+=1
        elif t[0]=='}':
            depth-=1
            if depth==0:return s[start:opening+t.end()]
    raise ValueError('Unbalanced source function: '+signature)

STDAFX=r'''
#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tchar.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <cstdarg>
#include <map>
#include <vector>
#include <string>
#include <cmath>
#include <float.h>
#include <limits>
typedef unsigned int u_int;
typedef unsigned long u_long;
typedef DWORD OBJID;
#define NULL_ID 0xffffffff
#define ASSERT assert
struct CRect { LONG left,top,right,bottom; };
struct PLAY_ACCOUNT { DWORD value[8]; };
'''
HEAP=r'''
#pragma once
class CHeapMng {
public:
 void* Malloc(size_t n,const char* = NULL,int = 0){return std::malloc(n);}
 void* Realloc(void* p,size_t n,const char* = NULL,int = 0){return std::realloc(p,n);}
 void Free(void* p){std::free(p);}
};
'''
DIRECTX=r'''
#pragma once
struct D3DXVECTOR3 {
 float x,y,z;
 D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
};
'''
MAIN=r'''
#include "StdAfx.h"
#include "ar.h"
#include "messenger.h"
#include "logger.h"
#include "request_validation.h"
static int checks=0;
static void check(bool b,const char* label) { ++checks; if(!b){std::fprintf(stderr,"FAIL: %s\n",label);std::exit(2);} }
struct TestItem {
 DWORD m_dwItemId,m_dwObjIndex;
 TestItem():m_dwItemId(0),m_dwObjIndex(0){}
 bool IsEmpty()const{return m_dwItemId==0;}
 void Empty(){m_dwItemId=0;}
 void Serialize(CAr& ar){if(ar.IsStoring())ar<<m_dwItemId;else ar>>m_dwItemId;}
};
template<class T> class CItemContainer {
public:
 DWORD m_dwItemType,m_dwIndexNum,m_dwItemMax;
 T* m_apItem;DWORD* m_apIndex;
 CItemContainer(DWORD type,DWORD size,DWORD extra=0):m_dwItemType(type),m_dwIndexNum(size),m_dwItemMax(size+extra){
  m_apItem=new T[m_dwItemMax];m_apIndex=new DWORD[m_dwItemMax];
  for(DWORD i=0;i<m_dwItemMax;++i){m_apIndex[i]=i;m_apItem[i].m_dwObjIndex=i;}
 }
 ~CItemContainer(){delete[] m_apItem;delete[] m_apIndex;}
 void Copy(CItemContainer& src);
 void Serialize(CAr& ar);
};
#include "item_serialize.inc"
#include "item_copy.inc"

struct FakeLock { int depth;FakeLock():depth(0){} void Enter(){++depth;}void Leave(){--depth;} };
struct CMclAutoLock {FakeLock& lock;CMclAutoLock(FakeLock& l):lock(l){lock.Enter();}~CMclAutoLock(){lock.Leave();}};
class CMover;
struct REPLACEOBJ {CMover* pObj;DWORD dwWorldID,dpid;D3DXVECTOR3 vPos;REPLACEOBJ():pObj(NULL),dwWorldID(0),dpid(0){}};
typedef REPLACEOBJ* LPREPLACEOBJ;
const int MAX_REPLACEOBJ=1024;
struct CWorld {
 FakeLock m_csReplaceObj,m_csModifyLink;
 int m_cbReplaceObj,m_cbModifyLink;REPLACEOBJ m_aReplaceObj[MAX_REPLACEOBJ];CMover* m_apModifyLink[4];
 CWorld():m_cbReplaceObj(0),m_cbModifyLink(0){std::memset(m_apModifyLink,0,sizeof(m_apModifyLink));}
 DWORD GetID(){return 1;}
};
class CMover {
public:
 CWorld* world;D3DXVECTOR3 m_vRemoval;bool copied;
 CMover(CWorld* p):world(p),m_vRemoval(1,2,3),copied(false){}
 CWorld* GetWorld(){return world;}bool IsCopy(){return copied;}
 BOOL Replace(DWORD dwWorldID,D3DXVECTOR3& vPos,DWORD dpid);
};
static void Error(const char*,...){ }
#include "replace.inc"

static CAr reader(CAr& w){int n=0;BYTE* p=w.GetBuffer(&n);return CAr(p,n);}
static void friendRecord(CAr& w,DWORD id){w<<(BOOL)0<<id<<(BYTE)0<<(LONG)1<<(BOOL)0<<(BYTE)0;}
int main(){
 {using namespace FlyffRequestValidation;check(Finite(0)&&Finite(FLT_MAX)&&!Finite(std::numeric_limits<float>::quiet_NaN())&&!Finite(std::numeric_limits<float>::infinity()),"finite request coordinates");check(InRange(0,0,0,6,8,0,10)&&!InRange(0,0,0,6,8.1f,0,10),"distance boundary uses double precision");check(!InRange(0,0,0,1,1,1,-1)&&!InRange(FLT_MAX,0,0,-FLT_MAX,0,0,FLT_MAX),"invalid or overflowing coordinate ranges rejected");check(Fresh(100,90,10)&&!Fresh(100,90,9)&&Fresh(5,0xfffffffcU,10)&&!Fresh(100,120,10),"permit expiry and unsigned clock wrap");}
 {BYTE b=1;CAr r(&b,1);DWORD v=0xdeadbeef;r>>v;check(r.IsOverrun()&&v==0,"truncated scalar marked failed");check(r.GetRemaining()==0,"failed reader exhausted");}
 {BYTE b=1;CAr r(&b,1);D3DXVECTOR3 v(1,2,3);r>>v;check(r.IsOverrun()&&v.x==0&&v.y==0&&v.z==0,"truncated typed vector initializes output");}
 {BYTE b=1;CAr r(&b,1);CRect v={1,2,3,4};r>>v;check(r.IsOverrun()&&v.left==0&&v.top==0&&v.right==0&&v.bottom==0,"truncated typed rectangle initializes output");}
 {BYTE b=1;CAr r(&b,1);__int64 v=99;r>>v;check(r.IsOverrun()&&v==0,"truncated typed int64 initializes output");}
 {BYTE b=1;CAr r(&b,1);DWORD guard=0x12345678;r.Read(&guard,1000000);check(r.IsOverrun()&&guard==0x12345678,"failed oversized bulk read never memset destination");}
 {CAr w;w.WriteString("ABCDE");CAr r=reader(w);struct{char left;char text[4];char right;}g={'L',{'x','x','x','x'},'R'};check(!r.ReadString(g.text),"oversized array string rejected");check(g.left=='L'&&g.right=='R'&&g.text[0]==0,"array canaries preserved");}
 {CAr w;w.WriteString("ABCDE");CAr r=reader(w);char s[6]={0};check(r.ReadString(s)&&!std::strcmp(s,"ABCDE"),"exact-capacity array string succeeds");}
 {CAr w;w<<(int)-1;CAr r=reader(w);char s[8]="before";check(!r.ReadString(s)&&r.IsOverrun(),"negative string length rejected");}
 {CAr w;w<<(int)5;w.Write("AB",2);CAr r=reader(w);char s[8]="before";check(!r.ReadString(s)&&r.IsOverrun(),"truncated string rejected");}
 {CAr w;w<<(DWORD)7<<(DWORD)8;CAr r=reader(w);CAr clone=r;DWORD x=0,y=0;clone>>x;r>>y;check(x==7&&y==7&&r.GetRemaining()==4,"copied loading cursor is independent");}
 {CMessenger a,b;a.AddFriend(1,2,0);a.AddDefferntFriend(3);a.m_dwMyState=FRS_REST;CAr w;a.Serialize(w);CAr r=reader(w);b.Serialize(r);check(!r.IsOverrun()&&b.GetSize()==1&&b.IsFriend(1)&&b.IsDefferntFriend(3)&&b.m_dwMyState==FRS_REST,"messenger complete roundtrip");}
 {CMessenger b;b.AddFriend(99,2,0);CAr w;w<<(int)(MAX_FRIEND+1);CAr r=reader(w);b.Serialize(r);check(r.IsOverrun()&&b.IsFriend(99)&&b.GetSize()==1,"oversized messenger list leaves state unchanged");}
 {CMessenger b;b.AddFriend(99,2,0);CAr w;w<<(int)2;friendRecord(w,1);friendRecord(w,1);w<<(int)0<<(DWORD)0;CAr r=reader(w);b.Serialize(r);check(r.IsOverrun()&&b.IsFriend(99)&&b.GetSize()==1,"duplicate messenger IDs rejected atomically");}
 {CMessenger b;b.AddFriend(99,2,0);CAr w;w<<(int)1;friendRecord(w,1);w<<(int)1;CAr r=reader(w);b.Serialize(r);check(r.IsOverrun()&&b.IsFriend(99)&&b.GetSize()==1,"truncated secondary list leaves state unchanged");}
 {CItemContainer<TestItem>a(1,3),b(1,3);a.m_apItem[2].m_dwItemId=123;CAr w;a.Serialize(w);CAr r=reader(w);b.Serialize(r);check(!r.IsOverrun()&&b.m_apItem[2].m_dwItemId==123,"container complete roundtrip");}
 {CItemContainer<TestItem>a(1,0),b(1,0);CAr w;a.Serialize(w);CAr r=reader(w);b.Serialize(r);check(!r.IsOverrun()&&r.GetRemaining()==0,"legacy zero-capacity container roundtrip");}
 {CItemContainer<TestItem>a(1,3),b(1,3);a.m_apIndex[0]=1;a.m_apIndex[1]=0;a.m_apItem[0].m_dwObjIndex=1;a.m_apItem[1].m_dwObjIndex=0;CAr w;a.Serialize(w);CAr r=reader(w);b.Serialize(r);check(!r.IsOverrun()&&b.m_apIndex[0]==1&&b.m_apItem[0].m_dwObjIndex==1&&b.m_apItem[1].m_dwObjIndex==0,"empty reindexed slots roundtrip with actual Copy");}
 {CItemContainer<TestItem>b(1,3);b.m_apItem[0].m_dwItemId=900;CAr w;for(DWORD i=0;i<3;++i)w<<i;w<<(BYTE)1<<(BYTE)3<<(DWORD)1;CAr r=reader(w);b.Serialize(r);check(r.IsOverrun()&&b.m_apItem[0].m_dwItemId==900,"container out-of-range index rejected atomically");}
 {CItemContainer<TestItem>b(1,3);b.m_apItem[0].m_dwItemId=900;CAr w;for(DWORD i=0;i<3;++i)w<<i;w<<(BYTE)2<<(BYTE)1<<(DWORD)11<<(BYTE)1<<(DWORD)22;CAr r=reader(w);b.Serialize(r);check(r.IsOverrun()&&b.m_apItem[0].m_dwItemId==900,"container duplicate index rejected atomically");}
 {CItemContainer<TestItem>a(1,3),b(1,3);a.m_apItem[2].m_dwItemId=123;b.m_apItem[0].m_dwItemId=900;CAr w;a.Serialize(w);int n=0;BYTE* p=w.GetBuffer(&n);CAr r(p,n-1);b.Serialize(r);check(r.IsOverrun()&&b.m_apItem[0].m_dwItemId==900,"truncated final container table leaves state unchanged");}
 {CItemContainer<TestItem>b(1,3);b.m_apItem[0].m_dwItemId=900;CAr w;w<<(DWORD)0<<(DWORD)0<<(DWORD)2<<(BYTE)0;w<<(DWORD)0<<(DWORD)1<<(DWORD)2;CAr r=reader(w);b.Serialize(r);check(r.IsOverrun()&&b.m_apItem[0].m_dwItemId==900,"aliased container mapping rejected atomically");}
 {chASSERTFAIL("file%name",7,"x%y","%s","100% verified");FILE* f=std::fopen("assert.log","rb");check(f!=NULL,"logger writes file");char b[4096]={0};std::fread(b,1,sizeof(b)-1,f);std::fclose(f);check(std::strstr(b,"100% verified")&&std::strstr(b,"file%name"),"logger preserves percent literals");std::string big(10000,'X');chASSERTFAIL("file",8,"x","%s",big.c_str());check(true,"logger truncates oversized message without crashing");DeleteFileA("assert.log");check(CreateDirectoryA("assert.log",NULL)!=0,"create unavailable logger target");chASSERTFAIL("file",9,"x","%s","failed destination");check(RemoveDirectoryA("assert.log")!=0,"logger tolerates open failure");}
 {CWorld w;CMover m(&w);w.m_cbReplaceObj=MAX_REPLACEOBJ;w.m_cbModifyLink=1;w.m_apModifyLink[0]=&m;D3DXVECTOR3 p(4,5,6);check(!m.Replace(1,p,0),"full replacement queue rejects extra distinct object");check(w.m_cbReplaceObj==MAX_REPLACEOBJ&&w.m_apModifyLink[0]==&m&&m.m_vRemoval.x==1,"queue rejection leaves links and removal state unchanged");check(w.m_csReplaceObj.depth==0&&w.m_csModifyLink.depth==0,"queue rejection releases locks");w.m_aReplaceObj[0].pObj=&m;check(m.Replace(1,p,0)&&w.m_cbReplaceObj==MAX_REPLACEOBJ,"existing replacement updates at full capacity");check(w.m_apModifyLink[0]==NULL&&m.m_vRemoval.x==0&&w.m_aReplaceObj[0].vPos.x==4,"valid replacement updates intended state");check(w.m_csReplaceObj.depth==0&&w.m_csModifyLink.depth==0,"successful replacement releases locks");}
 {CWorld w;CMover m(&w);D3DXVECTOR3 p(std::numeric_limits<float>::quiet_NaN(),0,0);check(!m.Replace(1,p,0)&&w.m_cbReplaceObj==0,"non-finite replacement rejected");}
 std::printf("PASS: %d native regression assertions\n",checks);return 0;
}
'''

def toolchain():
    pf=pathlib.Path(os.environ.get('ProgramFiles(x86)',r'C:\Program Files (x86)'))
    candidates=[]
    vswhere=pf/'Microsoft Visual Studio/Installer/vswhere.exe'
    if vswhere.exists():
        found=subprocess.run([str(vswhere),'-latest','-products','*','-requires','Microsoft.VisualStudio.Component.VC.Tools.x86.x64','-property','installationPath'],capture_output=True,timeout=15)
        for line in found.stdout.decode(errors='replace').splitlines():
            if line.strip():candidates.extend((pathlib.Path(line.strip())/'VC/Tools/MSVC').glob('*'))
    for location in {pf,pathlib.Path(os.environ.get('ProgramW6432',r'C:\Program Files')),pathlib.Path(os.environ.get('ProgramFiles',r'C:\Program Files'))}:
        candidates.extend((location/'Microsoft Visual Studio/2022').glob('*/VC/Tools/MSVC/*'))
    version=lambda p:tuple(int(x) for x in re.findall(r'\d+',p.name))
    candidates=[p for p in candidates if (p/'bin/Hostx64/x86/cl.exe').is_file()]
    vc=max(candidates,key=version) if candidates else None
    sdkdirs=[p for p in (pf/'Windows Kits/10/Include').glob('*') if (p/'ucrt').is_dir() and (p/'um').is_dir()]
    sdkdirs=sorted(sdkdirs,key=version)
    if not vc or not sdkdirs:raise RuntimeError('Visual Studio 2022 C++ tools and Windows SDK are required')
    sdk=sdkdirs[-1];env=os.environ.copy()
    env['INCLUDE']=';'.join(str(p) for p in [vc/'include',sdk/'ucrt',sdk/'shared',sdk/'um',sdk/'winrt'])
    libsdk=pf/'Windows Kits/10/Lib'/sdk.name
    env['LIB']=';'.join(str(p) for p in [vc/'lib/x86',libsdk/'ucrt/x86',libsdk/'um/x86'])
    return vc/'bin/Hostx64/x86/cl.exe',env

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--network',choices=['_Network','_Network2'],default='_Network');args=parser.parse_args()
    source=SOURCE
    build=ROOT/'Build'/('NativeRegression' if args.network=='_Network' else 'NativeRegressionNetwork2');build.mkdir(parents=True,exist_ok=True)
    (build/'StdAfx.h').write_text(STDAFX);(build/'HeapMng.h').write_text(HEAP);(build/'D3DX9Math.h').write_text(DIRECTX)
    shutil.copyfile(source/args.network/'Misc/Include/ar.h',build/'ar.h')
    shutil.copyfile(source/args.network/'Misc/Include/chassert.h',build/'logger.h')
    shutil.copyfile(source/'WorldServer/RequestValidation.h',build/'request_validation.h')
    body=function(read(source/'_Common/Item.h'),'template <class T> void CItemContainer<T>::Serialize( CAr & ar )')
    (build/'item_serialize.inc').write_text(body,encoding='latin1')
    body=function(read(source/'_Common/Item.h'),'template <class T> void CItemContainer<T>::Copy( CItemContainer<T> & rItemContainer )')
    (build/'item_copy.inc').write_text(body,encoding='latin1')
    body=function(read(source/'_Common/Mover.cpp'),'BOOL CMover::Replace( DWORD dwWorldID, D3DXVECTOR3 & vPos, DWORD dpid )')
    body='BOOL CMover::Replace(DWORD dwWorldID,D3DXVECTOR3& vPos,DWORD dpid)\n'+body[body.index('{'):]
    (build/'replace.inc').write_text(body,encoding='latin1')
    (build/'native_regressions.cpp').write_text(MAIN)
    cl,env=toolchain();exe=build/'native_regressions.exe'
    cmd=[str(cl),'/nologo','/std:c++14','/EHsc','/MT','/W3','/DNDEBUG','/D_CRT_SECURE_NO_WARNINGS','/I'+str(build),'/I'+str(source/'_Common'),str(build/'native_regressions.cpp'),str(source/args.network/'Misc/Src/ar.cpp'),str(source/'_Common/messenger.cpp'),'/Fe:'+str(exe),'/Fo'+str(build)+'\\']
    result={'source':str(source),'compiler':str(cl),'configuration':'Release-style NDEBUG','command':cmd};start=time.monotonic()
    c=subprocess.run(cmd,cwd=build,env=env,capture_output=True,timeout=60);result.update(compile_exit=c.returncode,compile_stdout=c.stdout.decode(errors='replace'),compile_stderr=c.stderr.decode(errors='replace'))
    if c.returncode==0:
        p=subprocess.run([str(exe)],cwd=build,env=env,capture_output=True,timeout=15)
        result.update(test_exit=p.returncode,test_stdout=p.stdout.decode(errors='replace'),test_stderr=p.stderr.decode(errors='replace'))
        negative=build/'pointer_rejection.cpp'
        negative.write_text('#include "StdAfx.h"\n#include "ar.h"\nvoid unsafe(CAr& ar,char* p){ar.ReadString(p);}\n')
        n=subprocess.run([str(cl),'/nologo','/Zs','/I'+str(build),str(negative)],cwd=build,env=env,capture_output=True,timeout=15)
        result.update(unsafe_pointer_overload_rejected=n.returncode!=0,negative_compile_exit=n.returncode,negative_compile_output=(n.stdout+n.stderr).decode(errors='replace'))
        if n.returncode==0:result['test_exit']=3
    result['elapsed_seconds']=round(time.monotonic()-start,3)
    (build/'results.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2))
    return result.get('test_exit',c.returncode or 1)

if __name__=='__main__':sys.exit(main())
