#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tchar.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include <climits>
#include <io.h>
class CFileIO{
public:
 FILE* fp;
 CFileIO():fp(0){}
 CFileIO( LPCTSTR lpszFileName, TCHAR* mode, int f = 1) : fp(0) { Open( lpszFileName, mode, f ); }
 virtual ~CFileIO(){Close();}
 virtual BOOL Close();
 virtual BOOL Open(LPCTSTR,TCHAR*,int=1);
 virtual long GetLength(){return _filelength(_fileno(fp));}
 virtual size_t Read(void* ptr,size_t size,size_t n=1){return fread(ptr,size,n,fp);}
 virtual LPVOID Read();
 virtual int Seek(long offset,int whence){return fseek(fp,offset,whence);}
 virtual char GetC(){return (char)getc(fp);}
 virtual WORD GetW(){return (WORD)getwc(fp);}
 virtual DWORD GetDW(void) { DWORD dw=0; return fp && fread(&dw,sizeof(dw),1,fp)==1?dw:0; }
};
class CFile {
public:
 enum {begin=0,end=2,current=1};
 std::vector<BYTE> bytes;size_t pos=0;
 UINT Read(void* out,UINT n){size_t available=pos<=bytes.size()?bytes.size()-pos:0;size_t actual=n<available?n:available;if(actual)memcpy(out,bytes.data()+pos,actual);pos+=actual;return (UINT)actual;}
 ULONGLONG Seek(LONGLONG off,UINT mode){if(mode!=begin||off<0)return (ULONGLONG)-1;pos=(size_t)off;return pos;}
};
class CResFile:public CFileIO{
public:
 CFile m_File;bool m_bResouceInFile=true,m_bEncryption=false;BYTE m_byEncryptionKey=0;
 DWORD m_nFileSize=0,m_nFileBeginPosition=0,m_nFileCurrentPosition=0,m_nFileEndPosition=0;
 BOOL IsEncryption(){return m_bEncryption;}
 static BYTE Decryption(BYTE byEncryptionKey,BYTE byData){byData=~byData^byEncryptionKey;return (byData<<4)|(byData>>4);}
 static BYTE Encryption(BYTE byEncryptionKey,BYTE byData){byData=(byData<<4)|(byData>>4);return (~byData)^byEncryptionKey;}
 virtual LPVOID Read();
 virtual size_t Read(void*,size_t,size_t=1);
 virtual int Seek(long,int);
 virtual char GetC();
 virtual WORD GetW();
 virtual DWORD GetDW();
 void fixture(std::vector<BYTE> bytes,DWORD begin,DWORD size){m_File.bytes=bytes;m_nFileBeginPosition=begin;m_nFileCurrentPosition=begin;m_nFileEndPosition=begin+size;m_nFileSize=size;m_File.pos=begin;}
};
BOOL CFileIO::Close(void)
{
	if( fp ) 
	{ 
		fclose( fp ); 
		fp = 0; 
		return TRUE; 
	}
	return FALSE;
}
BOOL CFileIO::Open( LPCTSTR fileName, TCHAR* mode, int f )
{
	TCHAR name[ 256 ];
	if(!fileName||!mode||_tcslen(fileName)>=sizeof(name)/sizeof(name[0])) return FALSE;
	Close();
	_tcscpy( name, fileName );
	if( ( fp = _tfopen( name, mode ) ) )
		return TRUE;
	return FALSE;
}
LPVOID CFileIO::Read(void)
{
	if(!fp) return NULL;
	const long size=GetLength();
	if(size<=0||fseek(fp,0,SEEK_SET)!=0) return NULL;
	BYTE* ptr=new BYTE[size];
	if(fread(ptr,1,size,fp)!=(size_t)size) { delete[] ptr; return NULL; }
	return ptr;
}
LPVOID CResFile::Read( void )
{
	if(!m_bResouceInFile) return CFileIO::Read();
	if(m_nFileSize>LONG_MAX||Seek(0,SEEK_SET)<0) return NULL;
	BYTE* ptr=new BYTE[m_nFileSize?m_nFileSize:1];
	if(m_nFileSize && Read(ptr,1,m_nFileSize)!=m_nFileSize) { delete[] ptr; return NULL; }
	return ptr;
}
size_t CResFile::Read( void *ptr, size_t size, size_t n /* = 1  */ )
{
	if(!m_bResouceInFile) return CFileIO::Read(ptr,size,n);
	if(!ptr||!size||!n||n>SIZE_MAX/size||m_nFileCurrentPosition<m_nFileBeginPosition||m_nFileCurrentPosition>m_nFileEndPosition) return 0;
	const size_t available=m_nFileEndPosition-m_nFileCurrentPosition;
	const size_t requested=size*n;
	const UINT count=(UINT)(requested<available?requested:available);
	if(!count) return 0;
	const UINT actual=m_File.Read(ptr,count);
	m_nFileCurrentPosition+=actual;
	if(IsEncryption()) for(UINT i=0;i<actual;++i) ((BYTE*)ptr)[i]=Decryption(m_byEncryptionKey,((BYTE*)ptr)[i]);
	return actual; // preserve legacy packaged-file byte-count convention
}
int CResFile::Seek( long offset, int whence )
{
	if(!m_bResouceInFile) return CFileIO::Seek(offset,whence);
	long long target;
	if(whence==SEEK_SET) target=(long long)m_nFileBeginPosition+offset;
	else if(whence==SEEK_CUR) target=(long long)m_nFileCurrentPosition+offset;
	else if(whence==SEEK_END) target=(long long)m_nFileEndPosition+offset;
	else return -1;
	if(target<m_nFileBeginPosition||target>m_nFileEndPosition||target>INT_MAX) return -1;
	if(m_File.Seek(target,CFile::begin)!=(ULONGLONG)target) return -1;
	m_nFileCurrentPosition=(DWORD)target;
	return (int)m_nFileCurrentPosition;
}
char CResFile::GetC( void )
{
	if(!m_bResouceInFile) return CFileIO::GetC();
	char c=0; return Read(&c,1,1)==1?c:(char)EOF;
}
WORD CResFile::GetW( void )
{
	if(!m_bResouceInFile) return CFileIO::GetW();
	WORD w=0; return Read(&w,1,sizeof(w))==sizeof(w)?w:0;
}
DWORD CResFile::GetDW( void )
{
	if(!m_bResouceInFile) return CFileIO::GetDW();
	DWORD dw=0; return Read(&dw,1,sizeof(dw))==sizeof(dw)?dw:0;
}

