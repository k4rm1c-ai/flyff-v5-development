from pathlib import Path
import re,json
base=Path(__file__).resolve().parents[1]; common=base/'StabilizationSource/Program/_Common'; tests=base/'Tests';tests.mkdir(exist_ok=True)
def read(p):return p.read_bytes().decode('latin1').replace('\r\r\n','\n').replace('\r\n','\n').replace('\r','\n')
s=read(common/'Project.cpp');h=read(common/'Project.h');c=read(common/'ProjectCmn.h')
def function(name):
 a=s.index(name);start=s.index('{',a);depth=0
 token=re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[{}]',re.S)
 for m in token.finditer(s,start):
  if m[0]=='{':depth+=1
  elif m[0]=='}':
   depth-=1
   if depth==0:return s[a:m.end()]
 raise ValueError(name)
classes=h[h.index('#define\tMAX_ITEM_PER_PACK'):h.index('#endif\t// __J0524',h.index('#define\tMAX_ITEM_PER_PACK'))]
dropclass=c[c.index('class CDropItemGenerator'):c.index('class CDropKindGenerator')]
cap=int(re.search(r'#define\s+MAX_DROPITEM\s+(\d+)',c)[1])
prefix=r'''// Generated from the repaired production methods by Tests/generate_resource_regression.py.
// Tests exercise production control flow; the minimal scanner supplies fixture tokens.
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <iostream>
using namespace std;
typedef uint32_t DWORD;
typedef int BOOL;
typedef const char* LPCTSTR;
#define TRUE 1
#define FALSE 0
#define CONST const
#define NULL_ID 0xffffffffu
#define _T(x) x
enum { FINISHED=9, NUMBER=3, HEX=4, IDENTIFIER=2, BLOCK=8 };
static map<string,string> fixture;
static void Error(const char*,...) {}
class CScript {
    vector<string> tokens; size_t at=0,mark=0;
public:
    string Token; int tok=0,tokenType=0; bool tokenError=false; BOOL HasTokenError() const {return tokenError;}
    BOOL Load(const char* name) {
        auto f=fixture.find(name); if(f==fixture.end()) return FALSE;
        const string& x=f->second; size_t i=0;
        while(i<x.size()) {
            if(isspace(static_cast<unsigned char>(x[i]))) { ++i;continue; }
            if(x[i]=='{'||x[i]=='}'){tokens.push_back(x.substr(i++,1));continue;}
            size_t a=i;while(i<x.size()&&!isspace(static_cast<unsigned char>(x[i]))&&x[i]!='{'&&x[i]!='}')++i;
            tokens.push_back(x.substr(a,i-a));
        }return TRUE;
    }
    int GetToken() {
        if(at==tokens.size()){Token.clear();tok=FINISHED;return tokenType=0;}
        Token=tokens[at++];tok=0;
        if(Token=="!SCAN_ERROR!"){tokenError=true;Token.clear();tok=FINISHED;return tokenType=0;}
        tokenType=(Token=="{"||Token=="}")?BLOCK:
            ((isdigit(static_cast<unsigned char>(Token[0]))||Token[0]=='-')?NUMBER:IDENTIFIER);
        if(Token.size()>2&&Token[0]=='0'&&(Token[1]=='x'||Token[1]=='X'))tokenType=HEX;
        return tokenType;
    }
    int GetNumber(){GetToken();return strtol(Token.c_str(),nullptr,tokenType==HEX?16:10);}
    void SetMark(){mark=at;}void GoMark(){at=mark;}
};
struct ItemProp {};
struct SETITEMAVAIL { int value; };
typedef SETITEMAVAIL* PSETITEMAVAIL;
struct DROPITEM { DWORD dtType,dwIndex,dwProbability,dwLevel,dwNumber,dwNumber2; };
'''
prefix+=f'\n#define MAX_DROPITEM {cap}\n'+dropclass+'\n'+classes+r'''
class CProject {
    ItemProp prop;
public:
    SETITEMAVAIL m_aSetItemAvail[10];
    set<DWORD> valid;
    ItemProp* GetItemProp(DWORD id){return valid.count(id)?&prop:nullptr;}
    BOOL LoadPackItem(LPCTSTR);
    PSETITEMAVAIL GetSetItemAvail(int);
};
'''
methods=['BOOL CDropItemGenerator::AddTail(','CPackItem::CPackItem(','CPackItem* CPackItem::GetInstance(','BOOL CPackItem::AddItem(','BOOL CPackItem::SetDuration(','PPACKITEMELEM CPackItem::Open(','static BOOL ReadPackNumber(','BOOL CProject::LoadPackItem(','PSETITEMAVAIL CProject::GetSetItemAvail(']
body='\n\n'.join(function(x) for x in methods)
# Convert the actual shipped symbolic pack data into numeric scanner fixtures.
# Symbol resolution and property presence are independently checked by check_resources.py.
res=base/'Run/Server/Resource'
def data(p):
 raw=p.read_bytes()
 return raw.decode('utf-16') if raw[:2] in (b'\xff\xfe',b'\xfe\xff') else raw.decode('latin1')
def clean(x):return re.sub(r'/\*.*?\*/|//[^\n]*','',x,flags=re.S)
defines={}
for f in res.glob('define*.h'):
 for m in re.finditer(r'^\s*#define\s+(\w+)\s+([^\r\n/]+)',clean(data(f)),re.M):defines[m[1]]=m[2].strip()
def number(x,seen=None):
 x=x.strip().strip('()');seen=set() if seen is None else seen
 if x in seen:raise ValueError(x)
 try:return int(x,0) if not re.fullmatch(r'0\d+',x) else int(x,10)
 except ValueError:return number(defines[x],seen|{x})
