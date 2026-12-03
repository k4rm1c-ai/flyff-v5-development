#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#include <string>
#include <climits>
class CResFile{public:static BYTE Decryption(BYTE key,BYTE b){b=~b^key;return (b<<4)|(b>>4);}};
class CFile{public:std::vector<char> b;size_t pos=0;ULONGLONG GetLength(){return b.size();}UINT Read(void* p,UINT n){size_t count=n<b.size()-pos?n:b.size()-pos;if(count)memcpy(p,&b[pos],count);pos+=count;return (UINT)count;}};
struct CheckedResourceEntry
{
	char name[_MAX_FNAME];
	DWORD size,offset;
};
static bool ParseResourceHeader(const char* data,size_t length,ULONGLONG total,ULONGLONG payload,std::vector<CheckedResourceEntry>& entries)
{
	if(!data||length<9||payload>total) return false;
	WORD count=0; memcpy(&count,data+7,sizeof(count));
	size_t pos=9;
	std::vector<CheckedResourceEntry> pending;
	const size_t tail=sizeof(int)+sizeof(time_t)+sizeof(int);
	if(count>(length-pos)/(sizeof(WORD)+1+tail)) return false;
	for(WORD i=0;i<count;++i)
	{
		WORD nameLen=0;
		if(length-pos<sizeof(nameLen)) return false;
		memcpy(&nameLen,data+pos,sizeof(nameLen)); pos+=sizeof(nameLen);
		if(!nameLen||nameLen>=_MAX_FNAME||length-pos<nameLen||length-pos-nameLen<tail) return false;
		if(memchr(data+pos,0,nameLen)) return false;
		CheckedResourceEntry e={};
		memcpy(e.name,data+pos,nameLen); pos+=nameLen;
		int size=0,offset=0;
		memcpy(&size,data+pos,sizeof(size)); pos+=sizeof(size)+sizeof(time_t);
		memcpy(&offset,data+pos,sizeof(offset)); pos+=sizeof(offset);
		if(size<0||offset<0||(ULONGLONG)offset<payload||(ULONGLONG)offset+size>total||(ULONGLONG)offset+size>INT_MAX) return false;
		e.size=(DWORD)size; e.offset=(DWORD)offset;
		pending.push_back(e);
	}
	entries.swap(pending); return true;
}
static bool ReadResourceHeader(CFile& file,BYTE& key,bool& encrypted,std::vector<CheckedResourceEntry>& entries)
{
	BYTE flag=0; int length=0;
	const ULONGLONG total=file.GetLength();
	const size_t prefix=sizeof(key)+sizeof(flag)+sizeof(length);
	if(total<prefix||file.Read(&key,sizeof(key))!=sizeof(key)||file.Read(&flag,sizeof(flag))!=sizeof(flag)||
		file.Read(&length,sizeof(length))!=sizeof(length)||flag>1||length<9||length>64*1024*1024||
		(ULONGLONG)length>total-prefix) return false;
	std::vector<char> data(length);
	if(file.Read(&data[0],length)!=(UINT)length) return false;
	for(int i=0;i<length;++i) data[i]=(char)CResFile::Decryption(key,(BYTE)data[i]);
	if(!ParseResourceHeader(&data[0],data.size(),total,prefix+data.size(),entries)) return false;
	encrypted=flag!=0; return true;
}

int passed=0;
void check(bool ok,const char* name){if(!ok){printf("FAIL %s\n",name);exit(1);}++passed;printf("PASS %s\n",name);}
template<class T>void push(std::vector<char>& a,T n){char* p=(char*)&n;a.insert(a.end(),p,p+sizeof(n));}
void row(std::vector<char>& a,std::string name,int size,int offset){push(a,(WORD)name.size());a.insert(a.end(),name.begin(),name.end());push(a,size);push(a,(time_t)0);push(a,offset);}
std::vector<char> header(WORD count){std::vector<char> a(7,'V');push(a,count);return a;}
std::vector<char> valid(){auto a=header(2);row(a,"abc",5,100);row(a,"def",0,105);return a;}
bool parse(std::vector<char> a,std::vector<CheckedResourceEntry>& e){return ParseResourceHeader(a.data(),a.size(),105,6+a.size(),e);}
int main(){
 std::vector<CheckedResourceEntry> e;auto a=valid();
 check(parse(a,e)&&e.size()==2&&!strcmp(e[0].name,"abc")&&e[0].size==5&&e[1].offset==105,"valid client header layout");
 for(size_t i=0;i<a.size();++i){std::vector<char> t(a.begin(),a.begin()+i);if(parse(t,e))return 3;}
 check(e.size()==2&&!strcmp(e[0].name,"abc"),"all truncated prefixes rejected without publication");
 auto b=header(0);check(parse(b,e)&&e.empty(),"zero entries accepted");
 b=header(65535);check(!parse(b,e),"count exceeds available header");
 b=header(1);row(b,"",0,100);check(!parse(b,e),"empty filename rejected");
 b=header(1);row(b,std::string(_MAX_FNAME,'a'),0,100);check(!ParseResourceHeader(b.data(),b.size(),1000,6+b.size(),e),"oversize filename rejected");
 b=header(1);row(b,std::string("a\0b",3),0,100);check(!parse(b,e),"embedded terminator rejected");
 b=header(1);row(b,"abc",-1,100);check(!parse(b,e),"negative entry size rejected");
 b=header(1);row(b,"abc",1,-1);check(!parse(b,e),"negative entry offset rejected");
 b=header(1);row(b,"abc",1,0);check(!parse(b,e),"entry cannot overlap header");
 b=header(1);row(b,"abc",6,100);check(!parse(b,e),"entry cannot cross physical end");
 b=header(1);row(b,"abc",100,INT_MAX);check(!ParseResourceHeader(b.data(),b.size(),(ULONGLONG)INT_MAX+100,6+b.size(),e),"entry cannot overflow supported position");
 b=header(2);row(b,"abc",1,100);row(b,"abc",2,101);check(parse(b,e)&&e.size()==2&&e[1].size==2,"duplicates retain ordering");
 CFile f;BYTE key=0x42;push(f.b,key);push(f.b,(BYTE)1);push(f.b,(int)a.size());for(BYTE c:a){BYTE swapped=(c<<4)|(c>>4);push(f.b,(BYTE)(~swapped^key));}f.b.resize(105);
 BYTE readKey=0;bool encrypted=false;check(ReadResourceHeader(f,readKey,encrypted,e)&&readKey==key&&encrypted&&e.size()==2,"encrypted header reader");
 f.pos=0;f.b[1]=2;check(!ReadResourceHeader(f,readKey,encrypted,e),"invalid encryption flag");
 f.pos=0;f.b[1]=1;int bad=INT_MAX;memcpy(&f.b[2],&bad,4);check(!ReadResourceHeader(f,readKey,encrypted,e),"oversize header rejected before allocation");
 f.pos=0;bad=-1;memcpy(&f.b[2],&bad,4);check(!ReadResourceHeader(f,readKey,encrypted,e),"negative header length");
 f.pos=0;bad=1000;memcpy(&f.b[2],&bad,4);check(!ReadResourceHeader(f,readKey,encrypted,e),"header exceeds file");
 printf("TOTAL %d\n",passed);
}
