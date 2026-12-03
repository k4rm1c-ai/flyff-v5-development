/*************************************************************
 *													                            		 *	
 *  정수만이 가능한 Recursive descent parser		        		 *	
 *  변수의 사용이 가능하고 함수를 호출할 수 있으며,			     *
 *  goto 명령 등 Little C에서 제공하지 않는 기능을 제공한다. *
 *                            															 *			        
 *  by Travis nam			                       								 *
 *												                                	 *			
 *************************************************************/

#include "StdAfx.h"
#include "vutil.h"
#include "xutil.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/***************
 * 토큰 스트림 *
 ***************/

//IMPLEMENT_SERIAL(CScanner,CObject,0)

#ifdef _MULTI_LANGUAGE_

WORD g_codePage = 949;

/*----------------------------------------------------------------------------*/ 
/*
namespace THAI
{
	enum CLASS {	
		CTRL= 0,
		 NON= 1,
		CONS= 2,
		  LV= 3,
		 FV1= 4,
		 FV2= 5,
		 FV3= 6,
		 BV1= 7,
		 BV2= 8,
		  BD= 9,
		TONE=10,
		 AD1=11,
		 AD2=12,
		 AD3=13,
		 AV1=14,
		 AV2=15,
		 AV3=16,
	};

	CLASS	CLASS_TABLE[256] = {
		CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, 
		CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, 
		 NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
		 NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
		 NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
		 NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
		 NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
		 NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, CTRL, 
		CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, 
		CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, 
		 NON, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, 
		CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, 
		CONS, CONS, CONS, CONS,  FV3, CONS,  FV3, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS,  NON, 
		 FV1,  AV2,  FV1,  FV1,  AV1,  AV3,  AV2,  AV3,  BV1,  BV2,   BD,  NON,  NON,  NON,  NON,  NON, 
		  LV,   LV,   LV,   LV,   LV,  FV2,  NON,  AD2, TONE, TONE, TONE, TONE,  AD1,  AD1,  AD3,  NON, 
		 NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, CTRL, 
	};

	namespace INPUT
	{
		enum TYPE { A, C, S, R, X };

		bool COMPOSIBLE[3][5] = {
			{ true, true, true, true, true },
			{ true, true, true,false, true },
			{ true, true,false,false, true },
		};

		TYPE STATE_CHECK[17][17] = {
			{ X,A,A,A,A,A,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,A,S,A,C,C,C,C,C,C,C,C,C,C },
			{ X,S,A,S,S,S,S,R,R,R,R,R,R,R,R,R,R },
			{ X,S,A,S,A,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,A,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,A,S,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,A,S,A,R,R,R,C,C,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,C,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,A,A,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,C,C,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,C,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,C,R,C,R,R,R,R },
		};
	}

	namespace OUTPUT
	{
		enum TYPE { N, C, X };

		TYPE STATE_CHECK[17][17] = {
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,C,C,C,C,C,C,C,C,C,C },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,C,C,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,C,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,N,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,C,C,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,C,N,N,N,N,N,N },
			{ N,N,N,N,N,N,X,N,N,N,C,N,C,N,N,N,N },
		};
	}
}
*/

namespace THAI
{
	enum CLASS {	
		CTRL= 0,
			NON= 1,
			CONS= 2,
			LV= 3,
			FV1= 4,
			FV2= 5,
			FV3= 6,
			BV1= 7,
			BV2= 8,
			BD= 9,
			TONE=10,
			AD1=11,
			AD2=12,
			AD3=13,
			AV1=14,
			AV2=15,
			AV3=16,
	};
	
	CLASS	CLASS_TABLE[256] = {
		CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, 
			CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, 
			NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
			NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
			NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
			NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
			NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, 
			NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, CTRL, 
			CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, 
			CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, CTRL, 
			NON, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, 
			CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS, 
			CONS, CONS, CONS, CONS,  FV3, CONS,  FV3, CONS, CONS, CONS, CONS, CONS, CONS, CONS, CONS,  NON, 
			FV1,  AV2,  FV1,  FV1,  AV1,  AV3,  AV2,  AV3,  BV1,  BV2,   BD,  NON,  NON,  NON,  NON,  NON, 
			LV,   LV,   LV,   LV,   LV,  FV2,  NON,  AD2, TONE, TONE, TONE, TONE,  AD1,  AD1,  AD3,  NON, 
			NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON,  NON, CTRL, 
	};
	
