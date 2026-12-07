#ifndef __OBJ_H__
#define __OBJ_H__

#pragma once

#include <d3dx9math.h>
#include "Define.h"
#include "Data.h"
#include "Ar.h"

#ifdef __SSKILLINFLUENCE
#include "SkillInfluence.h"
#endif // __SSKILLINFLUENCE

#ifdef __CHINA
 #if defined(__DBSERVER) || defined(__AEONCRM) || defined(__VPW)
  #include "..\DatabaseServerC\Project.h"
  extern	CProject	prj;
 #endif	//__DBSERVER || __AEONCRM || __VPW
#else
 #if defined(__DBSERVER) || defined(__AEONCRM) || defined(__VPW)
  #include "..\DatabaseServer\Project.h"
  extern	CProject	prj;
 #endif	//__DBSERVER || __AEONCRM || __VPW
#endif

#include "UserTaskBar.h"

#if defined(__DBSERVER) || defined(__AEONCRM)
#include "dbmanager.h"
#endif	//

#include "messenger.h"

typedef		\
DWORD	OBJID;

#define ITYPE_ITEM      0
#define ITYPE_CARD      1
#define ITYPE_CUBE      2 

#ifdef __INVENTORY_88_SLOTS
#define MAX_INVENTORY 88
#else
#define MAX_INVENTORY 42
#endif

enum {
	METHOD_NONE, METHOD_EXCLUDE_ITEM
};

#ifdef __11_MONTH_JOB_PRO
#define MAX_SKILL_JOB	( MAX_JOB_SKILL + MAX_EXPERT_SKILL + MAX_PRO_SKILL )
#else
#define MAX_SKILL_JOB	( MAX_JOB_SKILL + MAX_EXPERT_SKILL )
#endif

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

