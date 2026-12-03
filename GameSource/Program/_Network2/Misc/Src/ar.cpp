// String format:
//      UNICODE strings are always prefixed by 0xff, 0xfffe
//      if < 0xff chars: len:BYTE, TCHAR chars
//      if >= 0xff characters: 0xff, len:WORD, TCHAR chars
//      if >= 0xfffe characters: 0xff, 0xffff, len:DWORD, TCHARs

#include "StdAfx.h"
#include "Ar.h"

#ifdef _DEBUG
#define heapAlloc( nSize )	m_pHeapMng->Malloc( nSize, __FILE__, __LINE__ );
#define heapRealloc( lpMem, nSize )	m_pHeapMng->Realloc( lpMem, nSize, __FILE__, __LINE__ );
#else
#define heapAlloc( nSize )	m_pHeapMng->Malloc( nSize );
#define heapRealloc( lpMem, nSize )	m_pHeapMng->Realloc( lpMem, nSize );
#endif

CHeapMng*	CAr::m_pHeapMng		= new CHeapMng;

CAr::CAr( void* lpBuf, u_int nBufSize )
{
	if( lpBuf )
	{
		m_nMode		= load;
		m_lpBufStart	= (LPBYTE)lpBuf;
		m_nBufSize	= nBufSize;
	}
	else
	{
		m_nMode		= store;
		m_lpBufStart	= m_lpBuf;
		m_nBufSize	= nGrowSize;
	}
	m_lpBufMax	= m_lpBufStart + m_nBufSize;
	m_lpBufCur	= m_lpBufStart;
	m_bOverrun	= FALSE;
}

CAr::~CAr()
{
	if( IsStoring() && ( m_nBufSize > nGrowSize ) )
	{
		CAr::m_pHeapMng->Free( m_lpBufStart );
	}
}

void CAr::Read( void* lpBuf, u_int nSize )
{
	if( nSize == 0 )	return;
//	ASSERT( IsLoading() );
//	ASSERT( lpBuf );
//	ASSERT( m_lpBufCur + nSize <= m_lpBufMax );
	__va( IsLoading() );
	__va( lpBuf );
	// .masq//: SEC-02. Was only checked when __VERIFY_ARCHIVE1129 was defined (never), and
	// then only as an assert. A failed bulk read now leaves its destination unchanged.
	if( !lpBuf || GetRemaining() < nSize )
	{
		OnOverrun( lpBuf, nSize );
		return;
	}

	memcpy( lpBuf, m_lpBufCur, nSize );
	m_lpBufCur	+= nSize;
}

void CAr::Write( const void* lpBuf, u_int nSize )
{
	if( nSize == 0 )	return;
//	ASSERT( IsStoring() );
//	ASSERT( lpBuf );
	__va( IsStoring() );
	__va( lpBuf );
	
	CheckBuf( nSize );
	memcpy( m_lpBufCur, lpBuf, nSize );
	m_lpBufCur	+= nSize;
}

// special functions for text file input and output
void CAr::WriteString( LPCTSTR lpsz )
{
//#ifdef __OPTIMIZETHAI0805
//	u_short nLen	= (u_short)_tcslen( lpsz );
//#else	// __OPTIMIZETHAI0805
	int nLen	= _tcslen( lpsz );
//#endif	// __OPTIMIZETHAI0805
	*this << nLen;
	Write( lpsz, sizeof(TCHAR) * nLen );
}

LPTSTR CAr::ReadString( LPTSTR lpsz, int nBufSize )
{
    if( !lpsz || nBufSize <= 0 || m_bOverrun )
    {
        OnOverrun( NULL, 0 );
        return NULL;
    }
    lpsz[0] = '\0';
    int nLen = 0;
    *this >> nLen;
    if( m_bOverrun || nLen < 0 || nLen >= nBufSize
        || (u_int)nLen > GetRemaining() / sizeof(TCHAR) )
    {
        OnOverrun( NULL, 0 );
        return NULL;
    }
    Read( lpsz, sizeof(TCHAR) * (u_int)nLen );
    if( m_bOverrun ) return NULL;
    lpsz[nLen] = '\0';
    return lpsz;
}

// A failed read must never zero an unchecked caller-provided byte count.
// Scalar extractors initialize their own correctly-sized outputs.
void CAr::OnOverrun( void*, u_int )
{
    m_lpBufCur = m_lpBufMax;
    m_bOverrun = TRUE;
}

void CAr::CheckBuf( u_int nSize )
{
	if( m_lpBufCur + nSize > m_lpBufMax )
	{
		u_int uOffset	= m_lpBufCur - m_lpBufStart;

		u_int nExtension	= nGrowSize * ( nSize / nGrowSize + 1 );
		
		if( m_nBufSize > nGrowSize )
		{
			m_lpBufStart	= (LPBYTE) heapRealloc( m_lpBufStart, m_nBufSize + nExtension );
		}
		else
		{
			LPBYTE lpBuf	= (LPBYTE) heapAlloc( m_nBufSize + nExtension );
			memcpy( lpBuf, m_lpBufStart, m_nBufSize );
			m_lpBufStart	= lpBuf;
		}

//		ASSERT( m_lpBufStart );
		__va( m_lpBufStart );
//
//		if( !m_lpBufStart )
//			Error( "HEAP_GENERATE_EXCEPTIONS // %s, %d", __FILE__, __LINE__ );
//
		m_nBufSize	+= nExtension;
		m_lpBufCur	= m_lpBufStart + uOffset;
		m_lpBufMax	= m_lpBufStart + m_nBufSize;
	}
}

LPBYTE CAr::GetBuffer( int* pnBufSize )
{
//	ASSERT( IsStoring() );
//	ASSERT( pnBufSize );
	__va( IsStoring() );
	__va( pnBufSize );
	*pnBufSize	= m_lpBufCur - m_lpBufStart;
	return m_lpBufStart;
}

void CAr::Flush( void )
{
//	ASSERT( IsStoring() );
	__va( IsStoring() );
	m_lpBufCur	= m_lpBufStart;
}

void CAr::ReelIn( u_int uOffset )
{
//	ASSERT( IsStoring() );
//	ASSERT( m_lpBufStart + uOffset <= m_lpBufCur );
	__va( IsStoring() );
	__va( m_lpBufStart + uOffset <= m_lpBufCur );
	m_lpBufCur	= m_lpBufStart + uOffset;
}