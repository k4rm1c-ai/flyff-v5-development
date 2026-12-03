#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <vector>
#include <algorithm>
typedef unsigned long u_long;
const int MAX_PARTYMODE=4,MAX_PTMEMBER_SIZE=6;
struct CAr{
 std::vector<BYTE> bytes;size_t cursor=0;bool storing=true,over=false;
 CAr(){} CAr(const std::vector<BYTE>& b):bytes(b),storing(false){}
 bool IsStoring(){return storing;}bool IsOverrun(){return over;}
 unsigned GetRemaining(){return over?0:(unsigned)(bytes.size()-cursor);}
 void OnOverrun(void*,unsigned){over=true;cursor=bytes.size();}
 template<class T>CAr& operator<<(T x){auto p=(BYTE*)&x;bytes.insert(bytes.end(),p,p+sizeof(T));return *this;}
 template<class T>CAr& operator>>(T& x){if(GetRemaining()<sizeof(T)){x=0;OnOverrun(nullptr,0);}else{memcpy(&x,bytes.data()+cursor,sizeof(T));cursor+=sizeof(T);}return *this;}
 void WriteString(const char* s){int n=(int)strlen(s);*this<<n;bytes.insert(bytes.end(),s,s+n);}
 void ReadString(char* s,int cap){int n;*this>>n;if(over||n<0||n>=cap||GetRemaining()<(unsigned)n){*s=0;OnOverrun(nullptr,0);return;}memcpy(s,bytes.data()+cursor,n);s[n]=0;cursor+=n;}
 template<size_t N>void ReadString(char (&s)[N]){ReadString(s,(int)N);}
};
struct PartyMember{u_long m_uPlayerId=0;long m_tTime=123;BOOL m_bRemove=0;LONG m_nLevel=0,m_nJob=0;BYTE m_nSex=0;char m_szName[20]={};};
struct CParty {u_long m_uPartyId=0,m_idDuelParty=0;char m_sParty[33]={};PartyMember m_aMember[MAX_PTMEMBER_SIZE];int m_nSizeofMember=0,m_nTroupsShareExp=0,m_nTroupeShareItem=0,m_nKindTroup=0,m_nModeTime[MAX_PARTYMODE]={};LONG m_nLevel=1,m_nExp=0,m_nPoint=0;void Serialize(CAr&);};
struct CFileIO{std::vector<char> b;long len;bool packaged;CFileIO(std::initializer_list<char> a,long n=-2,bool p=false):b(a),len(n==-2?(long)b.size():n),packaged(p){}long GetLength(){return len;}size_t Read(void* p,size_t size,size_t n=1){size_t actual=(std::min)(size*n,b.size());if(actual)memcpy(p,b.data(),actual);return packaged?actual:(size?actual/size:0);}};
struct CScanner{char* m_pProg=nullptr,*m_pBuf=nullptr;BOOL m_bMemFlag=1,m_bWideChar=FALSE;int m_nProgSize=0;~CScanner(){Free();}void Free();BOOL Read(CFileIO*,BOOL);};

