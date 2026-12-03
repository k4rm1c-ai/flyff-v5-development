
#define NOMINMAX
#include <windows.h>
#include <atlstr.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <cstdarg>
#include <iterator>
using CString=CStringA;
#define MAX_TOKENSTR 1024
#define NULL_ID 0xffffffff
#ifdef _MULTI_LANGUAGE_
WORD g_codePage=949;
// Test scope excludes Thai; actual CharNextEx calls Win32 CharNextExA for the tested code pages.
const char* CharNextTh(const char*){throw std::runtime_error("Thai outside test scope");}
const char*	CharNextEx(const char* strText, WORD codePage = g_codePage)
{
	if(codePage == 874)
	{
		return CharNextTh(strText);
	}
	else
	{
		return CharNextExA(g_codePage, strText, 0);
	}
}
BOOL IsMultiByte( const char* pSrc )
{
	return ( CharNextEx(pSrc) - pSrc ) > 1;
}
#endif
struct CFileIO {
 std::vector<char> bytes;
 explicit CFileIO(const char* file){std::ifstream f(file,std::ios::binary);if(!f)throw std::runtime_error("input open");bytes.assign(std::istreambuf_iterator<char>(f),{});}
 long GetLength(){return (long)bytes.size();}
 size_t Read(void* dest,size_t size,size_t count){if(size!=1||count>bytes.size())return 0;memcpy(dest,bytes.data(),count);return count;}
};
void WriteError(const char* fmt,...){va_list a;va_start(a,fmt);vfprintf(stderr,fmt,a);fputc('\n',stderr);va_end(a);}
enum Toke
{
	NONE_,ARG,VAR,IF,ELSE,FOR,DO,WHILE,BREAK,SWITCH,ANSWER,SELECT,YESNO,
	CASE,DEFAULT,GOTO,RETURN,EOL,DEFINE,INCLUDE,ENUM,FINISHED,END
};
/*
 *  Add additional double operatoes here (such as->)
 */
enum DoubleOps 
{ 
	LT = 1, LE,GT,GE,EQ,NE,NT 
};

enum TokenType 
{ 
	TEMP,DELIMITER,IDENTIFIER,NUMBER,HEX,KEYWORD,STRING,BLOCK 
};

