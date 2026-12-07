#include <new>
#if !defined(AFX_ITEM_H__80E88B36_BD6B_449B_BE76_34F2B5B77552__INCLUDED_)
#define AFX_ITEM_H__80E88B36_BD6B_449B_BE76_34F2B5B77552__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#if defined(__DBSERVER) || defined(__CORESERVER)
#include "..\_Network\Objects\Obj.h"
#else
#include "Ctrl.h"
#endif
#ifdef __BEAST
#include "Respawn.h"
#endif
#include "ProjectCmn.h"

class CItemBase
{
public:
	CTexture*   m_pTexture;
	OBJID       m_dwObjId;		// 아이템 콘테이너 안에서의 ID (아이템의 ID로 사용)
	DWORD		m_dwObjIndex;	// 아이템 콘테이너 안에서의 Index
	DWORD		m_dwItemId;		// 아이템 식별 인덱스( Property에서 사용 )
	int 		m_nTrade;
	TCHAR       m_szItemText[ 32 ];
	DWORD       m_dwItemType;	// item, card, box
	BOOL        m_bEquip;
	DWORD		m_dwSerialNumber;
	int			m_nVend;
	int			m_nCost;

	CItemBase();
	virtual ~CItemBase()	{}

	virtual	CItemBase&	operator = ( CItemBase & ib );
	virtual void	Serialize( CAr & ar );

	BOOL			IsEmpty() { return m_dwItemId ? FALSE : TRUE; }
	ItemProp*		GetProp(); 
	void			Empty();
	void			SetTexture();
	int				GetCost();		// 아이템 가격을 리턴.
};

#ifdef __PIERCING_SM_TIME
#ifdef __SOCKET_V2_LAYOUT
#define MAX_PIERCING 10
#else
#define MAX_PIERCING 4
#endif
typedef	struct	_PIERCINGINFO
{
	int		nPiercedSize;
	DWORD	adwItemId[MAX_PIERCING];
}	PIERCINGINFO, *PPIERCINGINFO;
#endif	// __PIERCING_SM_TIME

class CItemElem : public CItemBase
{
private:
	int			m_nAbilityOption ;	// 추가 능력치 가변 옵션

public:
	int			m_nIndexRespawn;	// 리스폰될 오브젝트일 경우 재생이 필요한지 체크하기 위한 변수.
	DWORD		m_dwCreateId;		// 임의 생성되었다면 그것을 인식하기 위한 아이디 
	int			m_nHitPoint;
	short		m_nItemNum; 
	short		m_nAddItem;
	short		m_nNaturalEnemy;
	char		m_nItemColor;
	BYTE		m_nRepairNumber;
	short		m_nMaxHitPoint;
	short		m_nItemTime;
	TCHAR       m_szField[ 32 ];
	DWORD		m_dwItemReserve1;
	DWORD		m_dwItemReserve2;
	short		m_nInfctCnt;		//if 0, not infected
	short		m_nPoisonCnt;		//if 0, not poisoned
	short		m_nNaturalEnemyCnt;
	int			m_nMaterial;		// Reserve를 이걸로 씀
	BYTE		m_bStolenGoods;
	UINT		m_nKeyId;
	
#ifdef __CLIENT
	BOOL		m_bRepair;
#endif	// __CLIENT

#ifdef __NEWGUILD
	DWORD		m_idGuild;			// 아이템에 길드 번호가 붙는 경우(망토)
#endif 

#ifdef __UPGRADEBASE
	BYTE   	    m_bItemResist;				// 어느 속성 인가? / TEXT형태로 궤스트를 작동시키는 아이템에서 TRUE이면 더이상 퀘스트를 작동할 수 없게 된다.
	int			m_nResistAbilityOption;		// 속성 추가 능력치 가변 옵션
#endif // __UPGRADEBASE
	
#ifdef __S1201_NEW_SM_CODE
	int			m_nResistSMItemId;	
#endif // __S1201_NEW_SM_CODE

#ifdef __J0519
#ifdef __WORLDSERVER
	BOOL	m_bOnQuerying;
#endif	// __WORLDSERVER
#endif	// __J0519

public:
//	Constructions
	CItemElem();
	virtual	~CItemElem();

//	Attributes
	ItemProp*	GetProp()	{	return prj.GetItemProp( m_dwItemId );	}
	int			GetAttrOption();		// 아이템의 +옵션값과 속성/속성레벨값을 합쳐서 리턴.
	int			GetAbilityOption() { return m_nAbilityOption; }
	int*		GetAbilityOptionPtr() { return &m_nAbilityOption; }
	void		SetAbilityOption( int nAbilityOption ) { m_nAbilityOption = nAbilityOption; }
	int			GetGold();

#ifdef __PIERCING_SM_TIME
	PIERCINGINFO	m_piercingInfo;
	void	GetPiercingAvail( PPIERCINGAVAIL pPiercingAvail/*input, output*/ );
#endif	// __PIERCING_SM_TIME
#ifdef __PIERCING_SM_TIME
	BOOL	m_bCharged;
#endif	// __PIERCING_SM_TIME

//	Operations
	void		UseItem();
	virtual	CItemElem&	operator = ( CItemElem & ie );
	virtual	void		Serialize( CAr & ar );
};

inline int CItemElem::GetAttrOption()		// 아이템의 +옵션값과 속성/속성레벨값을 합쳐서 리턴.
{
#ifdef __XEFFECT1006
	int nAttr = (int)m_bItemResist;
	int nOption = m_nResistAbilityOption;
	int nRet = m_nAbilityOption;
	
	nRet |= (nAttr << 16);		// D16~D23 : 속성
	nRet |= (nOption << 24);	// D24~D31 : 속성레벨
	return nRet;
#else
	return m_nAbilityOption;
#endif
}

