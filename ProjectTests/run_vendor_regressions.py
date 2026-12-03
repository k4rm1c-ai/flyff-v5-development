"""Compile actual vendor generation with small fixtures; never starts the game."""
from pathlib import Path
import hashlib,json,subprocess,sys
from run_native_regressions import function,read,toolchain
ROOT=Path(__file__).resolve().parents[1]
STUBS=r'''
#include <windows.h>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cassert>
#define __MAINSERVER
#define MAX_ITEM_KIND3 3
#define MAX_UNIQUE_SIZE 4
struct ItemProp { DWORD dwShopAble=1,dwItemJob=1; };
struct VENDOR_ITEM { int m_nItemkind3=0,m_nUniqueMin=0,m_nUniqueMax=0,m_nItemJob=-1; };
typedef VENDOR_ITEM* LPVENDOR_ITEM;
struct CPtrArray { std::vector<ItemProp*> values; int GetSize(){return (int)values.size();} ItemProp* GetAt(int n){assert(n>=0&&n<GetSize());return values[n];} };
struct Project { CPtrArray array; int low[MAX_UNIQUE_SIZE],high[MAX_UNIQUE_SIZE];
 CPtrArray* GetItemKindAry(int kind){assert(kind>=0&&kind<MAX_ITEM_KIND3);return &array;}
 int GetMinIdx(int kind,int rarity){assert(kind>=0&&kind<MAX_ITEM_KIND3&&rarity>=0&&rarity<MAX_UNIQUE_SIZE);return low[rarity];}
 int GetMaxIdx(int kind,int rarity){assert(kind>=0&&kind<MAX_ITEM_KIND3&&rarity>=0&&rarity<MAX_UNIQUE_SIZE);return high[rarity];}
} prj;
int diagnostics=0;
void WriteError(const char*,...){++diagnostics;}
class CMover { public:const char* GetName(){return "fixture";} void GenerateVendorItem(ItemProp**,int*,int,LPVENDOR_ITEM); };
'''
TESTS=r'''
int checks=0;
void check(bool ok,const char* message){++checks;if(!ok){printf("FAIL %s\n",message);exit(1);}}
void reset(){prj.array.values.clear();for(int i=0;i<MAX_UNIQUE_SIZE;++i){prj.low[i]=-1;prj.high[i]=-1;}diagnostics=0;}
int main(){CMover mover;VENDOR_ITEM vendor;ItemProp a,b,c,d;ItemProp* out[4]={&d,&d,&d,&d};int count=0;
reset();mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1&&out[0]==&d,"empty category leaves output intact");
reset();vendor.m_nItemkind3=-1;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1,"negative category");
reset();vendor.m_nItemkind3=MAX_ITEM_KIND3;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1,"category above bound");
reset();vendor=VENDOR_ITEM();vendor.m_nUniqueMin=-1;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1,"negative rarity");
reset();vendor=VENDOR_ITEM();vendor.m_nUniqueMin=2;vendor.m_nUniqueMax=1;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1,"reversed rarity");
reset();vendor=VENDOR_ITEM();vendor.m_nUniqueMax=MAX_UNIQUE_SIZE;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1,"rarity above bound");
reset();vendor=VENDOR_ITEM();mover.GenerateVendorItem(NULL,&count,4,&vendor);mover.GenerateVendorItem(out,NULL,4,&vendor);mover.GenerateVendorItem(out,&count,4,NULL);check(count==0&&diagnostics==0,"null inputs");
count=-1;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==-1,"negative destination count");count=0;
mover.GenerateVendorItem(out,&count,0,&vendor);check(count==0,"zero output capacity");
reset();prj.array.values.push_back(&a);prj.low[0]=0;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1,"missing upper endpoint");
reset();prj.array.values={&a,&b};prj.low[0]=1;prj.high[0]=0;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1,"reversed index endpoints");
reset();prj.array.values.push_back(&a);prj.low[0]=0;prj.high[0]=1;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==0&&diagnostics==1,"upper index outside array");
reset();b.dwShopAble=(DWORD)-1;c.dwItemJob=2;prj.array.values={&a,&b,&c,NULL,&d};prj.low[0]=0;prj.high[0]=4;vendor.m_nItemJob=1;
mover.GenerateVendorItem(out,&count,4,&vendor);check(count==2&&out[0]==&a&&out[1]==&d,"valid stock filters unsellable null and wrong job");
count=1;out[0]=&d;mover.GenerateVendorItem(out,&count,2,&vendor);check(count==2&&out[0]==&d&&out[1]==&a,"preserve prefix and respect output capacity");
mover.GenerateVendorItem(out,&count,2,&vendor);check(count==2,"already full output");
reset();count=0;vendor=VENDOR_ITEM();vendor.m_nUniqueMax=2;prj.array.values={&a,&d};prj.low[1]=0;prj.high[1]=1;mover.GenerateVendorItem(out,&count,4,&vendor);check(count==2&&out[0]==&a&&out[1]==&d,"valid sparse rarity range");
printf("%d vendor assertions passed\n",checks);return 0;}
'''
def main():
    source=ROOT/'Source/Program/_Common/Mover.cpp'
    build=ROOT/'Build/VendorRegression';build.mkdir(parents=True,exist_ok=True)
    cpp=build/'vendor.cpp';cpp.write_text(STUBS+'\n'+function(read(source),'void CMover::GenerateVendorItem(')+'\n'+TESTS,encoding='latin1')
    compiler,env=toolchain();exe=build/'vendor.exe'
    compiled=subprocess.run([str(compiler),'/nologo','/EHsc','/std:c++14','/MT',str(cpp),'/Fe:'+str(exe),'/Fo'+str(build)+'\\'],cwd=build,env=env,capture_output=True,timeout=60)
    result={'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'compile_exit':compiled.returncode,'compile_output':(compiled.stdout+compiled.stderr).decode(errors='replace')}
    if compiled.returncode==0:
        test=subprocess.run([str(exe)],cwd=build,env=env,capture_output=True,timeout=15)
        result.update(test_exit=test.returncode,test_output=(test.stdout+test.stderr).decode(errors='replace'))
    (build/'results.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2));return result.get('test_exit',compiled.returncode or 1)
if __name__=='__main__':sys.exit(main())
