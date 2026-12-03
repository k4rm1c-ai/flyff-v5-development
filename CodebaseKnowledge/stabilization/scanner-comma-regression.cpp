#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <cwchar>
#include <string>
#include <vector>
#define __SCRIPT_TOOL
#define MAX_TOKENSTR 1024
#define NULL_ID 0xffffffff
#ifdef TEST_MULTILANG
#define _MULTI_LANGUAGE_
WORD g_codePage=932;
const char* CharNextEx(const char* s){return CharNextExA(g_codePage,s,0);}
BOOL IsMultiByte(const char* s){return CharNextEx(s)-s>1;}
#endif
enum {NONE_,ARG,VAR,IF,ELSE,FOR,DO,WHILE,BREAK,SWITCH,ANSWER,SELECT,YESNO,CASE,DEFAULT,GOTO,RETURN,EOL,DEFINE,INCLUDE,ENUM,FINISHED,END};
enum {LT=1,LE,GT,GE,EQ,NE,NT};
enum {TEMP,DELIMITER,IDENTIFIER,NUMBER,HEX,KEYWORD,STRING,BLOCK};
struct CString{std::string s;void Empty(){s.clear();}BOOL IsEmpty()const{return s.empty();}char operator[](int i)const{return s[i];}operator const char*()const{return s.c_str();}
 CString& operator=(const char* p){s=p;return *this;}
 CString& operator=(const wchar_t* p){int n=WideCharToMultiByte(CP_ACP,0,p,-1,NULL,0,NULL,NULL);std::vector<char> b(n?n:1);if(n)WideCharToMultiByte(CP_ACP,0,p,-1,b.data(),n,NULL,NULL);s=b.data();return *this;}
};
int errors=0;void WriteError(const char*){++errors;}
struct CScanner{
 BOOL m_bTokenFailed=FALSE,m_bComma=FALSE,m_bWideChar=FALSE,m_bErrorCheck=TRUE;DWORD m_dwDef=0;
 char* m_pBuf=nullptr,*m_pProg=nullptr,*token=m_mszToken;char m_mszToken[MAX_TOKENSTR]={};wchar_t m_wszToken[MAX_TOKENSTR]={};
 CString Token;int tok=NONE_,tokenType=TEMP,m_nDoubleOps=0;
 int isdelim(wchar_t c){return strchr(" !:;,+-<>'/*%^=()&|\"{}",c)||c==9||c=='\r'||c==0||c=='\n';}
 int iswhite(wchar_t c){return c>0&&c<=0x20;}
 BOOL HasTokenError()const{return m_bTokenFailed;}int RejectToken();
 int GetToken(BOOL=FALSE);int GetToken_Wide(BOOL);int GetToken2(BOOL=FALSE);void GetLastFull();int GetNumber(BOOL=FALSE);DWORD GetHex(BOOL=FALSE);int GetLineNum(LPVOID=nullptr);
 void fixture(std::string& s){m_bTokenFailed=FALSE;m_bWideChar=FALSE;m_pBuf=m_pProg=&s[0];m_mszToken[0]=0;}
 void fixture(std::wstring& s){m_bTokenFailed=FALSE;m_bWideChar=TRUE;m_pBuf=m_pProg=(char*)&s[0];m_mszToken[0]=0;}
};