class CCardElem : public CItemBase
{
public:
	TCHAR       m_szName[ 32 ];
	DWORD       m_dwSex;
	DWORD       m_dwHairMesh;
	DWORD       m_dwSkinSet;
	DWORD       m_adwEquipment[ MAX_HUMAN_PARTS ];
	DWORD       m_dwUserId;
	DWORD       m_dwCardKeyId;
	DWORD       m_dwWorldId;
	D3DXVECTOR3 m_vTeleportPos;

	CCardElem();
	ItemProp* GetProp()	{	return prj.GetItemProp( m_dwItemId );	}

	virtual	CCardElem&	operator = ( CCardElem & ce );
	virtual void	Serialize( CAr & ar );
};

typedef struct tagSkill
{
	DWORD dwSkill;
	DWORD dwExp;
	DWORD dwLevel;
	BOOL  bStop;
	ItemProp* GetProp()	{ return prj.GetSkillProp( dwSkill ); }
	
} SKILL,* LPSKILL;

class CCubeElem : public CItemBase
{
public:
	SKILL m_Skill;
	CCubeElem();
	~CCubeElem()	{}
	ItemProp* GetProp()	{	return prj.GetItemProp( m_dwItemId );	}
	virtual	CCubeElem&	operator = ( CCubeElem & ce );
	virtual void	Serialize( CAr & ar );
};

//////////////////////////////////////////////////////////////////////
// 이것은 아이템 하나하나의 요소를 배열로 만들어 추가, 삭제 등의 
// 편집이 가능한 컨테이너 클래스다.
//////////////////////////////////////////////////////////////////////
template <class T> class CItemContainer  
{
public:
	DWORD      m_dwItemType;
	LPDWORD    m_apIndex;
	DWORD      m_dwIndexNum; // equp을 제외한 순수 콘테이너 사이즈 
	DWORD      m_dwItemMax;  // equp을 포함한 전체 사이즈 
	T*         m_apItem;

	void SetItemContainer( DWORD dwItemType, DWORD dwItemMax, DWORD dwExtra = NULL_ID );
	CItemContainer();
	CItemContainer( DWORD dwItemType, DWORD dwItemMax, DWORD dwExtra = NULL_ID );
	virtual ~CItemContainer();

	void Clear();

	T* GetAt( DWORD dwIndex );
#ifdef __CLIENT
	void SetAt( DWORD dwIndex, DWORD dwItemId );
	void SetAt( DWORD dwIndex, T* pItemElem );
	void InsertAt( DWORD dwIndex, DWORD dwItemId );
	void InsertAt( DWORD dwIndex, T* pItemElem );
	void RemoveAt( DWORD dwIndex );
#endif

	// Equip 관련 
	BOOL DoEquip( DWORD dwSrcIndex, DWORD dwDstIndex );
	BOOL UnEquip( DWORD dwIndex );
	BOOL IsEquip( DWORD dwObjId );
	T* GetEquip( DWORD dwIndex );

	void	Swap( DWORD dwSrcIndex, DWORD dwDstIndex );
#ifdef __ITEMNUM1025
	BOOL	Add( T* pElem, BYTE* pnId = NULL, short* pnNum = NULL, BYTE* pnCount = NULL );
	BOOL	IsFull( ItemProp* pItemProp, short nNum );
#else	// __ITEMNUM1025
	BOOL	Add( T* pElem, BYTE* pnId = NULL, BYTE* pnNum = NULL, BYTE* pnCount = NULL );
	BOOL	IsFull( ItemProp* pItemProp, BYTE nNum );
#endif	// __ITEMNUM1025
	void	SetAtId( OBJID dwObjId, T* pItemElem );

	T*	GetAtId( OBJID dwObjId );
	T* GetAtItemId( DWORD dwItemId );
	int		GetAtItemNum( DWORD dwItemId );
	void	RemoveAtId( OBJID dwObjId );

	int		GetSize() { return int( m_dwIndexNum ); }
	int		GetMax() { return int( m_dwItemMax ); }
	void	Copy( CItemContainer<T> & rItemContainer );
	void	Serialize( CAr & ar );

	int		GetEmptyCount()
		{
			int nCount	= 0;
			int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
			{
				if( m_apItem[i].IsEmpty() && m_apItem[i].m_dwObjIndex < m_dwIndexNum )
					nCount++;
			}
			return( nCount );
		}
	int		GetCount()
		{
			int nCount	= 0;
			int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
			{
				if( m_apItem[i].IsEmpty() == FALSE && m_apItem[i].m_dwObjIndex < m_dwIndexNum )
					nCount++;
			}
			return( nCount );
		}
	int		GetCountByIK3( DWORD dwItemKind3 )
		{
			int nCount	= 0;
			int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
			{
				if( m_apItem[i].IsEmpty() == FALSE && m_apItem[i].GetProp()->dwItemKind3 == dwItemKind3 )
					nCount++;
			}
			return( nCount );
		}
	int		GetCount( DWORD dwItemId )
		{
			int nCount	= 0;
			int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
			{
				if( m_apItem[i].IsEmpty() == FALSE && m_apItem[i].m_dwItemId == dwItemId )
					nCount++;
			}
			return( nCount );
		}
private:
	void	Swap2( DWORD dwSrcIndex, DWORD dwDstIndex );
};

template <class T> CItemContainer<T>::CItemContainer()
{
	m_dwItemType = 0;
#ifdef __VOPTEQUIP
	m_dwIndexNum = 0;
	m_dwItemMax = 0;
#endif
	m_apItem = NULL;
	m_apIndex = NULL;
}


template <class T> CItemContainer<T>::CItemContainer( DWORD dwItemType, DWORD dwItemMax, DWORD dwExtra )
	: m_dwItemType(0), m_dwIndexNum(0), m_dwItemMax(0), m_apItem(NULL), m_apIndex(NULL)
{
	SetItemContainer( dwItemType, dwItemMax, dwExtra );
}

