#include "stdafx.h"
#include "BillingMgr.h"
#include "BillingMgrJP.h"
#include "BillingMgrJP2.h"
#include "BillingMgrTW.h"
#include "BillingMgrTH.h"

extern "C"
{
	#include "des.h"
}

///////////////////////////////////////////////////////////////////////
// global variable
///////////////////////////////////////////////////////////////////////

static			CBillingMgr* g_pBillingMgr = NULL;	
static char		g_szBillingPWD[256];

///////////////////////////////////////////////////////////////////////
// global function
///////////////////////////////////////////////////////////////////////

// strcpy와 같은기능 하지만, NULL이전의 포인터를 리턴한다.
char* StrCpyExcludeNull( char* dst, const char* src )
{
	char *cp = dst;

	while( *cp++ = *src++ )
		   ; 
	return( cp - 1 );
}

// pCur에서 pEnd까지 공백(0x20)을 붙인다.
void AppendSpace( char* pCur, char* pEnd )
{
	if( pEnd - pCur )
		memset( pCur, 0x20, pEnd - pCur );
}

const char* GetBillingPWD()
{
	return g_szBillingPWD;
}

BOOL SetBillingPWD( unsigned char* pEncryptedPWD, int nCount )
{
	int i;
	static unsigned char keys[3][8] =
	{
		{ 0x32, 0x89, 0x45, 0x9A, 0x89, 0xAB, 0xCD, 0x11 },
		{ 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF, 0x01 },
		{ 0x1F, 0x67, 0x89, 0x54, 0xCD, 0xEF, 0x00, 0x23 }
	};

    des3_context ctx3;
    des3_set_3keys( &ctx3, keys[0], keys[1], keys[2] );

/*
	{
		// uncomment this block to make encrypted password
		unsigned char input[24] = { '1', '2', };       // original password
		unsigned char output[24];
		
		for( i=0; i<3; i++ )
		{
			unsigned char buf[8] = { 0, };
			memcpy( buf, input+i*8, 8 );
			des3_encrypt( &ctx3, buf, output + i*8 );
		}

		char szBuffer[256] = {0, };
		for( i=0; i<24; i++ )
			sprintf( szBuffer+i*2, "%02X", output[i] );
		OutputDebugString( szBuffer );
		
		unsigned char result[24];
		for( i=0; i<3; i++ )
		{
			des3_decrypt( &ctx3, output + i*8, result + i*8 );
		}
	}
*/

    unsigned char* input = pEncryptedPWD;
    unsigned char* result = (unsigned char*)g_szBillingPWD;
	for( i=0; i<3; i++ )
	{
		des3_decrypt( &ctx3, input + i*8, result + i*8 );
	}
	return TRUE;
}

// TODO: LoadLibrary
BOOL CreateBillingMgr()
{
#ifdef __BILLING2_041021						// 디비방식 빌링 
	#if defined(__BILLING_TW)					
		g_pBillingMgr = new CBillingMgrTW;		// 대만 	
	#elif defined(__BILLING_JP)
		g_pBillingMgr = new CBillingMgrJP2;		// 일본 	
	#else
		#error BILLING TARGET MUST BE DEFINED.	// 빌링은 나라별로 디파인을 꼭 넣어야한다.
	#endif
#else
	#if defined(__BILLING_TH)
		g_pBillingMgr = new CBillingMgrTH;		// 태국 
	#elif defined(__BILLING_JP)
		g_pBillingMgr = new CBillingMgrJP;	
	#endif
#endif

	return TRUE;
}

CBillingMgr* GetBillingMgr()
{
	ASSERT( g_pBillingMgr );
	return g_pBillingMgr;
}
