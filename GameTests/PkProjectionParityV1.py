"""Isolated native container-copy/serialization and PK projection parity tests.
The actual two container method bodies and shared PK helper are compiled
against small synthetic item/archive actors. No game connection or SQL.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import argparse,re,subprocess
ROOT=Path(__file__).resolve().parent.parent
SRC=ROOT/'Source/Program'
if not SRC.is_dir():SRC=ROOT/'GameSource/Program'
def extract(s,name):
    m=re.search(r'(?m)^template\s*<class T>\s+void CItemContainer<T>::'+name+r'\s*\(',s)
    assert m,name
    i=s.index('{',m.start());depth=0
    for k in range(i,len(s)):
        depth+=(s[k]=='{')-(s[k]=='}')
        if not depth:return s[m.start():k+1]
    raise RuntimeError(name)
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--vcvars',type=Path,default=Path(r'C:\Program Files\Microsoft Visual Studio\2026\BuildTools\VC\Auxiliary\Build\vcvarsall.bat'))
    args=ap.parse_args()
    def run(job):
        arch,profile=job
        src=(SRC/('_Common/item.h' if profile=='world' else '_Network/Objects/Obj.h')).read_text(encoding='latin1')
        body='\n'.join(extract(src,k) for k in ('Copy','Serialize'))
        harness=r"""
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <cmath>
#include <cstdlib>
using DWORD=uint32_t;using BYTE=uint8_t;using BOOL=int;
using LPBYTE=BYTE*;using u_long=unsigned long;
#define TRUE 1
#define FALSE 0
#define NULL_ID 0xffffffffu
struct CAr {
 bool storing=true,bad=false;
 size_t offset=0;
 std::vector<BYTE> bytes;
 CAr()=default;
 explicit CAr(const std::vector<BYTE>& b):storing(false),bytes(b){}
 bool IsStoring(){return storing;}
 bool IsOverrun(){return bad;}
 void OnOverrun(void*,int){bad=true;}
 u_long GetOffset(){return (u_long)bytes.size();}
 LPBYTE GetBuffer(int* n){*n=(int)bytes.size();return bytes.data();}
 void Write(const void* p,size_t n){auto q=static_cast<const BYTE*>(p);bytes.insert(bytes.end(),q,q+n);}
 void Read(void* p,size_t n){if(bad||offset>bytes.size()||n>bytes.size()-offset){bad=true;return;}memcpy(p,bytes.data()+offset,n);offset+=n;}
 template<class T>CAr& operator<<(const T& v){Write(&v,sizeof(v));return *this;}
 template<class T>CAr& operator>>(T& v){Read(&v,sizeof(v));return *this;}
};
struct Item {
 DWORD m_dwObjId=0,m_dwObjIndex=NULL_ID,m_dwItemId=0,m_dwSerialNumber=0;
 int m_nTrade=0;
 short quantity=1;
 bool IsEmpty(){return !m_dwItemId;}
 void Empty(){m_dwItemId=0;m_nTrade=0;}
 // Model native assignment's deliberate omission of object metadata/trade.
 Item& operator=(const Item& b){m_dwItemId=b.m_dwItemId;m_dwSerialNumber=b.m_dwSerialNumber;quantity=b.quantity;return *this;}
 void Serialize(CAr& ar){
  if(ar.IsStoring())ar<<m_dwObjId<<m_dwItemId<<m_dwSerialNumber<<m_nTrade<<quantity;
  else ar>>m_dwObjId>>m_dwItemId>>m_dwSerialNumber>>m_nTrade>>quantity;
 }
};
template<class T>struct CItemContainer{
 DWORD m_dwItemType=0,m_dwIndexNum=0,m_dwItemMax=0;
 T* m_apItem=nullptr;DWORD* m_apIndex=nullptr;
 CItemContainer()=default;
 CItemContainer(DWORD type,DWORD bag,DWORD extra){SetItemContainer(type,bag,extra);}
 ~CItemContainer(){delete[] m_apItem;delete[] m_apIndex;}
 void SetItemContainer(DWORD type,DWORD bag,DWORD extra){
  delete[] m_apItem;delete[] m_apIndex;
  m_dwItemType=type;m_dwIndexNum=bag;m_dwItemMax=bag+extra;
  m_apItem=new T[m_dwItemMax];m_apIndex=new DWORD[m_dwItemMax];
  for(DWORD i=0;i<m_dwItemMax;++i){m_apItem[i].m_dwObjId=i;m_apItem[i].m_dwObjIndex=i<bag?i:NULL_ID;m_apIndex[i]=i<bag?i:NULL_ID;}
 }
 T* GetAtId(DWORD id){return id<m_dwItemMax&&!m_apItem[id].IsEmpty()?&m_apItem[id]:nullptr;}
 void Copy(CItemContainer&);
 void Serialize(CAr&);
};
""" + body + r"""
#include "PkInventoryCloneV1.h"
#include "ExpBoxDeath170.h"
static unsigned checks=0;
#define CHECK(x) do{++checks;if(!(x)){printf("FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
using Bag=CItemContainer<Item>;
static std::vector<BYTE> Wire(Bag& b){CAr ar;b.Serialize(ar);if(ar.IsOverrun())std::abort();return ar.bytes;}
static void Fill(Bag& b){
 for(DWORD i=0;i<b.m_dwItemMax;++i){
  b.m_apItem[i].m_dwObjId=i;b.m_apItem[i].m_dwObjIndex=i;
  b.m_apItem[i].m_dwItemId=100+i;b.m_apItem[i].m_dwSerialNumber=500+i;
  b.m_apItem[i].quantity=(short)(1+i%17);b.m_apItem[i].m_nTrade=i%4;b.m_apIndex[i]=i;
 }
}
int main(){
 using namespace PkInventoryCloneV1;
 constexpr DWORD bag=88,parts=31,right=5,left=6;
 Bag source(1,bag,parts);Fill(source);
 const auto original=Wire(source);
 for(DWORD slot=0;slot<bag+parts;++slot){
  Bag expected(1,bag,parts),projected(1,bag,parts);
  projected.m_apItem[slot].m_nTrade=1234;
  CAr in(original);projected.Serialize(in);
  CHECK(!in.IsOverrun()&&in.offset==original.size());
  CHECK(Wire(projected)==original);
  CHECK(CopyExact(source,expected)&&Wire(expected)==original);
  CHECK(!RemoveExact(expected,slot,100+slot,999,parts,right,left));
  CHECK(Wire(expected)==original);
  CHECK(RemoveExact(expected,slot,100+slot,500+slot,parts,right,left));
  CHECK(RemoveExact(projected,slot,100+slot,500+slot,parts,right,left));
  CHECK(!expected.GetAtId(slot)&&!projected.GetAtId(slot));
  CHECK(Wire(expected)==Wire(projected)&&ValidMapping(expected));
  CHECK(Wire(source)==original);
  if(slot<bag)CHECK(expected.m_apIndex[slot]==slot&&expected.m_apItem[slot].m_dwObjIndex==slot);
  else if(slot==bag+right)CHECK(expected.m_apIndex[bag+right]==bag+left&&expected.m_apIndex[bag+left]==NULL_ID&&expected.m_apItem[bag+left].m_dwObjIndex==bag+right);
  else CHECK(expected.m_apIndex[slot]==NULL_ID&&expected.m_apItem[slot].m_dwObjIndex==NULL_ID);
 }
 // Every truncation of a valid full frame must leave the previous bag intact.
 Bag target(1,bag,parts);Fill(target);target.m_apItem[0].m_nTrade=99;
 const auto prior=Wire(target);
 for(size_t n=0;n<original.size();++n){
  CAr shortFrame(std::vector<BYTE>(original.begin(),original.begin()+n));
  target.Serialize(shortFrame);
  CHECK(shortFrame.IsOverrun()&&Wire(target)==prior);
 }
 auto duplicate=original;
 memcpy(duplicate.data()+sizeof(DWORD),duplicate.data(),sizeof(DWORD));
 CAr badMap(duplicate);target.Serialize(badMap);CHECK(badMap.IsOverrun()&&Wire(target)==prior);
 auto badCount=original;badCount[(bag+parts)*sizeof(DWORD)]=255;
 CAr countFrame(badCount);target.Serialize(countFrame);CHECK(countFrame.IsOverrun()&&Wire(target)==prior);
 Bag empty(1,bag,parts);CAr emptyWire(Wire(empty));target.Serialize(emptyWire);
 CHECK(!emptyWire.IsOverrun()&&target.m_apItem[0].m_nTrade==0);
 ExpBoxDeath170::Pending p;ExpBoxDeath170::Site site{2,0,100,10,100};
 for(unsigned i=1;i<=10000;++i){
  CHECK(ExpBoxDeath170::Begin(p,3,site)&&p.generation==i);
  CHECK(ExpBoxDeath170::Resolve(p,i,1000,900,100,100,0)&&p.amount==30);
  ExpBoxDeath170::Retire(p);
  CHECK(p.generation==i&&!p.resolved&&!p.awaitingLoss);
 }
 printf("PASS %u checks; actual container Copy/Serialize and PK mapping helper; simulated archive/item actors\n",checks);
 return 0;
}
"""
        with TemporaryDirectory(prefix='fv5-pk-projection-') as td:
            work=Path(td);(work/'fixture.cpp').write_text(harness.encode('ascii','backslashreplace').decode('ascii'),encoding='ascii')
            cmd=f'call "{args.vcvars}" {arch} >nul && cl /nologo /EHsc /std:c++17 /O2 /I"{SRC/"_PendingPk/Database"}" /I"{SRC/"_Common"}" fixture.cpp /Fe:fixture.exe && fixture.exe'
            (work/'run.cmd').write_text('@echo off\n'+cmd+'\nexit /b %errorlevel%\n',encoding='ascii')
            x=subprocess.run(['cmd.exe','/d','/c','run.cmd'],cwd=work,capture_output=True,text=True,timeout=90)
            print(arch,profile,x.stdout.strip(),x.stderr.strip(),flush=True)
            if x.returncode:raise RuntimeError('Native projection fixture failed')
    with ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(run,[(a,p) for a in ('x86','x64') for p in ('world','database')]))
if __name__=='__main__':main()