class CScanner {
public:
 BOOL m_bTokenFailed=FALSE,m_bComma=FALSE,m_bWideChar=FALSE,m_bErrorCheck=TRUE;
 BYTE m_bMemFlag=0;int m_nProgSize=0;DWORD m_dwDef=0;
 CHAR* m_lpMark=nullptr;CHAR* m_pProg=nullptr;CHAR* m_pBuf=nullptr;
 CString Token;char* token=m_mszToken;wchar_t m_wszToken[MAX_TOKENSTR]={};char m_mszToken[MAX_TOKENSTR]={};
 int tokenType=TEMP,tok=NONE_,m_nDoubleOps=0;DWORD dwValue=0;char m_szFileName[256]={};
int isdelim( wchar_t c )
	{
		// LeadByte?? delim?? ???????? 0
		if(strchr(" !:;,+-<>'/*%^=()&|\"{}",c) || c == 9 || c == '\r' || c == 0 || c == '\n' ) 
			return 1;
		return 0;
	}
int iswhite( wchar_t c )
	{
		if(c > 0 && c <= 0x20)
			return 1;
		return 0;
	}
 ~CScanner(){Free();}
 void Free();BOOL Read(CFileIO*,BOOL);BOOL Load(LPCTSTR,BOOL=TRUE);void PutBack();int GetLineNum(LPVOID=nullptr);int RejectToken();
 virtual int GetToken(BOOL=FALSE);__int64 GetInt64(BOOL=FALSE);int GetToken_Wide(BOOL);int GetNumber(BOOL=FALSE);FLOAT GetFloat(BOOL=FALSE);
};
void CScanner::Free()
{
	if(!m_bMemFlag && m_pBuf) 
		delete[] m_pBuf;
	m_pProg = m_pBuf = 0;
	m_bTokenFailed=FALSE;
	m_lpMark=NULL;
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
	// 0xfffe?? 2???????? ???? ??(0x0000)?? 2???????? ???????? ???? m_nProgSize?? ???? ????.
	// ???????? ?????????? ???? ???????????? ???? 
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

int CScanner::GetLineNum( LPVOID lpProg )
{
	int nLine = 0;
	if( lpProg == NULL )
		lpProg = m_pProg;
	if(!m_pBuf || !lpProg) return 0;
	
	if( m_bWideChar == FALSE )
	{
		CHAR* pTemp = m_pBuf;
		int nLine = 0;
		while( *pTemp && lpProg != pTemp )
		{
			if( *pTemp == '\r' )
				nLine++;
			pTemp++;
		}
		return nLine;
	}
	else
	{
		wchar_t* pTemp = (wchar_t*)m_pBuf;
		int nLine = 0;
		while( *pTemp && lpProg != pTemp )
		{
			if( *pTemp == '\r' )
				nLine++;
			pTemp++;
		}
		return nLine;
	}
	return nLine;
}

int CScanner::RejectToken()
{
	if(!m_bTokenFailed && m_bErrorCheck)
	{
		const char* name = m_szFileName;
		const char* slash = strrchr(name, '\\');
		if(slash) name = slash + 1;
		slash = strrchr(name, '/');
		if(slash) name = slash + 1;
		char safeName[256];
		size_t i = 0;
		for(; i < sizeof(safeName)-1 && name[i]; ++i)
		{
			unsigned char ch = (unsigned char)name[i];
			safeName[i] = (ch < 32 || ch == 127) ? '?' : name[i];
		}
		safeName[i] = 0;
		WriteError("Scanner: invalid or oversized token [resource=%s, approximate line=%d]", safeName[0] ? safeName : "<buffer>", GetLineNum()+1);
	}
	m_bTokenFailed=TRUE;
	m_mszToken[0]=0; m_wszToken[0]=0; Token.Empty();
	tok=FINISHED; tokenType=DELIMITER; m_nDoubleOps=0;
	return tokenType;
}

static BOOL CopyScannerUnit(char*& src,char*& dst,const char* limit,bool quoted)
{
	if(!*src) return FALSE;
	const char* next=NULL;
#ifdef _MULTI_LANGUAGE_
	next=CharNextEx(src);
#else
#ifdef __CHARNEXT
	if(quoted) next=CharNextExA(CP_ACP,src,0); else
#endif
	{
		if(IsDBCSLeadByte((BYTE)*src)) { if(!src[1]) return FALSE; next=src+2; }
		else next=src+1;
	}
#endif
	if(next<=src || dst>limit || next-src>limit-dst) return FALSE;
	const size_t count=next-src; memcpy(dst,src,count); src+=count; dst+=count;
	return TRUE;
}

static BOOL ConvertScannerToken(const wchar_t* wide,char* narrow,size_t capacity)
{
#ifdef _MULTI_LANGUAGE_
	const UINT cp=g_codePage;
#else
	const UINT cp=CP_ACP;
#endif
	return WideCharToMultiByte(cp,0,wide,-1,narrow,(int)capacity,NULL,NULL)>0;
}

int CScanner::GetToken( BOOL bComma )
{
	if(!m_pProg||m_bTokenFailed) return RejectToken();
	if( m_bWideChar == TRUE )
		return GetToken_Wide( bComma );

//	char* m_pProg = m_pProg;
	char* pszTemp = m_mszToken; *pszTemp = '\0';
	tokenType = TEMP; tok = NONE_;
	m_nDoubleOps = 0;
BACK:
	// white space?? ????
	if(bComma || m_bComma)//if( 0 ) //bComma || m_bComma )
	{
		if( *m_pProg != '\r' && *m_pProg != '\0') 
		{
			while( iswhite( *m_pProg ) && *m_pProg ) 
				m_pProg++;
		}
		else
		{
			int a = 0;
			a++;
		}
	}
	else
	while( iswhite( *m_pProg ) && *m_pProg ) 
		m_pProg++;

	while(*m_pProg=='/') // ?????? ????
	{
		m_pProg++;
		if(*m_pProg=='/') 
		{ 
			m_pProg++;
			while(*m_pProg!='\r'&&*m_pProg!='\0') m_pProg++;
			if(*m_pProg=='\r') { ++m_pProg; if(*m_pProg=='\n') ++m_pProg; }
		}
		else
		if(*m_pProg=='*') 
		{
			m_pProg++;
			do 
			{
				while(*m_pProg!='*'&&*m_pProg!='\0') m_pProg++;
				// ?????? ?????????
				if(*m_pProg=='\0') 
				{
					return RejectToken();
				}
				m_pProg++;
			} while(*m_pProg!='/');
			m_pProg++;
			while(iswhite(*m_pProg) && *m_pProg) m_pProg++;
		}
		else 
		{
			m_pProg--;
			break;
		}
		goto BACK;
	}
	// ?????? ??
	if(*m_pProg=='\0') 
	{
		tok = FINISHED;
		tokenType = DELIMITER; 
		goto EXIT;
	}
	// Comma ?????? ???????????
	if( bComma || m_bComma )
	{
		// ?????? ???????? ??, ???? ???? ?????? ???? ?????? ??????.
		// ???? ?????? ?????? ?????? pszTemp?? NUMBER???? ????????.
		if(*m_pProg=='"') 
		{
			m_pProg++;
			while(*m_pProg!='"' && *m_pProg!='\r' && *m_pProg!='\0') { if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
			if(*m_pProg!='"') goto REJECT;
			m_pProg++; 
			tokenType = STRING; 
		}
		else
		{
			while(*m_pProg!=',' && *m_pProg!='\r' && *m_pProg!='\0') 
				{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
		}
		if( *m_pProg == ',' || *m_pProg == '\r')
			m_pProg++; // skim comma
		// white space?? ????
		if( pszTemp != token )
		{
			while(pszTemp>m_mszToken && iswhite(pszTemp[-1])) --pszTemp;
			*pszTemp=0;
			if( isdigit( token[0] ) )
				tokenType = NUMBER;
			if(token[0]=='0' && token[1]=='x') 
				tokenType = HEX;
		}
		goto EXIT;
	}
	if(strchr("!<>=",*m_pProg)) 
	{ // is or might be a relation operator
		switch(*m_pProg) 
		{
			case '=':
				if(*(m_pProg+1)=='=') 
				{
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					m_nDoubleOps = EQ;
				}
				break;
			case '!':
				if(*(m_pProg+1)=='=') 
				{
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					m_nDoubleOps = NE;
				}
				else 
				{
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					m_nDoubleOps = NT;
				}
				break;
			case '<':
				if(*(m_pProg+1)=='=') 
				{
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					m_nDoubleOps = LE;
				}
				else 
				{
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					m_nDoubleOps = LT;
				}
				break;
			case '>':
				if(*(m_pProg+1)=='=') 
				{
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					m_nDoubleOps = GE;
				}
				else 
				{
					{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
					m_nDoubleOps = GT;
				}
				break;
		}
		if(*token) { tokenType = DELIMITER; goto EXIT; }
	}
	// delimiter
	if(*m_pProg == '&' && *(m_pProg+1) == '&') 
	{
		*pszTemp = *(pszTemp+1) = '&';
		pszTemp+=2; m_pProg+=2; tokenType = DELIMITER; goto EXIT; 
	}
	if(*m_pProg == '|' && *(m_pProg+1) == '|') 
	{
		*pszTemp = *(pszTemp+1) = '|';
		pszTemp+=2; m_pProg+=2; tokenType = DELIMITER; goto EXIT; 
	}
	if( strchr( "+-*^/%=;(),':{}.", *m_pProg ) )  
	{
		*pszTemp = *m_pProg; m_pProg++;
		pszTemp++;	tokenType = DELIMITER; goto EXIT;
	}
	// ?????? 
	if(*m_pProg=='"')
	{
		++m_pProg;
		while(*m_pProg!='"' && *m_pProg!='\r' && *m_pProg!=0)
		{
			if(!CopyScannerUnit(m_pProg,pszTemp,m_mszToken+MAX_TOKENSTR-1,true)) goto REJECT;
		}
		if(*m_pProg!='"') goto REJECT;
		++m_pProg; tokenType=STRING; goto EXIT;
	}
	// hex
	if( *m_pProg=='0' && *(m_pProg + 1 )=='x' ) 
	{
		m_pProg+=2;
		while(!isdelim(*m_pProg)) { if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
//		if(*m_pProg=='\r'||*m_pProg=='\0') SntxErr(SYNTAX);
		//m_pProg++; 
		tokenType = HEX; goto EXIT;
	}
	// ????
#if !defined(_MULTI_LANGUAGE_)
	if( isdigit( *m_pProg ) && !IsDBCSLeadByte( *m_pProg ) ) //???? ?????????? ???????? ?? ?????? ???? ?????? ?????????
#else //_MULTI_LANGUAGE_
	if( isdigit( *m_pProg ) && !IsMultiByte( m_pProg ) ) //???? ?????????? ???????? ?? ?????? ???? ?????? ?????????
#endif //_MULTI_LANGUAGE_
	{
		while( !isdelim( *m_pProg ) ) { if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
		tokenType = NUMBER; goto EXIT;
	}
	// ?????? ????
#if !defined(_MULTI_LANGUAGE_)
	if( isalpha( *m_pProg ) || IsDBCSLeadByte( *m_pProg ) || *m_pProg == '#' || *m_pProg == '_' || *m_pProg == '@' || *m_pProg=='$' || *m_pProg == '?' ) 
#else //_MULTI_LANGUAGE_
	if( isalpha( *m_pProg ) || IsMultiByte( m_pProg ) || *m_pProg == '#' || *m_pProg == '_' || *m_pProg == '@' || *m_pProg=='$' || *m_pProg == '?' ) 
	//if( isalpha( *m_pProg ) || IsMultiByte( m_pProg ) || *m_pProg >= 0x80 ) || *m_pProg == '#' || *m_pProg == '_' || *m_pProg == '@' || *m_pProg=='$' || *m_pProg == '?' ) 
#endif //_MULTI_LANGUAGE_
	{
		while( !isdelim( *m_pProg ) ) 
		{
if(!CopyScannerUnit(m_pProg,pszTemp,m_mszToken+MAX_TOKENSTR-1,false)) goto REJECT;
		}
	}
	else
		{ if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
	tokenType = TEMP;
EXIT:
	*pszTemp = '\0';
	Token = token; 
	return tokenType;
REJECT:
	return RejectToken();
}

int CScanner::GetToken_Wide( BOOL bComma )
{
	if(!m_pProg||m_bTokenFailed) return RejectToken();
	wchar_t* pProg = (wchar_t*)m_pProg;
	wchar_t* pszTemp = m_wszToken; *pszTemp = '\0';
	tokenType = TEMP; tok = NONE_;
	m_nDoubleOps = 0;
BACK:
	// white space?? ????
	if( 0 ) //bComma || m_bComma )
	{
		if( *pProg != '\r' && *pProg != '\0') 
		{
			while( iswhite( *pProg ) && *pProg ) 
				pProg++;
		}
		else
		{
			int a = 0;
			a++;	// leftover breakpoint anchor
		}
	}
	else
	while( iswhite( *pProg ) && *pProg ) 
		pProg++;

	while(*pProg=='/') // ?????? ????
	{
		pProg++;
		if(*pProg=='/') 
		{ 
			pProg++;
			while(*pProg!='\r'&&*pProg!='\0') pProg++;
			if(*pProg=='\r') { ++pProg; if(*pProg=='\n') ++pProg; }
		}
		else
		if(*pProg=='*') 
		{
			pProg++;
			do 
			{
				while(*pProg!='*'&&*pProg!='\0') pProg++;
				// ?????? ?????????
				if(*pProg=='\0') 
				{
					m_pProg=(char*)pProg; return RejectToken();
				}
				pProg++;
			} while(*pProg!='/');
			pProg++;
			while(iswhite(*pProg) && *pProg) pProg++;
		}
		else 
		{
			pProg--;
			break;
		}
		goto BACK;
	}
	// ?????? ??
	if(*pProg=='\0') 
	{
		tok = FINISHED;
		tokenType = DELIMITER; 
		goto EXIT;
	}
	// Comma ?????? ???????????
	if( bComma || m_bComma )
	{
		// ?????? ???????? ??, ???? ???? ?????? ???? ?????? ??????.
		// ???? ?????? ?????? ?????? pszTemp?? NUMBER???? ????????.
		if(*pProg=='"') 
		{
			pProg++;
			while(*pProg!='"' && *pProg!='\r' && *pProg!='\0') { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
			if(*pProg!='"') goto REJECT;
			pProg++; 
			tokenType = STRING; 
		}
		else
		{
			while(*pProg!=',' && *pProg!='\r' && *pProg!='\0') 
				{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
		}
		if( *pProg == ',' || *pProg == '\r')
			pProg++; // skim comma
		// white space?? ????
		if( pszTemp != m_wszToken )
		{
			while(pszTemp>m_wszToken && iswhite(pszTemp[-1])) --pszTemp;
			*pszTemp=0;
			if( isdigit( m_wszToken[0] ) )
				tokenType = NUMBER;
			if(m_wszToken[0]=='0' && m_wszToken[1]=='x') 
				tokenType = HEX;
		}
		goto EXIT;
	}
	if(strchr("!<>=",*pProg)) 
	{ // is or might be a relation operator
		switch(*pProg) 
		{
			case '=':
				if(*(pProg+1)=='=') 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = EQ;
				}
				break;
			case '!':
				if(*(pProg+1)=='=') 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = NE;
				}
				else 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = NT;
				}
				break;
			case '<':
				if(*(pProg+1)=='=') 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = LE;
				}
				else 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = LT;
				}
				break;
			case '>':
				if(*(pProg+1)=='=') 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = GE;
				}
				else 
				{
					{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
					m_nDoubleOps = GT;
				}
				break;
		}
		if(m_wszToken[0]) { tokenType = DELIMITER; goto EXIT; }
	}
	// delimiter
	if(*pProg == '&' && *(pProg+1) == '&') 
	{
		*pszTemp = *(pszTemp+1) = '&';
		pszTemp+=2; pProg+=2; tokenType = DELIMITER; goto EXIT; 
	}
	if(*pProg == '|' && *(pProg+1) == '|') 
	{
		*pszTemp = *(pszTemp+1) = '|';
		pszTemp+=2; pProg+=2; tokenType = DELIMITER; goto EXIT; 
	}
	if( strchr( "+-*^/%=;(),':{}.", *pProg ) )  
	{
		*pszTemp = *pProg; pProg++;
		pszTemp++;	tokenType = DELIMITER; goto EXIT;
	}
	// ??????
	if(*pProg=='"')
	{
		++pProg;
		while(*pProg!='"' && *pProg!='\r' && *pProg!=0)
		{
			if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT;
			*pszTemp++=*pProg++;
		}
		if(*pProg!='"') goto REJECT;
		++pProg; tokenType=STRING; goto EXIT;
	}
	// hex
	if( *pProg=='0' && *(pProg + 1 )=='x' ) 
	{
		pProg+=2;
		while(!isdelim(*pProg)) { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
//		if(*pProg=='\r'||*pProg=='\0') SntxErr(SYNTAX);
		//pProg++; 
		tokenType = HEX; goto EXIT;
	}
	// ????
	if( isdigit( *pProg ) && !IsDBCSLeadByte( *pProg ) ) //???? ?????????? ???????? ?? ?????? ???? ?????? ?????????
	{
		while( !isdelim( *pProg ) ) { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
		tokenType = NUMBER; goto EXIT;
	}
	// ?????? ????
	if( isalpha( *pProg ) || IsDBCSLeadByte( *pProg ) || *pProg == '#' || *pProg == '_' || *pProg == '@' || *pProg=='$' || *pProg == '?' ) 
	{
		while(!isdelim(*pProg)) { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
	}
	else
		{ if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
	tokenType = TEMP;
EXIT:
	m_pProg = (char*)pProg;
	*pszTemp = '\0';
	Token = m_wszToken; 
if(!ConvertScannerToken(m_wszToken,m_mszToken,sizeof(m_mszToken))) return RejectToken();
	return tokenType;
REJECT:
	m_pProg=(char*)pProg;
	return RejectToken();
}

static BOOL ParseScannerHex(const char* text,DWORD& value,BOOL comma)
{
	if(!text||!*text) return FALSE;
	// Comma fields retain the 0x prefix; ordinary hex tokens omit it.
	if(comma && text[0]=='0' && text[1]=='x') text+=2; // A resolved script macro is already tokenized in ordinary mode.
	if(!*text) return FALSE;
	DWORD result=0;
	for(;*text;++text)
	{
		unsigned digit;
		if(*text>='0' && *text<='9') digit=*text-'0';
		else if(*text>='a' && *text<='f') digit=*text-'a'+10;
		else if(*text>='A' && *text<='F') digit=*text-'A'+10;
		else return FALSE;
		if(result>(0xffffffffUL-digit)/16) return FALSE;
		result=result*16+digit;
	}
	value=result; return TRUE;
}

int CScanner::GetNumber( BOOL bComma )
{
	m_dwDef = 1;
	if( GetToken( bComma ) == HEX )
	{
		DWORD value=0;
		const BOOL valid=ParseScannerHex(token,value,bComma||m_bComma);
		m_dwDef=0;
		if(!valid) { RejectToken(); return 0; }
		return value;
	}
	else
	if(!Token.IsEmpty())
	{
		switch(Token[0])
		{
			case '=': 
				m_dwDef = 0;
				return NULL_ID;
			case '-': 
				if( bComma == FALSE )
				{
					GetToken();	
					m_dwDef = 0;
					return -atoi(Token);
				}
				else
				{
					m_dwDef = 0;
					return atoi(Token);
				}
			case '+':	
				if( bComma == FALSE )
					GetToken();	
		}
		m_dwDef = 0;
		return atoi(Token);
	}
	m_dwDef = 0;
	return 0;
}

FLOAT CScanner::GetFloat( BOOL bComma )
{
	m_dwDef = 1;
	GetToken( bComma );
	if( !Token.IsEmpty() )
	{
		switch( Token[0] )
		{
			case '=': 
				m_dwDef = 0;
				return -1;
			case '-': 
				GetToken(bComma);	
				m_dwDef = 0;
				return (FLOAT)-atof(Token);
			case '+':	
				GetToken(bComma);	
		}
		m_dwDef = 0;
		return (FLOAT)atof(Token);
	}
	m_dwDef = 0;
	return 0.0f;
}


__int64 CScanner::GetInt64( BOOL bComma )
{
	m_dwDef		= 1;
	if( GetToken( bComma ) == HEX )
	{
		/*
		Token.MakeLower();
		DWORDLONG dwlNumber = 0;
		DWORD dwMulCnt = 0;
		CHAR cVal;
		int i = 0;
for( i = Token.GetLength() - 1; i >= 0; i--)
		{
			cVal = Token[ i ];
			if( cVal >= 'a' )
				cVal = ( cVal - 'a' ) + 10;
			else cVal -= '0';
			dwlNumber |= (DWORDLONG) cVal << dwMulCnt;
			dwMulCnt += 4;
		}
		m_dwDef = 0;
		return (DWORD)dwlNumber;
		*/
	}
	else if( !Token.IsEmpty() )
	{
		switch( Token[0] )
		{
			case '=': 
				m_dwDef = 0;
				return NULL_ID;
			case '-': 
				if( bComma == FALSE )
				{
					GetToken();	
					m_dwDef = 0;
					return -_atoi64( Token );
				}
				else
				{
					m_dwDef = 0;
					return _atoi64( Token );
				}
			case '+':	
				if( bComma == FALSE )
					GetToken();	
		}
		m_dwDef = 0;
		return _atoi64( Token );
	}
	m_dwDef = 0;
	return (__int64)0;
}
#include <map>
#include <set>
#include <type_traits>
#include <sstream>
#include <iomanip>
std::map<std::string,std::string> definitions;

#include <memory>
#include <cerrno>
#include <climits>
#define TRACE(...) ((void)0)
struct ScriptBoundaryFailure {};
static void RequireScriptBoundary(bool condition){if(!condition)throw ScriptBoundaryFailure();}
struct Command {char command[64];Toke tok;};
Command table[] = 
{ 
	" "       ,NONE_    ,
	" "       ,ARG     ,
	"int"     ,VAR     , 
	"if"      ,IF      , 
	"else"    ,ELSE    , 
	"for"     ,FOR     , 
	"do"      ,DO      , 
	"while"   ,WHILE   , 
	"break"   ,BREAK   ,
	"switch"  ,SWITCH  , 
	"answer"  ,ANSWER  ,
	"Select"  ,SELECT  ,
	"YesNo"   ,YESNO   ,
	"case"    ,CASE    , 
	"default" ,DEFAULT ,
	"goto"    ,GOTO    , 
	"return"  ,RETURN  , 
	" "       ,EOL     , 
	"#define" ,DEFINE  , 
	"#include",INCLUDE , 
	"enum"	  ,ENUM    , 
	" "       ,FINISHED,
	0         ,END      // ???????? ???? ????
};

const int NUM_FUNC=10,NUM_GLOBAL_VARS=10;
struct FuncType{char name[64];char* loc;};
struct VarType{char varName[64];int varType;int value;};
struct DefinitionMap {
 std::map<std::string,std::unique_ptr<char[]>> entries;
 BOOL Lookup(LPCTSTR key,void*& value)const{auto i=entries.find(key);if(i==entries.end())return FALSE;value=i->second.get();return TRUE;}
 void SetAt(LPCTSTR key,void* value){entries[std::string(key)].reset((char*)value);}
 void Free(){entries.clear();}
};
#ifdef __CLIENT
const int AUTH_GAMEMASTER=1;
struct PlayerFixture {bool IsAuthHigher(int){throw std::runtime_error("unexpected compiler auth branch");}};
PlayerFixture stubPlayer;PlayerFixture* g_pPlayer=&stubPlayer;
#endif

class CScript: public CScanner {
public:
 enum { INTERPRITER, COMPILER };
 int process=INTERPRITER;
 char* m_pOldProg=nullptr;char* m_pDefineBuff=nullptr;BOOL m_bOldWideChar=FALSE;CString m_strDefine;
 int cmd=0,funcIndex=0,gVarIndex=0;FuncType funcTable[NUM_FUNC]{};VarType globalVars[NUM_GLOBAL_VARS]{};
 static DefinitionMap m_globalDef,m_localDef;
 int GetTkn(BOOL bComma=FALSE);
 int GetToken(BOOL bComma=FALSE) override;
 BOOL IsInterpriterMode(){return process==INTERPRITER;}
 BOOL LookupDefine(LPCTSTR key,void*& data);
 char LookUp(char*);
 int InternalFunc(char*){return -1;} BOOL FindFunc(char*){return FALSE;}
 void SntxErr(CString str,int){throw std::runtime_error((const char*)str);}
 BOOL HasTokenError()const{return m_bTokenFailed;}
 BOOL Load(LPCTSTR path,BOOL multi=TRUE){process=INTERPRITER;return CScanner::Load(path,multi);}
 __int64 GetExpInteger(BOOL comma=FALSE){return GetInt64(comma);}
 BOOL PreScan(BOOL local,unsigned depth=0);
 void ExecDefine(BOOL local);
 void DeclGlobal();
};
DefinitionMap CScript::m_globalDef,CScript::m_localDef;

BOOL CScanner::Load(LPCTSTR path,BOOL multi){
 if(!path||strlen(path)>=sizeof(m_szFileName))return FALSE;
 CFileIO f(path);strcpy_s(m_szFileName,path);return Read(&f,multi);
}
void CScanner::PutBack()
{ 
	if( m_bWideChar )
	{
		for( WORD *t = (WORD *)m_wszToken; *t; t++ ) 
			m_pProg-=2;
		if( tokenType == STRING ) // ?????? ???? 
			m_pProg-=4;
	}
	else
	{
		for( CHAR *t = m_mszToken; *t; t++ ) 
			m_pProg--;
		if( tokenType == STRING ) // ?????? ???? 
			m_pProg-=2;
	}
}
char CScript::LookUp(char *s)
{
	if(!process) // ?????????? 
	{
		int i = 0;
for( i = 0; *table[i].command; i++)
			if(!strcmp(table[i].command,s)) 
				return cmd = table[i].tok;
	}
	else // ??????
	if(s[0]=='@') 
		return table[atoi(&s[1])].tok;
	return 0; 
}
BOOL CScript::PreScan( BOOL bLocalDef, unsigned depth )
{
	if(!m_pBuf || !m_pProg || depth>=32) return FALSE;
	try {
	char* p, temp[32], fileName[32];
	int eNum, brace = 0; // when 0, this var tells us that currnt source
                                  // position is outside of any function 
	funcIndex = 0;

	//m_globalDef.AddDefineMap(lpDefineFileName,nDefGlobal);
	p = m_pProg;

	GetTkn();
	if(!strcmp(token,"#"))
	{
		process = COMPILER;
		// ???? ??????. ???? ?????? ?????????? ???????? ?????? ???????? 
		// define?? ???????? ???? ?????? ????????. ?????? ?????? define ?????? ???? ????????.
		// ?????? ????, ???????? ???????? ????????????, ?????? ???????????? ???? ?????? 
		// ?????????? ?? ?? ????????, ?????? ?????????? ???????? ?????????????? ?????? ??????
		// ???????? ?????? ?????? ?????? ?? ????, ?????? ?????? ?????? ????????,
		// ?????????????? ?????? ???????? ?????? ?????? ?????? ???? ?? ???? ??????
		// ?????????? ???????? ??????.
#ifdef __CLIENT		
		// ???? ???????? define?? ???????? ??????. ?????? ???? ???? ???? ?????? ???????? ????.
		if( !g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			m_globalDef.Free();
#endif
	}
	else 
	{
		process = INTERPRITER;
		m_pProg = p;
	}
	do 
	{
		while(brace) 
		{ /* bypass code inside functions */
			return !HasTokenError(); // preserve legacy first-function-body stop
			if(*m_pProg=='{')	brace++; else
			if(*m_pProg=='}')	brace--;
			m_pProg++;
		}
		GetTkn();

		if(tok==DEFINE) 
			ExecDefine( bLocalDef );
		else
		if(tok==ENUM) 
		{
		eNum = 0; GetTkn(); RequireScriptBoundary(*token=='{');
		GetTkn();
		while(*token!='}')
		{
			RequireScriptBoundary(tok!=FINISHED && tokenType==IDENTIFIER);
			CString name=Token;
			GetTkn();
			if(*token=='=')
			{
				GetTkn(); RequireScriptBoundary(tok!=FINISHED);
				char* end=NULL; errno=0; long value=strtol(token,&end,10);
				RequireScriptBoundary(end!=token && errno!=ERANGE && value>=INT_MIN && value<=INT_MAX);
				eNum=(int)value; GetTkn();
			}
			RequireScriptBoundary(*token==',' || *token=='}');
			void* existing=NULL;
			if(!LookupDefine(name,(void*&)existing))
			{
				char* value=new char[16]; _itoa_s(eNum,value,16,10);
				if(bLocalDef) m_localDef.SetAt(name,value); else m_globalDef.SetAt(name,value);
			}
			if(*token=='}') break;
			GetTkn();
			if(*token!='}') { RequireScriptBoundary(eNum<INT_MAX); ++eNum; }
		}
			GetTkn(); // ;
		}
		else
		if(tok==INCLUDE) 
		{
			GetTkn(); //
		RequireScriptBoundary(tok!=FINISHED && *token && strlen(token)<sizeof(fileName));
		strcpy(fileName,token);
		CHAR* pOldProg=m_pProg; CHAR* pOldBuf=m_pBuf; CHAR* oldMark=m_lpMark;
		int nOldSize=m_nProgSize, oldMode=process, oldFuncIndex=funcIndex;
		BYTE oldMem=m_bMemFlag; BOOL oldWide=m_bWideChar;
		char oldFile[sizeof(m_szFileName)]; memcpy(oldFile,m_szFileName,sizeof(oldFile));
		FuncType oldFuncs[NUM_FUNC]; memcpy(oldFuncs,funcTable,sizeof(oldFuncs));
		m_pProg=m_pBuf=NULL; m_lpMark=NULL;
		BOOL loaded=FALSE;
		try { loaded=CScanner::Load(fileName) && PreScan(TRUE,depth+1); }
		catch(...) { loaded=FALSE; }
		CScanner::Free();
		m_nProgSize=nOldSize; m_pProg=pOldProg; m_pBuf=pOldBuf; m_lpMark=oldMark;
		m_bMemFlag=oldMem; m_bWideChar=oldWide; process=oldMode;
		memcpy(m_szFileName,oldFile,sizeof(oldFile)); funcIndex=oldFuncIndex; memcpy(funcTable,oldFuncs,sizeof(oldFuncs));
		RequireScriptBoundary(loaded!=FALSE);
			tok = 0;
		}
		else 
		if(tok==VAR) 
		{ /* is global var */
			PutBack(); DeclGlobal();
		}
		else
		if(tokenType==IDENTIFIER) 
		{
			RequireScriptBoundary(strlen(token)<sizeof(temp));
			strcpy(temp,token);	GetTkn();
			if(*token=='(') 
			{ /* must be assume a function */
				RequireScriptBoundary(funcIndex>=0 && funcIndex<NUM_FUNC && strlen(temp)<sizeof(funcTable[0].name));
				funcTable[funcIndex].loc = m_pProg;
				strcpy(funcTable[funcIndex++].name,temp);
				while(*m_pProg && *m_pProg!=')') 
					m_pProg++;	
				RequireScriptBoundary(*m_pProg==')');
				m_pProg++;
				/* m_pProg points to opening cyrly brace of function */
			}
			else PutBack();
		}
		else if(*token=='{') brace++;
	} while(tok!=FINISHED);
	RequireScriptBoundary(!HasTokenError());
	m_pProg = p; return TRUE;
	} catch(const ScriptBoundaryFailure&) { funcIndex=0; return FALSE; }
}
void CScript::ExecDefine( BOOL bLocalDef )
{
	GetTkn();
	char* pData2;
	if(LookupDefine(Token,(void*&)pData2) == TRUE)
	{
		TRACE("Define ???? ???? ???? : %s\n",Token);
		return;
	}
	char* tmp = token; 
	int c = 0;
	CHAR* pProg = (CHAR*) m_pProg;
	while( *pProg !='\r' && *pProg != '\0' ) 
	{
		RequireScriptBoundary(c<MAX_TOKENSTR-1);
		*tmp++ = *pProg++;
		c++;
	}
	*tmp = '\0';
	char* pData = new char[ c + 1 ];
	strcpy( pData, token );
	if( bLocalDef )
		m_localDef.SetAt( Token, pData );
	else
		m_globalDef.SetAt( Token, pData );
}
BOOL CScript::LookupDefine( LPCTSTR lpszString, void*& rValue )
{
	if( m_globalDef.Lookup( lpszString, (void*&)rValue ) == TRUE )	
		return TRUE;
	return m_localDef.Lookup( lpszString, (void*&)rValue );
}
void CScript::DeclGlobal()
{
	GetToken(); const int type=tok;
	do {
		RequireScriptBoundary(gVarIndex>=0 && gVarIndex<NUM_GLOBAL_VARS);
		GetToken(); RequireScriptBoundary(tokenType==IDENTIFIER && strlen(token)<sizeof(globalVars[0].varName));
		globalVars[gVarIndex].varType=type; globalVars[gVarIndex].value=0;
		strcpy(globalVars[gVarIndex].varName,token); ++gVarIndex;
		GetToken();
	} while(*token==',');
	RequireScriptBoundary(*token==';');
}

int CScript::GetTkn( BOOL bComma )
{
	CScanner::GetToken( bComma ); cmd = 0;

	if( tokenType == DELIMITER ) 
	{
		if( *token == '{' || *token == '}' ) // ???? ????
			tokenType = BLOCK;
	}
	else
	if( tokenType == TEMP ) 
	{
		if( tok = LookUp( token ) ) 
			tokenType = KEYWORD;
		else 
			tokenType = IDENTIFIER;
	}
	return tokenType;
}
int CScript::GetToken( BOOL bComma )
{
	if( m_pOldProg == NULL )
		m_strDefine = "";

	GetTkn( bComma );
	if( tokenType == IDENTIFIER ) 
	{
		// ?????????? ?????????? ???? 
		if( IsInterpriterMode() )
		{
			char* pData = NULL;
			if( LookupDefine( token, (void*&)pData ) )//||  m_localDef.Lookup( token, (void*&)pData ) )
			{
				m_strDefine = token;
				m_pOldProg = m_pProg; 
				m_pProg = pData;
				m_pDefineBuff = pData;
				m_bOldWideChar = m_bWideChar;
				m_bWideChar = FALSE;
				tokenType = GetToken();
				// GetToken?????? ???? define ???? ???? ???????? ?????? ??????.
				// ?????? ?? ???? ?? ???????? ?????? m_pProg?? ???? ?????????? ???? ?? ?????? ????.
				//m_pProg = m_pOldProg; m_pOldProg = 0;
			}
			else
			{
				if( m_dwDef == 1 )
				{
					// lookup?? ???? ???? ?????? ???? ???? ?????? ???? ????.
					if( *token != '\0' && *token != '=' && *token != '-' && *token != '+' ) // ???????? ??????. =?? -1?? ???????? ???? ?????????? ?????? ????.
					{
						CString string;
						string.Format( "%s Not Found.", token );
						//AfxMessageBox( string );
						//SetMark();
						SntxErr( string, 0 );
						//GoMark();
					}
				}
				else
				if( m_dwDef == 2 )
				{
					// ???????? ??????, ?????????? ??????, ?????????? ???????? ?????? ?????
					if( !( tok = LookUp( token ) ) && InternalFunc( token ) == -1 && FindFunc( token ) == FALSE && *token != '#' )
					{
						CString string;
						string.Format( "%s Not Found.", token );
						//AfxMessageBox( string );
						SntxErr( string, 0 );
					}
				}
			}
		}
		else
		{
			//SntxErr( token, 0 );
		}
	}
	else
	if( tok == FINISHED && m_pOldProg ) 
	{
		m_pProg = m_pOldProg; 
		m_pOldProg = 0;
		m_bWideChar = m_bOldWideChar;
		return GetToken( bComma );
	}
	return tokenType;
}
namespace SAI79 { enum ePropType { NO_PROP = 0, FIRE, WATER, ELECTRICITY, WIND, EARTH, END_PROP }; }
struct RANDOM_ITEM{};struct CDropItemGenerator{};struct CQuestItemGenerator{};struct CDropKindGenerator{};
typedef	__int64	EXPINTEGER;
struct ObjProp

{

	DWORD	dwID;		

	TCHAR	szName[64];	

	TCHAR	szNameEn[32];		

	DWORD	dwType; 

	DWORD	dwAI;		

	DWORD	dwHP;

};
struct CtrlProp : ObjProp

{

	DWORD   dwCtrlKind1;

	DWORD   dwCtrlKind2;



	DWORD   dwCtrlKind3;



	DWORD   dwSfxCtrl;

	DWORD   dwSndDamage;

	TCHAR	szCommand [128];

};
struct ItemProp : CtrlProp

{

	DWORD	dwMotion;		

	DWORD	dwNum;	

	DWORD	dwPackMax;	

	DWORD	dwItemKind1;	

	DWORD	dwItemKind2;	

	DWORD	dwItemKind3;	

	DWORD	dwItemJob;	

	BOOL	bPermanence;	

	DWORD	dwUseable;	

	DWORD	dwItemSex;	

	DWORD	dwWeight;		

	DWORD	dwCost;	

	DWORD	dwCash;	

	DWORD	dwEndurance;	

	DWORD	dwRepairNumber;	

	BOOL	bRepairUnable;	

	BOOL	bJammed;	

	int		nLog;	

	int		nAbrasion;	

	int		nHardness;	

	DWORD	dwHanded;		

	DWORD	dwHeelH;	

	DWORD	dwParts;	

	DWORD	dwPartsub;	

	DWORD	bPartsFile;	

	DWORD	dwExclusive;	

	DWORD	dwBasePartsIgnore;

	DWORD	dwItemLV;		

	DWORD	dwAddLV;	

	DWORD	dwItemRare;	

	DWORD   dwShopAble;



	DWORD	dwSpeedPenalty;	

	DWORD	dwLinkKindBullet;	

	DWORD	dwLinkKind;	

	DWORD	dwAbilityMin;		

	DWORD	dwAbilityMax;		

	BOOL	bCharged;		

	



	DWORD	dwSetItem;			



	



	SAI79::ePropType	eItemType;

	short				wItemEatk;	



	



	DWORD   dwParry;				

	DWORD   dwAtkRating;			

	DWORD   dwblockRating;			



	

	int		nAddSkillMin;		

	int		nAddSkillMax;		



	DWORD	dwAtkStyle;	

	DWORD	dwAtkType;	

	DWORD	dwWeaponType;		

	DWORD	dwItemAtkOrder1;	

	DWORD	dwItemAtkOrder2;	

	DWORD	dwItemAtkOrder3;	

	DWORD	dwItemAtkOrder4;	

	DWORD	dwItemMotion1;	

	DWORD	dwItemMotion2;	

	DWORD	dwItemMotion3;	

	DWORD	dwItemMotion4;	

    DWORD	tmContinuousPain;	

	int		nShellQuantity;	

	DWORD	dwRecoil;		

	DWORD	dwCaliber;	

	DWORD	dwBarrageRate;	

	DWORD	dwLoadingTime;	

	LONG	nAdjHitRate;	

	LONG	nAdjSpellRate;	



	FLOAT	fAttackSpeed;	







	DWORD	dwDmgShift;	





	DWORD	dwAttackRange;	









	int		nProbability;	







	

	DWORD	dwDestParam[2];		

	LONG	nAdjParamVal[2];	

	DWORD	dwChgParamVal[2];	



	int		nDestData1[3];		

	DWORD	dwActiveSkill;		

	DWORD	dwActiveSkillLv;

	DWORD	dwActiveSkillRate;	



	DWORD	dwReqJob;

	DWORD	dwReqStr;		

	DWORD	dwReqSta;		

	DWORD	dwReqDex;		

	DWORD	dwReqInt;		

	DWORD	dwReqMp;	

	DWORD	dwReqFp;	

	DWORD	dwReqJobLV;

	DWORD	dwReqDisLV;





	DWORD   dwReSkill1;

	DWORD   dwReSkillLevel1;

	DWORD   dwReSkill2;

	DWORD   dwReSkillLevel2;

	DWORD   dwBaseSkill;





	DWORD	dwSkillReadyType;

	DWORD	dwSkillReady;		

	DWORD	_dwSkillRange;		

	DWORD	dwSfxElemental;

	DWORD	dwSfxObj;	

	DWORD	dwSfxObj2;	



	DWORD	dwSfxObj3;	





	DWORD	dwSfxObj4;	





	DWORD	dwSfxObj5;	



	DWORD	dwUseMotion;	

	DWORD	dwCircleTime;		

	DWORD	dwSkillTime;	

	DWORD	dwExeChance;



	DWORD	dwExeTarget;



	DWORD	dwUseChance;

	DWORD	dwSpellRegion;	

	DWORD	dwSpellType;	

	

	DWORD   dwReferStat1;

	DWORD   dwReferStat2;

	DWORD   dwReferTarget1;

	DWORD   dwReferTarget2;

	DWORD   dwReferValue1;

	DWORD   dwReferValue2;



	DWORD	dwSkillType;	

	DWORD	dwItemResistMagic;	

	



	int		nItemResistElecricity;

	int		nItemResistDark;

	int		nItemResistFire;

	int		nItemResistWind;

	int		nItemResistWater;

	int		nItemResistEarth;



	BOOL	bAmplification;	

	BOOL	bFusion;	

	LONG	nEvildoing;	

	BOOL	bGrow;	

	BOOL	bCraft;	

	DWORD	dwExpertLV;	

	DWORD	dwExpertMax;	

	DWORD	dwSubDefine;

	DWORD	dwExp;	

	DWORD	LVRatio;	

	DWORD	dwComboStyle;

	DWORD	dwComboSkillTime;

	DWORD	dwCardType;	

	FLOAT	fFlightSpeed;	

	FLOAT	fFlightLRAngle;	

	FLOAT	fFlightTBAngle;	

	DWORD	dwFlightLimit;	

	DWORD	dwFFuelReMax;   

	DWORD	dwFFuelSp;      

	DWORD	dwAFuelReMax;   

	DWORD   dwFuelRe;    





	DWORD	dwLimitJob1;	

	DWORD	dwLimitLevel1;	

	DWORD	dwLimitJob2;	

	DWORD	dwLimitLevel2;	

	int		nReflect;		

	TCHAR	szCommand[128];	 



	DWORD	dwSndAttack1;		

	DWORD	dwSndAttack2;		

	DWORD	dwSndAttack3;		

	DWORD	dwSndAttack4;		

	DWORD	dwSndDefense;		

	DWORD	dwSndHit    ;		

	DWORD	dwSndDamage ;	

	DWORD   dwSndClang  ;	























    TCHAR	szIcon[64];	





	DWORD dwQuestId;

	TCHAR szTextFileName[ 64 ];





	DWORD	GetCoolTime()  { return dwSkillReady; }



};
struct MoverProp : CtrlProp

{

	DWORD	dwStr;	

	DWORD	dwSta;	

	DWORD	dwDex;	

	DWORD	dwInt;	



	DWORD	dwHR;

	DWORD   dwER;



	DWORD	dwRace;		

	DWORD	dwBelligerence;		

	DWORD	dwGender;	

	DWORD	dwLevel;	

	DWORD	dwFlightLevel;	

	DWORD	dwSize;		

	DWORD   dwClass;

	BOOL	bIfParts;	

	int		nChaotic;	



	DWORD	dwUseable;	







	DWORD	dwActionRadius;		

	DWORD	dwAtkMin;	

	DWORD	dwAtkMax;	

	DWORD	dwAtk1;

	DWORD	dwAtk2;

	DWORD	dwAtk3;

	DWORD	dwAtk4;		

	DWORD	dwVerticalRate;		

	DWORD	dwDiagonalRate;		

	DWORD	dwThrustRate;	



	DWORD	dwChestRate;

	DWORD	dwHeadRate;  

	DWORD	dwArmRate;

	DWORD	dwLegRate;



	DWORD	dwAttackSpeed;	

	DWORD	dwReAttackDelay;

	DWORD	dwAddHp;		



	DWORD	dwAddMp;		



	DWORD	dwNaturalArmor;	

	int		nAbrasion;	

	int		nHardness;	

	DWORD	dwAdjAtkDelay;	





	SAI79::ePropType	eElementType;

	short				wElementAtk;		







	DWORD	dwHideLevel;	

	FLOAT	fSpeed;	

	DWORD	dwShelter;	

	DWORD	dwFlying;	

	DWORD	dwJumpIng;	

	DWORD	dwAirJump;	

	DWORD	bTaming;	

	DWORD	dwResisMgic;	



	



	int		nResistElecricity;

	int		nResistDark;

	int		nResistFire;

	int		nResistWind;

	int		nResistWater;

	int		nResistEarth;

	

	DWORD	dwCash;		

	DWORD	dwSourceMaterial;	

	DWORD	dwMaterialAmount;	

	DWORD	dwCohesion;	

	DWORD	dwHoldingTime;	

	DWORD	dwCorrectionValue;	

	EXPINTEGER	nExpValue;

	int		nFxpValue;		

	DWORD	nBodyState;		

	DWORD	dwAddAbility;	

	DWORD	bKillable;	



	DWORD	dwVirtItem[3];

	DWORD	bVirtType[3]; 



	

	

	

	



	DWORD   dwSndAtk1  ;

	DWORD   dwSndAtk2  ;

	DWORD   dwSndDie1  ;

	DWORD   dwSndDie2  ;

	DWORD   dwSndDmg1  ;

	DWORD   dwSndDmg2  ;

	DWORD   dwSndDmg3  ;

	DWORD   dwSndIdle1 ;

	DWORD   dwSndIdle2 ;



	























	

	short   m_nEvasionHP;

	short	m_nEvasionSec;



	short   m_nRunawayHP          ; 













	short   m_nCallHelperMax       ; 

	short   m_nCallHP              ; 

	short   m_nCallHelperIdx  [ 5 ]; 

	short   m_nCallHelperNum  [ 5 ]; 

	short   m_bCallHelperParty[ 5 ]; 



	

	

	

	

	

	short   m_dwAttackMoveDelay;

	short   m_dwRunawayDelay;

	short   m_bPartyAttack;

	short   m_nHelperNum;





	int		m_nScanJob;		

	

	int		m_nHPCond;		

	int		m_nLvCond;		

	int		m_nRecvCondMe;	

	int		m_nRecvCondHow;	

	int		m_nRecvCondMP;	

	BYTE	m_bMeleeAttack;	

	BYTE	m_bRecvCondWho;	

	BYTE	m_bRecvCond;	

	BYTE	m_bHelpWho;		

	BYTE	m_bRangeAttack[ 16 ];		

	int		m_nSummProb;	

	int		m_nSummNum;		

	int		m_nSummID;		

	int		m_nHelpRangeMul;	

	DWORD	m_tmUnitHelp;			

	int		m_nBerserkHP;		

	float	m_fBerserkDmgMul;	

	int		m_nLoot;			

	int		m_nLootProb;		



	DWORD   m_dwScanQuestId; 

	DWORD   m_dwScanItemIdx; 



	



	int		m_nScanChao;		



	







	float	m_fHitPoint_Rate;		

	float	m_fAttackPower_Rate;	

	float	m_fDefence_Rate;		

	float	m_fExp_Rate;			

	float	m_fItemDrop_Rate;		

	float	m_fPenya_Rate;			

	BOOL	m_bRate;





	

	short	m_nAttackItemNear;

	short	m_nAttackItemFar;

	short	m_nAttackItem1;

	short	m_nAttackItem2;

	short	m_nAttackItem3;

	short	m_nAttackItem4;



	short	m_nAttackItemSec;

	short	m_nMagicReflection;

	short	m_nImmortality;

	BOOL 	m_bBlow;

	short	m_nChangeTargetRand;



	short   m_nAttackFirstRange;

	RANDOM_ITEM		m_randomItem  ;

	CDropItemGenerator	m_DropItemGenerator;

	CQuestItemGenerator		m_QuestItemGenerator;

	CDropKindGenerator	m_DropKindGenerator;

};
struct AddSkillProp

{

	DWORD	dwID;				

	DWORD	dwName;				

	DWORD	dwSkillLvl;			

	DWORD	dwAbilityMin;		

	DWORD	dwAbilityMax;	

	DWORD	dwAttackSpeed;		

	DWORD	dwDmgShift;			



	DWORD	nProbability;		







	DWORD	dwTaunt;			

	DWORD	dwDestParam[2];		

	DWORD	nAdjParamVal[2];	

	DWORD	dwChgParamVal[2];		



	int		nDestData1[3];		





	DWORD	dwActiveSkill;		

	DWORD	dwActiveSkillRate;	



	int		nReqMp;				

	int		nReqFp;				

	DWORD	dwSkillReady;		



	DWORD	dwSkillRange;		

	DWORD	dwCircleTime;		

	DWORD   dwPainTime;         

	DWORD	dwSkillTime;		



	int		nSkillCount;		







	DWORD   dwSkillExp;         





	DWORD	dwExp;				

	DWORD	dwComboSkillTime;	

	AddSkillProp()

	{

		dwID = dwName = 0;



		nProbability = 0;







		dwSkillLvl = dwAbilityMin = dwAbilityMax = dwAttackSpeed = dwDmgShift = dwTaunt = 0;

		dwDestParam[0] = dwDestParam[1] = nAdjParamVal[0] = nAdjParamVal[1] = dwChgParamVal[0] = dwChgParamVal[1] = 0;

		nReqMp = nReqFp = dwSkillReady = 0;

		dwCircleTime = dwSkillTime = dwExp = dwComboSkillTime = 0;

	}

};
void check(bool b,const char*m){if(!b)throw std::runtime_error(m);}
template<size_t N> void checked_copy(char(&dest)[N],const char*s){check(strlen(s)<N,"string destination capacity exceeded");memcpy(dest,s,strlen(s)+1);}
void Message(const char*,...){}
void Error(const char*,...){throw std::runtime_error("loader Error");}

#include <cassert>
#define ASSERT(x) do{if(!(x))throw std::runtime_error("legacy map assertion");}while(0)
#define SAFE_DELETE_ARRAY(p) do{delete[] (p);(p)=nullptr;}while(0)
#define FILEOUT(...) ((void)0)
struct CMclCritSec {
 CRITICAL_SECTION mutex;
 CMclCritSec(){InitializeCriticalSection(&mutex);}
 ~CMclCritSec(){DeleteCriticalSection(&mutex);}
 void Enter(){EnterCriticalSection(&mutex);}
 void Leave(){LeaveCriticalSection(&mutex);}
 CMclCritSec(const CMclCritSec&)=delete;
 CMclCritSec& operator=(const CMclCritSec&)=delete;
};
inline DWORD IDHash( DWORD id, size_t HashSize )
{
	return (((id) + (id>>8) + (id>>16) + (id>>24)) & (HashSize-1));
}
inline BOOL IsPrime( u_long n )
{
	u_long i = 2, j = n;
	while( i < j ) {
		if( n % i == 0 )
			return FALSE;
		j = n / i++;
	}
	return TRUE;
}
#include "C:/Users/jenca/FlyffOriginalV5/Source/Program/_Network/Misc/Include/MyMap.h"
struct NameMap {
 CMyMap2<DWORD> store;
 std::map<std::string,std::vector<DWORD>> inserted;
 NameMap(){store.SetSize(128,128,128);}
 void SetAt(const char* name,DWORD id){
  if(!name||!*name||strlen(name)>=64)throw std::runtime_error("legacy name-map key capacity");
  store.SetAt(name,id);inserted[name].push_back(id);
 }
 std::map<std::string,DWORD> lookup(){
  std::map<std::string,DWORD> result;
  for(const auto& x:inserted){DWORD value=0;if(!store.Lookup(x.first.c_str(),value))throw std::runtime_error("legacy map lookup");
   if(value!=x.second.front())throw std::runtime_error("legacy first-match semantics");result.emplace(x.first,value);}
  return result;
 }
 size_t conflicts() const{size_t n=0;for(const auto& x:inserted)if(std::set<DWORD>(x.second.begin(),x.second.end()).size()>1)++n;return n;}
};

template<typename T> std::string project(const T& p);
template<typename T> struct CFixedArray {
 std::map<int,std::string> values;
 void SetAtGrow(int id,T*p){check(id>0,"invalid published id");check(values.emplace(id,project(*p)).second,"duplicate published id");}
 void Optimize(){}
};
const int MAX_PROPMOVER=1000;
struct CProject {
 int m_nLanguage=1,m_nMoverPropSize=0;
 NameMap m_mapII,m_mapMVI;
 MoverProp m_pPropMover[MAX_PROPMOVER]{};
 CFixedArray<AddSkillProp> m_aPropAddSkill;
 BOOL LoadPropItem(LPCTSTR,CFixedArray<ItemProp>*);
 BOOL LoadPropMover(LPCTSTR);
 BOOL LoadPropAddSkill(LPCTSTR);
};
template<typename T> void emit(std::ostringstream& s,T v){
 if constexpr(std::is_floating_point_v<T>){uint32_t bits=0;static_assert(sizeof(T)==4);memcpy(&bits,&v,4);s<<'\t'<<bits;}
 else if constexpr(std::is_unsigned_v<T>)s<<'\t'<<static_cast<unsigned long long>(v);
 else s<<'\t'<<static_cast<long long>(v);
}
template<> std::string project(const ItemProp& p){std::ostringstream s;s<<p.dwID;emit(s,p.dwNum);emit(s,p.dwPackMax);emit(s,p.dwItemKind1);emit(s,p.dwItemKind2);emit(s,p.dwItemKind3);emit(s,p.dwItemJob);emit(s,p.bPermanence);emit(s,p.dwUseable);emit(s,p.dwItemSex);emit(s,p.dwWeight);emit(s,p.dwCost);emit(s,p.dwCash);emit(s,p.dwEndurance);emit(s,p.dwRepairNumber);emit(s,p.bRepairUnable);emit(s,p.bJammed);emit(s,p.nAbrasion);emit(s,p.nHardness);emit(s,p.dwHanded);emit(s,p.dwHeelH);emit(s,p.dwParts);emit(s,p.dwPartsub);emit(s,p.bPartsFile);emit(s,p.dwExclusive);emit(s,p.dwBasePartsIgnore);emit(s,p.dwItemLV);emit(s,p.dwAddLV);emit(s,p.dwItemRare);emit(s,p.dwShopAble);emit(s,p.nLog);emit(s,p.bCharged);emit(s,p.dwSpeedPenalty);emit(s,p.dwLinkKindBullet);emit(s,p.dwLinkKind);emit(s,p.dwAbilityMin);emit(s,p.dwAbilityMax);emit(s,p.dwSetItem);emit(s,p.eItemType);emit(s,p.wItemEatk);emit(s,p.dwParry);emit(s,p.dwAtkRating);emit(s,p.dwblockRating);emit(s,p.nAddSkillMin);emit(s,p.nAddSkillMax);emit(s,p.dwAtkStyle);emit(s,p.dwAtkType);emit(s,p.dwWeaponType);emit(s,p.dwItemAtkOrder1);emit(s,p.dwItemAtkOrder2);emit(s,p.dwItemAtkOrder3);emit(s,p.dwItemAtkOrder4);emit(s,p.dwItemMotion1);emit(s,p.dwItemMotion2);emit(s,p.dwItemMotion3);emit(s,p.dwItemMotion4);emit(s,p.tmContinuousPain);emit(s,p.nShellQuantity);emit(s,p.dwRecoil);emit(s,p.dwCaliber);emit(s,p.dwBarrageRate);emit(s,p.dwLoadingTime);emit(s,p.nAdjHitRate);emit(s,p.nAdjSpellRate);emit(s,p.fAttackSpeed);emit(s,p.dwDmgShift);emit(s,p.dwAttackRange);emit(s,p.nProbability);emit(s,p.dwDestParam[0]);emit(s,p.dwDestParam[1]);emit(s,p.nAdjParamVal[0]);emit(s,p.nAdjParamVal[1]);emit(s,p.dwChgParamVal[0]);emit(s,p.dwChgParamVal[1]);emit(s,p.nDestData1[0]);emit(s,p.nDestData1[1]);emit(s,p.nDestData1[2]);emit(s,p.dwActiveSkill);emit(s,p.dwActiveSkillLv);emit(s,p.dwActiveSkillRate);emit(s,p.dwReqJob);emit(s,p.dwReqStr);emit(s,p.dwReqSta);emit(s,p.dwReqDex);emit(s,p.dwReqInt);emit(s,p.dwReqMp);emit(s,p.dwReqFp);emit(s,p.dwReqJobLV);emit(s,p.dwReqDisLV);emit(s,p.dwReSkill1);emit(s,p.dwReSkillLevel1);emit(s,p.dwReSkill2);emit(s,p.dwReSkillLevel2);emit(s,p.dwBaseSkill);emit(s,p.dwSkillReadyType);emit(s,p.dwSkillReady);emit(s,p._dwSkillRange);emit(s,p.dwSfxElemental);emit(s,p.dwSfxObj);emit(s,p.dwSfxObj2);emit(s,p.dwSfxObj3);emit(s,p.dwSfxObj4);emit(s,p.dwSfxObj5);emit(s,p.dwUseMotion);emit(s,p.dwCircleTime);emit(s,p.dwSkillTime);emit(s,p.dwExeChance);emit(s,p.dwExeTarget);emit(s,p.dwUseChance);emit(s,p.dwSpellRegion);emit(s,p.dwSpellType);emit(s,p.dwReferStat1);emit(s,p.dwReferStat2);emit(s,p.dwReferTarget1);emit(s,p.dwReferTarget2);emit(s,p.dwReferValue1);emit(s,p.dwReferValue2);emit(s,p.dwSkillType);emit(s,p.dwItemResistMagic);emit(s,p.nItemResistElecricity);emit(s,p.nItemResistFire);emit(s,p.nItemResistWind);emit(s,p.nItemResistWater);emit(s,p.nItemResistEarth);emit(s,p.bAmplification);emit(s,p.bFusion);emit(s,p.nEvildoing);emit(s,p.bGrow);emit(s,p.bCraft);emit(s,p.dwExpertLV);emit(s,p.dwExpertMax);emit(s,p.dwSubDefine);emit(s,p.dwExp);emit(s,p.LVRatio);emit(s,p.dwComboStyle);emit(s,p.dwComboSkillTime);emit(s,p.dwCardType);emit(s,p.fFlightSpeed);emit(s,p.fFlightLRAngle);emit(s,p.fFlightTBAngle);emit(s,p.dwFlightLimit);emit(s,p.dwFFuelReMax);emit(s,p.dwFFuelSp);emit(s,p.dwAFuelReMax);emit(s,p.dwFuelRe);emit(s,p.dwLimitJob1);emit(s,p.dwLimitLevel1);emit(s,p.dwLimitJob2);emit(s,p.dwLimitLevel2);emit(s,p.nReflect);emit(s,p.dwSndAttack1);emit(s,p.dwSndAttack2);emit(s,p.dwSndAttack3);emit(s,p.dwSndAttack4);emit(s,p.dwSndDefense);emit(s,p.dwSndHit);emit(s,p.dwSndDamage);emit(s,p.dwSndClang);emit(s,p.dwQuestId);return s.str();}
template<> std::string project(const MoverProp& p){std::ostringstream s;s<<p.dwID;emit(s,p.dwAI);emit(s,p.dwStr);emit(s,p.dwSta);emit(s,p.dwDex);emit(s,p.dwInt);emit(s,p.dwHR);emit(s,p.dwER);emit(s,p.dwRace);emit(s,p.dwBelligerence);emit(s,p.dwGender);emit(s,p.dwLevel);emit(s,p.dwFlightLevel);emit(s,p.dwSize);emit(s,p.dwClass);emit(s,p.bIfParts);emit(s,p.nChaotic);emit(s,p.dwUseable);emit(s,p.dwActionRadius);emit(s,p.dwAtkMin);emit(s,p.dwAtkMax);emit(s,p.dwAtk1);emit(s,p.dwAtk2);emit(s,p.dwAtk3);emit(s,p.dwAtk4);emit(s,p.dwVerticalRate);emit(s,p.dwDiagonalRate);emit(s,p.dwThrustRate);emit(s,p.dwChestRate);emit(s,p.dwHeadRate);emit(s,p.dwArmRate);emit(s,p.dwLegRate);emit(s,p.dwAttackSpeed);emit(s,p.dwReAttackDelay);emit(s,p.dwAddHp);emit(s,p.dwAddMp);emit(s,p.dwNaturalArmor);emit(s,p.nAbrasion);emit(s,p.nHardness);emit(s,p.dwAdjAtkDelay);emit(s,p.eElementType);emit(s,p.wElementAtk);emit(s,p.dwHideLevel);emit(s,p.fSpeed);emit(s,p.dwShelter);emit(s,p.dwFlying);emit(s,p.dwJumpIng);emit(s,p.dwAirJump);emit(s,p.bTaming);emit(s,p.dwResisMgic);emit(s,p.nResistElecricity);emit(s,p.nResistFire);emit(s,p.nResistWind);emit(s,p.nResistWater);emit(s,p.nResistEarth);emit(s,p.dwCash);emit(s,p.dwSourceMaterial);emit(s,p.dwMaterialAmount);emit(s,p.dwCohesion);emit(s,p.dwHoldingTime);emit(s,p.dwCorrectionValue);emit(s,p.nExpValue);emit(s,p.nFxpValue);emit(s,p.nBodyState);emit(s,p.dwAddAbility);emit(s,p.bKillable);emit(s,p.dwVirtItem[0]);emit(s,p.dwVirtItem[1]);emit(s,p.dwVirtItem[2]);emit(s,p.bVirtType[0]);emit(s,p.bVirtType[1]);emit(s,p.bVirtType[2]);emit(s,p.dwSndAtk1);emit(s,p.dwSndAtk2);emit(s,p.dwSndDie1);emit(s,p.dwSndDie2);emit(s,p.dwSndDmg1);emit(s,p.dwSndDmg2);emit(s,p.dwSndDmg3);emit(s,p.dwSndIdle1);emit(s,p.dwSndIdle2);emit(s,p.m_fHitPoint_Rate);emit(s,p.m_fAttackPower_Rate);emit(s,p.m_fDefence_Rate);emit(s,p.m_fExp_Rate);emit(s,p.m_fItemDrop_Rate);emit(s,p.m_fPenya_Rate);emit(s,p.m_bRate);return s.str();}
template<> std::string project(const AddSkillProp& p){std::ostringstream s;s<<p.dwID;emit(s,p.dwName);emit(s,p.dwSkillLvl);emit(s,p.dwAbilityMin);emit(s,p.dwAbilityMax);emit(s,p.dwAttackSpeed);emit(s,p.dwDmgShift);emit(s,p.nProbability);emit(s,p.dwTaunt);emit(s,p.dwDestParam[0]);emit(s,p.dwDestParam[1]);emit(s,p.nAdjParamVal[0]);emit(s,p.nAdjParamVal[1]);emit(s,p.dwChgParamVal[0]);emit(s,p.dwChgParamVal[1]);emit(s,p.nDestData1[0]);emit(s,p.nDestData1[1]);emit(s,p.nDestData1[2]);emit(s,p.dwActiveSkill);emit(s,p.dwActiveSkillRate);emit(s,p.nReqMp);emit(s,p.nReqFp);emit(s,p.dwSkillReady);emit(s,p.dwSkillRange);emit(s,p.dwCircleTime);emit(s,p.dwPainTime);emit(s,p.dwSkillTime);emit(s,p.nSkillCount);emit(s,p.dwSkillExp);emit(s,p.dwExp);emit(s,p.dwComboSkillTime);return s.str();}
struct StubNeuz { HWND GetSafeHwnd(){return nullptr;} } g_Neuz; void _AddErrorMsg(const char*){}

// Keep legacy property layouts and source text intact. Only the fixed display

// field is shortened when its encoded byte capacity is exceeded.

template <size_t Capacity>

static BOOL CopyItemCommandText(char (&destination)[Capacity], const char* source,

    LPCTSTR fileName, int itemId, int language)

{

    const size_t length = strlen(source);

    if (length < Capacity)

    {

        memcpy(destination, source, length + 1);

        return TRUE;

    }

#ifdef _MULTI_LANGUAGE_

    const UINT codePage = g_codePage;

#else

    const UINT codePage = CP_ACP;

#endif

    // Validate the retained byte prefix, rather than cutting a DBCS/UTF-8 character.

    size_t retained = Capacity - 1;

    while (retained > 0 &&

        MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, source,

            static_cast<int>(retained), NULL, 0) == 0)

        --retained;

    if (retained == 0)

    {

        destination[0] = '\0';

        WriteError("Resource command conversion failed: file=%s id=%d language=%d",

            fileName, itemId, language);

        return FALSE;

    }

    memcpy(destination, source, retained);

    destination[retained] = '\0';

    WriteError("Resource command display shortened: file=%s id=%d language=%d bytes=%u retained=%u",

        fileName, itemId, language, static_cast<unsigned int>(length),

        static_cast<unsigned int>(retained));

    return TRUE;

}




#define strcpy checked_copy
BOOL CProject::LoadPropItem( LPCTSTR lpszFileName, CFixedArray< ItemProp >* apObjProp )

{

	CScript scanner;

	

	if( scanner.Load( lpszFileName, 0 ) == 0 )

	{



		MessageBoxA( g_Neuz.GetSafeHwnd(), "???????? ???????? : Item", "??????", 0x00000000L );

		_AddErrorMsg( "???????? ???????? : Item" );



		return 0;

	}





	ItemProp itemProp;

 

	char szTemp[ 128 ];

 



	int oldi	= 0;

	int i	= scanner.GetNumber();	



	while( scanner.tok != FINISHED )

	{

		itemProp.dwID = i;

 

		if( i <= 0 )

			Message( "%s ?????? ID?? %d????????. ?????????? ?????? %s", lpszFileName, i, szTemp );

 

		scanner.GetToken();

		scanner.GetToken();	

		__noop( "PropItem = %d, %s\n", i, scanner.token );

		if( m_nLanguage == 0 ) strcpy( itemProp.szName, scanner.token );

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken();	

		if( m_nLanguage == 1 ) strcpy( itemProp.szName, scanner.token );

 

		strcpy( szTemp, scanner.token );

 

 





		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 2 ) strcpy( itemProp.szName, scanner.token );

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 3 ) strcpy( itemProp.szName, scanner.token );

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 4 ) strcpy( itemProp.szName, scanner.token );

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 5 ) strcpy( itemProp.szName, scanner.token );

		scanner.GetToken();

		m_mapII.SetAt( itemProp.szName, itemProp.dwID );

 







		itemProp.dwNum	= scanner.GetNumber(  );            

		itemProp.dwPackMax	= scanner.GetNumber(  );      

		itemProp.dwItemKind1	= scanner.GetNumber(  );      

		itemProp.dwItemKind2	= scanner.GetNumber(  );      

		itemProp.dwItemKind3	= scanner.GetNumber(  );      

		itemProp.dwItemJob	= scanner.GetNumber(  );      









		itemProp.bPermanence	= scanner.GetNumber(  );      

		itemProp.dwUseable	= scanner.GetNumber(  );      

		itemProp.dwItemSex	= scanner.GetNumber(  );      

		itemProp.dwWeight	= scanner.GetNumber(  );      

		itemProp.dwCost		= scanner.GetNumber(  );      

		itemProp.dwCash		= scanner.GetNumber(  );      

		itemProp.dwEndurance	= scanner.GetNumber(  ); 

		itemProp.dwRepairNumber	= scanner.GetNumber(  );			

		itemProp.bRepairUnable	= scanner.GetNumber(  );      

		itemProp.bJammed	= scanner.GetNumber(  ); 

		itemProp.nAbrasion	= scanner.GetNumber(  );

		itemProp.nHardness	= scanner.GetNumber(  );

		itemProp.dwHanded	= scanner.GetNumber(  );      

		itemProp.dwHeelH	= scanner.GetNumber(  );      

		itemProp.dwParts	= scanner.GetNumber(  );      

		itemProp.dwPartsub	= scanner.GetNumber(  );      

		itemProp.bPartsFile		= scanner.GetNumber(  );      

		itemProp.dwExclusive	= scanner.GetNumber(  );      

		itemProp.dwBasePartsIgnore	= scanner.GetNumber(  );      

		itemProp.dwItemLV	= scanner.GetNumber(  );      

		itemProp.dwAddLV	= scanner.GetNumber(  );      

		itemProp.dwItemRare		=  scanner.GetNumber(  );   

		itemProp.dwShopAble = scanner.GetNumber(  );

		itemProp.nLog	= scanner.GetNumber(  );

		itemProp.bCharged	= scanner.GetNumber(  );







		itemProp.dwSpeedPenalty		= scanner.GetNumber(  );      

		itemProp.dwLinkKindBullet		= scanner.GetNumber(  );      

		itemProp.dwLinkKind		= scanner.GetNumber(  );      

		itemProp.dwAbilityMin	= scanner.GetNumber(  );      

		itemProp.dwAbilityMax	= scanner.GetNumber(  );      



		itemProp.dwSetItem	= scanner.GetNumber(  );      





 

		itemProp.eItemType		= static_cast<SAI79::ePropType>(scanner.GetNumber(  ));

		itemProp.wItemEatk		= static_cast<short>(scanner.GetNumber(  ));

 

		

 

		itemProp.dwParry		= scanner.GetNumber(  );

		itemProp.dwAtkRating	= scanner.GetNumber(  );

		itemProp.dwblockRating	= scanner.GetNumber(  );

 

		

		itemProp.nAddSkillMin	= scanner.GetNumber(  );

		itemProp.nAddSkillMax	= scanner.GetNumber(  );

		itemProp.dwAtkStyle		= scanner.GetNumber(  );      

		itemProp.dwAtkType	= scanner.GetNumber(  );      

		itemProp.dwWeaponType	= scanner.GetNumber(  );      



		itemProp.dwItemAtkOrder1	= scanner.GetNumber(  );      	

		itemProp.dwItemAtkOrder2	= scanner.GetNumber(  );      	

		itemProp.dwItemAtkOrder3	= scanner.GetNumber(  );      	

		itemProp.dwItemAtkOrder4	= scanner.GetNumber(  );      	

		itemProp.dwItemMotion1	= scanner.GetNumber(  );      	

		itemProp.dwItemMotion2	= scanner.GetNumber(  );      	

		itemProp.dwItemMotion3	= scanner.GetNumber(  );      	

		itemProp.dwItemMotion4	= scanner.GetNumber(  );      



		itemProp.tmContinuousPain	= scanner.GetNumber(  );      

		itemProp.nShellQuantity	= scanner.GetNumber(  );      

		itemProp.dwRecoil	= scanner.GetNumber(  );      

		itemProp.dwCaliber	= scanner.GetNumber(  );      

		itemProp.dwBarrageRate	= scanner.GetNumber(  );      

		itemProp.dwLoadingTime	= scanner.GetNumber(  );      

		itemProp.nAdjHitRate	= scanner.GetNumber(  );      

		itemProp.nAdjSpellRate	= scanner.GetNumber(  );      

 

		itemProp.fAttackSpeed	= scanner.GetFloat(  );      

 





		itemProp.dwDmgShift		= scanner.GetNumber(  );      





		itemProp.dwAttackRange	= scanner.GetNumber(  );      

 







		itemProp.nProbability	= scanner.GetNumber(  );      







		itemProp.dwDestParam[0]	= scanner.GetNumber(  );      

		itemProp.dwDestParam[1]	= scanner.GetNumber(  );      

		itemProp.nAdjParamVal[0] = scanner.GetNumber(  );      

		itemProp.nAdjParamVal[1] = scanner.GetNumber(  );      

		itemProp.dwChgParamVal[0]	= scanner.GetNumber(  );      

		itemProp.dwChgParamVal[1]	= scanner.GetNumber(  );      



		itemProp.nDestData1[0]		= scanner.GetNumber( );      

		itemProp.nDestData1[1]		= scanner.GetNumber( );   

		itemProp.nDestData1[2]		= scanner.GetNumber( );      

		itemProp.dwActiveSkill		= scanner.GetNumber( );      

		itemProp.dwActiveSkillLv	= scanner.GetNumber( );

		itemProp.dwActiveSkillRate	= scanner.GetNumber( );      



		

		itemProp.dwReqJob	= scanner.GetNumber(  );      

		itemProp.dwReqStr	= scanner.GetNumber(  );      

		itemProp.dwReqSta	= scanner.GetNumber(  );      

		itemProp.dwReqDex	= scanner.GetNumber(  );      

		itemProp.dwReqInt	= scanner.GetNumber(  );      

		itemProp.dwReqMp	= scanner.GetNumber(  );      

		itemProp.dwReqFp	= scanner.GetNumber(  );      

        itemProp.dwReqJobLV		= scanner.GetNumber(  );      

        itemProp.dwReqDisLV		= scanner.GetNumber(  );      





		itemProp.dwReSkill1			= scanner.GetNumber(  );

		itemProp.dwReSkillLevel1	= scanner.GetNumber(  );

		itemProp.dwReSkill2			= scanner.GetNumber(  );

		itemProp.dwReSkillLevel2	= scanner.GetNumber(  );

		itemProp.dwBaseSkill		= scanner.GetNumber(  );



		

        itemProp.dwSkillReadyType	= scanner.GetNumber(  );      



		itemProp.dwSkillReady	= scanner.GetNumber();      

		itemProp._dwSkillRange	= scanner.GetNumber();      

		itemProp.dwSfxElemental = scanner.GetNumber();      

		itemProp.dwSfxObj		= scanner.GetNumber();      

		itemProp.dwSfxObj2		= scanner.GetNumber();      

 

		itemProp.dwSfxObj3		= scanner.GetNumber();      

 

 

		itemProp.dwSfxObj4		= scanner.GetNumber();      

 



		itemProp.dwSfxObj5		= scanner.GetNumber();      



		itemProp.dwUseMotion	= scanner.GetNumber();      

		itemProp.dwCircleTime	= scanner.GetNumber();      

		itemProp.dwSkillTime	= scanner.GetNumber();      

		itemProp.dwExeChance	= scanner.GetNumber();      



		itemProp.dwExeTarget	= scanner.GetNumber();      





		itemProp.dwUseChance	= scanner.GetNumber();      

		itemProp.dwSpellRegion	= scanner.GetNumber();   



		itemProp.dwSpellType	= scanner.GetNumber();



		itemProp.dwReferStat1	= scanner.GetNumber();      

		itemProp.dwReferStat2	= scanner.GetNumber();      

		itemProp.dwReferTarget1	= scanner.GetNumber();      

		itemProp.dwReferTarget2	= scanner.GetNumber();      

		itemProp.dwReferValue1	= scanner.GetNumber();      

		itemProp.dwReferValue2	= scanner.GetNumber();      



		itemProp.dwSkillType	= scanner.GetNumber(  );      

		itemProp.dwItemResistMagic	= scanner.GetNumber(  );      



		

 

		itemProp.nItemResistElecricity	= (int)(scanner.GetFloat(  ) * 100.0f);

		itemProp.nItemResistFire	= (int)(scanner.GetFloat(  ) * 100.0f);      

		itemProp.nItemResistWind	= (int)(scanner.GetFloat(  ) * 100.0f);      

		itemProp.nItemResistWater	= (int)(scanner.GetFloat(  ) * 100.0f);      

		itemProp.nItemResistEarth	= (int)(scanner.GetFloat(  ) * 100.0f);      

 

















		



		itemProp.bAmplification	= scanner.GetNumber(  );      

		itemProp.bFusion	= scanner.GetNumber(  );      

		itemProp.nEvildoing		= scanner.GetNumber(  );      

		itemProp.bGrow	= scanner.GetNumber(  );      

		itemProp.bCraft		= scanner.GetNumber(  );      

		itemProp.dwExpertLV		= scanner.GetNumber(  );      

		itemProp.dwExpertMax	= scanner.GetNumber(  );   

		

		itemProp.dwSubDefine	= scanner.GetNumber(  );

		itemProp.dwExp	= scanner.GetNumber(  );      

		itemProp.LVRatio	= scanner.GetNumber(  );   

		itemProp.dwComboStyle	= scanner.GetNumber(  );      

		itemProp.dwComboSkillTime = scanner.GetNumber(  );      

		itemProp.dwCardType		= scanner.GetNumber(  );      

		itemProp.fFlightSpeed	= scanner.GetFloat(  );      

		itemProp.fFlightLRAngle	= scanner.GetFloat(  );      

		itemProp.fFlightTBAngle	= scanner.GetFloat(  );      

		itemProp.dwFlightLimit	= scanner.GetNumber(  );      

		itemProp.dwFFuelReMax	= scanner.GetNumber(  );      

		itemProp.dwFFuelSp		= scanner.GetNumber(  );      

		itemProp.dwAFuelReMax	= scanner.GetNumber(  );      

		itemProp.dwFuelRe		= scanner.GetNumber(  );      

		itemProp.dwLimitJob1	= scanner.GetNumber(  );      

		itemProp.dwLimitLevel1	= scanner.GetNumber(  );      

		itemProp.dwLimitJob2	= scanner.GetNumber(  );    

		itemProp.dwLimitLevel2	= scanner.GetNumber(  );      

		itemProp.nReflect		= scanner.GetNumber(  );      



		itemProp.dwSndAttack1	= scanner.GetNumber();     

		itemProp.dwSndAttack2	= scanner.GetNumber();     

		itemProp.dwSndAttack3	= scanner.GetNumber();     

		itemProp.dwSndAttack4	= scanner.GetNumber();     

		itemProp.dwSndDefense	= scanner.GetNumber();     

		itemProp.dwSndHit   	= scanner.GetNumber();     

		itemProp.dwSndDamage	= scanner.GetNumber();     

 













		itemProp.dwSndClang	    = scanner.GetNumber();     





		scanner.GetToken();

		scanner.GetToken();	

		strcpy( itemProp.szIcon, scanner.token );

		scanner.GetToken();





		itemProp.dwQuestId	= scanner.GetNumber(  );

		scanner.GetToken();

		scanner.GetToken(); 

		strcpy( itemProp.szTextFileName, scanner.token );

		scanner.GetToken();







		scanner.GetToken();

		scanner.GetToken();	

		if( m_nLanguage == 0 && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) ) return FALSE;

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken();	

		if( m_nLanguage == 1 && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) ) return FALSE;

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 2 && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) ) return FALSE;

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 3 && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) ) return FALSE;

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 4 && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) ) return FALSE;

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 5 && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) ) return FALSE;

		scanner.GetToken();



 



































		apObjProp->SetAtGrow( i, &itemProp);

		oldi = i;

		

		i = scanner.GetNumber(); 

	}

	

	apObjProp->Optimize();

	return 1;

}
BOOL CProject::LoadPropMover( LPCTSTR lpszFileName )

