#include "stdafx.h"

#if defined(__DBSERVER) || defined(__CORESERVER) || defined(__ACTIVEXPLAYER) || defined(__AEONCRM) || defined(__VPW)
#include "..\_Network\Objects\Obj.h"
#else
#include "Mover.h"
#endif


/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

#ifndef __OPTIMIZETHAI0805
void CObj::Serialize( CAr & ar )	// 29	// 52
{
	if( ar.IsStoring() )
	{
		ar << m_fAngle << m_vPos << (float)m_vScale.x << (BYTE)m_dwType << m_dwIndex << m_dwMotion;
	}
	else
	{
		float fValue;
		ar >> m_fAngle >> m_vPos >> fValue >> (BYTE &)m_dwType >> m_dwIndex;
#if defined(__DBSERVER) || defined(__CORESERVER) || defined(__ACTIVEXPLAYER) || defined(__AEONCRM) || defined(__VPW)
		ar >> m_dwMotion;
#else	// __DBSERVER, __CORESERVER, __ACTIVEXPLAYER
		DWORD dwValue;
		ar >> dwValue;
		SetMotion( dwValue );
		SetAngle( m_fAngle );
#ifdef __WORLDSERVER
		m_vLink		= m_vPos;
#endif	// __WORLDSERVER
#endif	// __DBSERVER, __CORESERVER, __ACTIVEXPLAYER
		m_vScale
			= D3DXVECTOR3( fValue, fValue, fValue );
	}
}
#endif	// __OPTIMIZETHAI0805

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

