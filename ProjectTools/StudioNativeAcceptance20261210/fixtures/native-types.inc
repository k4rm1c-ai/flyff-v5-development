#define MAX_VS_BONE 28
#define XE_NONE				0
#define XE_REFLECT			(0x00000001)
#define XE_OPACITY			(0x00000002)
#define XE_2SIDE			(0x00000004)
#define XE_SELF_ILLUMINATE	(0x00000008)
#define XE_SPECULAR			(0x00000010)
#define XE_BUMP				(0x00000020)

enum GMTYPE
{
	GMT_ERROR = -1,
	GMT_NORMAL,
	GMT_SKIN,
	GMT_BONE
};
struct SKINVERTEX
{
    D3DXVECTOR3 position;	// The 3D position for the vertex
	FLOAT		w1, w2;		// vertex weight
	DWORD		matIdx;
    D3DXVECTOR3 normal;		// The surface normal for the vertex
    FLOAT       tu, tv;		// The texture coordinates
};
struct NORMALVERTEX
{
    D3DXVECTOR3 position;	// The 3D position for the vertex
    D3DXVECTOR3 normal;		// The surface normal for the vertex
    FLOAT       tu, tv;		// The texture coordinates
};
struct	MATERIAL_BLOCK
{
	int		m_nStartVertex;			// 버텍스 버퍼에서의 시작 인덱스
	int		m_nPrimitiveCount;		// 프리미티브(삼각형)갯수
	int		m_nTextureID;			// 텍스쳐 번호
//	int		m_n2Side;				// 2 side render block
//	int		m_nReflect;
//	int		m_nOpacity;
	DWORD	m_dwEffect;
	int		m_nAmount;		// 투명도
	int		m_nMaxUseBone;
	int		m_UseBone[MAX_VS_BONE];
};
struct MATERIAL
{
	D3DMATERIAL9			m_Material;
	LPDIRECT3DTEXTURE9		m_pTexture;		// 텍스쳐메모리 포인터
	char			strBitMapFileName[64];	// 텍스쳐 파일명
	LPDIRECT3DDEVICE9       m_pd3dDevice;
	int						m_nUseCnt;		// 같은 텍스쳐가 몇번 사용됐는지 ...
	BOOL					m_bActive;
};
struct TM_ANIMATION;
struct GMOBJECT		// base object
{
	GMTYPE	m_Type;					// GMOBJECT Type
	int			m_nVertexSize;		// sizeof(FVF)
	DWORD		m_dwFVF;			// FVF 포맷
	int			m_nMaxUseBone;		
	int			m_UseBone[ MAX_VS_BONE ];
	int			m_nID;
	int			m_bOpacity;
	int			m_bBump;
	int			m_bRigid;
	int			m_bLight;
	int			m_nMaxVertexList;			// read
	int			m_nMaxFaceList;				// read
	int			m_nMaxMtrlBlk;				// read
	int			m_nMaxMaterial;				// read
	GMTYPE		m_ParentType;				// 부모의 타입
	int			m_nParentIdx;				// read		// 스킨일땐 본의 인덱스가 되고 일반일땐 GMOBJECT의 인덱스
	GMOBJECT*	m_pParent;					// 부모, 바이페드를 부모로 가진 링크메시는 이걸안쓴다.
	D3DXMATRIX		m_mLocalTM;			// read
	D3DXMATRIX		m_mInverseTM;			// read 미리 변환된 인버스TM 

	D3DXVECTOR3		*m_pVertexList;			// read 각 관절에 대해 Local좌표가 들어감
//	INDEX_BUFFER	*m_pIndexBuffer;		// read 
	int				*m_pPhysiqueVertex;		// read 피지크, 각 버텍스 피지x크들이 참조하는 본 ID
	MATERIAL_BLOCK	*m_pMtrlBlk;			// read
	LPDIRECT3DTEXTURE9	*m_pMtrlBlkTexture;		// 매터리얼 블럭내 텍스쳐포인터

#ifdef __YNORMAL_MAP
	VBTYPE		m_VBType;
	LPDIRECT3DTEXTURE9	*m_pNormalTexture;		// 노말맵(범프용)
	LPDIRECT3DTEXTURE9	*m_pNoSpecTexture;		// 노스팩큘러맵(범프용)
#endif //__YNORMAL_MAP
	
	TM_ANIMATION	*m_pFrame;				// 애니메이션이 있으면 프레임수만큼 있다

	D3DXVECTOR3		m_vBBMin, m_vBBMax;			// read bound box min, max
	D3DXVECTOR3		m_vBBVList[8];				// read bound box vlist

	int				m_bMaterial;				// MES파일에 매터리얼이 있었는지?.  저장을 위해서 백업 받아둠
	MATERIAL		m_MaterialAry[16];			// MES에 저장되어 있던 Material정보.  Save때나 다시 매터리얼을 셋팅 해야할 필요가 있을때 사용

	// void*의 VB를 쓸땐 항상 캐스팅을 할것.
//	NORMALVERTEX	*m_ptempVB;
	void			*m_pVB;			// Indexed용 버텍스 버퍼 - 버텍스 리스트와 다른점은 좌표는 같으나 TU,TV가 다른 버텍스들을 따로 빼낸것이다. matIdx는 가지고 있지 않다.

	WORD			*m_pIB;			// 인덱스 버퍼, m_pIIndexBuffer의 복사본.
	WORD			*m_pIIB;		// m_pVB가 어느 m_pVertexList에 대응되는지에 대한 인덱스, m_nMaxIVB, 스키닝에 쓰임.  버텍스 버퍼와 버텍스리스트의 크기가 다르기때문에 이런게 필요하다.
	int				m_nMaxVB;
	int				m_nMaxIB;

	// 스킨형 오브젝트일때는 VB는 NULL이다. 외부지정VB를 따로 써야 한다.
	LPDIRECT3DVERTEXBUFFER9		m_pd3d_VB;		// Indexed용 VB
	LPDIRECT3DINDEXBUFFER9		m_pd3d_IB;		// Indexed용 IB

	// temporary - 일시적으로 write함.
//	SKINVERTEX		*_pVB;					// 스키닝오브젝트에만 사용. d3d_VB와 같은 내용. 장차 사라질지도...
	

};