{

	CScript scanner;

	if( scanner.Load( lpszFileName, 0 ) == 0 )

	{



		MessageBoxA( g_Neuz.GetSafeHwnd(), "???????? ???????? : Mover", "??????", 0x00000000L );

		_AddErrorMsg( "???????? ???????? : Mover" );



		return 0;

	}





	std::set<int> checker;









	TCHAR szLastName[256];

	int i = 0;

	memset( szLastName, 0, sizeof(szLastName) );

	int old;

	while( 1 )

	{

		old = i;

		i = scanner.GetNumber();		

		if( scanner.tok == FINISHED )

			break;



		if( i == 0 )

			continue;



		if( i<0 || i>=MAX_PROPMOVER )		

		{

			Error( "too many mover property or invalid id:%d FILE:%s\n", i, lpszFileName );

			return 0;

		}



		if( !checker.insert( i ).second )	

		{

			Error( "Last read:%s, ID:%d is duplicated. ?????? ?????? ?????????? ????. FILE:%s\n", szLastName, i, lpszFileName );

			return 0;

		}



		MoverProp* pProperty = &m_pPropMover[i];

		pProperty->dwID	= i;

		

		scanner.GetToken();

		scanner.GetToken();	

		__noop( "PropMover = %d, %s\n", i, scanner.token );

		strcpy( szLastName, scanner.token );

		if( m_nLanguage == 0 ) strcpy( pProperty->szName, scanner.token );

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken();	

		if( m_nLanguage == 1 ) strcpy( pProperty->szName, scanner.token );







		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 2 ) strcpy( pProperty->szName, scanner.token );

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 3 ) strcpy( pProperty->szName, scanner.token );

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 4 ) strcpy( pProperty->szName, scanner.token );

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		if( m_nLanguage == 5 ) strcpy( pProperty->szName, scanner.token );

		scanner.GetToken();







		m_mapMVI.SetAt( pProperty->szName, pProperty->dwID );











		pProperty->dwAI					= scanner.GetNumber();

		pProperty->dwStr				= scanner.GetNumber();

		pProperty->dwSta				= scanner.GetNumber();

		pProperty->dwDex				= scanner.GetNumber();

		pProperty->dwInt				= scanner.GetNumber();



		pProperty->dwHR					= scanner.GetNumber();

		pProperty->dwER					= scanner.GetNumber();



		pProperty->dwRace				= scanner.GetNumber();

		pProperty->dwBelligerence		= scanner.GetNumber();

		pProperty->dwGender				= scanner.GetNumber();

		pProperty->dwLevel				= scanner.GetNumber();

		pProperty->dwFlightLevel		= scanner.GetNumber();

		pProperty->dwSize				= scanner.GetNumber();

		pProperty->dwClass				= scanner.GetNumber();

		pProperty->bIfParts				= scanner.GetNumber();













		if( pProperty->bIfParts == 0xffffffff )

			Message( "LoadPropMover : bIfParts?? -1?? ?????? ??????. %s \r\n?????? ???????? ?????????? ???????????????????? ", pProperty->szName );



		pProperty->nChaotic				= scanner.GetNumber();



		pProperty->dwUseable			= scanner.GetNumber();







		pProperty->dwActionRadius		= scanner.GetNumber();

		pProperty->dwAtkMin				= scanner.GetNumber();

		pProperty->dwAtkMax				= scanner.GetNumber();

		pProperty->dwAtk1				= scanner.GetNumber();

		pProperty->dwAtk2				= scanner.GetNumber();

		pProperty->dwAtk3				= scanner.GetNumber();

		pProperty->dwAtk4				= scanner.GetNumber();

		pProperty->dwVerticalRate		= scanner.GetNumber();

		pProperty->dwDiagonalRate		= scanner.GetNumber();

		pProperty->dwThrustRate			= scanner.GetNumber();



		pProperty->dwChestRate			= scanner.GetNumber();

		pProperty->dwHeadRate			= scanner.GetNumber();

		pProperty->dwArmRate			= scanner.GetNumber();

		pProperty->dwLegRate			= scanner.GetNumber();



		pProperty->dwAttackSpeed		= scanner.GetNumber();

		pProperty->dwReAttackDelay		= scanner.GetNumber();

		pProperty->dwAddHp				= scanner.GetNumber();



		pProperty->dwAddMp				= scanner.GetNumber();



		pProperty->dwNaturalArmor		= scanner.GetNumber();

		pProperty->nAbrasion			= scanner.GetNumber();

		pProperty->nHardness			= scanner.GetNumber();

		pProperty->dwAdjAtkDelay		= scanner.GetNumber();

		



		pProperty->eElementType			= static_cast<SAI79::ePropType>(scanner.GetNumber());	

		pProperty->wElementAtk			= static_cast<short>(scanner.GetNumber());				

		





		pProperty->dwHideLevel			= scanner.GetNumber();

		pProperty->fSpeed				= scanner.GetFloat();

		pProperty->dwShelter			= scanner.GetNumber();

		pProperty->dwFlying				= scanner.GetNumber();

		pProperty->dwJumpIng			= scanner.GetNumber();

		pProperty->dwAirJump			= scanner.GetNumber();

		pProperty->bTaming				= scanner.GetNumber();

		pProperty->dwResisMgic			= scanner.GetNumber();



















		pProperty->nResistElecricity	= (int)(scanner.GetFloat() * 100.0f);

		pProperty->nResistFire			= (int)(scanner.GetFloat() * 100.0f);

		pProperty->nResistWind			= (int)(scanner.GetFloat() * 100.0f);

		pProperty->nResistWater			= (int)(scanner.GetFloat() * 100.0f);

		pProperty->nResistEarth			= (int)(scanner.GetFloat() * 100.0f);



		



		pProperty->dwCash				= scanner.GetNumber();

		pProperty->dwSourceMaterial		= scanner.GetNumber();

		pProperty->dwMaterialAmount		= scanner.GetNumber();

		pProperty->dwCohesion			= scanner.GetNumber();

		pProperty->dwHoldingTime		= scanner.GetNumber();

		pProperty->dwCorrectionValue	= scanner.GetNumber();



		pProperty->nExpValue	= scanner.GetExpInteger();





		pProperty->nFxpValue			= scanner.GetNumber();







		pProperty->nBodyState			= scanner.GetNumber();

		pProperty->dwAddAbility			= scanner.GetNumber();

		pProperty->bKillable			= scanner.GetNumber();

		

		pProperty->dwVirtItem[0]		= scanner.GetNumber();

		pProperty->dwVirtItem[1]		= scanner.GetNumber();

		pProperty->dwVirtItem[2]		= scanner.GetNumber();

		pProperty->bVirtType[0]			= scanner.GetNumber();

		pProperty->bVirtType[1]			= scanner.GetNumber();

		pProperty->bVirtType[2]			= scanner.GetNumber();



		pProperty->dwSndAtk1				= scanner.GetNumber();

		pProperty->dwSndAtk2 			= scanner.GetNumber();



		pProperty->dwSndDie1 			= scanner.GetNumber();

		pProperty->dwSndDie2 			= scanner.GetNumber();



		pProperty->dwSndDmg1 			= scanner.GetNumber();

		pProperty->dwSndDmg2 			= scanner.GetNumber();

		pProperty->dwSndDmg3 			= scanner.GetNumber();



		pProperty->dwSndIdle1 			= scanner.GetNumber();

		pProperty->dwSndIdle2 			= scanner.GetNumber();



		scanner.GetToken();

		scanner.GetToken(); 

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		scanner.GetToken();

		scanner.GetToken();

		scanner.GetToken(); 

		scanner.GetToken();















		



		pProperty->m_fHitPoint_Rate = 1.0f;		

		pProperty->m_fAttackPower_Rate = 1.0f;

		pProperty->m_fDefence_Rate = 1.0f;		

		pProperty->m_fExp_Rate = 1.0f;			

		pProperty->m_fItemDrop_Rate = 1.0f;

		pProperty->m_fPenya_Rate = 1.0f;			

		pProperty->m_bRate = 0;





	}

	if( checker.size() > 0 )

		m_nMoverPropSize = *(checker.rbegin()) + 1;

	

	return 1;

}
BOOL CProject::LoadPropAddSkill( LPCTSTR lpszFileName )

