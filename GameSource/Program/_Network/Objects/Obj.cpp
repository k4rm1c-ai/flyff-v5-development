#include "stdafx.h"
#include "..\_Network\Objects\Obj.h"
#ifdef __CHINA
 #include "..\DatabaseServerC\Project.h"
#else
 #include "..\DatabaseServer\Project.h"
#endif
extern	CProject	prj;

int		CObj::m_nMethod		= METHOD_NONE;

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CObj::CObj()
{
	m_dwType		=	m_dwIndex	= m_dwMotion	= 0;
	m_vPos	= m_vAxis	= D3DXVECTOR3( 0, 0, 0 );
	m_vScale	= D3DXVECTOR3( 1, 1, 1 );
	m_fAngle	= 0;
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CCtrl::CCtrl()
{
	m_dwType	= OT_CTRL;
	m_objid		= NULL_ID;
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CItemBase::CItemBase()
{
	memset( m_szItemText, 0, sizeof(m_szItemText) );
	m_dwItemType = 0;
	m_dwItemId = 0;
	m_dwObjId = NULL_ID;
	m_dwObjIndex	= NULL_ID;
	m_nTrade = FALSE;
	m_bEquip = FALSE;
	m_dwSerialNumber	= 0;
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CItemElem::CItemElem()
{
	m_nItemNum	= 1;
	memset( m_szField, 0, sizeof(m_szField) );
#ifdef __NEWGUILD
	m_idGuild = 0;
#endif
	m_nAbilityOption	= 0;
	m_nIndexRespawn		= 0;
	m_dwCreateId	= 0;
	m_nItemColor	= 0;
	m_nAddItem	= 0;
	m_nRepairNumber		= 0;
	m_nNaturalEnemy		= 0;
	m_nHitPoint		= 0;
	m_nMaxHitPoint	= 0;
	m_nItemTime		= 0;
	m_dwItemReserve1	= 0;
	m_dwItemReserve2	= 0;
	m_nInfctCnt		= 0;
	m_nPoisonCnt	= 0;
	m_nNaturalEnemyCnt	= 0;
	m_nMaterial		= 0;
	m_bStolenGoods	= 0;
	m_nKeyId	= 0;
	
#ifdef __UPGRADEBASE
    m_bItemResist = SAI79::NO_PROP;
	m_nResistAbilityOption = 0;	
#endif // __UPGRADEBASE
	
#ifdef __S1201_NEW_SM_CODE
	m_nResistSMItemId = 0;
#endif // 

#ifdef __PIERCING_SM_TIME
	memset( &m_piercingInfo, 0, sizeof(m_piercingInfo) );
#endif	// __PIERCING_SM_TIME	

#ifdef __PIERCING_SM_TIME
	m_bCharged	= FALSE;
#endif	// __PIERCING_SM_TIME
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CCardElem::CCardElem()
{
	m_dwSex = SEX_FEMALE;
	m_dwSkinSet = SKINSET_01;
	m_dwHairMesh = HAIRMESH_01;
	ZeroMemory( m_szName, sizeof( m_szName ) );
	memset( m_adwEquipment, 0xff, sizeof(DWORD) * MAX_HUMAN_PARTS );
	m_dwUserId	= 0;
	m_dwCardKeyId	= 0;
	m_dwWorldId		= 0;
	m_vTeleportPos		= D3DXVECTOR3( 0.0f, 0.0f, 0.0f );
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CCubeElem::CCubeElem()
{
	ZeroMemory( &m_Skill, sizeof(SKILL) );
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CItem::CItem()
{
	m_dwType = OT_ITEM;
	m_pItemBase = NULL;
}

CItem::~CItem()
{
	SAFE_DELETE( m_pItemBase );
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
//#ifdef __DBSERVER
#if defined(__DBSERVER) || defined(__AEONCRM)
CMoverPool*	CMover::m_pPool	= new CMoverPool( 1024 );
#endif	// __DBSERVER

CMover::CMover()
{
	m_dwType		= OT_MOVER;
	m_bPlayer	= FALSE;
	m_idPlayer	= (u_long)0xffffffff;
	memset( m_szName, 0, sizeof(m_szName) );
	memset( m_szCharacterKey, 0, sizeof(m_szCharacterKey ) );
	m_nHitPoint		= m_nManaPoint	= m_nFatiguePoint	= 0;
	m_pActMover		= new CActionMover( this );
	m_Inventory.SetItemContainer( ITYPE_ITEM, MAX_INVENTORY, MAX_HUMAN_PARTS );
#ifndef __OPTIMIZEMOVERITEM1203
	m_Card.SetItemContainer( ITYPE_CARD, MAX_INVENTORY );
	m_Cube.SetItemContainer( ITYPE_CUBE, MAX_INVENTORY );
#endif	// __OPTIMIZEMOVERITEM1203

#ifdef __SSVRBANK
	m_nSlot = 0;
	int i = 0;
for( i = 0 ; i < 3 ; ++i )
	{
		m_Bank[i].SetItemContainer( ITYPE_ITEM, MAX_BANK ) ;
		m_dwGoldBank[i] = 0;
		m_idPlayerBank[i] = 0;
	}
#else // __SSVRBANK
	m_Bank.SetItemContainer( ITYPE_ITEM, MAX_BANK ) ;
	m_dwGoldBank = 0;
#endif // __SSVRBANK
	
#ifdef __SM_CODE_0729
	m_nPlusMaxHitPoint = 0;
#ifdef __S1201_NEW_SM_CODE
	m_nAttackResistLeft = (BYTE)0xff;
	m_nAttackResistRight = (BYTE)0xff;
	m_nDefenseResist = (BYTE)0xff;
#endif // __S1201_NEW_SM_CODE
	memset( m_dwSMTime, 0, sizeof( DWORD ) * SM_MAX );
	m_SkillState.Init();
	m_SkillState.SetMover( this );
#endif // __SM_CODE_0729

	memset( m_adwEquipment, 0xff, sizeof( m_adwEquipment ) );
	m_dwSkinSet	= 0;//SKINSET_00;
	m_dwHairMesh	= 0;//HAIRMESH_00;
	m_dwHairColor	= 0xffffffff;
	m_dwHeadMesh	= 0;
	m_nFlightLv		= 0;
	m_nFxp			= 0;
	m_nTxp			= 0;
	m_bySex		= SEX_FEMALE;
	m_dwRideItemIdx		= 0;

  	m_dwGold	= 0;

	m_nJob	= -1;
	
	m_nStr	= m_nSta	= m_nDex	= m_nInt	= 15;
	m_nLevel	= 1;
	m_nExp1	= m_nExp2	= m_nDeathExp	= 0;
	m_nDeathLevel = 0;

	m_idMarkingWorld	= NULL_ID;

	m_dwAuthorization	= AUTH_GENERAL;
	m_dwMode	= 0;
#ifdef __S0504_FLY
	m_dwStateMode = 0;
	m_dwUseItemId = 0;
#endif // __S0504_FLY
	m_nRemainGP	= m_nRemainLP	= 0;
//#define __V050322_CACHEQUEST
#ifdef __V050322_CACHEQUEST
	m_aQuest = new QUEST[ MAX_QUEST ]; 
	m_aCompleteQuest = new WORD[ MAX_COMPLETE_QUEST ];
	m_nQuestSize = 0;
	m_nCompleteQuestSize = 0;
	memset( m_aQuest, 0, sizeof(QUEST) * MAX_QUEST );
	memset( m_aCompleteQuest, 0, sizeof(WORD) * MAX_COMPLETE_QUEST );
#else // __V050322_CACHEQUEST
//{{AFX
#ifdef __NEWQUEST
	memset( m_aQuest, 0, sizeof(QUEST) * MAX_QUEST );
#else	// __NEWQUEST
	memset( m_lpQuestCntArray, 0, sizeof(BYTE) * MAX_QUEST );
#endif	// __NEWQUEST
	m_nQuestSize	= 0;
//}}AFX
#endif //__V050322_CACHEQUEST
	m_idparty = 0;
#ifdef __NEWGUILD
	m_idGuild	= 0;
#ifdef __GUILDWAR
	m_idWar	= 0;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

	m_nNumKill	= 0;
	m_nSlaughter	= 0;
	m_nFame		= 0;
	m_idMurderer	= 0;
#ifdef __DBSERVER
	m_dwWorldID		= WI_WORLD_NONE;
#endif // __DBSERVER
	memset( m_szBankPass, 0, sizeof( m_szBankPass ) );


	m_nDuel	= 0;
	m_idDuelOther	= 0;
	m_idDuelParty	= 0;

	m_nFuel		= -1;

	m_bActiveAttack		= FALSE;

#ifdef __XFLYAI0524
	m_nMovePattern = m_nMoveEvent = m_nMoveEventCnt = 0;
#endif
#ifdef __XACCFUEL0708
	m_tmAccFuel = 0;
#endif
	
#ifdef __DBSERVER
#ifdef __ADDNEWGUILD
	ZeroMemory( m_tGuildMember, sizeof(m_tGuildMember) );
#endif // __ADDNEWGUILD
#endif // __DBSERVER
#ifdef __XOPT0617
	m_nWeaponOption = 0;
#else
 #ifdef __11_MONTH_JOB_PRO
	memset( m_anEquipOption, 0, sizeof(m_anEquipOption) );
 #endif
#endif
#ifdef __11_MONTH_JOB_PRO
	m_dwSkillPoint = 0;
#endif // __11_MONTH_JOB_PRO

#ifdef __MEM_RELEASE1209
	Access();
#endif	// __MEM_RELEASE1209

#ifdef __PERIODIC_0513
	m_dwPeriodicTick	= 0;
#endif	// __PERIODIC_0513
}

CMover::~CMover()
{
	//m_Inventory.Clear();
	SAFE_DELETE( m_pActMover );
	SAFE_DELETE_ARRAY(m_aQuest);
	SAFE_DELETE_ARRAY(m_aCompleteQuest);
}

void CMover::InitProp( void )
{
#ifdef __DBSERVER
	MoverProp* pMvrProp	= GetProp();
	if( pMvrProp )
	{
		if( FALSE == m_bPlayer )
			_tcscpy( m_szName, pMvrProp->szName );

		for( int ii = 0 ; ii < MAX_JOB ; ii++ )
		{
			m_aJobLv[ii] = 1;
		}
		memset( m_aJobSkill, 0, sizeof(SKILL) * ( MAX_SKILL_JOB ) );
		memset( m_aLicenseSkill, 0, sizeof(SKILL) * ( MAX_SKILL_JOB ) );

/*
		m_aJobLv[0]	= 15;
		m_aJobLv[1]	= 15;
		m_aJobLv[2]	= 15;
		m_aJobLv[3]	= 15;
		m_aJobLv[4]	= 15;
*/
		LPSKILL lpSkill;
		int i = 0;
for( i = 0; i < MAX_SKILL_JOB; i++ )
		{
			m_aJobSkill[ i ].dwSkill = NULL_ID;
			m_aJobSkill[ i ].dwLevel = 1;
		}
		if( m_nJob >= 0 && m_nJob < MAX_JOB ) {
			ItemProp** apSkillProp = prj.m_aJobSkill[ m_nJob ];
			DWORD nJobNum = prj.m_aJobSkillNum[m_nJob];
			if(nJobNum>sizeof(prj.m_aJobSkill[0])/sizeof(prj.m_aJobSkill[0][0])) nJobNum=sizeof(prj.m_aJobSkill[0])/sizeof(prj.m_aJobSkill[0][0]);
			if(nJobNum>MAX_SKILL_JOB) nJobNum=MAX_SKILL_JOB;
			for( i = 0; i < nJobNum; i++ )
			{
				ItemProp* pSkillProp = apSkillProp[ i ];
				lpSkill = &m_aJobSkill[ i ];
				if(pSkillProp) lpSkill->dwSkill = pSkillProp->dwID;
			}
		}
		m_nHitPoint		= GetMaxHitPoint();
		m_nManaPoint	= GetMaxManaPoint();
		m_nFatiguePoint	= GetMaxFatiguePoint();
		memset( m_szBankPass, 0, sizeof( m_szBankPass ) );
		m_dwBelligerence	= pMvrProp->dwBelligerence;
	}
#endif	// __DBSERVER
}

BOOL CMover::AddItem( DWORD dwItemType, DWORD dwId, DWORD dwNum, int nOption, DWORD dwSerialNumber, int nItemResist, int nResistAbilityOption, int nCharged )
{
	if( dwSerialNumber == 0 )
		dwSerialNumber = xRand();
	
	if( dwItemType == ITYPE_ITEM )
		return m_Inventory.Add( dwId, dwNum, nOption, dwSerialNumber, nItemResist, nResistAbilityOption, NULL, NULL, NULL, nCharged );
#ifndef __OPTIMIZEMOVERITEM1203
	else if( dwItemType == ITYPE_CARD )
		return m_Card.Add( dwId, dwNum, nOption, dwSerialNumber );
	else if( dwItemType == ITYPE_CUBE )
		return m_Cube.Add( dwId, dwNum, nOption, dwSerialNumber );
#endif	// __OPTIMIZEMOVERITEM1203
	return FALSE;
}

#ifdef __SSVRBANK
BOOL CMover::AddItemBank( int nSlot, DWORD dwId, DWORD dwNum, int nOption, DWORD dwSerialNumber )
{
	if( dwSerialNumber == 0 )
		dwSerialNumber = xRand();
	
	return m_Bank[nSlot].Add( dwId, dwNum, nOption, dwSerialNumber );
}
#else // __SSVRBANK
BOOL CMover::AddItemBank( DWORD dwId, DWORD dwNum, int nOption, DWORD dwSerialNumber )
{
	if( dwSerialNumber == 0 )
		dwSerialNumber = xRand();

	return m_Bank.Add( dwId, dwNum, nOption, dwSerialNumber );
}
#endif // __SSVRBANK

BOOL CMover::IsAbnormalPlayerData()
{
#ifndef __CORESERVER
	DWORD dwId;
	int nMax	= m_Inventory.m_dwItemMax;
	int nNumberofIndex	= m_Inventory.m_dwIndexNum;
	
	int i = 0;
for( i = 0; i < nMax; i++ )
	{
		dwId	= m_Inventory.m_apIndex[i];
		if( dwId != NULL_ID )
		{
			if( m_Inventory.m_apItem[dwId].m_dwObjIndex != i )
				return TRUE;
		}
	}
	
	DWORD dwObjIndex;
	for( i = 0; i < nMax; i++ )
	{
		dwObjIndex	= m_Inventory.m_apItem[i].m_dwObjIndex;
		if( dwObjIndex != NULL_ID )
		{
			if( m_Inventory.m_apIndex[dwObjIndex] != i )
				return TRUE;
		}
		if( FALSE == m_Inventory.m_apItem[i].IsEmpty() )
		{
			ItemProp* pItemProp
				= prj.GetItemProp( m_Inventory.m_apItem[i].m_dwItemId );
			if( !pItemProp	/*It have not property*/
				|| pItemProp->dwItemKind3 == IK3_VIRTUAL/*It is monster's virtual weapon*/ )
				return TRUE;
		}
	}
	
	DWORD adwEquipment[MAX_HUMAN_PARTS];
	memset( adwEquipment, 0xff, sizeof(DWORD) * MAX_HUMAN_PARTS );
	for( i = nNumberofIndex; i < nMax; i++ )
	{
		dwId	= m_Inventory.m_apIndex[i];
		if( dwId != NULL_ID )
			adwEquipment[i - nNumberofIndex]	= dwId;
	}
	for( i = 0; i < MAX_HUMAN_PARTS; i++ )
	{
		if( adwEquipment[i] != m_adwEquipment[i] )
			return TRUE;
	}
#endif // __CORESERVER	
	return FALSE;
}

BOOL CMover::NormalizePlayerData()
{
	int nMax	= m_Inventory.m_dwItemMax;
	int nNumberofIndex	= m_Inventory.m_dwIndexNum;
	DWORD dwId;
	int i = 0;
for( i = 0; i < nMax; i++ )
	{
		dwId	= m_Inventory.m_apIndex[i];
		if( dwId != NULL_ID )
		{
			if( m_Inventory.m_apItem[dwId].m_dwObjIndex != i )
			{
				
				DWORD dwIndex	= NULL_ID;
				int j = 0;
	for( j = 0; j < nMax; j++ )
				{	
					if( m_Inventory.m_apItem[j].m_dwObjIndex == i )
					{
						dwIndex	= j;
						break;
					}
				}
				if( dwIndex != NULL_ID )
				{
					m_Inventory.m_apIndex[i]	= dwIndex;
				}
				else
				{
					if( i >= nNumberofIndex )
					{
						m_Inventory.m_apIndex[i]	= NULL_ID;
					}
					else
					{
						for( j = 0; j < nMax; j++ )
						{
							if( m_Inventory.m_apItem[j].m_dwObjIndex == NULL_ID )
							{
								m_Inventory.m_apItem[j].m_dwObjIndex	= i;
								m_Inventory.m_apIndex[i]	= j;
								break;
							}
						}
						if( j == nMax ) {
							ASSERT( 0 );
							return FALSE;
						}
					}
				}
				
			}
		}
	}
	
	DWORD dwObjIndex;
	for( i = 0; i < nMax; i++ )
	{
		dwObjIndex	= m_Inventory.m_apItem[i].m_dwObjIndex;
		if( dwObjIndex != NULL_ID )
		{
			if( m_Inventory.m_apIndex[dwObjIndex] != i )
				m_Inventory.m_apItem[i].m_dwObjIndex	= NULL_ID;
		}
	}
	
	DWORD adwEquipment[MAX_HUMAN_PARTS];
	memset( adwEquipment, 0xff, sizeof(DWORD) * MAX_HUMAN_PARTS );
	for( i = nNumberofIndex; i < nMax; i++ )
	{
		dwId	= m_Inventory.m_apIndex[i];
		if( dwId != NULL_ID )
			adwEquipment[i - nNumberofIndex]	= dwId;
	}
	for( i = 0; i < MAX_HUMAN_PARTS; i++ )
	{
		if( m_adwEquipment[i] != adwEquipment[i] )
			m_adwEquipment[i]	= adwEquipment[i];			
	}
	return TRUE;
}

#ifdef __S0701
// IK3로 삭제하기 예) IK3_CLOAK
void CMover::RemoveItemIK3()
{
	int	nSize	= m_Inventory.m_dwItemMax;
	CItemElem* pItemElem;
	BOOL bRemove;
	int i = 0;
for( i = 0 ; i < nSize; i++ )
	{
		bRemove = FALSE;
		pItemElem	= m_Inventory.GetAtId( i );
		if( pItemElem )
		{
		 	ItemProp* pItemProp		= prj.GetItemProp( pItemElem->m_dwItemId );	
			if( pItemProp )
			{
				if( pItemProp->dwItemKind3 == IK3_CLOAK )
				{
					if( pItemElem->m_idGuild != 0 )
					{
						if( m_idGuild != pItemElem->m_idGuild )
						{
							bRemove = TRUE;
						}
					}
				}
				else
				if( pItemProp->dwItemKind3 == IK3_DELETE )
				{
					bRemove = TRUE;
				}

				if( bRemove )
				{
					if( m_Inventory.IsEquip( pItemElem->m_dwObjId ) )		
					{
						if( m_Inventory.UnEquip( pItemProp->dwParts ) ) // 장비 해제
						{
							m_adwEquipment[ pItemProp->dwParts ]	= NULL_ID;
							m_Inventory.RemoveAt( pItemElem->m_dwObjIndex );
						}
						else
						{
							WriteLog( "Not UnEquip RemoveItemIK3  : %s, %d, %d", m_szName, pItemElem->m_dwObjId, pItemProp->dwID );
						}
					}
					else
					{
						m_Inventory.RemoveAt( pItemElem->m_dwObjIndex );
					}
				}
			}
			else
			{
				WriteLog( "Not ItemProp RemoveItemIK3  : %s, %d ", m_szName, pItemElem->m_dwObjId );
			}
		}
	}
}
#endif // __S0701

#ifdef __CONV_SKILL_11_MONTH_JOB1
int CMover::InitSkillExp()
{
	int dwSkillPoint = 0;
	int i = 0;
for( i = MAX_JOB_SKILL ; i < MAX_SKILL_JOB ; ++i )
	{
		LPSKILL pSkill = &m_aJobSkill[ i ];
		if( pSkill != NULL )
		{
			if( pSkill->dwSkill != NULL_ID )
			{
				ItemProp* pSkillProp = prj.GetSkillProp( pSkill->dwSkill );
				if( pSkillProp == NULL )
				{
					return 0;	// property not found
				}
				
				int j = 0;
	for( j = 1 ; j < pSkill->dwLevel ; ++j )
				{
					AddSkillProp* pAddSkillProp = prj.GetAddSkillProp( pSkillProp->dwSubDefine, j );
					if( pAddSkillProp == NULL )
					{
						return 0;	// property not found
					}
					if( prj.m_aExpSkill[ j + 1 ] != 0 )
						dwSkillPoint += prj.m_aExpSkill[ j + 1 ] * pAddSkillProp->dwSkillExp;
					else
						dwSkillPoint += pAddSkillProp->dwSkillExp;
				}
				
				AddSkillProp* pAddSkillProp = prj.GetAddSkillProp( pSkillProp->dwSubDefine, pSkill->dwLevel );
				if( pAddSkillProp == NULL )
				{
					return 0;	// property not found
				}
				dwSkillPoint += pSkill->dwExp * pAddSkillProp->dwSkillExp;
				
				pSkill->dwLevel = 1;
				pSkill->dwExp = 0;
			}
		}
	}
	return dwSkillPoint;
}
#endif // __CONV_SKILL_11_MONTH_JOB1

CItemElem& CItemElem::operator =( CItemElem & ie )
{
	CItemBase::operator =( ie );
/*	m_dwItemType	= 0;
	m_dwObjId		= ie.m_dwObjId;
	m_dwItemId	= ie.m_dwItemId;
	m_bEquip	= ie.m_bEquip;
	m_nTrade	= ie.m_nTrade;
	_tcscpy( m_szItemText, ie.m_szItemText );
	m_nItemNum	= ie.m_nItemNum;
	m_nRepairNumber	= ie.m_nRepairNumber;
	m_nHitPoint	= ie.m_nHitPoint;
	m_nMaxHitPoint	= ie.m_nMaxHitPoint;
	m_nMaterial	= ie.m_nMaterial;
	m_bStolenGoods	= ie.m_bStolenGoods;
	m_dwSerialNumber	= ie.m_dwSerialNumber;
	m_nAbilityOption	= ie.m_nAbilityOption;
#ifdef __UPGRADEBASE
	m_bItemResist	= ie.m_bItemResist;
	m_nResistAbilityOption	= ie.m_nResistAbilityOption;
#endif // __UPGRADEBASE
	
	m_idGuild = ie.m_idGuild;
*/
//*
	m_nIndexRespawn	= ie.m_nIndexRespawn;
	m_dwCreateId	= ie.m_dwCreateId;
	m_nItemNum	= ie.m_nItemNum;
	m_nItemColor	= ie.m_nItemColor;
	m_nAddItem	= ie.m_nAddItem;
	m_nRepairNumber	= ie.m_nRepairNumber;
	m_nNaturalEnemy	= ie.m_nNaturalEnemy;
	m_nHitPoint	= ie.m_nHitPoint;
	m_nMaxHitPoint	= ie.m_nMaxHitPoint;
	m_nItemTime	= ie.m_nItemTime;
	_tcscpy( m_szField, ie.m_szField );
	_tcscpy( m_szItemText, ie.m_szItemText );
	m_dwItemReserve1	= ie.m_dwItemReserve1;
	m_dwItemReserve2	= ie.m_dwItemReserve2;
	m_nInfctCnt	= ie.m_nInfctCnt;
	m_nPoisonCnt	= ie.m_nPoisonCnt;
	m_nNaturalEnemyCnt	= ie.m_nNaturalEnemyCnt;
	m_nMaterial	= ie.m_nMaterial;
	m_bStolenGoods	= ie.m_bStolenGoods;
	m_dwSerialNumber	= ie.m_dwSerialNumber;
	m_nKeyId	= ie.m_nKeyId;
	m_nAbilityOption	= ie.m_nAbilityOption;
#ifdef __NEWGUILD
	m_idGuild			= ie.m_idGuild;
#endif
	
#ifdef __UPGRADEBASE
	m_bItemResist = ie.m_bItemResist;
	m_nResistAbilityOption = ie.m_nResistAbilityOption;
#endif // __UPGRADEBASE
	
#ifdef __S1201_NEW_SM_CODE
	m_nResistSMItemId = ie.m_nResistSMItemId;
#endif // __S1201_NEW_SM_CODE
//*/

	return *this;
}

CItemBase& CItemBase::operator = ( CItemBase& ib )
{
	_tcscpy( m_szItemText, ib.m_szItemText );
	m_dwItemType	= ib.m_dwItemType;
	m_dwItemId	= ib.m_dwItemId  ;
	//	m_dwObjId	= ib.m_dwObjId;
	//	m_bTrade	= ib.m_bTrade;
	m_bEquip     = ib.m_bEquip;
	m_dwSerialNumber	= ib.m_dwSerialNumber;
	return *this;
}