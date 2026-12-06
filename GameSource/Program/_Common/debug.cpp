// DebugDlg.cpp : implementation file
//

#include "stdafx.h"
#include "Debug.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

void FILEOUT(LPCTSTR lpszFileName,LPCTSTR lpszFormat, ...)
{
	va_list args;
	va_start(args, lpszFormat);
	int nBuf;
	TCHAR szBuffer[512];
	nBuf = _vsntprintf(szBuffer, 511, lpszFormat, args);
	szBuffer[511] = 0;
	if (nBuf < 0) nBuf = (int)strlen(szBuffer);
	va_end(args);
	TRACE("%s", szBuffer);
	FILE* fp;
	if(!(fp = fopen(lpszFileName,"a")))
		if(!(fp = fopen(lpszFileName,"wt")))
			return;
	fprintf(fp,"%s",szBuffer);
	fprintf(fp,"\r\n");
	fclose(fp);
}

#if !defined( __XTOOL ) && !defined( __SFXEDITOR) //&& !defined( __DAISY )
//CRIT_SEC	s_csLog;
static void AppendOriginalDiagnostic(const char* path,const char* severity,
    const char* message,bool truncated)
{
    SYSTEMTIME now;
    GetLocalTime(&now);
    char module[MAX_PATH]={0};
    GetModuleFileNameA(NULL,module,sizeof(module));
    module[sizeof(module)-1]=0;
    const char* name=strrchr(module,'\\');
    name=name?name+1:module;
    char record[4608]={0};
    const int size=_snprintf_s(record,sizeof(record),_TRUNCATE,
        "%d/%02d/%02d\t%02d:%02d:%02d\n%s\n"
        "[diagnostic severity=%s module=%s pid=%lu tid=%lu ms=%03u truncated=%u]\n",
        now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,
        message,severity,*name?name:"unknown",(unsigned long)GetCurrentProcessId(),
        (unsigned long)GetCurrentThreadId(),(unsigned int)now.wMilliseconds,
        truncated?1U:0U);
    if(size<=0)return;
    HANDLE file=CreateFileA(path,FILE_APPEND_DATA,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return;
    DWORD written=0;
    WriteFile(file,record,(DWORD)size,&written,NULL);
    CloseHandle(file);
}

void WriteLog( LPCTSTR lpszFormat, ... )
{
    const DWORD savedError=GetLastError();
    char message[4096]={0};
    va_list args;
    va_start(args,lpszFormat);
    const int length=_vsnprintf_s(message,sizeof(message),_TRUNCATE,lpszFormat,args);
    va_end(args);
#ifdef __IDC
    AppendOriginalDiagnostic("..\\error.log","LOG",message,length<0);
#else
    AppendOriginalDiagnostic("error.log","LOG",message,length<0);
#endif
    SetLastError(savedError);
}

void WriteError( LPCTSTR lpszFormat, ... )
{
    const DWORD savedError=GetLastError();
    char message[4096]={0};
    va_list args;
    va_start(args,lpszFormat);
    const int length=_vsnprintf_s(message,sizeof(message),_TRUNCATE,lpszFormat,args);
    va_end(args);
#ifdef __IDC
    AppendOriginalDiagnostic("..\\eh.log","ERROR",message,length<0);
#else
    AppendOriginalDiagnostic("eh.log","ERROR",message,length<0);
#endif
    SetLastError(savedError);
}
#endif
void DEBUGOUT(LPCTSTR lpszFormat, ...)
{
	va_list args;
	va_start(args, lpszFormat);
	int nBuf;
	TCHAR szBuffer[512];
	nBuf = _vsntprintf(szBuffer, 511, lpszFormat, args);
	szBuffer[511] = 0;
	if (nBuf < 0) nBuf = (int)strlen(szBuffer);
	va_end(args);
	TRACE("%s", szBuffer);
	FILE* fp;
	if(!(fp = fopen("Result\\debug.txt","a")))
		if(!(fp = fopen("Result\\debug.txt","wt")))
			return;
	fprintf(fp,"%s",szBuffer);
	fprintf(fp,"\r\n");
	fclose(fp);
}

void DEBUGOUT2( LPCTSTR lpszStr, LPCTSTR szFileName )
{
	FILE* fp;
/*#ifdef __IDC
	fp = fopen("..\\error.txt","a");
#else	// __IDC
	fp = fopen("error.txt","a");
#endif	// __IDC
	*/
	fp = fopen( szFileName, "a" );
	if( fp == NULL )
	{
		return;
	}
//	if(!(fp = fopen("error.txt","a")))		// 폴더를 지정하니까 파일생성이 안됨.
//		if(!(fp = fopen("error.txt","wt")))
//			return;
	fprintf(fp,"%s", lpszStr );
	fprintf(fp,"\r\n");
	fflush(fp);
	fclose(fp);
}

// 접속 로그.
void ConnectLog( LPCTSTR szLog )
{
    char	szStr[8192];
	SYSTEMTIME		time;
	GetLocalTime( &time );
	_snprintf_s( szStr, sizeof(szStr), _TRUNCATE, "%d/%2d/%2d   %02d:%02d:%02d   %s", 
		time.wYear, time.wMonth, time.wDay,
		time.wHour, time.wMinute, time.wSecond, 
		szLog );		// 날짜까지 붙여서....

	DEBUGOUT2( szStr, "connect.txt" );
	
}

#ifdef _CLIENT
void mprintf(LPCTSTR lpszFormat, ...)
{
	va_list args;
	va_start(args, lpszFormat);

	int nBuf;
	TCHAR szBuffer[512];
	nBuf = _vsntprintf(szBuffer, 511, lpszFormat, args);
	szBuffer[511] = 0;
	if (nBuf < 0) nBuf = (int)strlen(szBuffer);
	CArcaneApp *pApp = (CArcaneApp *)::AfxGetApp();
	pApp->Print(szBuffer, nBuf);

	va_end(args);
}
#endif

CString		GetTimeString( void )
{
	SYSTEMTIME		time;
	CString			strTime;
	
	GetLocalTime( &time );
	strTime.Format( "%2d/%2d %02d:%02d:%02d ", 
			time.wMonth, time.wDay,
			time.wHour, time.wMinute, time.wSecond );

	return	strTime;

}

LPCTSTR Message( LPCTSTR str, ... )
{
#ifndef __COLA
//	s_mcs.Enter();
#endif
    static __declspec(thread) char szBuff[8192];
    va_list         vl;

    va_start(vl, str);
    _vsnprintf_s(szBuff, sizeof(szBuff), _TRUNCATE, str, vl);
	int len = strlen(szBuff);
#if defined(__MASTER) || defined(__ERRORTXT)	// 마스터 버전이거나 월드서버는 에러를 파일로 쓰자.
    static __declspec(thread) char szStr[8192];
	SYSTEMTIME		time;
	GetLocalTime( &time );
	_snprintf_s( szStr, sizeof(szStr), _TRUNCATE, "%d/%2d/%2d   %02d:%02d:%02d\r\n%s", 
		time.wYear, time.wMonth, time.wDay,
		time.wHour, time.wMinute, time.wSecond, 
		szBuff );		// 날짜까지 붙여서....
	
	DEBUGOUT2( szStr );	// 마스터 모드일땐 창으로 뜨면 안되고 파일로 써야 한다.	
#else
	HWND hWnd = NULL;
#ifdef __CLIENT
	hWnd = g_Neuz.GetSafeHwnd();
#endif
    MessageBox( hWnd, szBuff, "Notice", MB_OK);
#endif
    va_end(vl);

#ifndef __COLA
//	s_mcs.Leave();
#endif

#if defined(__MASTER) || defined(__ERRORTXT)	// 마스터 버전이거나 월드서버는 에러를 파일로 쓰자.
	return szStr;	// 타임스탬프가 붙은 스트링
#else
	return szBuff;	// 타임 스탬프가 없는 스트링
#endif
}