{

	CScript script;

	if( script.Load( lpszFileName ) == 0 )

		return 0;

	AddSkillProp propAddSkill;

	std::vector<AddSkillProp> pending;

	int i = script.GetNumber( 1 ); 

	while ( script.tok != FINISHED )

	{

		if( i == 0 )			

			break;













		if( script.HasTokenError() || i < 0 ) return 0;

		propAddSkill.dwID = i;

		propAddSkill.dwName = script.GetNumber( 1 );











		propAddSkill.dwSkillLvl = script.GetNumber( 1 );

		propAddSkill.dwAbilityMin = script.GetNumber( 1 );

		propAddSkill.dwAbilityMax = script.GetNumber( 1 );















		propAddSkill.dwAttackSpeed = script.GetNumber( 1 );

		propAddSkill.dwDmgShift = script.GetNumber( 1 );



		propAddSkill.nProbability = script.GetNumber( 1 );







		propAddSkill.dwTaunt = script.GetNumber( 1 );

		propAddSkill.dwDestParam[0] = script.GetNumber( 1 );

		propAddSkill.dwDestParam[1] = script.GetNumber( 1 );

		propAddSkill.nAdjParamVal[0] = script.GetNumber( 1 );

		propAddSkill.nAdjParamVal[1] = script.GetNumber( 1 );

		propAddSkill.dwChgParamVal[0] = script.GetNumber( 1 );

		propAddSkill.dwChgParamVal[1] = script.GetNumber( 1 );



		propAddSkill.nDestData1[0] = script.GetNumber( 1 );

		propAddSkill.nDestData1[1] = script.GetNumber( 1 );

		propAddSkill.nDestData1[2] = script.GetNumber( 1 );





		propAddSkill.dwActiveSkill = script.GetNumber( 1 );

		propAddSkill.dwActiveSkillRate = script.GetNumber( 1 );



		propAddSkill.nReqMp = script.GetNumber( 1 );

		propAddSkill.nReqFp = script.GetNumber( 1 );

		propAddSkill.dwSkillReady = script.GetNumber( 1 );



		propAddSkill.dwSkillRange = script.GetNumber( 1 );

		propAddSkill.dwCircleTime = script.GetNumber( 1 );

		propAddSkill.dwPainTime  = script.GetNumber( 1 );

		propAddSkill.dwSkillTime = script.GetNumber( 1 );

		propAddSkill.nSkillCount = script.GetNumber( 1 );





		propAddSkill.dwSkillExp = script.GetNumber( 1 );



		

		propAddSkill.dwExp = script.GetNumber( 1 );

		propAddSkill.dwComboSkillTime = script.GetNumber( 1 );

		

		if( script.HasTokenError() || script.tok == FINISHED ) return 0;

		pending.push_back( propAddSkill );



		__noop( "PropAddSkill : %d %d %d\r\n", i, propAddSkill.dwName, propAddSkill.dwSkillLvl );

		i = script.GetNumber( 1 ); 











	}

	if( script.HasTokenError() || pending.empty() ) return 0;

	for( size_t row = 0; row < pending.size(); ++row )

		m_aPropAddSkill.SetAtGrow( pending[row].dwID, &pending[row] );

	m_aPropAddSkill.Optimize();

	return 1;

}
#undef strcpy


