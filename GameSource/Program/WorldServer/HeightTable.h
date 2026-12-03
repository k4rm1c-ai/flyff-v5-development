#ifndef __HEIGHTTABLE_H__
#define __HEIGHTTABLE_H__

//#include "MyMap.h"
#include <map>

typedef	struct	tagHEIGHTINFO
{
	float	fHeight;
	tagHEIGHTINFO*	prev;
	tagHEIGHTINFO*	next;
}
HEIGHTINFO;

class CWorld;
typedef	struct tagFIRSTHEIGHTINFO
{
	HEIGHTINFO*		head;
	HEIGHTINFO*		tail;
}
FIRSTHEIGHTINFO;

class CHeightTable
{
private:
	CMyMap<FIRSTHEIGHTINFO*>	m_mapFirstHeightInfo;	// use next, next is head ptr
	float	m_afLandHeight[10240 * 10240];
//		map<u_long, FIRSTHEIGHTINFO*>	m_mapFirstHeightInfo;
//	FIRSTHEIGHTINFO*	m_pFirstHeightInfo[10240*10240];
	
	CWorld*		m_pWorld;
public:
//	Constructions
	CHeightTable();
	virtual	~CHeightTable();
//	Operations	// no remove
	void	Initialize( CWorld* pWorld );
	float	GetLandHeight( u_long uKey );
	float	GetFullHeight( const D3DXVECTOR3 & vPos );
private:
	u_long	GetKey( const D3DXVECTOR3 & vPos );
	FIRSTHEIGHTINFO*	GetFirstHeightInfo( u_long uKey );
	void	AddHeightInfo( const D3DXVECTOR3 & vPos, HEIGHTINFO* pHeightInfo );
	void	AddLandHeight( const D3DXVECTOR3 & vPos, float fLandHeight );
};

inline u_long CHeightTable::GetKey( const D3DXVECTOR3 & vPos )
	{	return (u_long)( (int)( vPos.x * 2 ) * 100000 + (int)( vPos.z * 2 ) );	}	// 50cm

inline FIRSTHEIGHTINFO* CHeightTable::GetFirstHeightInfo( u_long uKey )
{
	FIRSTHEIGHTINFO* pFirstHeightInfo;
//	map<u_long, FIRSTHEIGHTINFO*>::iterator i = m_mapFirstHeightInfo.find( uKey );
//	if( i != m_mapFirstHeightInfo.end() )
//		return i->second;

	if( m_mapFirstHeightInfo.Lookup( uKey, pFirstHeightInfo ) )
		return pFirstHeightInfo;
	return NULL;
//	return m_pFirstHeightInfo[uKey];
}

inline float CHeightTable::GetLandHeight( u_long uKey )
{	
	return m_afLandHeight[uKey];
}

#endif	// __HEIGHTTABLE_H__