int CScanner::RejectToken()
{
	if(!m_bTokenFailed && m_bErrorCheck) WriteError("Scanner: invalid or oversized token");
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
void CScanner::GetLastFull()
{
	if(!m_pProg||m_bTokenFailed) { RejectToken(); return; }
	if(m_bWideChar)
	{
		wchar_t* pProg=(wchar_t*)m_pProg; wchar_t* out=m_wszToken;
		while(iswhite(*pProg)&&*pProg!='\r') ++pProg;
		while(*pProg && *pProg!='\r')
		{ if(out>=m_wszToken+MAX_TOKENSTR-1) { m_pProg=(char*)pProg; RejectToken(); return; } *out++=*pProg++; }
		while(out>m_wszToken && iswhite(out[-1])) --out;
		*out=0; m_pProg=(char*)pProg;
		if(!ConvertScannerToken(m_wszToken,m_mszToken,sizeof(m_mszToken))) { RejectToken(); return; }
		Token=m_wszToken;
	}
	else
	{
		while(iswhite(*m_pProg)&&*m_pProg!='\r') ++m_pProg;
		char* out=m_mszToken;
		while(*m_pProg && *m_pProg!='\r')
		{ if(!CopyScannerUnit(m_pProg,out,m_mszToken+MAX_TOKENSTR-1,true)) { RejectToken(); return; } }
		while(out>m_mszToken && iswhite(out[-1])) --out;
		*out=0; Token=token;
	}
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
	// white space를 스킵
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

	while(*m_pProg=='/') // 주석문 처리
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
				// 파일의 끝이라면?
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
	// 화일의 끝
	if(*m_pProg=='\0') 
	{
		tok = FINISHED;
		tokenType = DELIMITER; 
		goto EXIT;
	}
	// Comma 형식의 구분자인가?
	if( bComma || m_bComma )
	{
		// 콤마나 데이타의 끝, 또는 엔터 코드가 나올 때까지 읽는다.
		// 콤마 구분일 경우는 그것은 pszTemp와 NUMBER만을 구분한다.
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
		// white space를 스킵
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
	// 스트링 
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
	// 숫자
#if !defined(_MULTI_LANGUAGE_)
	if( isdigit( *m_pProg ) && !IsDBCSLeadByte( *m_pProg ) ) //숫자 검사만으로 끝나는데 왜 한글이 아닐 경우도 체크하지?
#else //_MULTI_LANGUAGE_
	if( isdigit( *m_pProg ) && !IsMultiByte( m_pProg ) ) //숫자 검사만으로 끝나는데 왜 한글이 아닐 경우도 체크하지?
#endif //_MULTI_LANGUAGE_
	{
		while( !isdelim( *m_pProg ) ) { if(pszTemp>=m_mszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*m_pProg++; }
		tokenType = NUMBER; goto EXIT;
	}
	// 변수와 명령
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
	// white space를 스킵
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

	while(*pProg=='/') // 주석문 처리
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
				// 파일의 끝이라면?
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
	// 화일의 끝
	if(*pProg=='\0') 
	{
		tok = FINISHED;
		tokenType = DELIMITER; 
		goto EXIT;
	}
	// Comma 형식의 구분자인가?
	if( bComma || m_bComma )
	{
		// 콤마나 데이타의 끝, 또는 엔터 코드가 나올 때까지 읽는다.
		// 콤마 구분일 경우는 그것은 pszTemp와 NUMBER만을 구분한다.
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
		// white space를 스킵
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
	// 스트링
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
	// 숫자
	if( isdigit( *pProg ) && !IsDBCSLeadByte( *pProg ) ) //숫자 검사만으로 끝나는데 왜 한글이 아닐 경우도 체크하지?
	{
		while( !isdelim( *pProg ) ) { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
		tokenType = NUMBER; goto EXIT;
	}
	// 변수와 명령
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
int CScanner::GetToken2( BOOL bComma )
{
	if(!m_pProg||m_bTokenFailed) return RejectToken();
	wchar_t* pProg = (wchar_t*)m_pProg;
	wchar_t* pszTemp = m_wszToken; *pszTemp = '\0';
	tokenType = TEMP; tok = NONE_;
	m_nDoubleOps = 0;
BACK:
	// white space를 스킵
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
/*
	while(*pProg=='/') // 주석문 처리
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
				// 파일의 끝이라면?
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
	*/
	// 화일의 끝
	if(*pProg=='\0') 
	{
		tok = FINISHED;
		tokenType = DELIMITER; 
		goto EXIT;
	}
	// Comma 형식의 구분자인가?
	if( bComma || m_bComma )
	{
		// 콤마나 데이타의 끝, 또는 엔터 코드가 나올 때까지 읽는다.
		// 콤마 구분일 경우는 그것은 pszTemp와 NUMBER만을 구분한다.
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
		// white space를 스킵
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
	// 스트링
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
	// 숫자
	if( isdigit( *pProg ) && !IsDBCSLeadByte( *pProg ) ) //숫자 검사만으로 끝나는데 왜 한글이 아닐 경우도 체크하지?
	{
		while( !isdelim( *pProg ) ) { if(pszTemp>=m_wszToken+MAX_TOKENSTR-1) goto REJECT; *pszTemp++=*pProg++; }
		tokenType = NUMBER; goto EXIT;
	}
	// 변수와 명령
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
	if(comma) { if(text[0]!='0' || text[1]!='x') return FALSE; text+=2; }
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
DWORD CScanner::GetHex( BOOL bComma )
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
	m_dwDef = 0;
	return 0;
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

int passed=0;void check(bool b,const char* n){if(!b){printf("FAIL %s\n",n);exit(1);}++passed;printf("PASS %s\n",n);}
bool invalid(CScanner& s){return s.HasTokenError()&&s.tok==FINISHED&&s.tokenType==DELIMITER&&s.Token.IsEmpty()&&!s.m_mszToken[0]&&!s.m_wszToken[0];}
int main(){CScanner s;std::string a;std::wstring w;
 a="";s.fixture(a);check(s.GetToken()==DELIMITER&&s.tok==FINISHED&&!s.HasTokenError(),"ordinary EOF not error");
 {CScanner empty;empty.GetToken();check(invalid(empty),"unloaded scanner rejects safely");}
 a=std::string(1023,'a')+";";s.fixture(a);check(s.GetToken()==TEMP&&strlen(s.token)==1023&&!s.HasTokenError()&&s.GetToken()==DELIMITER&&s.token[0]==';',"narrow exact identifier capacity");
 a=std::string(1024,'a')+";";s.fixture(a);s.GetToken();check(invalid(s),"narrow oversize identifier rejected");
 s.GetToken();check(invalid(s),"scanner error latches");
 a=std::string(1024,'7');s.fixture(a);s.GetToken();check(invalid(s),"narrow oversize numeric token rejected");
 a="0x"+std::string(1024,'f');s.fixture(a);s.GetToken();check(invalid(s),"narrow oversize hexadecimal token rejected");
 a="\""+std::string(1023,'x')+"\"";s.fixture(a);check(s.GetToken()==STRING&&strlen(s.token)==1023&&!s.HasTokenError(),"quoted exact capacity");
 a="\""+std::string(1024,'x')+"\"";s.fixture(a);s.GetToken();check(invalid(s),"oversize quoted token rejected");
 a="\"unterminated";s.fixture(a);s.GetToken();check(invalid(s),"unterminated quote rejected");
 a="\"unterminated";s.fixture(a);s.GetToken(TRUE);check(invalid(s),"unterminated comma quote rejected");
 a=std::string(1023,'a')+",end";s.fixture(a);s.GetToken(TRUE);check(strlen(s.token)==1023&&!s.HasTokenError(),"comma exact capacity");
 a=std::string(1024,'a')+",end";s.fixture(a);s.GetToken(TRUE);check(invalid(s),"oversize comma field rejected");
 a="\"    \",end";s.fixture(a);s.GetToken(TRUE);check(!s.HasTokenError()&&!s.token[0],"all-space quoted comma field trims safely");
 a="// comment\rnext";s.fixture(a);s.GetToken();check(!s.HasTokenError()&&!strcmp(s.token,"next"),"CR-only comment preserves next character");
 a="// comment\r\nnext";s.fixture(a);s.GetToken();check(!s.HasTokenError()&&!strcmp(s.token,"next"),"CRLF comment preserved");
 a="/* unfinished";s.fixture(a);s.GetToken();check(invalid(s),"unterminated block comment rejected");
 a="/* complete */next";s.fixture(a);s.GetToken();check(!s.HasTokenError()&&!strcmp(s.token,"next"),"valid block comment skipped");
 a="  words here   \r";s.fixture(a);s.GetLastFull();check(!s.HasTokenError()&&!strcmp(s.token,"words here"),"last full preserves content and trims");
 a=std::string(1024,'x');s.fixture(a);s.GetLastFull();check(invalid(s),"last full oversize rejected");
 w=std::wstring(1023,L'x')+L";";s.fixture(w);check(s.GetToken()==TEMP&&wcslen(s.m_wszToken)==1023&&strlen(s.token)==1023&&!s.HasTokenError(),"wide exact capacity");
 w=std::wstring(1024,L'x');s.fixture(w);s.GetToken();check(invalid(s),"wide oversize identifier rejected");
 w=L"\""+std::wstring(1024,L'x')+L"\"";s.fixture(w);s.GetToken();check(invalid(s),"wide oversize string rejected");
 w=L"\"unfinished";s.fixture(w);s.GetToken(TRUE);check(invalid(s),"wide unterminated comma quote rejected");
 w=L"\"   \",end";s.fixture(w);s.GetToken(TRUE);check(!s.HasTokenError()&&!s.token[0],"wide empty trim safe");
 w=std::wstring(1024,L'a');s.fixture(w);s.GetLastFull();check(invalid(s),"wide last full bounded");
 w=std::wstring(1024,L'x');s.fixture(w);s.GetToken2();check(invalid(s),"script-tool token bounded");
 a="0xffffffff";s.fixture(a);check(s.GetHex()==0xffffffff&&!s.HasTokenError(),"unsigned hexadecimal maximum");
 a="0x00000000000000000000000000000001";s.fixture(a);check(s.GetHex()==1&&!s.HasTokenError(),"leading zero hex avoids oversized shifts");
 a="0x100000000";s.fixture(a);check(s.GetHex()==0&&invalid(s),"hex overflow rejected");
 a="0x1g";s.fixture(a);check(s.GetNumber()==0&&invalid(s),"invalid hexadecimal digit rejected");
 a="0x";s.fixture(a);check(s.GetHex()==0&&invalid(s),"empty hexadecimal rejected");
 a="a\r\nb\r\nc";s.fixture(a);char other=0;check(s.GetLineNum(&other)==2,"unrelated diagnostic pointer stops at source terminator");
#ifdef TEST_MULTILANG
 w=L"\""+std::wstring(511,(wchar_t)0x3042)+L"\"";s.fixture(w);check(s.GetToken()==STRING&&strlen(s.token)==1022&&!s.HasTokenError(),"multibyte conversion exact fitting output");
 w=L"\""+std::wstring(512,(wchar_t)0x3042)+L"\"";s.fixture(w);s.GetToken();check(invalid(s),"wide conversion expansion cannot overflow narrow buffer");
 a=std::string("\"")+std::string(1022,'x')+"\x82\xa0\"";s.fixture(a);s.GetToken();check(invalid(s),"DBCS unit never splits at destination boundary");
 a=std::string("\"")+std::string(1021,'x')+"\x82\xa0\"";s.fixture(a);check(s.GetToken()==STRING&&strlen(s.token)==1023&&!s.HasTokenError(),"DBCS unit fits exactly");
#endif

 a="0xff,next";s.fixture(a);check(s.GetHex(TRUE)==255&&!s.HasTokenError(),"comma prefix hex accepted");
 a="0xffffffff,next";s.fixture(a);check((DWORD)s.GetNumber(TRUE)==0xffffffff&&!s.HasTokenError(),"comma max hex accepted");
 a="0x100000000,next";s.fixture(a);check(s.GetHex(TRUE)==0&&invalid(s),"comma overflow rejected");
 a="0x,next";s.fixture(a);check(s.GetHex(TRUE)==0&&invalid(s),"comma empty hex rejected");
 a="0x0x1,next";s.fixture(a);check(s.GetHex(TRUE)==0&&invalid(s),"double comma prefix rejected");
 a="0x0x1";s.fixture(a);check(s.GetHex()==0&&invalid(s),"double ordinary prefix rejected");
 a="0x1a,next";s.fixture(a);s.m_bComma=TRUE;check(s.GetHex()==26&&!s.HasTokenError(),"persistent comma mode hex accepted");s.m_bComma=FALSE;
 w=L"0x7f,next";s.fixture(w);check(s.GetHex(TRUE)==127&&!s.HasTokenError(),"wide comma hex accepted");
 printf("TOTAL %d\n",passed);}