void initProject(const char* path,const char* output){
 CScanner project;check(project.Load(path),"project load");
 std::vector<std::string> found;
 for(int i=0;i<500;++i){
  project.GetToken();
  check(!project.m_bTokenFailed,"project scanner error");
  if(project.tok==FINISHED)break;
  std::string kind=project.token;
  if(kind=="define"||kind=="localDef"){
   project.GetToken();check(project.tokenType==STRING,"definition filename");
   std::string name=project.token;CScript s;
   check(s.Load(name.c_str()),"header load");
   if(!s.PreScan(kind=="localDef"))throw std::runtime_error("PreScan failed: "+name);
   found.push_back(kind+" "+name);
   printf("HEADER %s %s GLOBAL %zu LOCAL %zu\n",kind.c_str(),name.c_str(),CScript::m_globalDef.entries.size(),CScript::m_localDef.entries.size());
  }else if(kind=="textClient")break;
 }
 check(found.size()==13,"definition order length");
 std::ofstream f(std::string(output)+".macros",std::ios::binary);
 const char* hex="0123456789abcdef";
 auto dump=[&](const char* category,const DefinitionMap& m){for(auto const& x:m.entries){f<<category<<'\t'<<x.first<<'\t';for(auto p=(unsigned char*)x.second.get();*p;++p)f<<hex[*p>>4]<<hex[*p&15];f<<'\n';}};
 dump("global",CScript::m_globalDef);dump("local",CScript::m_localDef);
}