int passed=0;void check(bool b,const char* name){if(!b){printf("FAIL %s\n",name);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",name);}
int main(){
 {CFileIO f;check(!f.Read()&&f.GetDW()==0,"unopened raw file guards");}
 {CFileIO f;check(!f.Open(NULL,(char*)"rb",1),"null filename rejected");std::string tooLong(256,'x');check(!f.Open(tooLong.c_str(),(char*)"rb",1),"oversize path rejected");}
 {const char* name="resource-regression-owned-fixture.bin";FILE* fp=fopen(name,"wb");if(!fp)return 2;BYTE b[]={1,2,3,4};fwrite(b,1,4,fp);fclose(fp);CFileIO f(name,(char*)"rb");LPVOID a=f.Read();check(a&&memcmp(a,b,4)==0,"raw file constructor and whole read");delete[] (BYTE*)a;check(f.GetDW()==0,"raw EOF DWORD initialized");check(f.Open(name,(char*)"rb")&&f.GetDW()==0x04030201,"raw reopen and exact DWORD");f.Close();remove(name);}
 {CFileIO f;f.fp=tmpfile();check(f.fp&&!f.Read()&&f.GetDW()==0,"empty raw file retains NULL read");}
 CResFile r;r.fixture({99,98,1,2,3,4,77,76},2,4);
 BYTE b[8];memset(b,0xcc,sizeof(b));check(r.Read(b,2,3)==4&&b[0]==1&&b[3]==4&&b[4]==0xcc,"packaged read stops at entry boundary");
 check(r.Read(b,1,1)==0&&r.m_nFileCurrentPosition==6,"packaged EOF does not advance");
 check(r.Seek(-2,SEEK_END)==4&&r.GetW()==0x0403,"entry-relative end seek and scalar read");
 check(r.Seek(0,SEEK_SET)==2&&r.GetDW()==0x04030201,"entry-relative start and DWORD read");
 check(r.Seek(-1,SEEK_SET)==-1&&r.m_nFileCurrentPosition==6,"negative start seek rejected");
 check(r.Seek(1,SEEK_END)==-1&&r.m_nFileCurrentPosition==6,"seek beyond entry end rejected");
 check(r.Seek(0,999)==-1&&r.m_nFileCurrentPosition==6,"invalid seek origin rejected");
 check(r.Seek(1,SEEK_SET)==3&&r.GetC()==2,"byte read within entry");
 check(r.Seek(1,SEEK_CUR)==5&&r.GetC()==4,"relative current seek");
 check(r.GetC()==(char)EOF,"byte read EOF sentinel");
 check(r.Seek(3,SEEK_SET)==5&&r.GetW()==0&&r.m_nFileCurrentPosition==6,"truncated WORD rejected");
 check(r.Seek(1,SEEK_SET)==3&&r.GetDW()==0&&r.m_nFileCurrentPosition==6,"truncated DWORD rejected");
 check(r.Seek(0,SEEK_SET)==2&&r.Read(b,SIZE_MAX,2)==0&&r.m_nFileCurrentPosition==2,"size multiplication overflow rejected");
 check(r.Read(nullptr,1,1)==0&&r.Read(b,0,2)==0,"null and zero-sized read rejected");
 check(r.Seek(2,SEEK_SET)==4,"move cursor before whole read");BYTE* whole=(BYTE*)r.Read();check(whole&&whole[0]==1&&whole[3]==4&&r.m_nFileCurrentPosition==6,"whole read resets entry cursor");delete[] whole;
 CResFile e;e.m_bEncryption=true;e.m_byEncryptionKey=0x71;std::vector<BYTE> encrypted={0xee};for(BYTE x:{(BYTE)0x12,(BYTE)0x34,(BYTE)0x56,(BYTE)0x78})encrypted.push_back(CResFile::Encryption(e.m_byEncryptionKey,x));encrypted.push_back(0xee);e.fixture(encrypted,1,4);
 check(e.GetDW()==0x78563412,"encrypted DWORD uses actual bytes");
 check(e.Seek(0,SEEK_SET)==1&&e.GetW()==0x3412&&e.GetC()==0x56,"encrypted WORD and byte reads");
 CResFile t;t.fixture({9,1,2},1,4);check(!t.Read(),"physical short read returns NULL");
 CResFile z;z.fixture({1,2},1,0);check(z.Read(b,1,1)==0&&z.Seek(0,SEEK_END)==1,"zero-length entry bounded");
 printf("TOTAL %d\n",passed);
}