actual=[];valid=set();checks=[]
for m in re.finditer(r'\bPackItem\s+([0-9]+)\s+(\d+)\s*\{([^}]*)\}',clean(data(res/'propPackItem.inc'))):
 pack=number(m[1]);duration=int(m[2]);valid.add(pack)
 rows=[l.split() for l in m[3].splitlines() if l.strip()]
 actual.append(f'PackItem {pack} {duration} {{')
 checks.append(f'    p=CPackItem::GetInstance()->Open({pack});assert(p&&p->nSize=={len(rows)}&&p->nDurationMinutes=={duration});')
 for i,row in enumerate(rows):
  item=number(row[0]);ability=int(row[1]);qty=int(row[2]);valid.add(item)
  actual.append(f'{item} {ability} {qty}')
  checks.append(f'    assert(p->adwItem[{i}]=={item}&&p->anAbilityOption[{i}]=={ability}&&p->anNum[{i}]=={qty});')
 actual.append('}')
assert actual and len(checks)==134, 'Expected 34 pack headers and 100 content rows in this release fixture'
actualcase='    project.valid={'+','.join(str(n) for n in sorted(valid))+'};\n'
actualcase+='    fixture["actual"]=R"PACKDATA('+ '\n'.join(actual)+')PACKDATA";\n'
actualcase+='    assert(project.LoadPackItem("actual"));\n'+'\n'.join(checks)+'\n'
main=r'''
int main() {
    CProject project;project.valid={1,2,3};
    auto load=[&](const string& data){fixture["case"]=data;return project.LoadPackItem("case");};
    assert(load("PackItem 1 0 { 2 0 5 3 10 99 }"));
    auto p=CPackItem::GetInstance()->Open(1);assert(p&&p->nSize==2&&p->adwItem[0]==2&&p->anNum[0]==5&&p->anAbilityOption[1]==10);
    assert(load("PackItem 1 1 { 2 0 5 }"));assert(CPackItem::GetInstance()->Open(1)->nDurationMinutes==1);
    assert(load("PackItem 1 43200 { 2 0 5 }"));assert(CPackItem::GetInstance()->Open(1)->nDurationMinutes==43200);
    assert(load("PackItem 1 { 2 0 7 }")); // compatibility with old header-free schema
    p=CPackItem::GetInstance()->Open(1);assert(p&&p->anNum[0]==7);
    assert(!load("PackItem 1 0 { 2 0 99 } !SCAN_ERROR!"));
    p=CPackItem::GetInstance()->Open(1);assert(p&&p->anNum[0]==7); // failed scanner cannot publish partial file
    vector<string> bad={
        "", "Garbage", "PackItem 1 -1 { 2 0 1 }", "PackItem 1 35791395 { 2 0 1 }", "PackItem 1 0 2 0 1 }",
        "PackItem 1 0 { 2 0 1", "PackItem 1 0 { 2 }", "PackItem 1 0 { }",
        "PackItem 999 0 { 2 0 1 }", "PackItem 1 0 { 999 0 1 }",
        "PackItem 1 0 { 2 -1 1 }", "PackItem 1 0 { 2 11 1 }",
        "PackItem 1 0 { 2 0 0 }", "PackItem 1 0 { 2 0 -1 }", "PackItem 1 0 { 2 0 32768 }",
        "PackItem 1 0 { 2 0 1 } PackItem 1 0 { 3 0 1 }"
    };
    for(auto& x:bad){assert(!load(x));p=CPackItem::GetInstance()->Open(1);assert(p&&p->nSize==1&&p->anNum[0]==7);}
    string full="PackItem 1 0 { ";for(int i=0;i<MAX_ITEM_PER_PACK;++i) full+="2 0 1 ";
    assert(load(full+"}"));assert(!load(full+"2 0 1 }"));
    CPackItem pack;
    for(unsigned i=1;i<=MAX_PACKITEM;++i) assert(pack.AddItem(i,2,0,1));
    assert(!pack.AddItem(MAX_PACKITEM+1,2,0,1));assert(pack.Open(MAX_PACKITEM));
    assert(pack.AddItem(1,3,0,1)); // overflow rejection did not poison existing last/full table
    for(int i=2;i<MAX_ITEM_PER_PACK;++i)assert(pack.AddItem(1,3,0,1));
    assert(!pack.AddItem(1,3,0,1));
    CDropItemGenerator drops;DROPITEM d={};d.dwIndex=77;
    for(int i=0;i<MAX_DROPITEM;++i)assert(drops.AddTail(d));
    assert(drops.GetSize()==MAX_DROPITEM);assert(!drops.AddTail(d));assert(drops.GetSize()==MAX_DROPITEM);
    assert(project.GetSetItemAvail(-1)==nullptr);assert(project.GetSetItemAvail(0)==nullptr);
    assert(project.GetSetItemAvail(1)==&project.m_aSetItemAvail[0]);
    assert(project.GetSetItemAvail(10)==&project.m_aSetItemAvail[9]);assert(project.GetSetItemAvail(11)==nullptr);
    cout<<"Resource production-method regression cases passed.\n";
}
'''
main=main.replace('    cout<<"Resource production-method regression cases passed.\\n";',actualcase+'    cout<<"Resource production-method regression cases passed, including all 34 shipped packs and 100 content rows.\\n";')
(tests/'StabilizedResourceRegression.cpp').write_text(prefix+'\n'+body+'\n'+main,encoding='utf8')
print('Generated',tests/'StabilizedResourceRegression.cpp')