class CObj
{
public:
	DWORD	m_dwType;
	DWORD	m_dwIndex;
	D3DXVECTOR3		m_vScale;
	DWORD	m_dwMotion;
	D3DXVECTOR3		m_vPos;
	D3DXVECTOR3		m_vAxis;
	FLOAT	m_fAngle;

public:
//	Constructions
	CObj();
	virtual	~CObj()		{}
//	Operations
	virtual	void	Serialize( CAr & ar );
public:
static int	m_nMethod;
static int	GetMethod( void )	{	return m_nMethod;	}
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

class CCtrl : public CObj
{
public:
	OBJID	m_objid;

public:
//	Constructions
	CCtrl();
	virtual	~CCtrl()	{}
//	Operations
	void	SetId( OBJID objid )	{	m_objid		= objid;	}
	OBJID	GetId( void )	{	return m_objid;	}
	virtual	void	Serialize( CAr & ar );
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

class CItemBase
{
public:
	OBJID       m_dwObjId ;
	DWORD		m_dwItemId;
	DWORD	m_dwObjIndex;
	int		m_nTrade;
	TCHAR       m_szItemText[ 32 ];
	DWORD       m_dwItemType;
	BOOL        m_bEquip;
	DWORD	m_dwSerialNumber;

//	Constructions
	CItemBase();
	virtual ~CItemBase()	{}
//	Operations
	BOOL	IsEmpty( void )	{	return m_dwItemId ? FALSE : TRUE;	}
	void	Empty()
	{
//		memset( m_szItemText, 0, sizeof(m_szItemText) );
		memset( m_szItemText, 0, sizeof(TCHAR) );
		m_dwItemType = 0;
		m_dwItemId = 0;
//		m_dwObjId = NULL_ID;
//		m_dwObjIndex	= NULL_ID;
		m_nTrade	= 0;
		m_bEquip	= FALSE;
	}
	virtual	CItemBase&	operator = ( CItemBase & ib );
	virtual void	Serialize( CAr & ar );

};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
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
	int		m_nAbilityOption;
public:
	int		m_nIndexRespawn;
	DWORD	m_dwCreateId;
	short	m_nItemNum; 
	char	m_nItemColor;
	short	m_nAddItem;
	BYTE	m_nRepairNumber;
	short	m_nNaturalEnemy;
	int		m_nHitPoint;
	short	m_nMaxHitPoint;
	short	m_nItemTime;
	TCHAR	m_szField[ 32 ];
	DWORD	m_dwItemReserve1;
	DWORD	m_dwItemReserve2;
	short	m_nInfctCnt;	//if 0, not infected
	short	m_nPoisonCnt;	//if 0, not poisoned
	short	m_nNaturalEnemyCnt;
	int		m_nMaterial;
	BYTE	m_bStolenGoods;
	UINT	m_nKeyId;
#ifdef __NEWGUILD
	DWORD	m_idGuild;
#endif
	
#ifdef __UPGRADEBASE
	BYTE	m_bItemResist;	// ��� �Ӽ� �ΰ�?
	int		m_nResistAbilityOption ;	// �Ӽ� �߰� �ɷ�ġ ���� �ɼ�
#endif // __UPGRADEBASE
	
#ifdef __S1201_NEW_SM_CODE
	int		m_nResistSMItemId;
#endif // __S1201_NEW_SM_CODE

#ifdef __PIERCING_SM_TIME
	PIERCINGINFO	m_piercingInfo;
	BOOL	m_bCharged;
#endif	// __PIERCING_SM_TIME
public:
//	Constructions
	CItemElem();
	virtual	~CItemElem()	{}
//	Operations
	int GetOption( void )
	{
		return m_nAbilityOption;
	}
	void SetOption( int nOption ) { m_nAbilityOption = nOption; }
//	ItemProp* GetProp( void )	{	return prj.GetItemProp( m_dwItemId );	}
	virtual	CItemElem&	operator = ( CItemElem & ie );
	virtual	void	Serialize( CAr & ar );
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

class CCardElem : public CItemBase
{
public:
	TCHAR	m_szName[MAX_PLAYER];
	DWORD	m_dwSex;
	DWORD	m_dwHairMesh;
	DWORD	m_dwSkinSet;
	DWORD	m_adwEquipment[ MAX_HUMAN_PARTS ];
	DWORD	m_dwUserId;
	DWORD	m_dwCardKeyId;
	DWORD	m_dwWorldId;
	D3DXVECTOR3		m_vTeleportPos;
//	Constructions
	CCardElem();
	virtual	~CCardElem()	{}
//	Operations
//	ItemProp* GetProp( void )	{	return prj.GetItemProp( m_dwItemId );	}
	virtual	void	Serialize( CAr & ar );
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
typedef	struct	tagSKILL
{
	DWORD	dwSkill;
	DWORD	dwExp;
	DWORD	dwLevel;
	BOOL	bStop;
	void Init()	{};
}
SKILL, *LPSKILL;

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

class CCubeElem : public CItemBase
{
public:
	SKILL	m_Skill;
//	Constructions
	CCubeElem();
	virtual	~CCubeElem()	{}
//	Operations
//	ItemProp* GetProp( void )	{	return prj.GetSkillProp( m_dwItemId );	}
	virtual	void	Serialize( CAr & ar );
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

template <class T> class CItemContainer  
{
public:
	DWORD	m_dwItemType;
	LPDWORD	m_apIndex;
	DWORD	m_dwIndexNum;
	T*	m_apItem;
	DWORD	m_dwItemMax;

public:
//	Constructions
	CItemContainer();
//	CItemContainer( DWORD dwItemType, DWORD dwItemMax, DWORD dwExtra = 0xffffffff );
	virtual	~CItemContainer();
//	Operations
	void Clear();
	void	SetItemContainer( DWORD dwItemType, DWORD dwItemMax, DWORD dwExtra = 0xffffffff );
//	T*	Add( DWORD dwItemId );

#ifdef __ITEMNUM1025
	BOOL	Add( DWORD dwItemId, short nNum, int nOption, DWORD dwSerialNumber, int nItemResist = 0, int nResistAbilityOption = 0, BYTE* pnId = NULL, short* pnNum = NULL, BYTE* pnCount = NULL, int nCharged = 0 );
	BOOL	IsFull( ItemProp* pItemProp, short nNum );
#else	// __ITEMNUM1025
	BOOL	Add( DWORD dwItemId, BYTE nNum, int nOption, DWORD dwSerialNumber, int nItemResist = 0, int nResistAbilityOption = 0, BYTE* pnId = NULL, BYTE* pnNum = NULL, BYTE* pnCount = NULL );
	BOOL	IsFull( ItemProp* pItemProp, BYTE nNum );
#endif	// __ITEMNUM1025
	T*	GetAt( DWORD dwIndex );
	T*	GetAtId( OBJID dwObjId );
	T*	GetItem( ItemProp * pItemProp, int nAbilityOption );
	T*  GetItem( ItemProp * pItemProp, int nAbilityOption, int nItemResist, int nResistAbilityOption );
	BOOL IsEquip( DWORD dwObjId );
	void RemoveAt( DWORD dwIndex );

	T*	GetEquip( DWORD dwIndex );
	BOOL	UnEquip( DWORD dwIndex );
	void	DoEquip( DWORD dwSrcIndex, DWORD dwDstIndex );
	void	Copy( CItemContainer<T> & rItemContainer );
	void	Serialize( CAr & ar );
};

template <class T> CItemContainer<T>::CItemContainer()
{
	m_dwItemType	= 0;
	m_apItem = NULL;
	m_apIndex = NULL;
}
/*
template <class T> CItemContainer<T>::CItemContainer( DWORD dwItemType, DWORD dwItemMax, DWORD dwExtra )
{
	m_dwItemType = 0;
	m_apItem = NULL;
	m_apIndex = NULL;
	SetItemContainer( dwItemType, dwItemMax, dwExtra );
}
*/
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
//			m_apItem[i].m_dwObjIndex	= NULL_ID:
			m_apIndex[ i ] = NULL_ID;
		}
	}
}

template <class T> void CItemContainer<T>::SetItemContainer( DWORD dwItemType, DWORD dwItemMax, DWORD dwExtra )
{
	m_dwItemType	= dwItemType;
	m_dwIndexNum	= dwItemMax;
	m_dwItemMax		= dwItemMax;
	if( dwExtra != 0xffffffff )
		m_dwItemMax		+= dwExtra;

	SAFE_DELETE_ARRAY(m_apItem);
	SAFE_DELETE_ARRAY(m_apIndex);

	m_apItem	= new T[ m_dwItemMax ];
	m_apIndex	= new DWORD[ m_dwItemMax ];
	for( u_long i = 0; i < m_dwItemMax; i++ )
	{
		m_apItem[i].m_dwObjId = i;
		if( i < m_dwIndexNum )
		{
			m_apItem[i].m_dwObjIndex	= i;
			m_apIndex[i]	= i;
		}
		else 
			m_apIndex[i]	= NULL_ID;
	}
}

#ifdef __S1004_ADDITEM
#ifdef __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::Add( DWORD dwItemId, short nNum, int nOption, DWORD dwSerialNumber, int nItemResist, int nResistAbilityOption, BYTE* pnId, short* pnNum, BYTE* pnCount, int nCharged )
#else	// __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::Add( DWORD dwItemId, BYTE nNum, int nOption, DWORD dwSerialNumber, int nItemResist, int nResistAbilityOption, BYTE* pnId, BYTE* pnNum, BYTE* pnCount )
#endif	// __ITEMNUM1025
{
#if defined(__DBSERVER) || defined(__AEONCRM)
	if( pnId )
		*pnCount	= 0;
	ItemProp* pItemProp		= prj.GetItemProp( dwItemId );
	ASSERT( pItemProp );
	BOOL bPackItem = TRUE;
	int nId;

	if( m_dwItemType == ITYPE_ITEM )
	{
#ifdef __ITEMNUM1025
		short nNumtmp	= nNum;
#else	// __ITEMNUM1025
		BYTE nNumtmp	= nNum;
#endif	// __ITEMNUM1025
		if( IsFull( pItemProp, nNum ) )
			return FALSE;

		if( pItemProp->dwPackMax == 1 )
			bPackItem = FALSE;

		CItemElem* pElemtmp;
		if( bPackItem )
		{
			int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )	// �������� ������ ��ġ��
			{
				nId	= m_apIndex[i];
				pElemtmp	= (CItemElem*)&m_apItem[nId];
					
#ifdef __ITEMNUM1025
				if( pElemtmp->IsEmpty() == FALSE && pElemtmp->m_dwItemId == dwItemId && pElemtmp->m_nItemNum < (short)pItemProp->dwPackMax )
				{
					if( pElemtmp->m_nItemNum + nNumtmp > (short)pItemProp->dwPackMax )
					{
						nNumtmp	-= ( (short)pItemProp->dwPackMax - pElemtmp->m_nItemNum );
						pElemtmp->m_nItemNum	= (short)pItemProp->dwPackMax;
#else	// __ITEMNUM1025
				if( pElemtmp->IsEmpty() == FALSE && pElemtmp->m_dwItemId == dwItemId && pElemtmp->m_nItemNum < pItemProp->dwPackMax )
				{
					if( pElemtmp->m_nItemNum + nNumtmp > pItemProp->dwPackMax )
					{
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
						nNumtmp = 0;
						break;
					}
				}
			}
		}

		if( nNumtmp > 0 )
		{
			int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
			{
				nId	= m_apIndex[i];
				pElemtmp	= (CItemElem*)&m_apItem[nId];
				if( pElemtmp->IsEmpty() )
				{
					pElemtmp->m_dwItemId	= dwItemId;
					pElemtmp->m_dwObjId		= nId;
					pElemtmp->m_dwObjIndex	= i;
					pElemtmp->m_dwItemType	= m_dwItemType;
#ifdef __J0326
					ItemProp* pItemProp		= prj.GetItemProp( dwItemId );
					if( pItemProp )
						pElemtmp->m_nHitPoint	= pItemProp->dwEndurance;
#endif	// __J0326
					pElemtmp->SetOption( nOption );
					pElemtmp->m_dwSerialNumber	= dwSerialNumber;
#ifdef __UPGRADEBASE
					pElemtmp->m_bItemResist = nItemResist;
					pElemtmp->m_nResistAbilityOption = nResistAbilityOption;
#endif	// __UPGRADEBASE
#ifdef __PIERCING_SM_TIME
					pElemtmp->m_bCharged = nCharged;
#endif // __PIERCING_SM_TIME
					//				_tcscpy( pElemtmp->m_szItemText, pItemProp->szName );
					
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
							pnNum[*pnCount]	= pElemtmp->m_nItemNum;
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
			if( m_apItem[nId].IsEmpty() )
			{
				m_apItem[nId].m_dwItemId	= dwItemId;
				m_apItem[nId].m_dwObjId		= nId;
				m_apItem[nId].m_dwObjIndex	= i;
				m_apItem[nId].m_dwItemType	= m_dwItemType;
				m_apItem[nId].m_dwSerialNumber	= dwSerialNumber;
//				_tcscpy( m_apItem[nId].m_szItemText, pItemProp->szName );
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
#endif	// __DBSERVER
	return FALSE;
}
#else // __S1004_ADDITEM
#ifdef __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::Add( DWORD dwItemId, short nNum, int nOption, DWORD dwSerialNumber, int nItemResist, int nResistAbilityOption, BYTE* pnId, short* pnNum, BYTE* pnCount )
#else	// __ITEMNUM1025
template <class T> BOOL CItemContainer<T>::Add( DWORD dwItemId, BYTE nNum, int nOption, DWORD dwSerialNumber, int nItemResist, int nResistAbilityOption, BYTE* pnId, BYTE* pnNum, BYTE* pnCount )
#endif	// __ITEMNUM1025
{
#if defined(__DBSERVER) || defined(__AEONCRM)
	if( pnId )
		*pnCount	= 0;
	ItemProp* pItemProp		= prj.GetItemProp( dwItemId );
	ASSERT( pItemProp );
	int nId;

	if( m_dwItemType == ITYPE_ITEM )
	{
#ifdef __ITEMNUM1025
		short nNumtmp	= nNum;
#else	// __ITEMNUM1025
		BYTE nNumtmp	= nNum;
#endif	// __ITEMNUM1025
		if( IsFull( pItemProp, nNum ) )
			return FALSE;

		CItemElem* pElemtmp;
		int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
		{
			nId	= m_apIndex[i];
			pElemtmp	= (CItemElem*)&m_apItem[nId];
			if( pElemtmp->IsEmpty() )
			{
				pElemtmp->m_dwItemId	= dwItemId;
				pElemtmp->m_dwObjId		= nId;
				pElemtmp->m_dwObjIndex	= i;
				pElemtmp->m_dwItemType	= m_dwItemType;
#ifdef __J0326
				ItemProp* pItemProp		= prj.GetItemProp( dwItemId );
				if( pItemProp )
					pElemtmp->m_nHitPoint	= pItemProp->dwEndurance;
#endif	// __J0326
				pElemtmp->SetOption( nOption );
				pElemtmp->m_dwSerialNumber	= dwSerialNumber;
#ifdef __UPGRADEBASE
				pElemtmp->m_bItemResist = nItemResist;
				pElemtmp->m_nResistAbilityOption = nResistAbilityOption;
#endif	// __UPGRADEBASE
//				_tcscpy( pElemtmp->m_szItemText, pItemProp->szName );
			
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
						pnNum[*pnCount]	= pElemtmp->m_nItemNum;
						( *pnCount )++;
					}
					break;
				}
			}
			else if( pElemtmp->m_dwItemId == dwItemId )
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
						pnNum[*pnCount]	= pElemtmp->m_nItemNum;
						( *pnCount )++;
					}
					break;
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
			if( m_apItem[nId].IsEmpty() )
			{
				m_apItem[nId].m_dwItemId	= dwItemId;
				m_apItem[nId].m_dwObjId		= nId;
				m_apItem[nId].m_dwObjIndex	= i;
				m_apItem[nId].m_dwItemType	= m_dwItemType;
				m_apItem[nId].m_dwSerialNumber	= dwSerialNumber;
//				_tcscpy( m_apItem[nId].m_szItemText, pItemProp->szName );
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
#endif	// __DBSERVER
	return FALSE;
}
#endif // __S1004_ADDITEM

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
			pElemtmp	= (CItemElem*)&m_apItem[nId];
			if( pElemtmp->IsEmpty() )
			{
#ifdef __ITEMNUM1025
				if( nNumtmp > (short)pItemProp->dwPackMax )
					nNumtmp	-= (short)pItemProp->dwPackMax;
#else	// __ITEMNUM1025
				if( nNumtmp > pItemProp->dwPackMax )
					nNumtmp	-= pItemProp->dwPackMax;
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
			if( m_apItem[m_apIndex[i]].IsEmpty() )
				return FALSE;
		}
	}
	return TRUE;
}

template <class T> T* CItemContainer<T>::GetAt( DWORD dwIndex )
{
	DWORD dwIdx		= m_apIndex[dwIndex];
	if( dwIdx == NULL_ID )
		return NULL;
	T* pItemElem	= &m_apItem[dwIdx];
	if( pItemElem->IsEmpty() ) 
		return NULL;
	return pItemElem;
}

template <class T> T* CItemContainer<T>::GetAtId( OBJID dwObjId )
{
	if( dwObjId >= m_dwItemMax )	return NULL;
	T* pItemElem	= &m_apItem[dwObjId];
	if( pItemElem->IsEmpty() )
		return NULL;
	return pItemElem;
}

template <class T> T* CItemContainer<T>::GetItem( ItemProp * pItemProp, int nAbilityOption )
{
	int nId;
	int i = 0;
for( i = 0 ; i < m_dwItemMax ; i++ )
	{
		nId		= m_apIndex[i];
		if( m_apItem[nId].IsEmpty() == FALSE )
		{
			T* pItemElem = &m_apItem[nId];
			if( pItemElem->m_dwItemId == pItemProp->dwID && pItemElem->GetOption() == nAbilityOption )
			{
				return pItemElem;
			}
		}
	}
	return NULL;
}

template <class T> T* CItemContainer<T>::GetItem( ItemProp * pItemProp, int nAbilityOption, int nItemResist, int nResistAbilityOption )
{
	int nId;
	int i = 0;
for( i = 0 ; i < m_dwItemMax ; i++ )
	{
		nId		= m_apIndex[i];
		if( m_apItem[nId].IsEmpty() == FALSE )
		{
			T* pItemElem = &m_apItem[nId];
			if( pItemElem->m_dwItemId == pItemProp->dwID && pItemElem->GetOption() == nAbilityOption && pItemElem->m_bItemResist == nItemResist && pItemElem->m_nResistAbilityOption == nResistAbilityOption )
			{
				return pItemElem;
			}
		}
	}
	return NULL;
}

template <class T> BOOL CItemContainer<T>::IsEquip( DWORD dwObjId )
{
	if( m_apItem[ dwObjId ].m_dwObjIndex >= m_dwIndexNum )
		return TRUE;
	return FALSE;
}
template <class T> void CItemContainer<T>::RemoveAt( DWORD dwIndex )
{
	m_apItem[ m_apIndex[ dwIndex ] ].Empty();
	if( dwIndex >= m_dwIndexNum )
	{
		m_apItem[ m_apIndex[ dwIndex ] ].m_dwObjIndex = NULL_ID;
		m_apIndex[ dwIndex ] = NULL_ID;
	}
	//int i = 0;
//for( i = dwIndex; i < m_dwIndexNum - 1; i++ )
	//	m_apIndex[ i ] = m_apIndex[ i + 1 ];
	//m_dwIndexNum--;
}

template <class T> T* CItemContainer<T>::GetEquip( DWORD dwIndex )
{
	return GetAt( m_dwIndexNum + dwIndex );
}

template <class T> BOOL CItemContainer<T>::UnEquip( DWORD dwIndex )
{ 
	dwIndex		+= m_dwIndexNum;
	if( dwIndex >= m_dwItemMax )
		return FALSE;

	DWORD dwId	= m_apIndex[dwIndex];

	if( dwId >= m_dwItemMax )
		return FALSE;

	int i = 0;
for( i = 0; i < m_dwIndexNum; i++ )
	{
		if( m_apIndex[i] >= m_dwItemMax )
			continue;

		if( m_apItem[m_apIndex[i]].IsEmpty() )
		{
			m_apItem[m_apIndex[i]].m_dwObjIndex		= NULL_ID;
			m_apIndex[dwIndex]	= NULL_ID;
			m_apItem[dwId].m_dwObjIndex		= i;
			m_apIndex[i]	= dwId;
			return TRUE;
		}
	}
	return FALSE;
}

template <class T> void CItemContainer<T>::DoEquip( DWORD dwSrcIndex, DWORD dwDstIndex )
{
	dwDstIndex	+= m_dwIndexNum;
	int i = 0;
for( i = 0; i < m_dwItemMax; i++ )
	{
		if( m_apItem[i].IsEmpty() && m_apItem[i].m_dwObjIndex == NULL_ID )
		{
			m_apIndex[dwDstIndex]	= m_apIndex[dwSrcIndex];
			m_apIndex[dwSrcIndex]	= i;
			m_apItem[m_apIndex[dwSrcIndex]].m_dwObjIndex	= dwSrcIndex;
			m_apItem[m_apIndex[dwDstIndex]].m_dwObjIndex	= dwDstIndex;
			return;
		}
	}
}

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
        CItemContainer<T> pending;
        pending.SetItemContainer(m_dwItemType,m_dwIndexNum,m_dwItemMax-m_dwIndexNum);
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
            m_apItem[i].m_dwObjId = pending.m_apItem[i].m_dwObjId;
            // Copy() is also used for item moves and deliberately omits
            // trade reservation state. A wire load must instead replace the
            // serialized field, including clearing an old stale reservation.
            m_apItem[i].m_nTrade = pending.m_apItem[i].IsEmpty()?0:pending.m_apItem[i].m_nTrade;
        }
    }
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

class CItem : public CCtrl
{
public:
	CItemBase* m_pItemBase;

//	Constructions
	CItem();
	virtual ~CItem();
//	Operations
	virtual void	Serialize( CAr & ar );
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

class CAction
{
public:
	DWORD	m_dwState;
	DWORD	m_dwStateFlag;

public:
	CAction()
		{
			m_dwState	= 0;
			m_dwStateFlag		= 0;
		}
	void	ClearStateFlag() { m_dwStateFlag = 0; }
	void	AddStateFlag( DWORD dwStateFlag ) { m_dwStateFlag |= dwStateFlag; }
	DWORD	GetStateFlag() { return m_dwStateFlag; }
	virtual	~CAction()	{}
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
class CMover;
class CActionMover : public CAction
{
public:
	CActionMover()	{}
	CActionMover( CMover* pMover )	{}
	virtual	~CActionMover()	{}
	DWORD	GetState( void )	{	return m_dwState;	}
	void	__ForceSetState( DWORD dwState )	{	m_dwState	= dwState;	}
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
typedef struct tagQuest
{
	BYTE		m_nState;
	WORD		m_wTime;
	WORD		m_wId;
	// �߰� 
#ifdef __V050322_CACHEQUEST
	BYTE		m_nKillNPCNum[ 2 ];
	BYTE		m_bPatrol   : 1;
	BYTE		m_bReserve2 : 1;
	BYTE		m_bReserve3 : 1;
	BYTE		m_bReserve4 : 1;
	BYTE		m_bReserve5 : 1;
	BYTE		m_bReserve6 : 1;
	BYTE		m_bReserve7 : 1;
	BYTE		m_bReserve8 : 1;
#endif 
} QUEST,* LPQUEST;

//#ifdef __DBSERVER
#if defined(__DBSERVER) || defined(__AEONCRM)
//typedef	CMemPool<CMover>	CMoverPool;
typedef		MemPooler<CMover>	CMoverPool;
#endif	// __DBSERVER
class CMover: public CCtrl
{
private:
	DWORD	m_dwGold;

public:
	TCHAR	m_szName[32];
	TCHAR	m_szCharacterKey[ 32 ];
	BOOL	m_bPlayer;
	u_long	m_idPlayer;
	LONG	m_nHitPoint;
	LONG	m_nManaPoint;
	LONG	m_nFatiguePoint;

	DWORD	m_dwSkinSet;
	DWORD	m_dwHairMesh;
	DWORD	m_dwHairColor;
	DWORD	m_dwHeadMesh;
	LONG	m_nFlightLv, m_nFxp, m_nTxp;
	BYTE	m_bySex;
	DWORD	m_dwRideItemIdx;
	DWORD	m_dwBelligerence;
	int		m_nFuel;
#ifdef __XACCFUEL0708
	DWORD	m_tmAccFuel;
#endif
#ifdef __XOPT0617
	int		m_nWeaponOption;
#else
	int		m_anEquipOption[ MAX_HUMAN_PARTS ];
#endif
#ifdef __NEWGUILD
	int		m_idGuildCloak;
#endif

#ifdef __11_MONTH_JOB_PRO
	DWORD	m_dwSkillPoint;
#endif // __11_MONTH_JOB_PRO
	
#ifdef __DBSERVER
	DWORD	m_dwFlyTime;
#endif // __DBSERVER


	LONG	m_nJob;
	CActionMover*  m_pActMover; 
	CItemContainer< CItemElem  > m_Inventory ;
#ifndef __OPTIMIZEMOVERITEM1203
	CItemContainer< CCardElem  > m_Card;
	CItemContainer< CCubeElem > m_Cube; 
#endif	// __OPTIMIZEMOVERITEM1203

#ifdef __SSVRBANK
	BYTE	m_nSlot;
	u_long	m_idPlayerBank[3];
	CItemContainer< CItemElem  >  m_Bank[ 3 ] ;
	DWORD	m_dwGoldBank[ 3 ];
#else // __SSVRBANK
	CItemContainer< CItemElem  >  m_Bank ;
	DWORD	m_dwGoldBank;
#endif // __SSVRBANK
	
#ifdef __SM_CODE_0729
	LONG	m_nPlusMaxHitPoint;
	DWORD	m_dwSMTime[SM_MAX];
#ifdef __S1201_NEW_SM_CODE
	BYTE	m_nAttackResistLeft;
	BYTE	m_nAttackResistRight;
	BYTE	m_nDefenseResist;
#endif // __S1201_NEW_SM_CODE
#endif // __SM_CODE_0729

#ifdef __SSKILLINFLUENCE
	CSkillInfluence m_SkillState;				// ���Ӽ��� ���� ��ų�� ���� ó��(��:�����ؼ� ??�ʵ��� ���� �� ����)
#endif // __SSKILLINFLUENCE

	char	m_szBankPass[5];

	DWORD	m_adwEquipment[ MAX_HUMAN_PARTS ];
	
	LONG	m_nStr,	m_nSta,	m_nDex,	m_nInt;
	LONG	m_nLevel, m_nDeathLevel;

	EXPINTEGER	m_nExp1, m_nExp2, m_nDeathExp;

	SKILL	m_aJobSkill[ MAX_SKILL_JOB ];
	SKILL	m_aLicenseSkill[ MAX_SKILL_JOB ];
	DWORD	m_aJobLv[MAX_JOB];
	DWORD	m_dwExpertLv;

	OBJID	m_idMarkingWorld;
	D3DXVECTOR3 m_vMarkingPos;

	long	m_nRemainGP;
	long	m_nRemainLP;

	DWORD	m_dwAuthorization;
	DWORD	m_dwMode;
#ifdef __S0504_FLY
	DWORD	m_dwStateMode;
	OBJID	m_dwUseItemId;					// ���� ���� �ð�
#endif // __S0504_FLY

#ifdef __V050322_CACHEQUEST
	LPQUEST	m_aQuest;
	LPWORD  m_aCompleteQuest; 
	BYTE	m_nQuestSize;
	BYTE	m_nCompleteQuestSize;
#else // __V050322_CACHEQUEST
//{{AFX
#ifdef __NEWQUEST
	QUEST	m_aQuest[MAX_QUEST];
#else	// __NEWQUEST
	BYTE	m_lpQuestCntArray[MAX_QUEST];
#endif	// __NEWQUEST
	BYTE	m_nQuestSize;
//}}AFX
#endif
	CUserTaskBar m_UserTaskBar;
	u_long	m_idparty;

	BOOL	m_bActiveAttack;

#ifdef __NEWGUILD
	u_long	m_idGuild;
#ifdef __GUILDWAR
	u_long	m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

	CMessenger m_Messenger;

	int		m_nNumKill;
	int		m_nSlaughter;
	int		m_nFame;
	u_long	m_idMurderer;

	int		m_nDuel;			// ������ΰ�.( 0:���� 1:���ε���� 2:��Ƽ�����.
	OBJID	m_idDuelOther;		// ��� ����� ���̵�
	u_long	m_idDuelParty;		// ��Ƽ������̸� ���� ��Ƽ�� id
#ifdef __XFLYAI0524
	int		m_nMovePattern;
	int		m_nMoveEvent;
	int		m_nMoveEventCnt;
#endif

#ifdef __PERIODIC_0513
	DWORD	m_dwPeriodicTick;
#endif	// __PERIODIC_0513

#ifdef __DBSERVER
#ifdef __ADDNEWGUILD
	char	m_tGuildMember[15];
#endif // __ADDNEWGUILD
#endif // __DBSERVER

#ifdef __MEM_RELEASE1209
private:
	DWORD	m_dwAccess;
public:
	void	Access( void )	{	m_dwAccess	= GetTickCount();	}
	BOOL	IsReleasable( DWORD dwTickCount )	{	return( m_dwAccess + MIN( 120 ) < dwTickCount );	}
#endif	// __MEM_RELEASE1209
		

//#ifdef __DBSERVER
#if defined(__DBSERVER) || defined(__AEONCRM)
	DWORD	m_dwWorldID;
	CMclCritSec	m_AccessLock;
	void	Lock( void )	{	m_AccessLock.Enter();	}
	void	Unlock( void )	{	m_AccessLock.Leave();	}
#endif	// __DBSERVER

public:
//	Constructions
	CMover();
	virtual	~CMover();
//	Operations
	void	InitProp( void );
#ifdef __CONV_SKILL_11_MONTH_JOB1
	int		InitSkillExp( void );
#endif // __CONV_SKILL_11_MONTH_JOB1
//#ifdef __DBSERVER
#if defined(__DBSERVER) || defined(__AEONCRM)
	MoverProp*	GetProp( void )		{	return( prj.GetMoverProp( m_dwIndex ) );	}
#endif	// __DBSERVER
	BOOL	AddItem( DWORD dwItemType, DWORD dwId, DWORD dwNum, int nOption, DWORD dwSerialNumber, int nItemResist = 0, int nResistAbilityOption = 0, int nCharged = 0 );

#ifdef __SSVRBANK
	BOOL	AddItemBank( int nSlot, DWORD dwId, DWORD dwNum, int nOption, DWORD dwSerialNumber );
#else // __SSVRBANK
	BOOL	AddItemBank( DWORD dwId, DWORD dwNum, int nOption, DWORD dwSerialNumber );
#endif // __SSVRBANK
	virtual void	Serialize( CAr & ar );
//	Attributes
	int		GetMaxHitPoint( void )	{	return( ( m_nLevel * 16 ) + ( m_nSta * 6 ) + ( m_nStr  * 3 ) );		}
	int		GetMaxManaPoint( void )		{	return( ( m_nLevel + m_nInt ) * 2 + 20 );		}
	int		GetMaxFatiguePoint( void )		{	return(int)( ( m_nLevel * 2 ) + ( m_nSta * m_nLevel / 40 ) + ( ( m_nStr + m_nSta + m_nDex ) * 2.5 ) );	}
	BOOL	IsAbnormalPlayerData();
	BOOL	NormalizePlayerData();
	void	RemoveItemIK3();

	BYTE	GetSex() { return m_bySex; }
	void	SetSex( BYTE bySex ) { m_bySex = bySex; }
	int		GetGold();
	void	SetGold( int nGold );
	BOOL	AddGold( int nGold, BOOL bSend = TRUE );


#if defined(__DBSERVER) || defined(__AEONCRM)
public:
	static CMoverPool*	m_pPool;
	void*	operator new( size_t nSize )	{	return CMover::m_pPool->Alloc();	}
	void*	operator new( size_t nSize, LPCSTR lpszFileName, int nLine )	{	return CMover::m_pPool->Alloc();	}
	void	operator delete( void* lpMem )	{	CMover::m_pPool->Free( (CMover*)lpMem );	}
	void	operator delete( void* lpMem, LPCSTR lpszFileName, int nLine )	{	CMover::m_pPool->Free( (CMover*)lpMem );	}
#endif	// __DBSERVER
};

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

inline int CMover::GetGold()
{
	ASSERT( m_dwGold <= INT_MAX );
	return m_dwGold;
}

inline void CMover::SetGold( int nGold )
{
	ASSERT( nGold >= 0 );
	m_dwGold = (DWORD)nGold;
}

inline BOOL CMover::AddGold( int nGold, BOOL bSend )
{
	if( nGold == 0 )
		return TRUE;

	int nTotal = GetGold() + nGold;

	if( nGold > 0 )
	{
		if( nTotal < 0 )		// overflow?
			nTotal = INT_MAX;
	}
	else
	{
		if( nTotal < 0 )		// underflow?
			return FALSE;
	}

	SetGold( nTotal );

	if( bSend )
	{
	#ifdef __WORLDSERVER
		g_UserMng.AddSetPointParam( this, DST_GOLD, nTotal );
	#endif	// __WORLDSERVER
	}

	return TRUE;
}

#endif	// __OBJ_H__