void CCtrl::Serialize( CAr & ar )	// 33
{
	CObj::Serialize( ar );

	if( ar.IsStoring() )
	{
		ar << m_objid;
	}
	else
	{
		ar >> m_objid;
	}
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

void CItemBase::Serialize( CAr & ar )	// 11	// 20
{
	if( ar.IsStoring() )
	{
		ar << m_dwObjId << m_dwItemId << (BYTE)m_dwItemType;
#ifdef __ITEMNUM1025
		ar << (BYTE)m_bEquip << (short)m_nTrade;
#else	// __ITEMNUM1025
		ar << (BYTE)m_bEquip << (BYTE)m_nTrade;
#endif	// __ITEMNUM1025
		ar << m_dwSerialNumber;
		ar.WriteString( m_szItemText );
	}
	else
	{
		ar >> m_dwObjId >> m_dwItemId >> (BYTE &)m_dwItemType;
		ar >> (BYTE &)m_bEquip;
#ifdef __ITEMNUM1025
		short nTrade	= 0;
		ar >> nTrade;
		m_nTrade	= nTrade;
#else	// __ITEMNUM1025
		 ar >> (BYTE &)m_nTrade;
#endif	// __ITEMNUM1025
		ar >> m_dwSerialNumber;
		ar.ReadString( m_szItemText, sizeof( m_szItemText ) );
#ifdef __CLIENT
		SetTexture();
#endif
	}
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

void CItemElem::Serialize( CAr & ar )	// 18
{
	CItemBase::Serialize( ar );
	if( ar.IsStoring() )
	{
		ar /*<< m_nIndexRespawn*//*<< m_dwCreateId*/<< m_nItemNum;
		ar << m_nItemColor/*<< m_nAddItem*/ << m_nRepairNumber/*<< m_nNaturalEnemy*/ << m_nHitPoint << m_nMaxHitPoint/*<< m_nItemTime*/;
//		ar.WriteString( m_szField );
//		ar.WriteString( m_szItemText );	
//		ar << m_dwItemReserve1 << m_dwItemReserve2;
//		ar << m_nInfctCnt << m_nPoisonCnt << m_nNaturalEnemyCnt;
		ar << m_nMaterial << m_bStolenGoods;
		ar << m_nAbilityOption;
#ifdef __XCLOAK614
#ifdef __NEWGUILD		
		ar << m_idGuild;		// 길드번호도 저장.
#endif
#endif
#ifdef __UPGRADEBASE
		ar << m_bItemResist;	// 어느 속성 인가?
		ar << m_nResistAbilityOption ;	// 속성 추가 능력치 가변 옵션
#endif // __UPGRADEBASE

#ifdef __S1201_NEW_SM_CODE
		ar << m_nResistSMItemId;
#endif // __S1201_NEW_SM_CODE

#ifdef __PIERCING_SM_TIME
        if(m_piercingInfo.nPiercedSize<0 || m_piercingInfo.nPiercedSize>MAX_PIERCING)
        { ar.OnOverrun(NULL,0);return; }
        for(int c=0;c<m_piercingInfo.nPiercedSize;++c)
            if(m_piercingInfo.adwItemId[c]>65535){ar.OnOverrun(NULL,0);return;}
		ar << (BYTE)m_piercingInfo.nPiercedSize;
		int i = 0;
for( i = 0; i < m_piercingInfo.nPiercedSize; i++ )
			ar << (WORD)m_piercingInfo.adwItemId[i];
#endif	// __PIERCING_SM_TIME
#ifdef __PIERCING_SM_TIME
		ar << m_bCharged;
#endif	// __PIERCING_SM_TIME
	}
	else
	{
		ar /*>> m_nIndexRespawn*//*>> m_dwCreateId*/>> m_nItemNum;
		ar >> m_nItemColor/*>> m_nAddItem*/ >> m_nRepairNumber/*>> m_nNaturalEnemy*/ >> m_nHitPoint >> m_nMaxHitPoint/*>> m_nItemTime*/;
//		ar.ReadString( m_szField );
//		ar.ReadString( m_szItemText );	
//		ar >> m_dwItemReserve1 >> m_dwItemReserve2;
//		ar >> m_nInfctCnt >> m_nPoisonCnt >> m_nNaturalEnemyCnt;
		ar >> m_nMaterial >> m_bStolenGoods;
		ar >> m_nAbilityOption;
#ifdef __XCLOAK614
#ifdef __NEWGUILD
		ar >> m_idGuild;		// 길드번호도 저장.
#endif
#endif		
#ifdef __UPGRADEBASE
		ar >> m_bItemResist;	// 어느 속성 인가?
		ar >> m_nResistAbilityOption ;	// 속성 추가 능력치 가변 옵션
#endif // __UPGRADEBASE
		
#ifdef __S1201_NEW_SM_CODE
		ar >> m_nResistSMItemId;
#endif // __S1201_NEW_SM_CODE
#ifdef __PIERCING_SM_TIME
		memset( &m_piercingInfo, 0, sizeof(m_piercingInfo) );
		ar >> (BYTE &)m_piercingInfo.nPiercedSize;
		if( ar.IsOverrun() || m_piercingInfo.nPiercedSize > MAX_PIERCING )
		{
			ar.OnOverrun( NULL, 0 );
			return;
		}
		int i = 0;
for( i = 0; i < m_piercingInfo.nPiercedSize; i++ )
			ar >> (WORD &)m_piercingInfo.adwItemId[i];
#endif	// __PIERCING_SM_TIME
#ifdef __PIERCING_SM_TIME
		ar >> m_bCharged;
#endif	// __PIERCING_SM_TIME
	}
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
void CCardElem::Serialize( CAr & ar )
{
	CItemBase::Serialize( ar );
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
void CCubeElem::Serialize( CAr & ar )
{
	CItemBase::Serialize( ar );
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/
void CItem::Serialize( CAr & ar )	// 45
{
	CCtrl::Serialize( ar );		// 33
	
	if( ar.IsStoring() )
	{
		ar << (BYTE)m_pItemBase->m_dwItemType;
	}
	else
	{
		SAFE_DELETE( m_pItemBase );

		BYTE nItemType;
		ar >> nItemType;

		switch( (DWORD)nItemType )
		{
			case ITYPE_ITEM:	m_pItemBase	= new CItemElem;	break;
			case ITYPE_CARD:	m_pItemBase	= new CCardElem;	break;
			case ITYPE_CUBE:	m_pItemBase	= new CCubeElem;	break;
		}
	}

	m_pItemBase->Serialize( ar );	// 11
}

/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

#ifndef __OPTIMIZETHAI0805
void CMover::Serialize( CAr & ar )	// 61/125/185/2027
{
#ifndef __BEAST
	CCtrl::Serialize( ar );		// 33
	DWORD dwGold;
	if( ar.IsStoring() )
	{
		ar.WriteString( m_szName );
		ar << (BYTE)m_bPlayer;
		ar << CMover::m_nHitPoint << CMover::m_nManaPoint << CMover::m_nFatiguePoint;
		ar << m_pActMover->GetState();
		ar << m_pActMover->GetStateFlag();
		if( m_bPlayer )
		{
			ar << GetSex() << (BYTE)m_dwSkinSet << (BYTE)m_dwHairMesh;
			ar << m_dwHairColor;
			ar << (BYTE)m_dwHeadMesh;
			ar << m_nFlightLv << m_nFxp << m_nTxp;
			ar << m_dwRideItemIdx;

			ar << m_idPlayer;
			ar << (CHAR)m_nJob;
			
			ar << (short)m_nStr << (short)m_nSta << (short)m_nDex << (short)m_nInt;
			ar << (short)m_nLevel;
//			ar << m_dwExpertLv;

// 			ar << m_dwGold;
			dwGold = GetGold();
			ar << dwGold;
			ar << m_nFuel;
#ifdef __XACCFUEL0708
			ar << m_tmAccFuel;		// 가속연료 저장.
#endif

			ar.Write( m_adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );

			ar.Write( (void*)m_aJobSkill, sizeof(SKILL) *  ( MAX_SKILL_JOB ) );
			if( CObj::GetMethod() == METHOD_NONE )
			{
				ar << m_nExp1 << m_nExp2; 
//#ifdef __VREVIVAL
				ar << m_nDeathExp << m_nDeathLevel;
//#endif
				ar.Write( (void*)m_aLicenseSkill, sizeof(SKILL) *  ( MAX_SKILL_JOB ) );
				ar.Write( (void*)m_aJobLv, sizeof(DWORD) * MAX_JOB );
				ar << m_idMarkingWorld << m_vMarkingPos;
				ar << m_nQuestSize;
				ar.Write( m_aQuest, sizeof(QUEST) * m_nQuestSize );
#ifdef __SSVRBANK
				ar << m_nSlot;
				for( int k = 0 ; k < 3 ; ++k )
				{
					ar << m_dwGoldBank[k];
				}
				for( k = 0 ; k < 3 ; ++k )
				{
					ar << m_idPlayerBank[k];
				}
#else // __SSVRBANK
				ar << m_dwGoldBank;
#endif // __SSVRBANK

#ifdef __SM_CODE_0729
				int j = 0;
	for( j = 0 ; j < SM_MAX ; ++j )
				{
					ar << m_dwSMTime[j];
				}
#endif // __SM_CODE_0729

#ifdef __SSKILLINFLUENCE
				m_SkillState.Serialize( ar );
#endif // __SSKILLINFLUENCE
			}
#ifdef __NEWGUILD
			ar << m_idGuild;
			ar << m_idGuildCloak;
#ifdef __GUILDWAR
			ar << m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
			ar << m_idparty;
			ar << (CHAR)m_dwAuthorization;
			ar << m_dwMode;
			ar << m_nNumKill << m_idMurderer << m_nSlaughter << m_nFame;
#ifdef __XDUELPARTY0531
			ar << m_nDuel << m_idDuelParty;
#endif
#ifdef __XOPT0617
			ar << m_nWeaponOption;
#endif
		}
		else
		{
			ar << (BYTE)m_bActiveAttack;
#ifdef __XFLYAI0524
			ar << (BYTE)m_nMovePattern << (BYTE)m_nMoveEvent << m_nMoveEventCnt;
#endif			
		}

		ar << m_dwBelligerence;
		ar.WriteString( m_szCharacterKey );
		ar << m_nRemainGP << m_nRemainLP;	// 2 
	}
	else
	{
		ar.ReadString( m_szName, sizeof( m_szName ) );
		ar >> (BYTE &)m_bPlayer;
/* 
InitProp()은 CMover의 경우 m_bPlayer가 설정 된 이 후에만 정상 작동한다.(리크 발생)
CMover 하위 객체에 대해서는 CreateObj()의 실행시 호출하도록 한다.
*/
		InitProp();

//#if !( defined( __CORESERVER ) || defined( __DBSERVER ) ) 
#ifdef __WORLDSERVER
		if( m_bPlayer )
			SetAIInterface( AII_HUMAN );
#endif	// __WORLDSERVER

		ar >> CMover::m_nHitPoint >> CMover::m_nManaPoint >> CMover::m_nFatiguePoint;
		DWORD	dwState, dwStateFlag;
		ar >> dwState;
		ar >> dwStateFlag;
		m_pActMover->ClearStateFlag();
		m_pActMover->AddStateFlag( dwStateFlag );
		m_pActMover->__ForceSetState( dwState );
//		m_pActMover->__ForceSetState( 0 );
//		m_dwMotion = -1;
		
		if( m_bPlayer )
		{
			BYTE bySex;
			ar >> bySex >> (BYTE &)m_dwSkinSet >> (BYTE &)m_dwHairMesh;
			SetSex( bySex );
			ar >> m_dwHairColor;
#if defined(__WORLDSERVER) || defined(__CLIENT)
			SetHairColor( m_dwHairColor );
#endif	//
			ar >> (BYTE &)m_dwHeadMesh;
			ar >> m_nFlightLv >> m_nFxp >> m_nTxp;
			ar >> m_dwRideItemIdx;
			
			ar >> m_idPlayer;
			m_nJob	= 0;
			ar >> (CHAR &)m_nJob;

			m_nStr	= m_nSta	= m_nDex	= m_nInt	= m_nLevel	= 0L;
			ar >> (short &)m_nStr >> (short &)m_nSta >> (short &)m_nDex >> (short &)m_nInt;
			ar >> (short &)m_nLevel;
//			ar >> m_dwExpertLv;

//			ar >> m_dwGold;
			ar >> dwGold;
			SetGold( dwGold );
			ar >> m_nFuel;
#ifdef __XACCFUEL0708
			ar >> m_tmAccFuel;		// 가속연료 로딩.
#endif
			
			ar.Read( m_adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );

			ar.Read( (void*)m_aJobSkill, sizeof(SKILL) *  ( MAX_SKILL_JOB ) );
			if( CObj::GetMethod() == METHOD_NONE )
			{
				ar >> m_nExp1 >> m_nExp2;
//#ifdef __VREVIVAL
				ar >> m_nDeathExp >> m_nDeathLevel; 
//#endif
				ar.Read( (void*)m_aLicenseSkill, sizeof(SKILL) *  ( MAX_SKILL_JOB ) );
				ar.Read( (void*)m_aJobLv, sizeof(DWORD) * MAX_JOB );
				ar >> m_idMarkingWorld >> m_vMarkingPos;
				BYTE questCount=0;
				QUEST pendingQuests[MAX_QUEST];
				ar >> questCount;
				if(ar.IsOverrun()||questCount>MAX_QUEST||!m_aQuest||ar.GetRemaining()<(size_t)questCount*sizeof(QUEST))
				{ ar.OnOverrun(NULL,0); return; }
				ar.Read(pendingQuests,sizeof(QUEST)*questCount);
				if(ar.IsOverrun()) return;
				memcpy(m_aQuest,pendingQuests,sizeof(QUEST)*questCount);
				m_nQuestSize=questCount;
#ifdef __SSVRBANK
				ar >> m_nSlot;
				for( int k = 0 ; k < 3 ; ++k )
				{
					ar >> m_dwGoldBank[k];
				}
				for( k = 0 ; k < 3 ; ++k )
				{
					ar >> m_idPlayerBank[k];
				}
#else // __SSVRBANK
				ar >> m_dwGoldBank;
#endif // __SSVRBANK
				
#ifdef __SM_CODE_0729
				int j = 0;
	for( j = 0 ; j < SM_MAX ; ++j )
				{
					ar >> m_dwSMTime[j];
				}
#endif // __SM_CODE_0729

#ifdef __SSKILLINFLUENCE
				m_SkillState.Serialize( ar );
#endif // __SSKILLINFLUENCE
			}
#ifdef	__NEWGUILD
			ar >> m_idGuild;
			ar >> m_idGuildCloak;
#ifdef __GUILDWAR
			ar >> m_idWar;
#endif	// __GUILDWAR
#endif	// __NEWGUILD
			ar >> m_idparty;
			m_dwAuthorization	= 0;
			ar >> (CHAR &)m_dwAuthorization;
			ar >> m_dwMode;
			ar >> m_nNumKill >> m_idMurderer >> m_nSlaughter >> m_nFame;
#ifdef __XDUELPARTY0531
			ar >> m_nDuel >> m_idDuelParty;
#endif
#ifdef __XOPT0617
			ar >> m_nWeaponOption;
#endif
			
#if defined(__WORLDSERVER) || defined(__CLIENT)			
			// 빗자루 타고 있는상태였다면 연료 채워줌.
			if( m_dwRideItemIdx )
			{
				ItemProp *pItemProp = prj.GetItemProp( m_dwRideItemIdx );
				if( pItemProp && m_nFuel == -1 )
				{
					m_nFuel = (int)(pItemProp->dwFFuelReMax * 0.2f);
				}
			}
#endif
		}
		else
		{
			m_bActiveAttack		= 0;
			ar >> (BYTE &)m_bActiveAttack;
#ifdef __XFLYAI0524
			m_nMovePattern = m_nMoveEvent = m_nMoveEventCnt = 0;
			ar >> (BYTE &)m_nMovePattern >> (BYTE &)m_nMoveEvent >> m_nMoveEventCnt;
#endif			
		}

		ar >> m_dwBelligerence;
		ar.ReadString( m_szCharacterKey, sizeof( m_szCharacterKey ) );
		ar >> m_nRemainGP >> m_nRemainLP;
	}

	if( CObj::GetMethod() == METHOD_NONE )
	{
		m_Inventory.Serialize( ar );
#ifndef __OPTIMIZEMOVERITEM1203
		m_Card.Serialize( ar );
		m_Cube.Serialize( ar );
#endif	// __OPTIMIZEMOVERITEM1203
#ifdef __SSVRBANK
		for( int k = 0 ; k < 3 ; ++k )
		{
			m_Bank[k].Serialize( ar );
		}
#else // __SSVRBANK
		m_Bank.Serialize( ar );
#endif // __SSVRBANK
	}
#ifndef __DBSERVER
#ifndef __CORESERVER
#ifndef __ACTIVEXPLAYER
#ifndef __AEONCRM
	else if( CObj::GetMethod() == METHOD_EXCLUDE_ITEM )		// Equip
	{
		if( m_bPlayer )
		{
			CItemElem* pItemElem;
			DWORD dwId;
			if( ar.IsStoring() )
			{
				ar.WriteString( m_szPVendor );
				int i = 0;
for( i = 0; i < MAX_HUMAN_PARTS; i++ )
				{
					dwId	= m_adwEquipment[i];
					if( dwId != NULL_ID )
					{
						pItemElem	= m_Inventory.GetAtId( dwId );
//						ASSERT( pItemElem );
						if( pItemElem )
							ar << pItemElem->m_dwItemId;
						else
							ar << NULL_ID;
					}
				}
			}
			else
			{
				ar.ReadString( m_szPVendor, sizeof( m_szPVendor ) );
				DWORD dwItemId;
				int i = 0;
for( i = 0; i < MAX_HUMAN_PARTS; i++ )
				{
					dwId	= m_adwEquipment[i];
					if( dwId != NULL_ID )
					{
						ar >> dwItemId;
						m_adwEquipment[i]	= dwItemId;
					}
				}
			}
		}
#ifdef __ONLINE
		if( ar.IsLoading() )
			InitInterpolation();
#endif	// __ONLINE
	}

#ifdef __X0811
#ifdef __CLIENT	
	m_fDestScale = GetScale().x;
	if( m_fDestScale > 10.0f )
	{
		LPCTSTR szErr = Message( "Serialize:%f %s", m_fDestScale, GetName() );
		ADDERRORMSG( szErr );
	}
#endif
#endif
	
#endif	// not __AEONCRM
#endif	// not __ACTIVEXPLAYER
#endif	// not __CORESERVER
#endif	// not __DBSERVER
#endif	// not BEAST
}
#endif	// __OPTIMIZETHAI0805
/*------------------------------------------------------------------------------------------------------------------------------------------------------------*/

