int		CObject3D::LoadGMObject( CResFile *file, GMOBJECT *pObject )
{
	DWORD	dwTemp;
	int		i;
	
	file->Read( &pObject->m_vBBMin, sizeof(D3DXVECTOR3), 1 );
	file->Read( &pObject->m_vBBMax, sizeof(D3DXVECTOR3), 1 );
	
	file->Read( &pObject->m_bOpacity,    4, 1 );
	file->Read( &pObject->m_bBump, 4, 1 );
	file->Read( &pObject->m_bRigid,		4, 1 );
	file->Seek( 28, SEEK_CUR );		// reserved

	// size of list
	file->Read( &pObject->m_nMaxVertexList,	4, 1 );		// 버텍스 개수
	file->Read( &pObject->m_nMaxVB,			4, 1 );		// 버텍스 버퍼 크기
	file->Read( &pObject->m_nMaxFaceList,	4, 1 );		// 페이스 개수
	file->Read( &pObject->m_nMaxIB,		4, 1 );		// indexed 인덱스 버퍼개수

	m_nMaxFace += pObject->m_nMaxFaceList;

	// 버텍스 리스트를 할당하고 버텍스개수만큼 통째로 읽음
	// Vertex list
	if( pObject->m_Type == GMT_SKIN )	// 이런 LoadObject()에서 이미 읽어서 온것이다.
	{
		pObject->m_pVertexList	= new D3DXVECTOR3[ pObject->m_nMaxVertexList ];
		SKINVERTEX *pVB			= new SKINVERTEX[ pObject->m_nMaxVB ];	// Indexed Vertex buffer -
		pObject->m_pVB = pVB;
//		pObject->_pVB			= new SKINVERTEX[ pObject->m_nMaxVB ];
	} else
	{
		pObject->m_pVertexList	= new D3DXVECTOR3[ pObject->m_nMaxVertexList ];
		NORMALVERTEX *pVB		= new NORMALVERTEX[ pObject->m_nMaxVB ];	// Indexed Vertex buffer

		pObject->m_pVB = pVB;
	}
	pObject->m_pIB  = new WORD[ pObject->m_nMaxIB + pObject->m_nMaxVB ];		// m_pIIB도 WORD형을  쓰므로 같이 할당해서 씀.
	pObject->m_pIIB = pObject->m_pIB + pObject->m_nMaxIB;

	file->Read( pObject->m_pVertexList, sizeof(D3DXVECTOR3) * pObject->m_nMaxVertexList, 1 );
	if( pObject->m_Type == GMT_SKIN )
		file->Read( pObject->m_pVB,  sizeof(SKINVERTEX) * pObject->m_nMaxVB, 1 );		// 버텍스 버퍼 읽음
	else
		file->Read( pObject->m_pVB,  sizeof(NORMALVERTEX) * pObject->m_nMaxVB, 1 );		// 버텍스 버퍼 읽음


	file->Read( pObject->m_pIB,  sizeof(WORD) * pObject->m_nMaxIB, 1 );			// 인덱스 버퍼 읽음
	file->Read( pObject->m_pIIB, sizeof(WORD) * pObject->m_nMaxVB, 1 );

	file->Read( &dwTemp, 4, 1 );			// 피지크가 있는가 없는가
	if( dwTemp )
	{
		// Physique
		pObject->m_pPhysiqueVertex = new int[ pObject->m_nMaxVertexList ];
		file->Read( pObject->m_pPhysiqueVertex, sizeof(int) * pObject->m_nMaxVertexList, 1 );	// 버텍스개수와 같은 피지크데이타 읽음

		// m_pVB에는 world로 변환된 버텍스들이 들어가있게 되고
		// _pVB에는 뼈대 기준 로컬로 들어있게 된다.
		// 스키닝 오브젝트의 intersect등을 처리하려면 m_pVB를 써야 한다.
	}


	// Material
	D3DMATERIAL9	mMaterial;
	char			szBitmap[256];
	int				nLen;
	MATERIAL		*mMaterialAry[16];
//nt				nIdx = 0;
	int				bIsMaterial;

	file->Read( &bIsMaterial, 4, 1 );		// ASE의 Main MaxMaterial을 저장했다.  이게 0이면 매터리얼이 없다는 것.
	pObject->m_bMaterial = bIsMaterial;				// 나중에 저장을 위해서 백업받아둔다.
	if( bIsMaterial )
	{
		memset( mMaterialAry, 0, sizeof(mMaterialAry) );
//		for( i = 0; i < 16; i ++ )	mMaterialAry[i] = NULL;
		
		file->Read( &pObject->m_nMaxMaterial, 4, 1 );				// 사용하는 매트리얼 개수 읽음

		if( pObject->m_nMaxMaterial == 0 )	pObject->m_nMaxMaterial = 1;	// CASEMesh의 Save부분을 참고할것.

		for( i = 0; i < pObject->m_nMaxMaterial; i ++ )
		{
			file->Read( &mMaterial, sizeof(D3DMATERIAL9), 1 );
			file->Read( &nLen, 4, 1 );		// bitmap filename length;  null 포함
#ifdef	__XDEBUG
			if( nLen > sizeof(szBitmap) )		Error( "CObject3D::LoadGMObject : %s 텍스쳐 파일명이 너무길다 : 길이 = %d", m_szFileName, nLen );
#endif
			memset(szBitmap,0,sizeof(szBitmap));
			file->Read( szBitmap, nLen, 1 );
			strlwr( szBitmap );		// 소문자로 변환
			
			pObject->m_MaterialAry[i].m_Material = mMaterial;
#ifdef	__XDEBUG
			if( strlen(szBitmap)+1 > sizeof(pObject->m_MaterialAry[i].strBitMapFileName) )
				Error( "CObject3D::LoadGeoMesh() : %s의 길이가 너무 길다", szBitmap );
#endif
			strcpy( pObject->m_MaterialAry[i].strBitMapFileName, szBitmap );
			if( IsEmpty(szBitmap) == FALSE )
				mMaterialAry[i] = g_TextureMng.AddMaterial( m_pd3dDevice, &mMaterial, szBitmap );
		}
	}

	// vertex buffer Material block
	file->Read( &pObject->m_nMaxMtrlBlk, 4, 1 );

	if( pObject->m_nMaxMtrlBlk >= 32 )
	{
#ifdef __XDEBUG
		Error( "매터리얼 갯수가 32개를 넘었다. %s", m_szFileName );
#endif
		return FAIL;
	}
	if( pObject->m_nMaxMtrlBlk > 0 )
	{
		pObject->m_pMtrlBlk = new MATERIAL_BLOCK[ pObject->m_nMaxMtrlBlk ];		// 매터리얼 블럭을 할당하고 읽음
#ifdef __XTEXTURE_EX
 #ifdef __XTEXTURE_EX2
		pObject->m_pMtrlBlkTexture = new LPDIRECT3DTEXTURE9[ pObject->m_nMaxMtrlBlk * 8 ];	// 확장텍스쳐(최대8개)랑 같이 쓴다. 없으면 걍 널이다.
		memset( pObject->m_pMtrlBlkTexture, 0, sizeof(LPDIRECT3DTEXTURE9) * (pObject->m_nMaxMtrlBlk * 8) );
#else
		pObject->m_pMtrlBlkTexture = new LPDIRECT3DTEXTURE9[ pObject->m_nMaxMtrlBlk * 2 ];	// 확장텍스쳐랑 같이 쓴다. 없으면 걍 널이다.
		memset( pObject->m_pMtrlBlkTexture, 0, sizeof(LPDIRECT3DTEXTURE9) * (pObject->m_nMaxMtrlBlk * 2) );
 #endif
#else
		pObject->m_pMtrlBlkTexture = new LPDIRECT3DTEXTURE9[ pObject->m_nMaxMtrlBlk ];
		memset( pObject->m_pMtrlBlkTexture, 0, sizeof(LPDIRECT3DTEXTURE9) * pObject->m_nMaxMtrlBlk );
#endif
		file->Read( pObject->m_pMtrlBlk, sizeof(MATERIAL_BLOCK) * pObject->m_nMaxMtrlBlk, 1 );
#ifndef __WORLDSERVER

#ifdef __YNORMAL_MAP
		if( g_Option.m_bSpecBump )
		{
			// 노말맵	
			pObject->m_pNormalTexture = new LPDIRECT3DTEXTURE9[ pObject->m_nMaxMtrlBlk ];
			memset( pObject->m_pNormalTexture, 0, sizeof(LPDIRECT3DTEXTURE9) * (pObject->m_nMaxMtrlBlk) );

			// 노스팩큘러맵	
			pObject->m_pNoSpecTexture = new LPDIRECT3DTEXTURE9[ pObject->m_nMaxMtrlBlk ];
			memset( pObject->m_pNoSpecTexture, 0, sizeof(LPDIRECT3DTEXTURE9) * (pObject->m_nMaxMtrlBlk) );
		}
#endif //__YNORMAL_MAP
		
		
		for( i = 0; i < pObject->m_nMaxMtrlBlk; i ++ )
		{
			if( bIsMaterial )
			{
				if( mMaterialAry[ pObject->m_pMtrlBlk[i].m_nTextureID ] )
				{
					pObject->m_pMtrlBlkTexture[i] = mMaterialAry[ pObject->m_pMtrlBlk[i].m_nTextureID ]->m_pTexture;
						
					#ifdef __YNORMAL_MAP
					if( pObject->m_pMtrlBlk[i].m_dwEffect & XE_BUMP && g_Option.m_bSpecBump )
					{
						char	szTexture[ 1024 ];
						char*	strFileName = mMaterialAry[ pObject->m_pMtrlBlk[i].m_nTextureID ]->strBitMapFileName;

						strcpy( szTexture, strFileName );
						strcpy( szTexture, ::GetFileTitle( strFileName ) );
						strcat( szTexture, "-n." );
						strcat( szTexture, ::GetFileExt( strFileName ) );
							
						if( IsEmpty(szTexture) == FALSE )
						{
							 CreateNormalMap( pObject->m_Type, m_pd3dDevice, &(pObject->m_pNormalTexture[i]), szTexture );
						}
					}

					// 노스팩큘러맵
					if( pObject->m_pMtrlBlk[i].m_dwEffect & XE_BUMP && g_Option.m_bSpecBump )
					{
						char	szTexture[ 1024 ];
						char*	strFileName = mMaterialAry[ pObject->m_pMtrlBlk[i].m_nTextureID ]->strBitMapFileName;
						
						strcpy( szTexture, strFileName );
						strcpy( szTexture, ::GetFileTitle( strFileName ) );
						strcat( szTexture, "-s." );
						strcat( szTexture, ::GetFileExt( strFileName ) );
							
						if( IsEmpty(szTexture) == FALSE )
						{
							if( (_access( MakePath( DIR_MODELTEX, szTexture ), 0 )) != -1 )
								LoadTextureFromRes( m_pd3dDevice, MakePath( DIR_MODELTEX, szTexture ), &(pObject->m_pNoSpecTexture[i] ) );
						}
					}
					
					#endif //__YNORMAL_MAP
				}
//				if( (pObject->m_pMtrlBlk[i].m_nReflect & 0xfffffffe) == 0 )	// 마지막 1비트를 뺀 나머지에 아무값도 없으면 옛날버전일 가능성이있다.
//				{
//					// 이럴땐 컨버트.
//					if( pObject->m_pMtrlBlk[i].m_n2Side )			pObject->m_pMtrlBlk[i].m_nReflect |= XE_2SIDE;
//					if( pObject->m_pMtrlBlk[i].m_nOpacity )			pObject->m_pMtrlBlk[i].m_nReflect |= XE_OPACITY;
//					// XE_REFLECT는 m_nReflect에 값이 들어있는 상태이므로 따로 넣어줄필요 없다.
//				}


			}
		}
#endif
	}

	return SUCCESS;
}