template <class T> CItemContainer<T>::~CItemContainer()
{
	SAFE_DELETE_ARRAY( m_apItem );
	SAFE_DELETE_ARRAY( m_apIndex );
}

template <class T> void CItemContainer<T>::Clear()
{
	int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
	{
		m_apItem[ i ].Empty();
		m_apItem[ i ].m_dwObjId = i;
		if( i < m_dwIndexNum )
		{
			m_apItem[ i ].m_dwObjIndex = i;
			m_apIndex[ i ] = i;
		}
		else 
		{
			m_apIndex[ i ] = NULL_ID;
		}
	}
}

template <class T> void CItemContainer<T>::SetItemContainer( DWORD dwItemType, DWORD dwItemMax, DWORD dwExtra )
{
	DWORD capacity = dwItemMax;
	if( dwExtra != NULL_ID )
	{
		if( dwExtra > 0xffffffffUL - capacity ) throw std::bad_alloc();
		capacity += dwExtra;
	}
	// Build a complete replacement before retiring any existing storage.
	CItemContainer<T> pending;
	pending.m_dwItemType = dwItemType;
	pending.m_dwIndexNum = dwItemMax;
	pending.m_dwItemMax = capacity;
	pending.m_apItem = new T[ capacity ];
	pending.m_apIndex = new DWORD[ capacity ];
	pending.Clear();
	T* oldItems = m_apItem;
	DWORD* oldIndex = m_apIndex;
	m_apItem = pending.m_apItem;
	m_apIndex = pending.m_apIndex;
	m_dwItemType = pending.m_dwItemType;
	m_dwIndexNum = pending.m_dwIndexNum;
	m_dwItemMax = pending.m_dwItemMax;
	pending.m_apItem = oldItems;
	pending.m_apIndex = oldIndex;
}

// 인수를 오브젝트 아이디를 사용해서 얻는다.
// 오브젝트 아이디는 배열에 한번 추가할 때 생성되며 삭제되지 않는 한 절대 바뀌지 않는다.
template <class T> T* CItemContainer<T>::GetAtId( DWORD dwId )
{
	if( !m_apItem || dwId >= m_dwItemMax ) return NULL;
	T* pItemElem = &m_apItem[ dwId ];
	if( pItemElem->IsEmpty() ) 
		return NULL;
	return pItemElem;
}

template <class T> T* CItemContainer<T>::GetAtItemId( DWORD dwItemId )
{
	int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
	{
		if( m_apItem[i].m_dwItemId == dwItemId )
			return &m_apItem[i];
	}
	return NULL;
}

template <class T> int CItemContainer<T>::GetAtItemNum( DWORD dwItemId )
{
	int nResult = 0;
	int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
	{
		if( m_apItem[i].m_dwItemId == dwItemId )
			nResult += m_apItem[i].m_nItemNum;
	}
	return nResult;
}

template <class T> BOOL CItemContainer<T>::DoEquip( DWORD dwSrcIndex, DWORD dwDstIndex )
{ 
	dwDstIndex += m_dwIndexNum;		// dwDstIndex = 가방크기(42) + PARTS_???;

	if( dwSrcIndex == dwDstIndex )
		return FALSE;

	if( dwSrcIndex >= m_dwItemMax || dwDstIndex >= m_dwItemMax )
		return FALSE;

	int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
	{
		if( m_apItem[ i ].IsEmpty() && m_apItem[ i ].m_dwObjIndex == NULL_ID )
		{
			if( m_apIndex[dwSrcIndex] >= m_dwItemMax )
				return FALSE;
			m_apIndex[ dwDstIndex ] = m_apIndex[ dwSrcIndex ];		// 가방에 있던 index값을 장착부위(dwDstIndex)로 옮김.
			m_apIndex[ dwSrcIndex ] = i;							// 원래 아템이 있던곳(dwSrcIndex)은 비어있게(i) 만든다.
			m_apItem[ m_apIndex[ dwSrcIndex ] ].m_dwObjIndex = dwSrcIndex;	// 옮겨져서 비게된곳의 m_dwObjIndex에는 왜 dwSrcIndex를 넣어주는가?
			m_apItem[ m_apIndex[ dwDstIndex ] ].m_dwObjIndex = dwDstIndex;	// dwObjIndex는 apItem에서 역으로 apIndex의 index를 알기위함인가?
			return TRUE;
		}
	}
	return FALSE;
}

template <class T> BOOL CItemContainer<T>::UnEquip( DWORD dwIndex )
{ 
#ifdef _DEBUG
	if( dwIndex == PARTS_RIDE )
	{
		int a = 0;
	}
#endif
	dwIndex += m_dwIndexNum;
	if( dwIndex >= m_dwItemMax )
		return FALSE;

	DWORD dwId = m_apIndex[ dwIndex ];

	if( dwId >= m_dwItemMax )
		return FALSE;

	int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
	{
		if( m_apIndex[i] >= m_dwItemMax )
			continue;

		if( m_apItem[ m_apIndex[ i ] ].IsEmpty() )
		{
			m_apItem[ m_apIndex[ i ] ].m_dwObjIndex = NULL_ID;
			m_apIndex[ dwIndex ] = NULL_ID;
			m_apItem[ dwId ].m_dwObjIndex = i;
			m_apIndex[ i ] = dwId;
			return TRUE;
		}
	}
	return FALSE;
}

template <class T> BOOL CItemContainer<T>::IsEquip( DWORD dwObjId )
{
    if(!m_apItem || dwObjId>=m_dwItemMax)return FALSE;
#ifdef __VERIFY_ITEMCONTAINER1123
	if( !m_apItem )
	{
		WriteError( "CONTAINER//0" );
		return FALSE;
	}
#endif	// __VERIFY_ITEMCONTAINER1123
	if( m_apItem[ dwObjId ].m_dwObjIndex >= m_dwIndexNum )
		return TRUE;
	return FALSE;
}