	namespace INPUT
	{
		enum TYPE { A, C, S, R, X };
		
		bool COMPOSIBLE[3][5] = {
			{ true, true, true, true, true },
			{ true, true, true,false, true },
			{ true, true,false,false, true },
		};

		TYPE STATE_CHECK[17][17] = {
		//    0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 
			{ X,A,A,A,A,A,A,R,R,R,R,R,R,R,R,R,R }, // 0 
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R }, // 1 
			{ X,A,A,A,A,S,A,C,C,C,C,C,C,C,C,C,C }, // 2 
			{ X,S,A,S,S,S,S,R,R,R,R,R,R,R,R,R,R }, // 3 
			{ X,S,A,S,A,S,A,R,R,R,R,R,R,R,R,R,R }, // 4 
			{ X,A,A,A,A,S,A,R,R,R,R,R,R,R,R,R,R }, // 5 
			{ X,A,A,A,S,A,S,R,R,R,R,R,R,R,R,R,R }, // 6 
			{ X,A,A,A,A,S,A,R,R,R,C,C,R,R,R,R,R }, // 7 
			{ X,A,A,A,S,S,A,R,R,R,C,R,R,R,R,R,R }, // 8 
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R }, // 9 
			{ X,A,A,A,A,A,A,R,R,R,R,R,R,R,R,R,R }, // 0 
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R }, // 1 
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R }, // 2 
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R }, // 3 
			{ X,A,A,A,S,S,A,R,R,R,C,C,R,R,R,R,R }, // 4 
			{ X,A,A,A,S,S,A,R,R,R,C,R,R,R,R,R,R }, // 5 
			{ X,A,A,A,S,S,A,R,R,R,C,R,C,R,R,R,R }, // 6 
		};
		/*
		TYPE STATE_CHECK[17][17] = {
			{ X,A,A,A,R,R,R,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,R,R,R,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,A,S,A,C,C,C,C,C,C,C,C,C,C },
			{ X,S,A,S,S,S,S,R,R,R,R,R,R,R,R,R,R },
			{ X,S,A,S,A,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,A,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,A,S,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,A,S,A,R,R,R,C,C,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,C,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,A,A,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,R,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,C,C,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,C,R,R,R,R,R,R },
			{ X,A,A,A,S,S,A,R,R,R,C,R,C,R,R,R,R },
		};
		*/
	}
	
	namespace OUTPUT
	{
		enum TYPE { N, C, X };
		/*
		TYPE STATE_CHECK[17][17] = {
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,C,C,C,C,C,C,C,C,C,C,C,C,C },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,C,C,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,C,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,C,C,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,C,N,N,N,N,N,N },
			{ X,N,N,N,N,N,N,N,N,N,C,N,C,N,N,N,N },
		};
		*/
		//    0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 
		TYPE STATE_CHECK[17][17] = {
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 0 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 1 
			{ X,N,N,N,N,N,N,C,C,C,C,C,C,C,C,C,C }, // 2 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 3 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 4 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 5 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 6 
			{ X,N,N,N,N,N,N,N,N,N,C,C,N,N,N,N,N }, // 7 
			{ X,N,N,N,N,N,N,N,N,N,C,N,N,N,N,N,N }, // 8 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 9 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 0 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 1 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 2 
			{ X,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N,N }, // 3 
			{ X,N,N,N,N,N,N,N,N,N,C,C,N,N,N,N,N }, // 4 
			{ X,N,N,N,N,N,N,N,N,N,C,N,N,N,N,N,N }, // 5 
			{ X,N,N,N,N,N,N,N,N,N,C,N,C,N,N,N,N }, // 6 
		};
	}
	
}

bool	IsComposibleTh(BYTE prev, BYTE curr, int mode)
{
	using namespace THAI;
	using namespace INPUT;

	if(mode > 2) {
		return false;
	} else {
		return COMPOSIBLE[mode][STATE_CHECK[CLASS_TABLE[prev]][CLASS_TABLE[curr]]];
	}
}

// Unicode of thai : 0x0E00~0x0E7F (Direct Mapping)
// Thai Character -> Unicode    (char+0x0E00)-0xA0 =    char+0x0D60
// Unicode -> Thai Character (wchar_t-0x0E00)+0xA0 = wchar_t-0x0D60

