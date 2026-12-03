#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef unsigned char u_char;typedef unsigned short u_short;
struct CAr{const std::vector<BYTE>& b;size_t p=0;bool over=false;CAr(const std::vector<BYTE>& v):b(v){}
 bool IsOverrun(){return over;}size_t GetRemaining(){return over?0:b.size()-p;}
 void OnOverrun(void*,size_t){over=true;}
 template<class T>CAr& operator>>(T& out){if(GetRemaining()<sizeof(T)){over=true;out=T{};}else{memcpy(&out,&b[p],sizeof(T));p+=sizeof(T);}return *this;}
};
template <size_t N> static BOOL ReadEquipmentParts(CAr& ar,DWORD (&destination)[N])
{
	u_char count=0; ar>>count;
	if(ar.IsOverrun() || count>N || ar.GetRemaining()<(size_t)count*(sizeof(u_char)+sizeof(u_short)))
	{ ar.OnOverrun(NULL,0); return FALSE; }
	DWORD pending[N]; bool seen[N]={}; memset(pending,0xff,sizeof(pending));
	for(unsigned i=0;i<count;++i)
	{
		u_char part=0; u_short item=0; ar>>part>>item;
		if(ar.IsOverrun() || part>=N || seen[part]) { ar.OnOverrun(NULL,0); return FALSE; }
		seen[part]=true; pending[part]=(DWORD)item;
	}
	memcpy(destination,pending,sizeof(pending)); return TRUE;
}

int passed=0;void check(bool b,const char* n){if(!b){printf("FAIL %s\n",n);exit(1);}++passed;printf("PASS %s\n",n);}
void add(std::vector<BYTE>& b,BYTE part,WORD item){b.push_back(part);b.push_back((BYTE)item);b.push_back((BYTE)(item>>8));}
bool reject(std::vector<BYTE> b){DWORD arr[4]={1,2,3,4};CAr ar(b);return !ReadEquipmentParts(ar,arr)&&ar.IsOverrun()&&arr[0]==1&&arr[1]==2&&arr[2]==3&&arr[3]==4;}
int main(){
 {std::vector<BYTE> b={2};add(b,0,123);add(b,3,65535);b.push_back(77);CAr ar(b);DWORD a[4]={};check(ReadEquipmentParts(ar,a)&&a[0]==123&&a[1]==0xffffffff&&a[2]==0xffffffff&&a[3]==65535&&ar.GetRemaining()==1,"valid sparse equipment and following field preserved");}
 {std::vector<BYTE> b={0};CAr ar(b);DWORD a[4]={1,2,3,4};check(ReadEquipmentParts(ar,a)&&a[0]==0xffffffff&&a[3]==0xffffffff,"empty snapshot clears equipment");}
 {std::vector<BYTE> b={4};for(BYTE i=0;i<4;++i)add(b,i,100+i);CAr ar(b);DWORD a[4]={};check(ReadEquipmentParts(ar,a)&&a[0]==100&&a[3]==103,"exact slot capacity");}
 check(reject({5}),"oversized count rejected");
 check(reject({255}),"maximum byte count rejected");
 {std::vector<BYTE> b={1};add(b,4,1);check(reject(b),"upper-bound part rejected");}
 {std::vector<BYTE> b={1};add(b,255,1);check(reject(b),"maximum byte part rejected");}
 {std::vector<BYTE> b={2};add(b,1,100);add(b,1,200);check(reject(b),"duplicate part rejected without publishing first part");}
 {std::vector<BYTE> b={2};add(b,0,100);add(b,2,200);for(size_t i=0;i<b.size();++i){if(!reject(std::vector<BYTE>(b.begin(),b.begin()+i)))return 2;}check(true,"all truncated prefixes leave destination intact");}
 {std::vector<BYTE> b={0};CAr ar(b);ar.OnOverrun(NULL,0);DWORD a[4]={1,2,3,4};check(!ReadEquipmentParts(ar,a)&&a[0]==1,"prior archive failure remains rejected");}
 printf("TOTAL %d\n",passed);
}
