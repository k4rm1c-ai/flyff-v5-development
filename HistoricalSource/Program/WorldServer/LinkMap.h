#ifndef __LINKMAP_H__20041210
#define __LINKMAP_H__20041210

class CObj;

struct LINKMAP_INFO
{
	int			nMaxLevel;
	int			nWidth[MAX_LINKLEVEL];
	CObj**		apObj[MAX_LINKLEVEL];
};

class CLinkMap
{
public:
	CLinkMap();

private:

#ifdef __OPT_LINKMAP041220
	LINKMAP_INFO	m_infos[MAX_LINKTYPE];	
#else
	CObj**		m_apObjLink[MAX_LINKTYPE][MAX_LINKLEVEL];
	int			m_nWidthLinkMap[MAX_LINKTYPE][MAX_LINKLEVEL];
#endif	// __OPT_LINKMAP041220

	int			m_nLandWidth, m_nLandHeight;
	BOOL*		m_apfMask[MAX_LINKLEVEL];
	int			m_nVisibilityRange[MAX_LINKLEVEL];

public:
	void		Init( int nLandWidth, int nLandHeight );
	void		Release();

	int			GetLinkWidth( DWORD dwLinkType, int dwLinkLevel );
	CObj**		GetObj( DWORD dwLinkType, DWORD dwLinkLevel );
	DWORD		CalcLinkLevel( CObj* pObj, float fObjWidth );

	int			GetMaxLinkLevel( DWORD dwLinkType );
	void		SetMaxLinkLevel( DWORD dwLinkType, int nLevel );

	BOOL		InsertObjLink( CObj* pObj );
	BOOL		RemoveObjLink2( CObj* pObj );
	BOOL		RemoveObjLink( CObj* pObj );
	CObj*		GetObjInLinkMap( const D3DXVECTOR3 & vPos, DWORD dwLinkType, int nLinkLevel );
	BOOL		SetObjInLinkMap( const D3DXVECTOR3 & vPos, DWORD dwLinkType, int nLinkLevel, CObj* pObj );

	void		AddItToView( CCtrl* pCtrl );
	void		ModifyView( CCtrl* pCtrl );

private:
	int			IsOverlapped( int c, int p, int r, int w );
	CObj**		GetObjPtr( const D3DXVECTOR3 & vPos, DWORD dwLinkType, int nLinkLevel );
};

inline int CLinkMap::GetMaxLinkLevel( DWORD dwLinkType )
{
#ifdef __OPT_LINKMAP041220
	return m_infos[dwLinkType].nMaxLevel;
#else
	return MAX_LINKLEVEL;
#endif
}

#ifdef __OPT_LINKMAP041220
	inline int	CLinkMap::GetLinkWidth( DWORD dwLinkType, int dwLinkLevel ) 
	{ 
		return m_infos[dwLinkType].nWidth[dwLinkLevel]; 
	}	

	inline CObj** CLinkMap::GetObj( DWORD dwLinkType, DWORD dwLinkLevel ) 
	{ 
		return m_infos[dwLinkType].apObj[dwLinkLevel]; 
	}		
#else
	inline int	CLinkMap::GetLinkWidth( DWORD dwLinkType, int dwLinkLevel ) 
	{ 
		return m_nWidthLinkMap[dwLinkType][dwLinkLevel]; 
	}	

	inline CObj** CLinkMap::GetObj( DWORD dwLinkType, DWORD dwLinkLevel ) 
	{ 
		return m_apObjLink[dwLinkType][dwLinkLevel]; 
	}		
#endif // !__OPT_LINKMAP041220

#endif  //__LINKMAP_H__20041210 