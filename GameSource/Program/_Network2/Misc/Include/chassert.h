#ifndef __CHASSERT_H__
#define	__CHASSERT_H__

#include <stdio.h>
#include <stdarg.h>

#define	MAXBUFF		1024
// Keep assertion reporting safe even while diagnosing malformed state.
inline void chASSERTFAIL( LPCSTR file, int line, PCSTR expr, LPCSTR szFmt, ... )
{
    char pszBuffer[MAXBUFF];
    va_list marker;
    va_start( marker, szFmt );
    _vsnprintf( pszBuffer, MAXBUFF - 1, szFmt ? szFmt : "", marker );
    va_end( marker );
    pszBuffer[MAXBUFF - 1] = '\0';

    char pchBuffer[MAXBUFF];
    _snprintf( pchBuffer, MAXBUFF - 1, "%s(%d): %s\r\n\t-%s\r\n",
        file ? file : "", line, expr ? expr : "", pszBuffer );
    pchBuffer[MAXBUFF - 1] = '\0';
#ifdef __IDC
    FILE* f = fopen( "..\\assert.log", "a" );
#else
    FILE* f = fopen( "assert.log", "a" );
#endif
    if( !f ) return;
    fputs( pchBuffer, f );
    fflush( f );
    fclose( f );
}


#define	chASSERT( x )	if( !( x ) )	{	chASSERTFAIL( __FILE__, __LINE__, #x, "" );		return;		}
#define	chFAIL()	{	chASSERTFAIL( __FILE__, __LINE__, "", "" );	return;		}

#define	chASSERT1( x, format, p1 )	if( !( x ) )	{	chASSERTFAIL( __FILE__, __LINE__, #x, format, p1 );		return;		}
#define	chASSERT2( x, format, p1, p2 )	if( !( x ) )	{	chASSERTFAIL( __FILE__, __LINE__, #x, format, p1, p2 );		return;		}
#define	chFAIL1( format, p1 )	{	chASSERTFAIL( __FILE__, __LINE__, "", format, p1 );	return;		}

#endif	// __CHASSERT_H__
