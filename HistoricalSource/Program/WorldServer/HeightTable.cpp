#include "stdafx.h"
#include "heighttable.h"
#include "world.h"

int nAllocSize	= 0;

CHeightTable::CHeightTable()
{
	m_pWorld	= NULL;
//	m_mapFirstHeightInfo.SetSize( 10240*10240/12, 10240*10240/12, 10240 );
	m_mapFirstHeightInfo.SetSize( 10240*10240/12, 10240/**10240/12*/, 10240 );
	nAllocSize	+= sizeof(CMyBucket<FIRSTHEIGHTINFO*>) * 10240*10240 / 12;
	memset( m_afLandHeight, 0, sizeof(float) * 10240 * 10240 );
	nAllocSize	+= sizeof(float) * 10240 * 10240;
//	memset( m_pFirstHeightInfo, 0, sizeof(FIRSTHEIGHTINFO*)*10240*10240 );
}

CHeightTable::~CHeightTable()
{
//	Cleanup
	CMyBucket<FIRSTHEIGHTINFO*>* pBucket	= m_mapFirstHeightInfo.GetFirstActive();
	FIRSTHEIGHTINFO* pFirstHeightInfo;
	HEIGHTINFO* pHeightInfo, *ptmp;

	while( pBucket )
	{
		pFirstHeightInfo	= pBucket->m_value;
		pHeightInfo	= pFirstHeightInfo->head;
		while( pHeightInfo )
		{
			ptmp	= pHeightInfo;
			pHeightInfo	= pHeightInfo->next;
			SAFE_DELETE( ptmp );
		}
		SAFE_DELETE( pFirstHeightInfo );
		pBucket		= pBucket->pNext;
	}
}

void CHeightTable::Initialize( CWorld* pWorld )
{
	m_pWorld	= pWorld;

	u_long uHeight, uWidth;
	uHeight	= 512;// m_nLandHeight * MAP_SIZE * MPU * 2 -16 ;
	uWidth	= 512;// m_nLandWidth * MAP_SIZE * MPU * 2 -16;
	D3DXVECTOR3 vPos;
	float fHeight;
//	int a= 0;
//	int tot	= uHeight*uWidth;
	for( u_long h = 0; h < uHeight; h++ )
	{
		for( u_long w = 0; w < uWidth; w++ )
		{
			vPos.x	= (float)h / 2;
			vPos.z	= (float)w / 2;
			vPos.y	= 1000;

			fHeight	= pWorld->GetFullHeight( vPos );
			float fLandHeight	= pWorld->GetLandHeight( vPos );

			AddLandHeight( vPos, fLandHeight );
			while( fabs( fHeight - fLandHeight ) > 0.010f  )
			{
				HEIGHTINFO* pHeightInfo	= new HEIGHTINFO;
				nAllocSize	+= sizeof(HEIGHTINFO);
				pHeightInfo->fHeight	= fHeight;
				AddHeightInfo( vPos, pHeightInfo );

				vPos.y	= fHeight - 0.5f;
				fHeight		= pWorld->GetFullHeight( vPos );
			}

//			a++;
//			if( a % 100000 == 0 )
//				TRACE( "%d / %d loading, %f %%\n", a, tot, (float)a * 100 / (float)tot );
		}
	}
//	TRACE( "Size = %d KB\n", nSize / 1024 );

	DWORD dw;
	DWORD t1	= 0, t2	= 0;

	vPos.x	= (float)xRandom( 512 );//153;//
	vPos.y	= (float)xRandom( 1000 );//1000;//xRandom( 1000 );
	vPos.z	= (float)xRandom( 512 );//98.5;//xRandom( 512 );

	dw	= timeGetTime();
	int i = 0;
for( i = 0; i < 240000; i++ )
	{
//			vPos.x	= xRandom( 512 );//153;//
//			vPos.y	= xRandom( 1000 );//1000;//xRandom( 1000 );
//			vPos.z	= xRandom( 512 );//98.5;//xRandom( 512 );
//			dw	= timeGetTime();
//			GetFullHeight( vPos );
//			t1	+= timeGetTime() - dw;
//			dw	= timeGetTime();
//			m_pWorld->GetFullHeight( vPos );
//			t2	+= timeGetTime() - dw;
			GetFullHeight( vPos );
	}
	
	TRACE( "t1 = %d, t2 = %d\n", t1, t2 );
	t1	= timeGetTime() - dw;

	dw	= timeGetTime();
	for( i = 0; i < 240000; i++ )
	{
//			vPos.x	= xRandom( 512 );//153;//
//			vPos.y	= xRandom( 1000 );//1000;//xRandom( 1000 );
//			vPos.z	= xRandom( 512 );//98.5;//xRandom( 512 );
//			dw	= timeGetTime();
//			GetFullHeight( vPos );
//			t1	+= timeGetTime() - dw;
//			dw	= timeGetTime();
			m_pWorld->GetFullHeight( vPos );
//			t2	+= timeGetTime() - dw;
	}
	//	TRACE( "t1 = %d, t2 = %d\n", t1, t2 );
	t2	= timeGetTime() - dw;

	CHAR lpString[64];
	sprintf( lpString, "t1 = %d, t2 = %d\n", t1, t2 );
	AfxMessageBox( lpString );
	t1	= t2	= 0;
	sprintf( lpString, "%d byte allocated", nAllocSize );
	AfxMessageBox( lpString );
}

void CHeightTable::AddHeightInfo( const D3DXVECTOR3 & vPos, HEIGHTINFO* pHeightInfo )
{
	u_long uKey		= GetKey( vPos );

	FIRSTHEIGHTINFO* pFirstHeightInfo	= GetFirstHeightInfo( uKey );
	if( pFirstHeightInfo ) {
		pHeightInfo->prev	= NULL;
		pHeightInfo->next	= pFirstHeightInfo->head;
		pFirstHeightInfo->head->prev	= pHeightInfo;
		pFirstHeightInfo->head	= pHeightInfo;
	}
	else {
		pFirstHeightInfo	= new FIRSTHEIGHTINFO;
		nAllocSize	+= sizeof(FIRSTHEIGHTINFO);
		pFirstHeightInfo->head	= pFirstHeightInfo->tail	= pHeightInfo;
		pHeightInfo->prev	= NULL;
		pHeightInfo->next	= NULL;

		m_mapFirstHeightInfo.SetAt( uKey, pFirstHeightInfo );
//		m_mapFirstHeightInfo[ uKey ]	= pFirstHeightInfo;
//		m_pFirstHeightInfo[uKey]	= pFirstHeightInfo;
	}
}

void CHeightTable::AddLandHeight( const D3DXVECTOR3 & vPos, float fLandHeight )
{
	u_long uKey	= GetKey( vPos );
	m_afLandHeight[uKey]	= fLandHeight;
}

float CHeightTable::GetFullHeight( const D3DXVECTOR3 & vPos )
{
	u_long uKey		= GetKey( vPos );

	FIRSTHEIGHTINFO* pFirstHeightInfo	= GetFirstHeightInfo( uKey );

	HEIGHTINFO* pHeightInfo;
	float fHeight	= GetLandHeight( uKey );

	if( pFirstHeightInfo ) {
		pHeightInfo		= pFirstHeightInfo->head;
		
		while( pHeightInfo && pHeightInfo->fHeight <= vPos.y )
		{
			fHeight	= pHeightInfo->fHeight;
			pHeightInfo		= pHeightInfo->next;
		}
	}

	return fHeight;
}