void CParty::Serialize( CAr & ar )
{
//	CMclAutoLock Lock( m_AddRemoveLock );
	
	if( ar.IsStoring() )
	{
		ar << m_uPartyId << m_nKindTroup << m_nSizeofMember;
		ar << m_nLevel << m_nExp << m_nPoint;
		ar << m_nTroupsShareExp << m_nTroupeShareItem;
		ar << m_idDuelParty;
		int i = 0;
		for( i = 0 ; i < MAX_PARTYMODE  ; i++ )
		{
			ar << m_nModeTime[i];
		}
		if( m_nKindTroup )
			ar.WriteString( m_sParty );
		for( i = 0 ; i < m_nSizeofMember ; i++ )
		{
			ar << m_aMember[i].m_uPlayerId;
			ar << m_aMember[i].m_nLevel;
			ar << m_aMember[i].m_nJob;
			ar << m_aMember[i].m_bRemove;
			ar << m_aMember[i].m_nSex;
			ar.WriteString( m_aMember[i].m_szName );
		}
	}
	else
	{
		u_long partyId = 0, duelId = 0;
		int kind = 0, count = 0, shareExp = 0, shareItem = 0;
		LONG level = 0, exp = 0, point = 0;
		int modeTime[MAX_PARTYMODE] = { 0 };
		TCHAR name[33];
		memcpy( name, m_sParty, sizeof(name) );
		PartyMember members[MAX_PTMEMBER_SIZE];
		for( int i = 0; i < MAX_PTMEMBER_SIZE; ++i )
			members[i] = m_aMember[i]; // retain nonserialized member state
		ar >> partyId >> kind >> count;
		if( ar.IsOverrun() || count < 0 || count > MAX_PTMEMBER_SIZE )
		{ ar.OnOverrun(NULL, 0); return; }
		ar >> level >> exp >> point >> shareExp >> shareItem >> duelId;
		for( int i = 0; i < MAX_PARTYMODE; ++i )
			ar >> modeTime[i];
		if( kind )
			ar.ReadString( name, sizeof(name) / sizeof(name[0]) );
		if( ar.IsOverrun() ) return;
		for( int i = 0; i < count; ++i )
		{
			ar >> members[i].m_uPlayerId >> members[i].m_nLevel >> members[i].m_nJob;
			ar >> members[i].m_bRemove >> members[i].m_nSex;
			ar.ReadString( members[i].m_szName, sizeof(members[i].m_szName) / sizeof(members[i].m_szName[0]) );
			if( ar.IsOverrun() ) return;
		}
		m_uPartyId = partyId; m_nKindTroup = kind; m_nSizeofMember = count;
		m_nLevel = level; m_nExp = exp; m_nPoint = point;
		m_nTroupsShareExp = shareExp; m_nTroupeShareItem = shareItem; m_idDuelParty = duelId;
		memcpy( m_nModeTime, modeTime, sizeof(modeTime) );
		memcpy( m_sParty, name, sizeof(name) );
		for( int i = 0; i < count; ++i ) m_aMember[i] = members[i];
	}
}
void CScanner::Free()
{
	if(!m_bMemFlag && m_pBuf) 
		delete[] m_pBuf;
	m_pProg = m_pBuf = 0;
}
BOOL CScanner::Read( CFileIO* pFile, BOOL bMultiByte  )
{
	if( !pFile ) return FALSE;
	const long length = pFile->GetLength();
	if( length < 0 || length > INT_MAX - 2 ) return FALSE;
	Free(); // release the previous owned buffer, never a borrowed buffer
	m_bMemFlag = 0;
	m_bWideChar = FALSE;
	m_nProgSize = (int)length;
	char* pProg;
	pProg = new char[ m_nProgSize + 2 ];
	m_pProg = m_pBuf = pProg;
	if( !m_pBuf ) return 0;
	if( m_nProgSize && pFile->Read( m_pBuf, 1, m_nProgSize ) != (size_t)m_nProgSize )
	{
		Free();
		return FALSE;
	}
	*(pProg + m_nProgSize ) = '\0';
	*(pProg + m_nProgSize + 1 ) = '\0';
	// 0xfffe의 2바이트를 빼고 널(0x0000)을 2바이트를 추가해서 결국 m_nProgSize는 변화 없음.
	// 텍스트가 유니코드일 경우 멀티바이트로 변경 
	/*
	int lpi;
	BOOL b = IsTextUnicode( (LPVOID)m_pProg, nLength, NULL );//&lpi );
	CString strUnicode;
	CString strProg = m_pProg;
	strProg = strProg.Left( 250 );
	strUnicode.Format( "%s - %s (%d) Unicode Flag %x \n", lpszFileName, strProg, b, lpi );
	AfxMessageBox( strUnicode );
	if( lpi == IS_TEXT_UNICODE_ASCII16 )
	*/
	//if( IsTextUnicode( (LPVOID)m_pProg, nLength, NULL ) ) //NT only :-<
	if( (BYTE)*(pProg + 0 ) == 0xff && (BYTE)*(pProg + 1 ) == 0xfe ) // is unicode ?
	{
		if( m_nProgSize % 2 != 0 ) { Free(); return FALSE; }
		m_bWideChar = TRUE;
		if( bMultiByte ) // is unicode ?
		{
			CHAR* lpMultiByte = new CHAR[ m_nProgSize + 2 ];
#if !defined(_MULTI_LANGUAGE_)
			int nResult = WideCharToMultiByte( CP_ACP, 0, (LPCWSTR)(pProg + 2), -1, lpMultiByte, 
#else //_MULTI_LANGUAGE_
			int nResult = WideCharToMultiByte( g_codePage, 0, (LPCWSTR)(pProg + 2), -1, lpMultiByte, 
#endif //_MULTI_LANGUAGE_
				(m_nProgSize + 2) * sizeof(CHAR), NULL, NULL );
			//cchWideChar
			if( nResult <= 0 ) { delete[] lpMultiByte; Free(); return FALSE; }
			memcpy( pProg, lpMultiByte, nResult );
			delete[] lpMultiByte;
			m_bWideChar = FALSE;
		}
		else
		{
			memmove( pProg, pProg + 2, m_nProgSize );
			//CHAR* lpMultiByte = new CHAR[ m_nProgSize + 1 ];
			//lpMultiByte[ nResult ] = '\0';
			//memcpy( pProg, lpMultiByte, nResult );
			//delete lpMultiByte;
			//m_bWideChar = FALSE;
		}
	}
	//m_pProg = m_pBuf;
	/*
#if !defined( __RESOURCE_TOOL ) && defined( __CLIENT )
	if( file.IsEncryption() )
	{
		do {
			*m_pProg = (*m_pProg << 4) | ((BYTE)*m_pProg >> 4);
			*m_pProg = ~(*m_pProg);
		} while(*(++m_pProg));
		m_pProg = m_pBuf;
	}
#endif
	*/
	return 1;
}

int passed=0;
void check(bool ok,const char* name){if(!ok){printf("FAIL %s\n",name);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",name);}
bool same(CParty& a,CParty& b){CAr x,y;a.Serialize(x);b.Serialize(y);return x.bytes==y.bytes;}
void badParty(const std::vector<BYTE>& bytes,CParty& original,const char* name){CParty x=original;CAr a(bytes);x.Serialize(a);check(a.IsOverrun()&&same(x,original),name);}
int main(){
 CParty p;p.m_uPartyId=42;p.m_nKindTroup=1;p.m_nSizeofMember=2;p.m_nLevel=20;strcpy_s(p.m_sParty,"party");p.m_aMember[0].m_uPlayerId=11;strcpy_s(p.m_aMember[0].m_szName,"one");p.m_aMember[1].m_uPlayerId=22;strcpy_s(p.m_aMember[1].m_szName,"two");p.m_nModeTime[3]=42;
 CAr w;p.Serialize(w);CParty x;CAr r(w.bytes);x.Serialize(r);check(!r.IsOverrun()&&same(x,p),"party valid wire round trip");
 {CFileIO f({'A','B','C'});CScanner s;check(s.Read(&f,TRUE)&&strcmp(s.m_pBuf,"ABC")==0&&!s.m_bWideChar,"scanner narrow file");}
 {CFileIO f({(char)0xff,(char)0xfe,'A',0});CScanner s;check(s.Read(&f,TRUE)&&strcmp(s.m_pBuf,"A")==0&&!s.m_bWideChar,"scanner UTF16 to ACP");}
#ifndef BASELINE
 {CAr a;a<<(u_long)42<<1<<7;badParty(a.bytes,p,"party excessive member count");}
 {CAr a;a<<(u_long)42<<1<<-1;badParty(a.bytes,p,"party negative member count");}
 {auto b=w.bytes;b.pop_back();badParty(b,p,"party truncated member name");}
 {CParty q=p;q.m_aMember[0].m_tTime=99;CAr a(w.bytes);q.Serialize(a);check(!a.IsOverrun()&&q.m_aMember[0].m_tTime==99,"party preserves local member state");}
 {CFileIO f({'A'},2);CScanner s;check(!s.Read(&f,TRUE)&&!s.m_pBuf,"scanner short read");}
 {CFileIO f({'A','B'},2,true);CScanner s;check(s.Read(&f,TRUE)&&strcmp(s.m_pBuf,"AB")==0,"scanner packaged read");}
 {CFileIO f({(char)0xff,(char)0xfe,'A'});CScanner s;check(!s.Read(&f,TRUE)&&!s.m_pBuf,"scanner odd UTF16 length");}
 {CFileIO f({(char)0xff,(char)0xfe,'A',0});CScanner s;check(s.Read(&f,FALSE)&&s.m_bWideChar&&s.m_pBuf[0]=='A'&&s.m_pBuf[1]==0,"scanner UTF16 wide buffer");}
 {CFileIO a({'X'}),b({'Y','Z'});CScanner s;check(s.Read(&a,TRUE)&&s.Read(&b,TRUE)&&strcmp(s.m_pBuf,"YZ")==0,"scanner repeated load");}
 {char borrowed[]="borrowed";CScanner s;s.m_pBuf=s.m_pProg=borrowed;check(!s.Read(nullptr,TRUE)&&s.m_bMemFlag&&s.m_pBuf==borrowed,"scanner null file retains borrowed ownership");}
 {CFileIO f({},-1);CScanner s;check(!s.Read(&f,TRUE)&&!s.m_pBuf,"scanner negative length");}
 {CFileIO f({});CScanner s;check(s.Read(&f,TRUE)&&s.m_pBuf[0]==0,"scanner empty file");}
#endif
 printf("TOTAL %d\n",passed);
}
