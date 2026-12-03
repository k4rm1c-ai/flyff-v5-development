#include "stdafx.h"

#ifdef __OPTIMIZETHAI0805
#	if defined(__WORLDSERVER) || defined(__CLIENT)
#include "mover.h"
#include "defineItem.h"
#	else	// __WORLDSERVER, __CLIENT
#include "..\_network\objects\obj.h"
#	endif	// __WORLDSERVER, __CLIENT

#ifndef GETBLOCK
#define	GETBLOCK( ar, lpBuf, nBufSize )	\
										int nBufSize;	\
										LPBYTE lpBuf	= ar.GetBuffer( &nBufSize );
#endif	// __GETBLOCK

void CObj::Serialize( CAr & ar )	// 21
{
	if( ar.IsStoring() )
	{
		ar << (u_char)m_dwType;
		ar << (u_short)m_dwIndex;
		ar << (u_short)( m_vScale.x * 100.0f );
		ar << (u_short)m_dwMotion;
		ar << m_vPos;
		ar << (short)( m_fAngle * 10.0f );
	}
	else
	{
		u_short u2;

		short i2;
		
		m_dwType	=
		m_dwIndex		=
		m_dwMotion	= 0;
		
		ar >> (u_char&)m_dwType;	// m_dwType
		ar >> u2;								// m_dwIndex
		m_dwIndex	= (DWORD)u2;
		ar >> u2;								// m_vScale.x * 100.0f
		m_vScale.x	=	m_vScale.y	=	m_vScale.z	= (float)u2 / 100.0f;
		ar >> u2;								// m_dwMotion
		ar >> m_vPos;							// m_vPos
		ar >> i2;									// m_fAngle * 10.0f
		if(ar.IsOverrun()) return;
		m_fAngle	= (float)i2 / 10.0f;
#	if defined(__WORLDSERVER) || defined(__CLIENT)
		SetMotion( u2 );
		SetAngle( m_fAngle );
#	else	// __WORLDSERVER	// __CLIENT
		m_dwMotion	= (DWORD)u2;
#	endif	// __WORLDSERVER	// __CLIENT
#	ifdef __WORLDSERVER
		m_vLink		= m_vPos;
#	endif	// __WORLDSERVER
	}
}

template <size_t N> static BOOL ReadEquipmentParts(CAr& ar,DWORD (&destination)[N])
{
	u_char count=0; ar>>count;
	if(ar.IsOverrun() || count>N || ar.GetRemaining()<(size_t)count*(sizeof(u_char)+sizeof(u_short)))
	{ ar.OnOverrun(NULL,0); return FALSE; }
	DWORD pending[N]; bool seen[N]={}; memset(pending,0xff,sizeof(pending));
	for(unsigned i=0;i<count;++i)
	{
		u_char part=0; u_short item=0; ar>>part>>item;
		if(ar.IsOverrun() || part>=N || seen[part]) { ar.OnOverrun(NULL,0); return FALSE; }
		seen[part]=true; pending[part]=(DWORD)item;
	}
	memcpy(destination,pending,sizeof(pending)); return TRUE;
}