#include "nlohmann/json.hpp"
#include <limits>
#include <cmath>
using Json=nlohmann::json;
void exactKeys(const Json& obj,std::initializer_list<const char*> keys){
 check(obj.is_object()&&obj.size()==keys.size(),"unexpected object shape");
 for(auto k:keys)check(obj.contains(k),"required key missing");
}
Json readJson(const char* path){
 std::ifstream in(path,std::ios::binary|std::ios::ate);
 check(bool(in),"JSON open");auto size=in.tellg();check(size>0&&size<=64*1024*1024,"JSON size");in.seekg(0);
 std::map<int,std::set<std::string>> objectKeys;
 auto callback=[&](int depth,Json::parse_event_t event,Json& value){
  check(depth<=16,"JSON nesting exceeds limit");
  if(event==Json::parse_event_t::object_start)objectKeys[depth].clear();
  if(event==Json::parse_event_t::key)check(objectKeys[depth-1].insert(value.get<std::string>()).second,"duplicate JSON object key");
  if(event==Json::parse_event_t::object_end)objectKeys.erase(depth);
  return true;
 };
 return Json::parse(in,callback,true,false);
}
template<typename T>T readInteger(const Json& v){
 static_assert(std::is_integral_v<T>,"integer type");
 check(v.is_number_integer(),"expected integer JSON value");
 if(v.is_number_unsigned()){
  auto x=v.get<uint64_t>();check(x<=static_cast<uint64_t>((std::numeric_limits<T>::max)()),"integer above destination range");return static_cast<T>(x);
 }
 auto x=v.get<int64_t>();
 if constexpr(std::is_unsigned_v<T>){check(x>=0&&static_cast<uint64_t>(x)<=static_cast<uint64_t>((std::numeric_limits<T>::max)()),"unsigned destination range");}
 else check(x>=static_cast<int64_t>((std::numeric_limits<T>::min)())&&x<=static_cast<int64_t>((std::numeric_limits<T>::max)()),"signed destination range");
 return static_cast<T>(x);
}
float readFloat(const Json& v){
 check(v.is_number(),"expected numeric float");
 const double x=v.get<double>();check(std::isfinite(x)&&std::abs(x)<=(std::numeric_limits<float>::max)(),"invalid float");
 const float f=static_cast<float>(x);check(double(f)==x,"runtime float must be pre-rounded to float32");return f;
}
std::string utf8(const Json& v){
 check(v.is_string(),"expected string");auto s=v.get<std::string>();check(s.size()<=4096&&s.find('\0')==std::string::npos,"invalid text size or embedded NUL");return s;
}
std::string narrowText(const Json& v,UINT cp){
 auto s=utf8(v);if(s.empty())return "";
 int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),(int)s.size(),nullptr,0);check(count>0,"invalid UTF8");
 std::wstring wide(count,L'\0');check(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),(int)s.size(),&wide[0],count)==count,"UTF8 conversion");
 int bytes=WideCharToMultiByte(cp,0,wide.c_str(),-1,nullptr,0,nullptr,nullptr);check(bytes>0&&bytes<=1024,"legacy text conversion size");
 std::string out(bytes,'\0');check(WideCharToMultiByte(cp,0,wide.c_str(),-1,&out[0],bytes,nullptr,nullptr)==bytes,"legacy text conversion");out.pop_back();return out;
}
bool isSha(const Json& v){
 if(!v.is_string())return false;
 auto s=v.get<std::string>();return s.size()==64&&s.find_first_not_of("0123456789abcdef")==std::string::npos;
}
std::string hextext(const char* v){static const char* h="0123456789abcdef";std::string s;for(auto p=(const unsigned char*)v;*p;++p){s+=h[*p>>4];s+=h[*p&15];}return s;}
DWORD resolveId(const Json& v,const std::string& prefix){
 auto symbol=utf8(v);check(symbol.size()<=127&&symbol.rfind(prefix,0)==0&&symbol.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_")==std::string::npos,"invalid identity symbol");
 std::string token=symbol+"\r\n";CScript s;s.m_pProg=s.m_pBuf=&token[0];s.m_bMemFlag=1;
 int id=s.GetNumber();check(!s.HasTokenError()&&id>0,"invalid macro identity");return static_cast<DWORD>(id);
}
template<typename T> void applyNames(T& p,const Json& row,int lang,UINT cp,NameMap& names,bool english){
 const auto& a=row.at("names");check(a.is_array()&&a.size()==6,"localized name array");
 for(const auto& v:a)utf8(v);
 checked_copy(p.szName,narrowText(a.at(lang),cp).c_str());names.SetAt(p.szName,p.dwID);
 if(english){checked_copy(p.szNameEn,narrowText(a.at(1),cp).c_str());names.SetAt(p.szNameEn,p.dwID);}
}

void readProperties(ItemProp& p,const Json& v){
 exactKeys(v,{"dwID","dwNum","dwPackMax","dwItemKind1","dwItemKind2","dwItemKind3","dwItemJob","bPermanence","dwUseable","dwItemSex","dwWeight","dwCost","dwCash","dwEndurance","dwRepairNumber","bRepairUnable","bJammed","nAbrasion","nHardness","dwHanded","dwHeelH","dwParts","dwPartsub","bPartsFile","dwExclusive","dwBasePartsIgnore","dwItemLV","dwAddLV","dwItemRare","dwShopAble","nLog","bCharged","dwSpeedPenalty","dwLinkKindBullet","dwLinkKind","dwAbilityMin","dwAbilityMax","dwSetItem","eItemType","wItemEatk","dwParry","dwAtkRating","dwblockRating","nAddSkillMin","nAddSkillMax","dwAtkStyle","dwAtkType","dwWeaponType","dwItemAtkOrder1","dwItemAtkOrder2","dwItemAtkOrder3","dwItemAtkOrder4","dwItemMotion1","dwItemMotion2","dwItemMotion3","dwItemMotion4","tmContinuousPain","nShellQuantity","dwRecoil","dwCaliber","dwBarrageRate","dwLoadingTime","nAdjHitRate","nAdjSpellRate","fAttackSpeed","dwDmgShift","dwAttackRange","nProbability","dwDestParam[0]","dwDestParam[1]","nAdjParamVal[0]","nAdjParamVal[1]","dwChgParamVal[0]","dwChgParamVal[1]","nDestData1[0]","nDestData1[1]","nDestData1[2]","dwActiveSkill","dwActiveSkillLv","dwActiveSkillRate","dwReqJob","dwReqStr","dwReqSta","dwReqDex","dwReqInt","dwReqMp","dwReqFp","dwReqJobLV","dwReqDisLV","dwReSkill1","dwReSkillLevel1","dwReSkill2","dwReSkillLevel2","dwBaseSkill","dwSkillReadyType","dwSkillReady","_dwSkillRange","dwSfxElemental","dwSfxObj","dwSfxObj2","dwSfxObj3","dwSfxObj4","dwSfxObj5","dwUseMotion","dwCircleTime","dwSkillTime","dwExeChance","dwExeTarget","dwUseChance","dwSpellRegion","dwSpellType","dwReferStat1","dwReferStat2","dwReferTarget1","dwReferTarget2","dwReferValue1","dwReferValue2","dwSkillType","dwItemResistMagic","nItemResistElecricity","nItemResistFire","nItemResistWind","nItemResistWater","nItemResistEarth","bAmplification","bFusion","nEvildoing","bGrow","bCraft","dwExpertLV","dwExpertMax","dwSubDefine","dwExp","LVRatio","dwComboStyle","dwComboSkillTime","dwCardType","fFlightSpeed","fFlightLRAngle","fFlightTBAngle","dwFlightLimit","dwFFuelReMax","dwFFuelSp","dwAFuelReMax","dwFuelRe","dwLimitJob1","dwLimitLevel1","dwLimitJob2","dwLimitLevel2","nReflect","dwSndAttack1","dwSndAttack2","dwSndAttack3","dwSndAttack4","dwSndDefense","dwSndHit","dwSndDamage","dwSndClang","dwQuestId"});
 p.dwID=readInteger<DWORD>(v.at("dwID"));
 p.dwNum=readInteger<DWORD>(v.at("dwNum"));
 p.dwPackMax=readInteger<DWORD>(v.at("dwPackMax"));
 p.dwItemKind1=readInteger<DWORD>(v.at("dwItemKind1"));
 p.dwItemKind2=readInteger<DWORD>(v.at("dwItemKind2"));
 p.dwItemKind3=readInteger<DWORD>(v.at("dwItemKind3"));
 p.dwItemJob=readInteger<DWORD>(v.at("dwItemJob"));
 p.bPermanence=readInteger<BOOL>(v.at("bPermanence"));
 p.dwUseable=readInteger<DWORD>(v.at("dwUseable"));
 p.dwItemSex=readInteger<DWORD>(v.at("dwItemSex"));
 p.dwWeight=readInteger<DWORD>(v.at("dwWeight"));
 p.dwCost=readInteger<DWORD>(v.at("dwCost"));
 p.dwCash=readInteger<DWORD>(v.at("dwCash"));
 p.dwEndurance=readInteger<DWORD>(v.at("dwEndurance"));
 p.dwRepairNumber=readInteger<DWORD>(v.at("dwRepairNumber"));
 p.bRepairUnable=readInteger<BOOL>(v.at("bRepairUnable"));
 p.bJammed=readInteger<BOOL>(v.at("bJammed"));
 p.nAbrasion=readInteger<int>(v.at("nAbrasion"));
 p.nHardness=readInteger<int>(v.at("nHardness"));
 p.dwHanded=readInteger<DWORD>(v.at("dwHanded"));
 p.dwHeelH=readInteger<DWORD>(v.at("dwHeelH"));
 p.dwParts=readInteger<DWORD>(v.at("dwParts"));
 p.dwPartsub=readInteger<DWORD>(v.at("dwPartsub"));
 p.bPartsFile=readInteger<DWORD>(v.at("bPartsFile"));
 p.dwExclusive=readInteger<DWORD>(v.at("dwExclusive"));
 p.dwBasePartsIgnore=readInteger<DWORD>(v.at("dwBasePartsIgnore"));
 p.dwItemLV=readInteger<DWORD>(v.at("dwItemLV"));
 p.dwAddLV=readInteger<DWORD>(v.at("dwAddLV"));
 p.dwItemRare=readInteger<DWORD>(v.at("dwItemRare"));
 p.dwShopAble=readInteger<DWORD>(v.at("dwShopAble"));
 p.nLog=readInteger<int>(v.at("nLog"));
 p.bCharged=readInteger<BOOL>(v.at("bCharged"));
 p.dwSpeedPenalty=readInteger<DWORD>(v.at("dwSpeedPenalty"));
 p.dwLinkKindBullet=readInteger<DWORD>(v.at("dwLinkKindBullet"));
 p.dwLinkKind=readInteger<DWORD>(v.at("dwLinkKind"));
 p.dwAbilityMin=readInteger<DWORD>(v.at("dwAbilityMin"));
 p.dwAbilityMax=readInteger<DWORD>(v.at("dwAbilityMax"));
 p.dwSetItem=readInteger<DWORD>(v.at("dwSetItem"));
 p.eItemType=static_cast<SAI79::ePropType>(readInteger<int32_t>(v.at("eItemType")));
 p.wItemEatk=readInteger<short>(v.at("wItemEatk"));
 p.dwParry=readInteger<DWORD>(v.at("dwParry"));
 p.dwAtkRating=readInteger<DWORD>(v.at("dwAtkRating"));
 p.dwblockRating=readInteger<DWORD>(v.at("dwblockRating"));
 p.nAddSkillMin=readInteger<int>(v.at("nAddSkillMin"));
 p.nAddSkillMax=readInteger<int>(v.at("nAddSkillMax"));
 p.dwAtkStyle=readInteger<DWORD>(v.at("dwAtkStyle"));
 p.dwAtkType=readInteger<DWORD>(v.at("dwAtkType"));
 p.dwWeaponType=readInteger<DWORD>(v.at("dwWeaponType"));
 p.dwItemAtkOrder1=readInteger<DWORD>(v.at("dwItemAtkOrder1"));
 p.dwItemAtkOrder2=readInteger<DWORD>(v.at("dwItemAtkOrder2"));
 p.dwItemAtkOrder3=readInteger<DWORD>(v.at("dwItemAtkOrder3"));
 p.dwItemAtkOrder4=readInteger<DWORD>(v.at("dwItemAtkOrder4"));
 p.dwItemMotion1=readInteger<DWORD>(v.at("dwItemMotion1"));
 p.dwItemMotion2=readInteger<DWORD>(v.at("dwItemMotion2"));
 p.dwItemMotion3=readInteger<DWORD>(v.at("dwItemMotion3"));
 p.dwItemMotion4=readInteger<DWORD>(v.at("dwItemMotion4"));
 p.tmContinuousPain=readInteger<DWORD>(v.at("tmContinuousPain"));
 p.nShellQuantity=readInteger<int>(v.at("nShellQuantity"));
 p.dwRecoil=readInteger<DWORD>(v.at("dwRecoil"));
 p.dwCaliber=readInteger<DWORD>(v.at("dwCaliber"));
 p.dwBarrageRate=readInteger<DWORD>(v.at("dwBarrageRate"));
 p.dwLoadingTime=readInteger<DWORD>(v.at("dwLoadingTime"));
 p.nAdjHitRate=readInteger<LONG>(v.at("nAdjHitRate"));
 p.nAdjSpellRate=readInteger<LONG>(v.at("nAdjSpellRate"));
 p.fAttackSpeed=readFloat(v.at("fAttackSpeed"));
 p.dwDmgShift=readInteger<DWORD>(v.at("dwDmgShift"));
 p.dwAttackRange=readInteger<DWORD>(v.at("dwAttackRange"));
 p.nProbability=readInteger<int>(v.at("nProbability"));
 p.dwDestParam[0]=readInteger<DWORD>(v.at("dwDestParam[0]"));
 p.dwDestParam[1]=readInteger<DWORD>(v.at("dwDestParam[1]"));
 p.nAdjParamVal[0]=readInteger<LONG>(v.at("nAdjParamVal[0]"));
 p.nAdjParamVal[1]=readInteger<LONG>(v.at("nAdjParamVal[1]"));
 p.dwChgParamVal[0]=readInteger<DWORD>(v.at("dwChgParamVal[0]"));
 p.dwChgParamVal[1]=readInteger<DWORD>(v.at("dwChgParamVal[1]"));
 p.nDestData1[0]=readInteger<int>(v.at("nDestData1[0]"));
 p.nDestData1[1]=readInteger<int>(v.at("nDestData1[1]"));
 p.nDestData1[2]=readInteger<int>(v.at("nDestData1[2]"));
 p.dwActiveSkill=readInteger<DWORD>(v.at("dwActiveSkill"));
 p.dwActiveSkillLv=readInteger<DWORD>(v.at("dwActiveSkillLv"));
 p.dwActiveSkillRate=readInteger<DWORD>(v.at("dwActiveSkillRate"));
 p.dwReqJob=readInteger<DWORD>(v.at("dwReqJob"));
 p.dwReqStr=readInteger<DWORD>(v.at("dwReqStr"));
 p.dwReqSta=readInteger<DWORD>(v.at("dwReqSta"));
 p.dwReqDex=readInteger<DWORD>(v.at("dwReqDex"));
 p.dwReqInt=readInteger<DWORD>(v.at("dwReqInt"));
 p.dwReqMp=readInteger<DWORD>(v.at("dwReqMp"));
 p.dwReqFp=readInteger<DWORD>(v.at("dwReqFp"));
 p.dwReqJobLV=readInteger<DWORD>(v.at("dwReqJobLV"));
 p.dwReqDisLV=readInteger<DWORD>(v.at("dwReqDisLV"));
 p.dwReSkill1=readInteger<DWORD>(v.at("dwReSkill1"));
 p.dwReSkillLevel1=readInteger<DWORD>(v.at("dwReSkillLevel1"));
 p.dwReSkill2=readInteger<DWORD>(v.at("dwReSkill2"));
 p.dwReSkillLevel2=readInteger<DWORD>(v.at("dwReSkillLevel2"));
 p.dwBaseSkill=readInteger<DWORD>(v.at("dwBaseSkill"));
 p.dwSkillReadyType=readInteger<DWORD>(v.at("dwSkillReadyType"));
 p.dwSkillReady=readInteger<DWORD>(v.at("dwSkillReady"));
 p._dwSkillRange=readInteger<DWORD>(v.at("_dwSkillRange"));
 p.dwSfxElemental=readInteger<DWORD>(v.at("dwSfxElemental"));
 p.dwSfxObj=readInteger<DWORD>(v.at("dwSfxObj"));
 p.dwSfxObj2=readInteger<DWORD>(v.at("dwSfxObj2"));
 p.dwSfxObj3=readInteger<DWORD>(v.at("dwSfxObj3"));
 p.dwSfxObj4=readInteger<DWORD>(v.at("dwSfxObj4"));
 p.dwSfxObj5=readInteger<DWORD>(v.at("dwSfxObj5"));
 p.dwUseMotion=readInteger<DWORD>(v.at("dwUseMotion"));
 p.dwCircleTime=readInteger<DWORD>(v.at("dwCircleTime"));
 p.dwSkillTime=readInteger<DWORD>(v.at("dwSkillTime"));
 p.dwExeChance=readInteger<DWORD>(v.at("dwExeChance"));
 p.dwExeTarget=readInteger<DWORD>(v.at("dwExeTarget"));
 p.dwUseChance=readInteger<DWORD>(v.at("dwUseChance"));
 p.dwSpellRegion=readInteger<DWORD>(v.at("dwSpellRegion"));
 p.dwSpellType=readInteger<DWORD>(v.at("dwSpellType"));
 p.dwReferStat1=readInteger<DWORD>(v.at("dwReferStat1"));
 p.dwReferStat2=readInteger<DWORD>(v.at("dwReferStat2"));
 p.dwReferTarget1=readInteger<DWORD>(v.at("dwReferTarget1"));
 p.dwReferTarget2=readInteger<DWORD>(v.at("dwReferTarget2"));
 p.dwReferValue1=readInteger<DWORD>(v.at("dwReferValue1"));
 p.dwReferValue2=readInteger<DWORD>(v.at("dwReferValue2"));
 p.dwSkillType=readInteger<DWORD>(v.at("dwSkillType"));
 p.dwItemResistMagic=readInteger<DWORD>(v.at("dwItemResistMagic"));
 p.nItemResistElecricity=readInteger<int>(v.at("nItemResistElecricity"));
 p.nItemResistFire=readInteger<int>(v.at("nItemResistFire"));
 p.nItemResistWind=readInteger<int>(v.at("nItemResistWind"));
 p.nItemResistWater=readInteger<int>(v.at("nItemResistWater"));
 p.nItemResistEarth=readInteger<int>(v.at("nItemResistEarth"));
 p.bAmplification=readInteger<BOOL>(v.at("bAmplification"));
 p.bFusion=readInteger<BOOL>(v.at("bFusion"));
 p.nEvildoing=readInteger<LONG>(v.at("nEvildoing"));
 p.bGrow=readInteger<BOOL>(v.at("bGrow"));
 p.bCraft=readInteger<BOOL>(v.at("bCraft"));
 p.dwExpertLV=readInteger<DWORD>(v.at("dwExpertLV"));
 p.dwExpertMax=readInteger<DWORD>(v.at("dwExpertMax"));
 p.dwSubDefine=readInteger<DWORD>(v.at("dwSubDefine"));
 p.dwExp=readInteger<DWORD>(v.at("dwExp"));
 p.LVRatio=readInteger<DWORD>(v.at("LVRatio"));
 p.dwComboStyle=readInteger<DWORD>(v.at("dwComboStyle"));
 p.dwComboSkillTime=readInteger<DWORD>(v.at("dwComboSkillTime"));
 p.dwCardType=readInteger<DWORD>(v.at("dwCardType"));
 p.fFlightSpeed=readFloat(v.at("fFlightSpeed"));
 p.fFlightLRAngle=readFloat(v.at("fFlightLRAngle"));
 p.fFlightTBAngle=readFloat(v.at("fFlightTBAngle"));
 p.dwFlightLimit=readInteger<DWORD>(v.at("dwFlightLimit"));
 p.dwFFuelReMax=readInteger<DWORD>(v.at("dwFFuelReMax"));
 p.dwFFuelSp=readInteger<DWORD>(v.at("dwFFuelSp"));
 p.dwAFuelReMax=readInteger<DWORD>(v.at("dwAFuelReMax"));
 p.dwFuelRe=readInteger<DWORD>(v.at("dwFuelRe"));
 p.dwLimitJob1=readInteger<DWORD>(v.at("dwLimitJob1"));
 p.dwLimitLevel1=readInteger<DWORD>(v.at("dwLimitLevel1"));
 p.dwLimitJob2=readInteger<DWORD>(v.at("dwLimitJob2"));
 p.dwLimitLevel2=readInteger<DWORD>(v.at("dwLimitLevel2"));
 p.nReflect=readInteger<int>(v.at("nReflect"));
 p.dwSndAttack1=readInteger<DWORD>(v.at("dwSndAttack1"));
 p.dwSndAttack2=readInteger<DWORD>(v.at("dwSndAttack2"));
 p.dwSndAttack3=readInteger<DWORD>(v.at("dwSndAttack3"));
 p.dwSndAttack4=readInteger<DWORD>(v.at("dwSndAttack4"));
 p.dwSndDefense=readInteger<DWORD>(v.at("dwSndDefense"));
 p.dwSndHit=readInteger<DWORD>(v.at("dwSndHit"));
 p.dwSndDamage=readInteger<DWORD>(v.at("dwSndDamage"));
 p.dwSndClang=readInteger<DWORD>(v.at("dwSndClang"));
 p.dwQuestId=readInteger<DWORD>(v.at("dwQuestId"));
}
void readProperties(MoverProp& p,const Json& v){
 exactKeys(v,{"dwID","dwAI","dwStr","dwSta","dwDex","dwInt","dwHR","dwER","dwRace","dwBelligerence","dwGender","dwLevel","dwFlightLevel","dwSize","dwClass","bIfParts","nChaotic","dwUseable","dwActionRadius","dwAtkMin","dwAtkMax","dwAtk1","dwAtk2","dwAtk3","dwAtk4","dwVerticalRate","dwDiagonalRate","dwThrustRate","dwChestRate","dwHeadRate","dwArmRate","dwLegRate","dwAttackSpeed","dwReAttackDelay","dwAddHp","dwAddMp","dwNaturalArmor","nAbrasion","nHardness","dwAdjAtkDelay","eElementType","wElementAtk","dwHideLevel","fSpeed","dwShelter","dwFlying","dwJumpIng","dwAirJump","bTaming","dwResisMgic","nResistElecricity","nResistFire","nResistWind","nResistWater","nResistEarth","dwCash","dwSourceMaterial","dwMaterialAmount","dwCohesion","dwHoldingTime","dwCorrectionValue","nExpValue","nFxpValue","nBodyState","dwAddAbility","bKillable","dwVirtItem[0]","dwVirtItem[1]","dwVirtItem[2]","bVirtType[0]","bVirtType[1]","bVirtType[2]","dwSndAtk1","dwSndAtk2","dwSndDie1","dwSndDie2","dwSndDmg1","dwSndDmg2","dwSndDmg3","dwSndIdle1","dwSndIdle2"});
 p.dwID=readInteger<DWORD>(v.at("dwID"));
 p.dwAI=readInteger<DWORD>(v.at("dwAI"));
 p.dwStr=readInteger<DWORD>(v.at("dwStr"));
 p.dwSta=readInteger<DWORD>(v.at("dwSta"));
 p.dwDex=readInteger<DWORD>(v.at("dwDex"));
 p.dwInt=readInteger<DWORD>(v.at("dwInt"));
 p.dwHR=readInteger<DWORD>(v.at("dwHR"));
 p.dwER=readInteger<DWORD>(v.at("dwER"));
 p.dwRace=readInteger<DWORD>(v.at("dwRace"));
 p.dwBelligerence=readInteger<DWORD>(v.at("dwBelligerence"));
 p.dwGender=readInteger<DWORD>(v.at("dwGender"));
 p.dwLevel=readInteger<DWORD>(v.at("dwLevel"));
 p.dwFlightLevel=readInteger<DWORD>(v.at("dwFlightLevel"));
 p.dwSize=readInteger<DWORD>(v.at("dwSize"));
 p.dwClass=readInteger<DWORD>(v.at("dwClass"));
 p.bIfParts=readInteger<BOOL>(v.at("bIfParts"));
 p.nChaotic=readInteger<int>(v.at("nChaotic"));
 p.dwUseable=readInteger<DWORD>(v.at("dwUseable"));
 p.dwActionRadius=readInteger<DWORD>(v.at("dwActionRadius"));
 p.dwAtkMin=readInteger<DWORD>(v.at("dwAtkMin"));
 p.dwAtkMax=readInteger<DWORD>(v.at("dwAtkMax"));
 p.dwAtk1=readInteger<DWORD>(v.at("dwAtk1"));
 p.dwAtk2=readInteger<DWORD>(v.at("dwAtk2"));
 p.dwAtk3=readInteger<DWORD>(v.at("dwAtk3"));
 p.dwAtk4=readInteger<DWORD>(v.at("dwAtk4"));
 p.dwVerticalRate=readInteger<DWORD>(v.at("dwVerticalRate"));
 p.dwDiagonalRate=readInteger<DWORD>(v.at("dwDiagonalRate"));
 p.dwThrustRate=readInteger<DWORD>(v.at("dwThrustRate"));
 p.dwChestRate=readInteger<DWORD>(v.at("dwChestRate"));
 p.dwHeadRate=readInteger<DWORD>(v.at("dwHeadRate"));
 p.dwArmRate=readInteger<DWORD>(v.at("dwArmRate"));
 p.dwLegRate=readInteger<DWORD>(v.at("dwLegRate"));
 p.dwAttackSpeed=readInteger<DWORD>(v.at("dwAttackSpeed"));
 p.dwReAttackDelay=readInteger<DWORD>(v.at("dwReAttackDelay"));
 p.dwAddHp=readInteger<DWORD>(v.at("dwAddHp"));
 p.dwAddMp=readInteger<DWORD>(v.at("dwAddMp"));
 p.dwNaturalArmor=readInteger<DWORD>(v.at("dwNaturalArmor"));
 p.nAbrasion=readInteger<int>(v.at("nAbrasion"));
 p.nHardness=readInteger<int>(v.at("nHardness"));
 p.dwAdjAtkDelay=readInteger<DWORD>(v.at("dwAdjAtkDelay"));
 p.eElementType=static_cast<SAI79::ePropType>(readInteger<int32_t>(v.at("eElementType")));
 p.wElementAtk=readInteger<short>(v.at("wElementAtk"));
 p.dwHideLevel=readInteger<DWORD>(v.at("dwHideLevel"));
 p.fSpeed=readFloat(v.at("fSpeed"));
 p.dwShelter=readInteger<DWORD>(v.at("dwShelter"));
 p.dwFlying=readInteger<DWORD>(v.at("dwFlying"));
 p.dwJumpIng=readInteger<DWORD>(v.at("dwJumpIng"));
 p.dwAirJump=readInteger<DWORD>(v.at("dwAirJump"));
 p.bTaming=readInteger<DWORD>(v.at("bTaming"));
 p.dwResisMgic=readInteger<DWORD>(v.at("dwResisMgic"));
 p.nResistElecricity=readInteger<int>(v.at("nResistElecricity"));
 p.nResistFire=readInteger<int>(v.at("nResistFire"));
 p.nResistWind=readInteger<int>(v.at("nResistWind"));
 p.nResistWater=readInteger<int>(v.at("nResistWater"));
 p.nResistEarth=readInteger<int>(v.at("nResistEarth"));
 p.dwCash=readInteger<DWORD>(v.at("dwCash"));
 p.dwSourceMaterial=readInteger<DWORD>(v.at("dwSourceMaterial"));
 p.dwMaterialAmount=readInteger<DWORD>(v.at("dwMaterialAmount"));
 p.dwCohesion=readInteger<DWORD>(v.at("dwCohesion"));
 p.dwHoldingTime=readInteger<DWORD>(v.at("dwHoldingTime"));
 p.dwCorrectionValue=readInteger<DWORD>(v.at("dwCorrectionValue"));
 p.nExpValue=readInteger<EXPINTEGER>(v.at("nExpValue"));
 p.nFxpValue=readInteger<int>(v.at("nFxpValue"));
 p.nBodyState=readInteger<DWORD>(v.at("nBodyState"));
 p.dwAddAbility=readInteger<DWORD>(v.at("dwAddAbility"));
 p.bKillable=readInteger<DWORD>(v.at("bKillable"));
 p.dwVirtItem[0]=readInteger<DWORD>(v.at("dwVirtItem[0]"));
 p.dwVirtItem[1]=readInteger<DWORD>(v.at("dwVirtItem[1]"));
 p.dwVirtItem[2]=readInteger<DWORD>(v.at("dwVirtItem[2]"));
 p.bVirtType[0]=readInteger<DWORD>(v.at("bVirtType[0]"));
 p.bVirtType[1]=readInteger<DWORD>(v.at("bVirtType[1]"));
 p.bVirtType[2]=readInteger<DWORD>(v.at("bVirtType[2]"));
 p.dwSndAtk1=readInteger<DWORD>(v.at("dwSndAtk1"));
 p.dwSndAtk2=readInteger<DWORD>(v.at("dwSndAtk2"));
 p.dwSndDie1=readInteger<DWORD>(v.at("dwSndDie1"));
 p.dwSndDie2=readInteger<DWORD>(v.at("dwSndDie2"));
 p.dwSndDmg1=readInteger<DWORD>(v.at("dwSndDmg1"));
 p.dwSndDmg2=readInteger<DWORD>(v.at("dwSndDmg2"));
 p.dwSndDmg3=readInteger<DWORD>(v.at("dwSndDmg3"));
 p.dwSndIdle1=readInteger<DWORD>(v.at("dwSndIdle1"));
 p.dwSndIdle2=readInteger<DWORD>(v.at("dwSndIdle2"));
 p.m_fHitPoint_Rate=1.0f;
 p.m_fAttackPower_Rate=1.0f;
 p.m_fDefence_Rate=1.0f;
 p.m_fExp_Rate=1.0f;
 p.m_fItemDrop_Rate=1.0f;
 p.m_fPenya_Rate=1.0f;
 p.m_bRate=0;
}
void readProperties(AddSkillProp& p,const Json& v){
 exactKeys(v,{"dwID","dwName","dwSkillLvl","dwAbilityMin","dwAbilityMax","dwAttackSpeed","dwDmgShift","nProbability","dwTaunt","dwDestParam[0]","dwDestParam[1]","nAdjParamVal[0]","nAdjParamVal[1]","dwChgParamVal[0]","dwChgParamVal[1]","nDestData1[0]","nDestData1[1]","nDestData1[2]","dwActiveSkill","dwActiveSkillRate","nReqMp","nReqFp","dwSkillReady","dwSkillRange","dwCircleTime","dwPainTime","dwSkillTime","nSkillCount","dwSkillExp","dwExp","dwComboSkillTime"});
 p.dwID=readInteger<DWORD>(v.at("dwID"));
 p.dwName=readInteger<DWORD>(v.at("dwName"));
 p.dwSkillLvl=readInteger<DWORD>(v.at("dwSkillLvl"));
 p.dwAbilityMin=readInteger<DWORD>(v.at("dwAbilityMin"));
 p.dwAbilityMax=readInteger<DWORD>(v.at("dwAbilityMax"));
 p.dwAttackSpeed=readInteger<DWORD>(v.at("dwAttackSpeed"));
 p.dwDmgShift=readInteger<DWORD>(v.at("dwDmgShift"));
 p.nProbability=readInteger<DWORD>(v.at("nProbability"));
 p.dwTaunt=readInteger<DWORD>(v.at("dwTaunt"));
 p.dwDestParam[0]=readInteger<DWORD>(v.at("dwDestParam[0]"));
 p.dwDestParam[1]=readInteger<DWORD>(v.at("dwDestParam[1]"));
 p.nAdjParamVal[0]=readInteger<DWORD>(v.at("nAdjParamVal[0]"));
 p.nAdjParamVal[1]=readInteger<DWORD>(v.at("nAdjParamVal[1]"));
 p.dwChgParamVal[0]=readInteger<DWORD>(v.at("dwChgParamVal[0]"));
 p.dwChgParamVal[1]=readInteger<DWORD>(v.at("dwChgParamVal[1]"));
 p.nDestData1[0]=readInteger<int>(v.at("nDestData1[0]"));
 p.nDestData1[1]=readInteger<int>(v.at("nDestData1[1]"));
 p.nDestData1[2]=readInteger<int>(v.at("nDestData1[2]"));
 p.dwActiveSkill=readInteger<DWORD>(v.at("dwActiveSkill"));
 p.dwActiveSkillRate=readInteger<DWORD>(v.at("dwActiveSkillRate"));
 p.nReqMp=readInteger<int>(v.at("nReqMp"));
 p.nReqFp=readInteger<int>(v.at("nReqFp"));
 p.dwSkillReady=readInteger<DWORD>(v.at("dwSkillReady"));
 p.dwSkillRange=readInteger<DWORD>(v.at("dwSkillRange"));
 p.dwCircleTime=readInteger<DWORD>(v.at("dwCircleTime"));
 p.dwPainTime=readInteger<DWORD>(v.at("dwPainTime"));
 p.dwSkillTime=readInteger<DWORD>(v.at("dwSkillTime"));
 p.nSkillCount=readInteger<int>(v.at("nSkillCount"));
 p.dwSkillExp=readInteger<DWORD>(v.at("dwSkillExp"));
 p.dwExp=readInteger<DWORD>(v.at("dwExp"));
 p.dwComboSkillTime=readInteger<DWORD>(v.at("dwComboSkillTime"));
}


#include "BundleGuard.h"
#include <psapi.h>
#include <chrono>
struct Snapshot {
 std::string manifest_sha;
 std::map<DWORD,MoverProp> movers;
 std::map<DWORD,ItemProp> items,skills;
 std::map<DWORD,AddSkillProp> skilllevels;
 NameMap itemNames,moverNames;
 std::array<std::map<int,std::string>,4> text;
};
template<class P> void storeProperty(std::map<DWORD,P>& output,DWORD id,const P& p){check(output.emplace(id,p).second,"duplicate numeric id");}
std::unique_ptr<Snapshot> loadSnapshot(const char* path,const char* digest,int lang,UINT cp){
 auto bundle=FlyffBundle::stage(path,digest);
 auto snapshot=std::make_unique<Snapshot>();snapshot->manifest_sha=bundle.manifest_sha;
 for(size_t table=0;table<4;++table){
  const bool mover=table==0,skilllevel=table==3,skill=table==2;
  const auto& doc=bundle.tables[table];const auto& rows=doc.at("rows");
  std::set<std::string> symbols;
  for(const auto& row:rows){
   auto symbol=utf8(row.at("symbol"));check(symbols.insert(symbol).second,"duplicate symbol");
   const DWORD id=resolveId(row.at("symbol"),mover?"MI_":skilllevel?"SA_":skill?"SI_":"II_");
   const auto& props=row.at("properties");
   if(mover){
    exactKeys(row,{"symbol","properties","names"});MoverProp p{};readProperties(p,props);
    check(p.dwID==id&&id<MAX_PROPMOVER,"mover numeric identity");
    applyNames(p,row,lang,cp,snapshot->moverNames,false);
    storeProperty(snapshot->movers,id,p);
    std::string t=std::to_string(id)+"\t"+hextext(p.szName);
    if(false)t+="\t"+hextext(p.szNameEn);snapshot->text[table].emplace(id,t);
   }else if(skilllevel){
    exactKeys(row,{"symbol","properties"});AddSkillProp p{};readProperties(p,props);
    check(p.dwID==id&&p.dwSkillLvl>0,"skill level identity");
    storeProperty(snapshot->skilllevels,id,p);
   }else{
    exactKeys(row,{"symbol","properties","names","commands","icon","text_file"});ItemProp p{};readProperties(p,props);
    check(p.dwID==id,"item numeric identity");
    applyNames(p,row,lang,cp,snapshot->itemNames,false);
    const auto& a=row.at("commands");check(a.is_array()&&a.size()==6,"localized command array");for(const auto& v:a)utf8(v);
    checked_copy(p.szIcon,narrowText(row.at("icon"),cp).c_str());checked_copy(p.szTextFileName,narrowText(row.at("text_file"),cp).c_str());
    auto cmd=narrowText(a.at(lang),cp);check(CopyItemCommandText(p.szCommand,cmd.c_str(),FlyffResourceContract::Tables[table].name,id,lang),"command conversion");
    storeProperty(skill?snapshot->skills:snapshot->items,id,p);
    std::string t=std::to_string(id)+"\t"+hextext(p.szName);
    if(false)t+="\t"+hextext(p.szNameEn);
    t+="\t"+hextext(p.szIcon)+"\t"+hextext(p.szTextFileName)+"\t"+hextext(p.szCommand);snapshot->text[table].emplace(id,t);
   }
  }
  // The table was already verified from the exact authenticated bytes.
  // Release its DOM once property staging is complete.
  bundle.tables[table]=Json();
 }
 for(const auto& x:snapshot->skilllevels)check(snapshot->skills.count(x.second.dwName)==1,"typed skill reference");
 return snapshot;
}
template<class T> void writeNumeric(const std::map<DWORD,T>& records,const std::filesystem::path& path){
 std::ofstream f(path);check(bool(f),"numeric output open");
 for(const auto& x:records)f<<project(x.second)<<'\n';check(bool(f),"numeric output write");
}
void writeNameMap(NameMap& map,const std::filesystem::path& path){
 const auto lookups=map.lookup();std::ofstream f(path);check(bool(f),"map output open");
 for(const auto& x:lookups)f<<hextext(x.first.c_str())<<'\t'<<x.second<<'\n';check(bool(f),"map output write");
}
void dumpSnapshot(Snapshot& s,const std::filesystem::path& output){
 std::filesystem::create_directories(output);
 writeNumeric(s.movers,output/"propMover.txt.tsv");writeNumeric(s.items,output/"propItem.txt.tsv");
 writeNumeric(s.skills,output/"propSkill.txt.tsv");writeNumeric(s.skilllevels,output/"propSkillAdd.csv.tsv");
 for(size_t i=0;i<4;++i){std::ofstream f(output/(std::string(FlyffResourceContract::Tables[i].name)+".text"));for(const auto& x:s.text[i])f<<x.second<<'\n';check(bool(f),"text output");}
 writeNameMap(s.moverNames,output/"mover.names");writeNameMap(s.itemNames,output/"item_skill.names");
 printf("LOOKUPS %zu %zu CONFLICTS %zu %zu\n",s.moverNames.inserted.size(),s.itemNames.inserted.size(),s.moverNames.conflicts(),s.itemNames.conflicts());
}
void legacyNames(const std::filesystem::path& output,int lang){
 auto p=std::make_unique<CProject>();p->m_nLanguage=lang;
 CFixedArray<ItemProp> items,skills;
 check(p->LoadPropMover("propMover.txt"),"legacy movers");
 check(p->LoadPropItem("propItem.txt",&items),"legacy items");
 check(p->LoadPropItem("propSkill.txt",&skills),"legacy skills");
 writeNameMap(p->m_mapMVI,output/"legacy_mover.names");writeNameMap(p->m_mapII,output/"legacy_item_skill.names");
 printf("LEGACY_LOOKUPS %zu %zu CONFLICTS %zu %zu\n",p->m_mapMVI.inserted.size(),p->m_mapII.inserted.size(),p->m_mapMVI.conflicts(),p->m_mapII.conflicts());
}
// Startup-only publication model. No pointer swap into CProject or hot reload.
class SnapshotOwner {
 std::unique_ptr<Snapshot> active_;
public:
 const Snapshot* get()const{return active_.get();}
 void replace(std::unique_ptr<Snapshot> next)noexcept{active_.swap(next);}
 Snapshot& view(){check(bool(active_),"no active snapshot");return *active_;}
};
int main(int argc,char**argv){
 try{
  check(argc>=8&&(argc-8)%2==0,"usage: project baseline trusted-digest output language codepage optional-suite [candidate digest]...");
  const int lang=atoi(argv[5]);const UINT cp=atoi(argv[6]);
  check(lang>=0&&lang<6,"language");
  g_codePage=(WORD)cp;
  std::filesystem::path out=argv[4];std::filesystem::create_directories(out);
  initProject(argv[1],(out/"initialization").string().c_str());
  const auto start=std::chrono::steady_clock::now();
  SnapshotOwner owner;owner.replace(loadSnapshot(argv[2],argv[3],lang,cp));
  dumpSnapshot(owner.view(),out/"baseline");legacyNames(out,lang);
  printf("BASELINE_READY %zu\n",owner.get()->items.size()+owner.get()->skills.size()+owner.get()->movers.size()+owner.get()->skilllevels.size());
  const std::string mode=argv[7];
  if(mode=="reject"){
   for(int i=8;i<argc;i+=2){
    const auto* old=owner.get();auto before=project(old->items.begin()->second);
    try{auto staged=loadSnapshot(argv[i],argv[i+1],lang,cp);throw std::logic_error("invalid candidate accepted");}
    catch(const std::logic_error&){throw;}
    catch(const std::exception& ex){printf("REJECT %s | %s\n",std::filesystem::path(argv[i]).filename().string().c_str(),ex.what());}
    check(owner.get()==old&&project(owner.get()->items.begin()->second)==before,"rejected load changed active snapshot");
   }
   dumpSnapshot(owner.view(),out/"after_rejection");
  }else if(mode=="replace"){
   check(argc==10,"replace args");auto next=loadSnapshot(argv[8],argv[9],lang,cp);
   const auto* old=owner.get();check(next.get()!=old,"staged snapshot identity");
   owner.replace(std::move(next));dumpSnapshot(owner.view(),out/"replacement");
   printf("REPLACEMENT_READY %zu\n",owner.get()->items.size()+owner.get()->skills.size()+owner.get()->movers.size()+owner.get()->skilllevels.size());
  }else check(mode=="baseline"&&argc==8,"invalid mode");
  PROCESS_MEMORY_COUNTERS counters{};counters.cb=sizeof(counters);
  if(GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters)))printf("PEAK_WORKING_SET %zu\n",(size_t)counters.PeakWorkingSetSize);
  printf("ELAPSED_MS %lld\n",(long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count());
  return 0;
 }catch(std::exception const& ex){fprintf(stderr,"%s\n",ex.what());return 2;}
}
