typedef struct tagMODELELEM
{
	DWORD m_dwType;
	DWORD m_dwIndex;
	TCHAR m_szName [48];

	TCHAR* GetMotion( int i ) 
	{ 
#ifdef __XDEBUG
		if( i < 0 || i >= m_nMax )
		{
			Error( "tagMODELELEM : 범위를 벗어남 %d", i );
			i = 0;
		}
#endif
		if( m_apszMotion ) 
			return &m_apszMotion[ i * 32 ]; 
		return NULL; 
	}
	int		m_nMax;
	TCHAR* m_apszMotion;
	DWORD m_dwModelType;
	TCHAR m_szPart[48]; 
	FLOAT m_fScale;
	LPDIRECT3DTEXTURE9 m_pTexture;	// 4바이트 정렬을 위해서 옮김.-xuzhu-
	BYTE  m_bMark;
	BYTE  m_bFly      : 1;
	BYTE  m_dwDistant : 2;
	BYTE  m_bPick     : 1; // 캐릭터 이동시 마우스 피킹에 걸리는 오브젝트인가?
	BYTE  m_bUsed     : 1;
	BYTE  m_bTrans    : 1; // 캐릭터를 가릴 시 반투명이 되는 오브젝트인가?
	BYTE  m_bShadow   : 1;
#ifdef __XTEXTURE_EX
 #ifdef __XTEXTURE_EX2
	BYTE  m_bReserved : 1;
	int m_nTextureEx;			// 텍스쳐 셋 번호 0 ~ 7
 #else
	BYTE  m_bTextureEx : 1;		// 확장 텍스쳐를 사용하는 모델이냐.
 #endif
#endif

}* LPMODELELEM, MODELELEM;