void CMover::Serialize( CAr & ar )
{
	CCtrl::Serialize( ar );	//	25
	if(ar.IsOverrun()) return;
	DWORD dwGold;

	if( ar.IsStoring() )	// STORING
	{
		ar << (u_char)m_bPlayer;
		ar << m_nHitPoint;
		ar << m_pActMover->GetState();
		ar << m_pActMover->GetStateFlag();
		ar << (u_char)m_dwBelligerence;

		if( m_bPlayer )	// PLAYER
		{
			ar.WriteString( m_szName );
			ar << GetSex();
			ar << (u_char)m_dwSkinSet;
			ar << (u_char)m_dwHairMesh;
			ar << m_dwHairColor;
			ar << (u_char)m_dwHeadMesh;
			ar << m_idPlayer;
			ar << (u_char)m_nJob;
			ar << (u_short)m_nStr;
			ar << (u_short)m_nSta;
			ar << (u_short)m_nDex;
			ar << (u_short)m_nInt;
			ar << (u_short)m_nLevel;
			ar << m_nFuel;
#	ifdef __XACCFUEL0708
			ar << m_tmAccFuel;
#	endif	// __XACCFUEL0708
#	ifdef __NEWGUILD
			if( m_idGuild > 0 )
			{
				ar << (u_char)1;
				ar << m_idGuild;
#ifdef __GUILDWAR
				ar << m_idWar;
#endif	// __GUILDWAR
			}
			else
			{
				ar << (u_char)0;
			}
			ar << m_idGuildCloak;
#endif	// __NEWGUILD
			if( m_idparty > 0 )
			{
				ar << (u_char)1;
				ar << m_idparty;
#ifdef __XDUELPARTY0531
				ar << m_idDuelParty;
#endif	// __XDUELPARTY0531
			}
			else
			{
				ar << (u_char)0;
			}

			ar << (char)m_dwAuthorization;
			ar << m_dwMode;
#ifdef __S0504_FLY	
			ar << m_dwStateMode;
 #ifdef __WORLDSERVER
			CItemElem* pItemElem = m_Inventory.GetAtId( m_dwUseItemId );
			if( pItemElem )
				ar << pItemElem->GetProp()->dwID;
			else
				ar << (OBJID)0;
 #else // __WORLDSERVER
			ar << m_dwUseItemId;
 #endif // __WORLDSERVER
#endif // __S0504_FLY
			ar << (u_short)m_nNumKill;
			ar << m_nSlaughter;
#ifdef __BUGFIX_FAMEOVERFLOW1027
			ar << m_nFame;
#else	// __BUGFIX_FAMEOVERFLOW1027
			ar << (short)m_nFame;
#endif	// __BUGFIX_FAMEOVERFLOW1027

#ifdef __XDUELPARTY0531
			ar << (u_char)m_nDuel;
#endif	// __XDUELPARTY0531
#ifdef __XOPT0617
			ar << (u_char)m_nWeaponOption;
 #ifdef __XEFFECT1006
			short wWeaponAttr = (m_nWeaponOption & 0xFFFF0000) >> 16;
			ar << wWeaponAttr;		//무기의 속성값도 더 보내자.
 #endif
#else	// xOpt0617
 #ifdef __11_MONTH_JOB_PRO
			{
				int i;
				for( i = 0; i < MAX_HUMAN_PARTS; i ++ )
					ar << m_anEquipOption[i];
			}
 #endif // 11Mon
#endif	// not XOPT0617

			if( CObj::GetMethod() == METHOD_NONE )
			{
				ar << (u_short)m_nManaPoint;
				ar << (u_short)m_nFatiguePoint;
				ar << (u_short)m_nFlightLv;
				ar << m_nFxp;
				ar << m_nTxp;
				
//				ar << m_dwGold;
				dwGold = GetGold();
				ar << dwGold;
				ar << m_nExp1;
				ar << m_nExp2;
				ar << m_nDeathExp;
				ar << m_nDeathLevel;
				ar.Write( (void*)m_aLicenseSkill, sizeof(SKILL) *  ( MAX_SKILL_JOB ) );
				ar.Write( (void*)m_aJobLv, sizeof(DWORD) * MAX_JOB );
				ar << m_idMarkingWorld;
				ar << m_vMarkingPos;
				ar << m_nQuestSize;
				ar.Write( m_aQuest, sizeof(QUEST) * m_nQuestSize );
#ifdef __V050322_CACHEQUEST
				ar << m_nCompleteQuestSize;
				ar.Write( m_aCompleteQuest, sizeof(WORD) * m_nCompleteQuestSize ); 
#endif // __V050322_CACHEQUEST
				ar << m_idMurderer;
				ar << (short)m_nRemainGP;
				ar << (short)m_nRemainLP;
				ar.Write( m_adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );
				ar.Write( (void*)m_aJobSkill, sizeof(SKILL) *  ( MAX_SKILL_JOB ) );
				

//#			ifdef __SSVRBANK
				ar << m_nSlot;
				int k = 0;
				for(  k = 0 ; k < 3 ; ++k )
					ar << m_dwGoldBank[k];
				for( k = 0 ; k < 3 ; ++k )
					ar << m_idPlayerBank[k];
//#			else	// __SSVRBANK
//				ar << m_dwGoldBank;
//#			endif	// __SSVRBANK
#			ifdef __SM_CODE_0729
				ar << m_nPlusMaxHitPoint;
#ifdef __S1201_NEW_SM_CODE
				ar << m_nAttackResistLeft;
				ar << m_nAttackResistRight;
				ar << m_nDefenseResist;
#endif // __S1201_NEW_SM_CODE
				int j = 0;
	for( j = 0 ; j < SM_MAX ; ++j )
					ar << m_dwSMTime[j];
#			endif	// __SM_CODE_0729

#		ifndef __XINFL1011				
#			ifdef __SSKILLINFLUENCE
				m_SkillState.Serialize( ar );
#			endif // __SSKILLINFLUENCE
#		endif // not xInfl1011

#ifdef __11_MONTH_JOB_PRO
				ar << m_dwSkillPoint;
#endif // __11_MONTH_JOB_PRO
				m_Inventory.Serialize( ar );
#			ifndef __OPTIMIZEMOVERITEM1203
				m_Card.Serialize( ar );
				m_Cube.Serialize( ar );
#			endif	// __OPTIMIZEMOVERITEM1203
#			ifdef __SSVRBANK
				for( k = 0 ; k < 3 ; ++k )
					m_Bank[k].Serialize( ar );
#			else	// __SSVRBANK
				m_Bank.Serialize( ar );
#			endif	// __SSVRBANK

			}
			else if( CObj::GetMethod() == METHOD_EXCLUDE_ITEM )
			{
#	if defined (__WORLDSERVER) || defined(__CLIENT)
				ar.WriteString( m_szPVendor );
#	endif
				u_char uSize	= 0;
				u_long uOffset	= ar.GetOffset();
				ar << uSize;
				CItemElem* pItemElem;
				for( u_char uParts = 0; uParts < MAX_HUMAN_PARTS; uParts++ )
				{
#ifdef __VOPTEQUIP
					pItemElem	= m_Inventory.GetEquip( uParts );
					if( pItemElem )
					{
						uSize++;
						ar << uParts;
						ar << (u_short)pItemElem->m_dwItemId;
					}
#else
					DWORD dwId	= m_adwEquipment[uParts];
					if( dwId != NULL_ID )
					{
						pItemElem	= m_Inventory.GetAtId( dwId );
						if( pItemElem )
						{
							uSize++;
							ar << uParts;
							ar << (u_short)pItemElem->m_dwItemId;
						}
					}
#endif
				}
				GETBLOCK( ar, pBlock, nBlockSize );
				*(UNALIGNED u_char*)( pBlock + uOffset )	= uSize;
			}
		}
		else	// NPC
		{
#ifdef __VOPTEQUIP
			ar << (u_char)m_dwHairMesh << m_dwHairColor << (u_char)m_dwHeadMesh;

			u_char uSize	= 0;
			u_long uOffset	= ar.GetOffset();
			ar << uSize;
			CItemElem* pItemElem;
			for( u_char uParts = 0; uParts < MAX_HUMAN_PARTS; uParts++ )
			{
				pItemElem	= m_Inventory.GetEquip( uParts );
				if( pItemElem )
				{
					uSize++;
					ar << uParts;
					ar << (u_short)pItemElem->m_dwItemId;
				}
			}
			GETBLOCK( ar, pBlock, nBlockSize );
			*(UNALIGNED u_char*)( pBlock + uOffset )	= uSize;

			//m_Inventory.Serialize( ar );
#endif
			ar << (u_char)m_bActiveAttack;
#ifdef __XFLYAI0524
			ar << (u_char)m_nMovePattern;
			ar << (u_char)m_nMoveEvent;
			ar << m_nMoveEventCnt;
#endif	// __XFLYAI0524
			ar.WriteString( m_szCharacterKey );
		}

#ifdef __XINFL1011
#ifdef __SSKILLINFLUENCE
		m_SkillState.Serialize( ar );
#endif // __SSKILLINFLUENCE
#endif
		
		
	}
	else	// LOADING
	{
		m_bPlayer	=
		m_dwBelligerence	=
#ifdef __NEWGUILD
		m_idGuild	=
#ifdef __GUILDWAR
		m_idWar	=
#endif	// __GUILDWAR
#endif	// __NEWGUILD
		m_idparty	=
#ifdef __XDUELPARTY0531
		m_idDuelParty	=
#endif	// __XDUELPARTY0531
#ifdef __XDUELPARTY0531
		m_nDuel		= 
#endif	// __XDUELPARTY0531
		m_dwRideItemIdx		= 0;

#ifdef __XOPT0617
		m_nWeaponOption		= 0 ;
#else // xOpt0617
 #ifdef __11_MONTH_JOB_PRO
		memset(	m_anEquipOption, 0, sizeof(m_anEquipOption) );
 #endif
#endif	// not XOPT0617
		

		ar >> (u_char&)m_bPlayer;
		if(ar.IsOverrun() || (m_bPlayer!=0 && m_bPlayer!=1)) { ar.OnOverrun(NULL,0); return; }

		if(m_dwType!=OT_MOVER) { ar.OnOverrun(NULL,0); return; }
#ifdef __DBSERVER
		if(!GetProp()) { ar.OnOverrun(NULL,0); return; }
#endif
		InitProp();
		if(!m_pActMover) { ar.OnOverrun(NULL,0); return; }
#ifdef __WORLDSERVER
		if( m_bPlayer )
			SetAIInterface( AII_HUMAN );
#endif	// __WORLDSERVER

		m_nHitPoint	=
								0;

		ar >> m_nHitPoint;
		DWORD dw1, dw2;
		ar >> dw1;
		ar >> dw2;
		if(ar.IsOverrun()) return;
		m_pActMover->ClearStateFlag();
		m_pActMover->AddStateFlag( dw2 );
		m_pActMover->__ForceSetState( dw1 );
		ar >> (u_char&)m_dwBelligerence;

		if( m_bPlayer )	// PLAYER
		{
			m_dwSkinSet		=
			m_dwHairMesh	=
			m_dwHeadMesh	=
			m_idPlayer	=
			m_nJob	=
			m_nStr	=
			m_nSta	=
			m_nDex	=
			m_nInt	=
			m_nLevel	=
			m_dwAuthorization	=
			m_nNumKill	=
									0;

			BYTE bySex;
			ar.ReadString( m_szName, sizeof( m_szName ) );
			ar >> bySex;
			if(ar.IsOverrun() || (bySex!=SEX_MALE && bySex!=SEX_FEMALE)) { ar.OnOverrun(NULL,0); return; }
			SetSex( bySex );
			ar >> (u_char&)m_dwSkinSet;
			ar >> (u_char&)m_dwHairMesh;
			ar >> m_dwHairColor;
			ar >> (u_char&)m_dwHeadMesh;
#	if defined (__WORLDSERVER) || defined(__CLIENT)
			SetHairColor( m_dwHairColor );
#	endif	// __WORLDSERVER	//__CLIENT
			ar >> m_idPlayer;
			ar >> (u_char&)m_nJob;
			ar >> (u_short&)m_nStr;
			ar >> (u_short&)m_nSta;
			ar >> (u_short&)m_nDex;
			ar >> (u_short&)m_nInt;
			ar >> (u_short&)m_nLevel;
			ar >> m_nFuel;
#	ifdef __XACCFUEL0708
			ar >> m_tmAccFuel;
#	endif	// __XACCFUEL0708

			u_char u1;
#	ifdef __NEWGUILD
			ar >> u1;
			if( u1 == 1 )
			{
				ar >> m_idGuild;
#		ifdef __GUILDWAR
				ar >> m_idWar;
#		endif	// __GUILDWAR
			}
			ar >> m_idGuildCloak;
#	endif	// __NEWGUILD
			ar >> u1;
			if( u1 == 1 )
			{
				ar >> m_idparty;
#	ifdef __XDUELPARTY0531
				ar >> m_idDuelParty;
#	endif	// __XDUELPARTY0531
			}

			ar >> (char&)m_dwAuthorization;
			ar >> m_dwMode;
#ifdef __S0504_FLY
			ar >> m_dwStateMode;
 #ifdef __WORLDSERVER
			OBJID dwItemTem;
			ar >> dwItemTem;
 #else // __WORLDSERVER
			ar >> m_dwUseItemId;
 #endif // __WORLDSERVER
#endif // __S0504_FLY
			ar >> (u_short&)m_nNumKill;
			ar >> m_nSlaughter;
#ifdef __BUGFIX_FAMEOVERFLOW1027
			ar >> m_nFame;
#else	// __BUGFIX_FAMEOVERFLOW1027
			short i2;
			ar >> i2;
			m_nFame		= i2;
#endif	// __BUGFIX_FAMEOVERFLOW1027

#ifdef __XDUELPARTY0531
			ar >> (u_char&)m_nDuel;
#endif	// __XDUELPARTY0531
#ifdef __XOPT0617
			ar >> (u_char&)m_nWeaponOption;
 #ifdef __XEFFECT1006
			short wWeaponAttr;
			ar >> wWeaponAttr;		// 무기의 속성값
			m_nWeaponOption |= ((int)wWeaponAttr << 16);
 #endif
#else // xOpt0617
 #ifdef __11_MONTH_JOB_PRO
			{
				int i = 0;
for( i = 0; i < MAX_HUMAN_PARTS; i ++ )
					ar >> m_anEquipOption[i];
			}
 #endif // 11Month
#endif	// not xOPT0617
			
			if( CObj::GetMethod() == METHOD_NONE )
			{
				m_nManaPoint	=
				m_nFatiguePoint		=
				m_nFlightLv		=
				m_nRemainGP		=
				m_nRemainLP		=
										0;

				ar >> (u_short&)m_nManaPoint;
				ar >> (u_short&)m_nFatiguePoint;
				ar >> (u_short&)m_nFlightLv;
				ar >> m_nFxp;
				ar >> m_nTxp;

//				ar >> m_dwGold;
				ar >> dwGold;
				SetGold( dwGold );

				ar >> m_nExp1;
				ar >> m_nExp2;
				ar >> m_nDeathExp;
				ar >> m_nDeathLevel; 

				ar.Read( (void*)m_aLicenseSkill, sizeof(SKILL) *  ( MAX_SKILL_JOB ) );
				ar.Read( (void*)m_aJobLv, sizeof(DWORD) * MAX_JOB );
				ar >> m_idMarkingWorld;
				ar >> m_vMarkingPos;
				BYTE questCount=0;
				QUEST pendingQuests[MAX_QUEST];
				ar >> questCount;
				if(ar.IsOverrun()||questCount>MAX_QUEST||!m_aQuest||
					ar.GetRemaining()<(size_t)questCount*sizeof(QUEST))
				{ ar.OnOverrun(NULL,0); return; }
				ar.Read(pendingQuests,sizeof(QUEST)*questCount);
#ifdef __V050322_CACHEQUEST
				BYTE completedCount=0;
				WORD pendingCompleted[MAX_COMPLETE_QUEST];
				ar >> completedCount;
				if(ar.IsOverrun()||completedCount>MAX_COMPLETE_QUEST||!m_aCompleteQuest||
					ar.GetRemaining()<(size_t)completedCount*sizeof(WORD))
				{ ar.OnOverrun(NULL,0); return; }
				ar.Read(pendingCompleted,sizeof(WORD)*completedCount);
#endif
				if(ar.IsOverrun()) return;
				memcpy(m_aQuest,pendingQuests,sizeof(QUEST)*questCount);
				m_nQuestSize=questCount;
#ifdef __V050322_CACHEQUEST
				memcpy(m_aCompleteQuest,pendingCompleted,sizeof(WORD)*completedCount);
				m_nCompleteQuestSize=completedCount;
#endif
				ar >> m_idMurderer;
				short n1, n2;
				ar >> n1 >> n2;
				m_nRemainGP		= n1;
				m_nRemainLP		= n2;
//				ar >> (short&)m_nRemainGP;
//				ar >> (short&)m_nRemainLP;
				ar.Read( m_adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );
				ar.Read( (void*)m_aJobSkill, sizeof(SKILL) *  ( MAX_SKILL_JOB ) );

//#			ifdef __SSVRBANK
				ar >> m_nSlot;
				int k = 0;
				for( k = 0 ; k < 3 ; ++k )
					ar >> m_dwGoldBank[k];
				for( k = 0 ; k < 3 ; ++k )
					ar >> m_idPlayerBank[k];
//#			else	// __SSVRBANK
//				ar >> m_dwGoldBank;
//#			endif	// __SSVRBANK
#			ifdef __SM_CODE_0729
				ar >> m_nPlusMaxHitPoint;
#ifdef __S1201_NEW_SM_CODE
				ar >> m_nAttackResistLeft;
				ar >> m_nAttackResistRight;
				ar >> m_nDefenseResist;
#endif // __S1201_NEW_SM_CODE
				int j = 0;
	for( j = 0 ; j < SM_MAX ; ++j )
				{
					ar >> m_dwSMTime[j];
#	if defined(__WORLDSERVER) || defined(__CLIENT)
					if( ( j == SM_MAX_HP || j == SM_MAX_HP50 ) && m_dwSMTime[j] > 0 )
					{
						ItemProp* aItemprop;
						DWORD nAdjParamVal;
						if( j == SM_MAX_HP )
						{
							aItemprop = prj.GetItemProp( II_CHR_FOO_COO_BULLHAMS );
							nAdjParamVal = aItemprop->nAdjParamVal2;
						}
						else
						{
							aItemprop = prj.GetItemProp( II_CHR_FOO_COO_GRILLEDEEL );
							nAdjParamVal = m_nPlusMaxHitPoint;
						}
						SetDestParam( aItemprop->dwDestParam1, nAdjParamVal, nAdjParamVal, 1 );
					}
#ifdef __S050524_SM_ITEM
					else if( j == SM_VELOCIJUMP && m_dwSMTime[j] > 0 )
					{
						ItemProp* aItemprop = prj.GetItemProp( g_AddSMMode.dwSMItemID[SM_VELOCIJUMP] );
						if( aItemprop )
						{
							if( aItemprop->dwDestParam1 != -1 )
								SetDestParam( aItemprop->dwDestParam1, aItemprop->nAdjParamVal1, aItemprop->nAdjParamVal1 );
							if( aItemprop->dwDestParam2 != -1 )
								SetDestParam( aItemprop->dwDestParam2, aItemprop->nAdjParamVal2, aItemprop->nAdjParamVal2 );
						}
					}
#endif // __S050524_SM_ITEM
#endif // defined(__WORLDSERVER) || defined(__CLIENT)
				}
				
#			endif	// __SM_CODE_0729
				
#		ifndef __XINFL1011
#			ifdef __SSKILLINFLUENCE
				m_SkillState.Serialize( ar );
#			endif // __SSKILLINFLUENCE
#		endif // not xInfl1011

#ifdef __11_MONTH_JOB_PRO
				ar >> m_dwSkillPoint;
#endif // __11_MONTH_JOB_PRO
				m_Inventory.Serialize( ar );
#			ifndef __OPTIMIZEMOVERITEM1203
				m_Card.Serialize( ar );
				m_Cube.Serialize( ar );
#			endif	// __OPTIMIZEMOVERITEM1203
#			ifdef __SSVRBANK
				for( k = 0 ; k < 3 ; ++k )
					m_Bank[k].Serialize( ar );
#			else	// __SSVRBANK
				m_Bank.Serialize( ar );
#			endif	// __SSVRBANK
//				CItemElem* pItemElem	= GetEquipItem( PARTS_RIDE );
#ifdef __VOPTEQUIP
				CItemElem* pItemElem	= m_Inventory.GetEquip( PARTS_RIDE );
#else	// __VOPTEQUIP
				CItemElem* pItemElem	= m_Inventory.GetAtId( m_adwEquipment[ PARTS_RIDE ] );
#endif	// __VOPTEQUIP
				if( pItemElem )
					m_dwRideItemIdx		= pItemElem->m_dwItemId;
			}
			else if( CObj::GetMethod() == METHOD_EXCLUDE_ITEM )
			{
#	if defined (__WORLDSERVER) || defined(__CLIENT)
				ar.ReadString( m_szPVendor, sizeof( m_szPVendor ) );
#	endif
				if(!ReadEquipmentParts(ar,m_adwEquipment)) return;
				if( m_adwEquipment[PARTS_RIDE] != NULL_ID )
					m_dwRideItemIdx		= m_adwEquipment[PARTS_RIDE];
			}
#		if defined(__WORLDSERVER) || defined(__CLIENT)
			if( m_dwRideItemIdx )
			{
				ItemProp *pItemProp	= prj.GetItemProp( m_dwRideItemIdx );
				if( pItemProp && m_nFuel == -1 )
					m_nFuel		= (int)( pItemProp->dwFFuelReMax * 0.2f );
			}
#		endif	// __WORLDSERVER	// __CLIENT
		}
		else	// NPC
		{
#ifdef __VOPTEQUIP
			ar >> (u_char&)m_dwHairMesh >> m_dwHairColor >> (u_char&)m_dwHeadMesh;
#	if defined (__WORLDSERVER) || defined(__CLIENT)
			SetHairColor( m_dwHairColor );
#	endif	// __WORLDSERVER	//__CLIENT
			if(!ReadEquipmentParts(ar,m_adwEquipment)) return;
			//m_Inventory.Serialize( ar );
#endif
			m_bActiveAttack	=
#ifdef __XFLYAI0524
			m_nMovePattern	=
			m_nMoveEvent	=
#endif	// __XFLYAI0524
									0;

			ar >> (u_char&)m_bActiveAttack;
#ifdef __XFLYAI0524
			ar >> (u_char&)m_nMovePattern;
			ar >> (u_char&)m_nMoveEvent;
			ar >> m_nMoveEventCnt;
#endif	// __XFLYAI0524
			ar.ReadString( m_szCharacterKey, sizeof( m_szCharacterKey ) );
#ifdef __CLIENT
			if( *m_szCharacterKey )
			{

				LPCHARACTER pCharacter	= prj.GetCharacter( m_szCharacterKey );
				if( pCharacter )
				{
					_tcscpy( m_szName, pCharacter->m_strName );
#ifdef __SHOPINVENTORY1201
					AllocShopInventory( pCharacter );
#endif	// __SHOPINVENTORY1201
				}
			}
#endif	// __CLIENT
		}

#ifdef __XINFL1011
#ifdef __SSKILLINFLUENCE
		m_SkillState.Serialize( ar );
#endif // __SSKILLINFLUENCE
#endif
		
#ifdef __ONLINE
		InitInterpolation();
#endif	// __ONLINE
	}
#ifdef __X0811
#ifdef __CLIENT	
	m_fDestScale = GetScale().x;
	if( m_fDestScale > 10.0f )
	{
		LPCTSTR szErr = Message( "SerializeOpt:%f %s", m_fDestScale, GetName() );
		ADDERRORMSG( szErr );
	}
#endif
#endif
}
#endif	// __OPTIMIZETHAI0805