template <class T> T* CItemContainer<T>::GetEquip( DWORD dwIndex )
{
#ifdef __VOPTEQUIP
	if( m_dwIndexNum )
	{
		if( dwIndex < 0 || dwIndex >= ( m_dwItemMax - m_dwIndexNum ) )
		{
			WriteError( "GETEQUIP//%d, %d, %d", m_dwIndexNum, m_dwItemMax - m_dwIndexNum, dwIndex );
			return NULL;
		}
		return GetAt( m_dwIndexNum + dwIndex );
	}
	return NULL;
#else
	return GetAt( m_dwIndexNum + dwIndex );
#endif
}

#ifdef __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::IsFull( ItemProp* pItemProp, short nNum )
#else	// __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::IsFull( ItemProp* pItemProp, BYTE nNum )
#endif	// __ITEMNUM1025
{
	int nId;
	if( m_dwItemType == ITYPE_ITEM )
	{
#ifdef __ITEMNUM1025
		short nNumtmp	= nNum;
#else	// __ITEMNUM1025
		BYTE nNumtmp	= nNum;
#endif	// __ITEMNUM1025
		CItemElem* pElemtmp;
		int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
		{
			nId	= m_apIndex[i];
			if( nId < 0 || nId >= m_dwItemMax )
				continue;
			pElemtmp	= (CItemElem*)&m_apItem[nId];
			if( pElemtmp->IsEmpty() )
			{
#ifdef __ITEMNUM1025
				if( nNumtmp > (short)pItemProp->dwPackMax )
					nNumtmp		-= (short)pItemProp->dwPackMax;
#else	// __ITEMNUM1025
				if( nNumtmp > pItemProp->dwPackMax )
					nNumtmp		-= pItemProp->dwPackMax;
#endif	// __ITEMNUM1025
				else
					return FALSE;
			}
			else if( pElemtmp->m_dwItemId == pItemProp->dwID )
			{
#ifdef __ITEMNUM1025
				if( pElemtmp->m_nItemNum + nNumtmp > (short)pItemProp->dwPackMax )
					nNumtmp	-= ( (short)pItemProp->dwPackMax - pElemtmp->m_nItemNum );
#else	// __ITEMNUM1025
				if( pElemtmp->m_nItemNum + nNumtmp > pItemProp->dwPackMax )
					nNumtmp	-= ( pItemProp->dwPackMax - pElemtmp->m_nItemNum );
#endif	// __ITEMNUM1025
				else
					return FALSE;
			}
		}
	}
	else
	{
		int i = 0;
for( i = 0; i < m_dwIndexNum; i++ ) {
			if( m_apIndex[i] < 0 || m_apIndex[i] >= m_dwItemMax )
				continue;
			if( m_apItem[m_apIndex[i]].IsEmpty() )
				return FALSE;
		}
	}
	return TRUE;
}