const char* CharNextTh(const char* lpsz)
{
	using namespace THAI;
	using namespace OUTPUT;

	const BYTE* stream = (const BYTE*)(lpsz);

	while(STATE_CHECK
		[ 
			CLASS_TABLE
			[ 
				stream[ 0 ] 
			] 
		]
		[ 
			CLASS_TABLE
			[ 
				stream[ 1 ] 
			] 
		] == C) ++stream;

	return (const char*)(stream+1);
}

const char*	CharNextEx(const char* strText, WORD codePage)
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

#endif //_MULTI_LANGUAGE_



/*
void CScanner::Serialize(CArchive& ar)
{
	if(ar.IsStoring())
		ar.Write(m_pBuf,m_nProgSize);
	else
	{
		m_nProgSize = ar.GetFile()->GetLength();
		m_pProg = m_pBuf = new char[m_nProgSize+1];
		ar.Read(m_pBuf,m_nProgSize);
		*(m_pProg+m_nProgSize) = '\0';
	}
}
*/
CScanner::CScanner( BOOL bComma )
{
	m_bTokenFailed=FALSE;
	m_bComma = bComma;
	m_pProg = m_pBuf = NULL;
	m_bMemFlag = 1;
	dwValue	= 0;
	m_lpMark = NULL;
	m_dwDef = 0;
	token = m_mszToken;
	m_bWideChar = FALSE;
	m_bErrorCheck = TRUE;
	m_szFileName[ 0 ] = 0;
}
CScanner::CScanner( LPVOID p, BOOL bComma )
{
	m_bTokenFailed=FALSE;
	m_bComma = bComma;
	m_pProg = m_pBuf = (CHAR*)p;
	m_bMemFlag = 1;
	dwValue	= 0;
	m_dwDef = 0;
	token = m_mszToken;
	m_bWideChar = FALSE;
	m_bErrorCheck = TRUE;
	m_szFileName[ 0 ] = 0;
}
CScanner::~CScanner()
{
	Free();
}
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
BOOL CScanner::Load( LPCTSTR lpszFileName, BOOL bMultiByte )
{
	if( !lpszFileName || strlen(lpszFileName) >= sizeof(m_szFileName) ) return FALSE;
#ifdef __COLA
	return Load_FileIO( lpszFileName );
#endif
	CResFile file; 
	CString fileName = lpszFileName;
	fileName.MakeLower();
	if( !file.Open(lpszFileName, "rb" ) ) 
		return 0;
	strcpy( m_szFileName, lpszFileName );
	return Read( &file, bMultiByte );
}
#include <comdef.h>
BOOL CScanner::Load_FileIO( LPCTSTR lpszFileName, BOOL bMultiByte )
{
	if( !lpszFileName || strlen(lpszFileName) >= sizeof(m_szFileName) ) return FALSE;
	CFileIO file;
	CString fileName = lpszFileName;
	fileName.MakeLower();
	if( !file.Open(lpszFileName, "rb" ) ) 
		return 0;
	strcpy( m_szFileName, lpszFileName );
	return Read( &file, bMultiByte );
}
void CScanner::SetProg( LPVOID pProg )
{
	m_bMemFlag = 1; m_pProg = m_pBuf = (CHAR*)pProg;
	m_bTokenFailed=FALSE; m_lpMark=NULL; m_szFileName[0]=0;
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
CScanner& CScanner::operator>>(int& i)
{
	i = GetNumber();
	return *this;
}
CScanner& CScanner::operator>>(float& f)
{
	f = GetFloat();
	return *this;
}
/*
CScanner& CScanner::operator>>( LPWSTR lpwszStr )
{
	GetToken();
	//strcpy( lpszStr, Token );
	return *this;
}
*/
/*
	int a,b,c;
	TCHAR arg1[10];
	TCHAR arg2[10];
	CScanner scanner( lpData );
	scanner >> a >> b >> c >> arg1 >> arg2;
*/
void CScanner::SkipToken( int nNumber, BOOL bComma )
{
	int i = 0;
for( i = 0; i < nNumber; i++ )
		GetToken( bComma );
}
void CScanner::PutBack()
{ 
	if( m_bWideChar )
	{
		for( WORD *t = (WORD *)m_wszToken; *t; t++ ) 
			m_pProg-=2;
		if( tokenType == STRING ) // 따옴표 처리 
			m_pProg-=4;
	}
	else
	{
		for( CHAR *t = m_mszToken; *t; t++ ) 
			m_pProg--;
		if( tokenType == STRING ) // 따옴표 처리 
			m_pProg-=2;
	}
}
#ifdef __SCRIPT_TOOL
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
#endif //__SCRIPT_TOOL