#ifdef __S1004_ADDITEM
#ifdef __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::Add( T* pElem, BYTE* pnId, short* pnNum, BYTE* pnCount )
#else	// __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::Add( T* pElem, BYTE* pnId, BYTE* pnNum, BYTE* pnCount )
#endif	// __ITEMNUM1025
{
	if( pnId )
		*pnCount	= 0;
	ItemProp* pItemProp		= pElem->GetProp();
	if( !pItemProp )
		return FALSE;
	BOOL bPackItem = TRUE;
	int nId;

	if( m_dwItemType == ITYPE_ITEM )
	{
#ifdef __ITEMNUM1025
		short nNumtmp	= ( (CItemElem*)pElem )->m_nItemNum;
#else	// __ITEMNUM1025
		BYTE nNumtmp	= ( (CItemElem*)pElem )->m_nItemNum;
#endif	// __ITEMNUM1025
		if( IsFull( pItemProp, nNumtmp ) )	// 아이템을 넣을수 있는지 검사
			return FALSE;

		if( pItemProp->dwPackMax == 1 )
			bPackItem = FALSE;

		CItemElem* pElemtmp;
		if( bPackItem )
		{
			int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
			{
				nId	= m_apIndex[i];
				if( nId < 0 || nId >= m_dwItemMax )
					continue;
				pElemtmp	= (CItemElem*)&m_apItem[nId];
				
				if( pElemtmp->IsEmpty() == FALSE && pElemtmp->m_dwItemId == pElem->m_dwItemId && pElemtmp->m_nItemNum < (short)pItemProp->dwPackMax )
				{
#ifdef __ITEMNUM1025
					if( pElemtmp->m_nItemNum + nNumtmp > (short)pItemProp->dwPackMax )
					{
						nNumtmp	-= ( (short)pItemProp->dwPackMax - pElemtmp->m_nItemNum );
						pElemtmp->m_nItemNum	= (short)pItemProp->dwPackMax;
#else	// __ITEMNUM1025
					if( pElemtmp->m_nItemNum + nNumtmp > pItemProp->dwPackMax )
					{
						nNumtmp	-= ( pItemProp->dwPackMax - pElemtmp->m_nItemNum );
						pElemtmp->m_nItemNum	= pItemProp->dwPackMax;
#endif	// __ITEMNUM1025
						if( pnId )
						{
							pnId[*pnCount]	= nId;
							pnNum[*pnCount]	= pElemtmp->m_nItemNum;
							( *pnCount )++;
						}
					}
					else {
						pElemtmp->m_nItemNum	+= nNumtmp;
						if( pnId ) {
							pnId[*pnCount]	= nId;
							pnNum[*pnCount]		= pElemtmp->m_nItemNum;	
							( *pnCount )++;
						}
						nNumtmp = 0;
						break;
					}
				}
				
			}
		}

		if( nNumtmp > 0 )
		{
			int i = 0;
for( i = 0 ; i < m_dwIndexNum ; i++ )
			{
				nId	= m_apIndex[i];
				if( nId < 0 || nId >= m_dwItemMax )
					continue;
				pElemtmp	= (CItemElem*)&m_apItem[nId];
				if( pElemtmp->IsEmpty() )	// 빈공간인지 검사
				{
					*pElemtmp	= *( (CItemElem*)pElem );
					pElemtmp->m_dwObjId	= nId;
					pElemtmp->m_dwObjIndex		= i;
					pElemtmp->SetTexture();


#ifdef __PIERCING_SM_TIME
					memcpy( &pElemtmp->m_piercingInfo, &pElem->m_piercingInfo, sizeof(PIERCINGINFO) );
					pElemtmp->m_bCharged	= pElem->m_bCharged;
#endif	// __PIERCING_SM_TIME
					
#ifdef __ITEMNUM1025
					if( nNumtmp > (short)pItemProp->dwPackMax )
					{
						pElemtmp->m_nItemNum	= (short)pItemProp->dwPackMax;
						nNumtmp		-= (short)pItemProp->dwPackMax;
#else	// __ITEMNUM1025
					if( nNumtmp > pItemProp->dwPackMax )
					{
						pElemtmp->m_nItemNum	= pItemProp->dwPackMax;
						nNumtmp	-= pItemProp->dwPackMax;
#endif	// __ITEMNUM1025
						if( pnId ) {
							pnId[*pnCount]	= nId;
							pnNum[*pnCount]	= pElemtmp->m_nItemNum;
							( *pnCount )++;
						}
					}
					else
					{
						pElemtmp->m_nItemNum	= nNumtmp;
						if( pnId )
						{
							pnId[*pnCount]	= nId;
							pnNum[*pnCount]		= pElemtmp->m_nItemNum;
							( *pnCount )++;
						}
						break;
					}
				}
			}
		}

		return TRUE;
	}
	else
	{
		int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
		{
			nId		= m_apIndex[i];
			if( nId < 0 || nId >= m_dwItemMax )
				continue;
			if( m_apItem[nId].IsEmpty() )
			{
				m_apItem[nId]	= *pElem;
				m_apItem[nId].m_dwObjId		= nId;
				m_apItem[nId].m_dwObjIndex	= i;
				m_apItem[nId].SetTexture();
				if( pnId ) {
					pnId[*pnCount]	= nId;
					pnNum[*pnCount]	= 0;
					( *pnCount )++;
				}

				return TRUE;
			}
		}
		return FALSE;
	}
}
#else // __S1004_ADDITEM
#ifdef __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::Add( T* pElem, BYTE* pnId, short* pnNum, BYTE* pnCount )
#else	// __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::Add( T* pElem, BYTE* pnId, BYTE* pnNum, BYTE* pnCount )
#endif	// __ITEMNUM1025
{
	if( pnId )
		*pnCount	= 0;
	ItemProp* pItemProp		= pElem->GetProp();
//	ASSERT( pItemProp );
	if( !pItemProp )
		return FALSE;

	int nId;

	if( m_dwItemType == ITYPE_ITEM )
	{
#ifdef __ITEMNUM1025
		short nNumtmp	= ( (CItemElem*)pElem )->m_nItemNum;
#else	// __ITEMNUM1025
		BYTE nNumtmp	= ( (CItemElem*)pElem )->m_nItemNum;
#endif	// __ITEMNUM1025
		if( IsFull( pItemProp, nNumtmp ) )
			return FALSE;

		CItemElem* pElemtmp;
		int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
		{
			nId	= m_apIndex[i];
			if( nId < 0 || nId >= m_dwItemMax )
				continue;
			pElemtmp	= (CItemElem*)&m_apItem[nId];
			if( pElemtmp->IsEmpty() )
			{
				*pElemtmp	= *( (CItemElem*)pElem );
				pElemtmp->m_dwObjId	= nId;
				pElemtmp->m_dwObjIndex		= i;
				pElemtmp->SetTexture();

#ifdef __PIERCING_SM_TIME
				memcpy( &pElemtmp->m_piercingInfo, &pElem->m_piercingInfo, sizeof(PIERCINGINFO) );
				pElemtmp->m_bCharged	= pElem->m_bCharged;
#endif	// __PIERCING_SM_TIME
			
#ifdef __ITEMNUM1025
				if( nNumtmp > (short)pItemProp->dwPackMax )
				{
					pElemtmp->m_nItemNum	= (short)pItemProp->dwPackMax;
					nNumtmp	-= (short)pItemProp->dwPackMax;
#else	// __ITEMNUM1025
				if( nNumtmp > pItemProp->dwPackMax )
				{
					pElemtmp->m_nItemNum	= pItemProp->dwPackMax;
					nNumtmp	-= pItemProp->dwPackMax;
#endif	// __ITEMNUM1025
					if( pnId ) {
						pnId[*pnCount]	= nId;
						pnNum[*pnCount]	= pElemtmp->m_nItemNum;
						( *pnCount )++;
					}
				}
				else
				{
					pElemtmp->m_nItemNum	= nNumtmp;
					if( pnId ) {
						pnId[*pnCount]	= nId;
						pnNum[*pnCount]		= pElemtmp->m_nItemNum;
						( *pnCount )++;
					}
					break;
				}
			}
			else if( pElemtmp->m_dwItemId == pElem->m_dwItemId )
			{
#ifdef __ITEMNUM1025
				if( pElemtmp->m_nItemNum == (short)pItemProp->dwPackMax )
				{
					// nop
				}
				else if( pElemtmp->m_nItemNum + nNumtmp > (short)pItemProp->dwPackMax ) {
					nNumtmp	-= ( (short)pItemProp->dwPackMax - pElemtmp->m_nItemNum );
					pElemtmp->m_nItemNum	= (short)pItemProp->dwPackMax;
#else	// __ITEMNUM1025
				if( pElemtmp->m_nItemNum == pItemProp->dwPackMax )
				{
					// nop
				}
				else if( pElemtmp->m_nItemNum + nNumtmp > pItemProp->dwPackMax ) {
					nNumtmp	-= ( pItemProp->dwPackMax - pElemtmp->m_nItemNum );
					pElemtmp->m_nItemNum	= pItemProp->dwPackMax;
#endif	// __ITEMNUM1025
					if( pnId ) {
						pnId[*pnCount]	= nId;
						pnNum[*pnCount]	= pElemtmp->m_nItemNum;
						( *pnCount )++;
					}
				}
				else {
					pElemtmp->m_nItemNum	+= nNumtmp;
					if( pnId ) {
						pnId[*pnCount]	= nId;
						pnNum[*pnCount]		= pElemtmp->m_nItemNum;	
						( *pnCount )++;
					}
					break;
				}
			}
		}

//		ASSERT( 0 );
		return TRUE;
	}
	else
	{
		int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
		{
			nId		= m_apIndex[i];
			if( nId < 0 || nId >= m_dwItemMax )
				continue;
			if( m_apItem[nId].IsEmpty() )
			{
				m_apItem[nId]	= *pElem;
				m_apItem[nId].m_dwObjId		= nId;
				m_apItem[nId].m_dwObjIndex	= i;
				m_apItem[nId].SetTexture();
				if( pnId ) {
					pnId[*pnCount]	= nId;
					pnNum[*pnCount]	= 0;
					( *pnCount )++;
				}

				return TRUE;
			}
		}
		return FALSE;
	}
}
#endif // __S1004_ADDITEM

template <class T> void CItemContainer<T>::RemoveAtId( OBJID dwObjId )
{
	if( dwObjId >= m_dwItemMax )
		return;
	if( m_apItem[ dwObjId ].m_dwObjIndex >= m_dwItemMax )
		return;
	m_apItem[ dwObjId ].Empty();
	if( m_apItem[ dwObjId ].m_dwObjIndex >= m_dwIndexNum )
	{
		m_apIndex[ m_apItem[ dwObjId ].m_dwObjIndex ] = NULL_ID;
		m_apItem[ dwObjId ].m_dwObjIndex = NULL_ID;
	}
}


template <class T> void CItemContainer<T>::SetAtId( OBJID dwObjId, T* pItemElem )
{
	if( dwObjId >= m_dwItemMax )
		return;
	m_apItem[dwObjId]	= *pItemElem;
	m_apItem[dwObjId].m_dwObjId	= dwObjId;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////
// client 전용 
#ifdef __CLIENT
/*
template <class T> void CItemContainer<T>::InsertAt( DWORD dwIndex, DWORD dwItemId )
{
	int i = 0;
for( i = m_dwIndexNum; i > dwIndex; i-- )
		m_apIndex[ i ] = m_apIndex[ i - 1 ];
	m_dwIndexNum++;
	for( i = 0; i < m_dwItemMax; i++ )
	{
		if( m_apItem[ i ].IsEmpty() )
		{
			m_apItem[ i ].m_dwItemId = dwItemId;
			m_apItem[ i ].m_dwObjId = i;
			m_apIndex[ dwIndex ] = i;
			break;
		}
	}
}
template <class T> void CItemContainer<T>::InsertAt( DWORD dwIndex, T* pItemElem )
{
	int i = 0;
for( i = m_dwIndexNum; i > dwIndex; i-- )
		m_apIndex[ i ] = m_apIndex[ i - 1 ];
	m_dwIndexNum++;
	for( i = 0; i < m_dwItemMax; i++ )
	{
		if( m_apItem[ i ].IsEmpty() )
		{
			m_apItem[ i ]	= *pItemElem;
			m_apItem[ i ].m_dwObjId = i;
			m_apIndex[ dwIndex ] = i;
			break;
		}
	}
}
*/
template <class T> void CItemContainer<T>::RemoveAt( DWORD dwIndex )
{
	m_apItem[ m_apIndex[ dwIndex ] ].Empty();
	if( dwIndex >= m_dwIndexNum )
	{
		m_apItem[ m_apIndex[ dwIndex ] ].m_dwObjIndex = NULL_ID;
		m_apIndex[ dwIndex ] = NULL_ID;
	}
	//int i = 0;
for( i = dwIndex; i < m_dwIndexNum - 1; i++ )
	//	m_apIndex[ i ] = m_apIndex[ i + 1 ];
	//m_dwIndexNum--;
}
template <class T> void CItemContainer<T>::SetAt( DWORD dwIndex, DWORD dwItemId )
{
	// 인덱스가 비어있나?
	T* pItemElem = &m_apItem[ m_apIndex[ dwIndex ] ];
	pItemElem->m_dwItemId = dwItemId;
	pItemElem->m_dwObjId = m_apIndex[ dwIndex ];
	pItemElem->m_dwObjIndex = dwIndex;
}
template <class T> void CItemContainer<T>::SetAt( DWORD dwIndex, T* pItemElem )
{
	CItemElem* pItemElem2 = &m_apItem[ m_apIndex[ dwIndex ] ];
	*pItemElem2	= *pItemElem;
	pItemElem2->m_dwObjId = m_apIndex[ dwIndex ];
	pItemElem2->m_dwObjIndex = dwIndex;
}
#endif
// 순수하게 인덱스 배열에서 CItemElem을 꺼낸다.
template <class T> T* CItemContainer<T>::GetAt( DWORD dwIndex )
{
	if(!m_apItem || !m_apIndex || dwIndex>=m_dwItemMax)return NULL;
	DWORD dwIdx = m_apIndex[ dwIndex ];
	if( dwIdx == NULL_ID || dwIdx>=m_dwItemMax )
		return NULL;
	T* pItemElem = &m_apItem[ dwIdx ];
	if( pItemElem->IsEmpty() ) 
		return NULL;
	return pItemElem;
}

template<class T> void CItemContainer<T>::Swap2( DWORD dwSrcIndex, DWORD dwDstIndex )
{
	DWORD dwItem = m_apIndex[ dwSrcIndex ];
	m_apIndex[ dwSrcIndex ] = m_apIndex[ dwDstIndex ];
	m_apIndex[ dwDstIndex ] = dwItem;

#ifdef __XDUALEQUIP
	DWORD dwSrcItem	= m_apIndex[dwSrcIndex];
	DWORD dwDstItem	= m_apIndex[dwDstIndex];
	if( dwSrcItem != NULL_ID )
		m_apItem[dwSrcItem].m_dwObjIndex	= dwSrcIndex;
	if( dwDstItem != NULL_ID )
		m_apItem[dwDstItem].m_dwObjIndex	= dwDstIndex;
#else	// __XDUALEQUIP
	m_apItem[ m_apIndex[ dwSrcIndex ] ].m_dwObjIndex = dwSrcIndex;
	m_apItem[ m_apIndex[ dwDstIndex ] ].m_dwObjIndex = dwDstIndex;
#endif	// __XDUALEQUIP
}

template <class T> void CItemContainer<T>::Swap( DWORD dwSrcIndex, DWORD dwDstIndex )
{
    if(!m_apItem || !m_apIndex || dwSrcIndex>=m_dwItemMax || dwDstIndex>=m_dwItemMax)return;
    const DWORD sourceId=m_apIndex[dwSrcIndex],destinationId=m_apIndex[dwDstIndex];
    if((sourceId!=NULL_ID && sourceId>=m_dwItemMax) ||
       (destinationId!=NULL_ID && destinationId>=m_dwItemMax) ||
       (sourceId!=NULL_ID && sourceId==destinationId))return;
#ifndef __XDUALEQUIP
    if(sourceId==NULL_ID || destinationId==NULL_ID)return;
#endif
#ifdef __XDUALEQUIP
	if( dwSrcIndex == dwDstIndex || dwSrcIndex >= m_dwItemMax || dwDstIndex >= m_dwItemMax )
#else	// __XDUALEQUIP
	if( dwSrcIndex == dwDstIndex || dwSrcIndex >= m_dwIndexNum || dwDstIndex >= m_dwIndexNum )
#endif	// __XDUALEQUIP
		return;

	if( m_dwItemType == ITYPE_ITEM )
	{
		CItemElem* pItemElemSrc, *pItemElemDst;
		pItemElemSrc	= (CItemElem*)GetAtId( m_apIndex[dwSrcIndex] );
		pItemElemDst	= (CItemElem*)GetAtId( m_apIndex[dwDstIndex] );
	
		if( pItemElemSrc && pItemElemDst && pItemElemSrc->m_dwItemId == pItemElemDst->m_dwItemId )
		{
			ItemProp* pItemProp;
			int nPackMax;
			if( ( pItemProp = pItemElemSrc->GetProp() ) && ( nPackMax = pItemProp->dwPackMax ) > 1 )
			{
				if(nPackMax>32767 || pItemElemSrc->m_nItemNum<=0 || pItemElemDst->m_nItemNum<=0 ||
                    pItemElemSrc->m_nItemNum>nPackMax || pItemElemDst->m_nItemNum>nPackMax)return;
                const int nRemnant=nPackMax-pItemElemDst->m_nItemNum;
				if( nRemnant >= pItemElemSrc->m_nItemNum )
				{
					pItemElemDst->m_nItemNum	+= pItemElemSrc->m_nItemNum;
					RemoveAtId( m_apIndex[dwSrcIndex] );
				}
				else
				{
					pItemElemDst->m_nItemNum	+= nRemnant;
					pItemElemSrc->m_nItemNum	-= nRemnant;
				}
				return;
			}
		}
	}
	Swap2( dwSrcIndex, dwDstIndex );
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

template <class T> void CItemContainer<T>::Copy( CItemContainer<T> & rItemContainer )
{
	m_dwIndexNum	= rItemContainer.m_dwIndexNum;
//	memcpy( (void*)m_apIndex, (void*)rItemContainer.m_apIndex, sizeof(DWORD) * m_dwIndexNum );
	memcpy( (void*)m_apIndex, (void*)rItemContainer.m_apIndex, sizeof(DWORD) * m_dwItemMax );
	for( u_long i = 0; i < m_dwItemMax; i++ )
	{
		if( rItemContainer.m_apItem[i].IsEmpty() == FALSE )
			m_apItem[i]		= rItemContainer.m_apItem[i];
		else
			m_apItem[i].Empty();
	}
}

template <class T> void CItemContainer<T>::Serialize( CAr & ar )
{
    // Both count and indices are bytes on the existing wire format.
    if( m_dwItemMax > 255 || m_dwIndexNum > m_dwItemMax )
    { ar.OnOverrun( NULL, 0 ); return; }
    DWORD adwObjIndex[255] = { 0 };
    BYTE chSize = 0;
    if( ar.IsStoring() )
    {
        ar.Write( m_apIndex, sizeof(DWORD) * m_dwItemMax );
        u_long offset = ar.GetOffset();
        ar << chSize;
        for( DWORD i = 0; i < m_dwItemMax; ++i )
        {
            if( !m_apItem[i].IsEmpty() )
            {
                ar << (BYTE)i;
                m_apItem[i].Serialize(ar);
                ++chSize;
            }
            adwObjIndex[i] = m_apItem[i].m_dwObjIndex;
        }
        ar.Write( adwObjIndex, sizeof(DWORD) * m_dwItemMax );
        int size = 0;
        LPBYTE buffer = ar.GetBuffer(&size);
        buffer[offset] = chSize;
    }
    else
    {
        CItemContainer<T> pending(m_dwItemType, m_dwIndexNum, m_dwItemMax - m_dwIndexNum);
        ar.Read( pending.m_apIndex, sizeof(DWORD) * m_dwItemMax );
        ar >> chSize;
        if( ar.IsOverrun() || chSize > m_dwItemMax )
        { ar.OnOverrun( NULL, 0 ); return; }
        if( m_dwItemMax == 0 ) return; // The legacy empty-container wire form is one zero count.
        BOOL seen[255] = { FALSE };
        for( DWORD i = 0; i < chSize; ++i )
        {
            BYTE index = 0;
            ar >> index;
            if( ar.IsOverrun() || index >= m_dwItemMax || seen[index] )
            { ar.OnOverrun( NULL, 0 ); return; }
            seen[index] = TRUE;
            pending.m_apItem[index].Serialize(ar);
            if( ar.IsOverrun() ) return;
        }
        ar.Read( adwObjIndex, sizeof(DWORD) * m_dwItemMax );
        if( ar.IsOverrun() ) return;
        for( DWORD i = 0; i < m_dwItemMax; ++i )
        {
            if( (pending.m_apIndex[i] != NULL_ID && pending.m_apIndex[i] >= m_dwItemMax)
                || (adwObjIndex[i] != NULL_ID && adwObjIndex[i] >= m_dwItemMax) )
            { ar.OnOverrun( NULL, 0 ); return; }
            pending.m_apItem[i].m_dwObjIndex = adwObjIndex[i];
        }
        BOOL mapped[255] = { FALSE };
        for( DWORD i = 0; i < m_dwItemMax; ++i )
        {
            DWORD id = pending.m_apIndex[i];
            if( id == NULL_ID ) continue;
            if( mapped[id] || adwObjIndex[id] != i )
            { ar.OnOverrun( NULL, 0 ); return; }
            mapped[id] = TRUE;
        }
        for( DWORD i = 0; i < m_dwItemMax; ++i )
        {
            if( !pending.m_apItem[i].IsEmpty() && !mapped[i] )
            { ar.OnOverrun( NULL, 0 ); return; }
        }
        Copy(pending);
        // Copy() deliberately only empties empty entries; restore their index
        // metadata too, otherwise a successful staged load leaves stale slots.
        for( DWORD i = 0; i < m_dwItemMax; ++i )
        {
            m_apItem[i].m_dwObjIndex = adwObjIndex[i];
            // Copy() is also used for item moves and deliberately omits
            // trade reservation state. A wire load must instead replace the
            // serialized field, including clearing an old stale reservation.
            m_apItem[i].m_nTrade = pending.m_apItem[i].IsEmpty()?0:pending.m_apItem[i].m_nTrade;
        }
    }
}

#ifndef __BEAST
#include "mempooler.h"
typedef		MemPooler<CItem>	\
	CItemPool;
#endif
class CItem  : public CCtrl
{
private:
#ifdef __XITEMDROP0908
	float	m_fGroundY;		// 아이템이 생성될당시 그 위치의 Y좌표를 미리 구해놓자.
	D3DXVECTOR3	 m_vDelta;	// 
#endif
	
public:
	CItemBase* m_pItemBase;
	u_long	m_idHolder;
	OBJID	m_idOwn;		// 누가 이아이템을 가질 권리가 있는가.
	DWORD	m_dwDropTime;	// 드랍했을때의 시간.
	BOOL	m_bDropMob;		// 몬스터가 죽어서 드랍한것이냐?.
#ifdef __WORLDSERVER
	BYTE m_pkGroundEventId[16];
	BOOL IsPkLedgerGround() const;
    int64_t m_pkGroundExpiresUnixMs;
    BOOL IsPkLedgerGroundActive() const;
    BOOL SetPkLedgerGroundEvent(const BYTE* eventId,int64_t expiresUnixMs);
#endif
#if !defined(__NPP_050308)						
	OBJID	m_idFrom;		// 누가 떨어트린건가.
#endif

public:
	CItem();
	virtual ~CItem();

	void SetOwner( OBJID id );
	DWORD GetItemType() const { return m_pItemBase->m_dwItemType; }
	void SetItemBase( CItemBase* pItemBase ) { m_pItemBase = pItemBase; }

	CItemBase* GetItemBase() const { return m_pItemBase; }
	ItemProp* GetProp()
    {
#ifdef __WORLDSERVER
        if(IsPkLedgerGround()&&m_pItemBase)return m_pItemBase->GetProp();
#endif
        return prj.GetItemProp(GetIndex());
    }
	
	virtual void Serialize( CAr & ar );
	virtual void Process( FLOAT fElapsedTime );
	virtual void Render( LPDIRECT3DDEVICE9 pd3dDevice );
	virtual void RenderName( LPDIRECT3DDEVICE9 pd3dDevice, CD3DFont* pFont, DWORD dwColor = 0xffffffff );
	virtual BOOL Read( CFileIO* pFile );
	virtual BOOL Write( CFileIO* pFile );
		
#ifdef __XITEMDROP0908
	void SetDelta( float fGroundY, D3DXVECTOR3 &vDelta );
#endif

#ifdef __BEAST
	CRespawnInfo m_respawnInfo;
	BOOL IsRespawn() { return m_respawnInfo.m_dwIndex ? TRUE : FALSE; }
#endif

public:
#ifndef __BEAST
	static	CItemPool*		m_pPool;
	void*	operator new( size_t nSize )	{	return CItem::m_pPool->Alloc();	}
	void*	operator new( size_t nSize, LPCSTR lpszFileName, int nLine )	{	return CItem::m_pPool->Alloc();	}
	void	operator delete( void* lpMem )	{	CItem::m_pPool->Free( (CItem*)lpMem );	}
	void	operator delete( void* lpMem, LPCSTR lpszFileName, int nLine )	{	CItem::m_pPool->Free( (CItem*)lpMem );	}
#endif
};

#endif // !defined(AFX_ITEM_H__80E88B36_BD6B_449B_BE76_34F2B5B77552__INCLUDED_)
