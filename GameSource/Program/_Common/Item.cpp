#include "stdafx.h"
#include "defineObj.h"
#include "CreateObj.h"
#ifdef __WORLDSERVER
#include "PkJournalTimeV1.h"
#endif
#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//////////////////////////////////////////////////////////////////////
// CItemBase
//////////////////////////////////////////////////////////////////////
CItemBase::CItemBase() 
{ 
	memset( m_szItemText, 0, sizeof(TCHAR) );
	m_dwItemType	= 0;
	m_dwItemId	= 0;
	m_dwObjId	= NULL_ID;
	m_dwObjIndex	= NULL_ID;
	m_nTrade	= 0;
	m_pTexture	= NULL;
	m_bEquip	= FALSE;
	m_nVend		= 0;
	m_nCost		= 0;
	m_dwSerialNumber	= 0;
	
}

void CItemBase::Empty()
{
	memset( m_szItemText, 0, sizeof(m_szItemText) );
	m_dwItemType = 0;
	m_dwItemId = 0;
	m_nTrade = FALSE;
	m_pTexture = NULL;
	m_bEquip = FALSE;
}

ItemProp* CItemBase::GetProp() 
{ 
	return	prj.GetItemProp( m_dwItemId );	
}

CItemBase& CItemBase::operator = ( CItemBase& ib )
{
	_tcscpy( m_szItemText, ib.m_szItemText );
	m_dwItemType	= ib.m_dwItemType;
	m_dwItemId	= ib.m_dwItemId  ;
	m_pTexture   = ib.m_pTexture;
	m_bEquip     = ib.m_bEquip;
#ifdef __J0205
	m_dwSerialNumber	= ib.m_dwSerialNumber;
#endif	// __J0205
	m_nVend		= ib.m_nVend;
	m_nCost		= ib.m_nCost;
	return *this;
}

void CItemBase::SetTexture()
{
#ifdef __CLIENT
	ItemProp* pProp =GetProp();
	if (!pProp)
	{
		LPCTSTR szErr = Error("CItemBase::SetTexture GetProp() NULL Return %d", m_dwItemId);
        ADDERRORMSG(szErr);m_pTexture=NULL;return;
    }
    m_pTexture=CWndBase::m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_ITEM,pProp->szIcon),0xffff00ff);
#endif
}

//
// 아이템 가격을 계산해서 리턴한다.
// -1을 리턴하면 처리해선 안된다.
//
int	CItemBase::GetCost( void )
{
	if( m_dwItemType != ITYPE_ITEM )		return -1;	// 일단 아이템이 아닌것은 가격을 처리하지 않도록 하자

	ItemProp *pProp = GetProp();
	if( pProp == NULL )		return -1;
	if( pProp->dwCost == 0xFFFFFFFF )	return -1;
		
	CItemElem *pItemElem = (CItemElem *)this;

	int nCost;
	if( pItemElem->GetAbilityOption() )
	{
		//INT((아이템가격+아이템가격*(0.1+(아이템강화레벨*아이템강화레벨)/18))
		nCost = (int)( pProp->dwCost + pProp->dwCost * ( 0.1f + ( pItemElem->GetAbilityOption() * pItemElem->GetAbilityOption() ) / 18.0f ) );
//		nCost = (int)((pProp->dwCost + pProp->dwCost * ((100 - pProp->dwItemLV) / 6.0f + (pItemElem->m_nAbilityOption - 1) * 2.0f)) / 10 / 100) * 100;
	}
	else
	{
		nCost = (int)pProp->dwCost;
	}
	
	return nCost;
}

//////////////////////////////////////////////////////////////////////
// CItemElem - 아이템 하나하나의 요소를 말한다.
//////////////////////////////////////////////////////////////////////
/*
	1 ~ 99    
	100 ~ 유저 지정 로고

	아이템에 로고 번호.

*/

CItemElem::CItemElem()
{
	memset( m_szField, 0, sizeof(m_szField) );
#ifdef __NEWGUILD
	m_idGuild = 0;
#endif
	m_nItemNum = 1;
	m_nAbilityOption = 0;
	m_nIndexRespawn		= 0;
	m_dwCreateId	= 0;
	m_nItemColor	= 0;
	m_nAddItem	= 0;
	m_nRepairNumber	= 0;
	m_nNaturalEnemy		= 0;
	m_nHitPoint		= -1;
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
#ifdef __CLIENT
	m_bRepair	= FALSE;
#endif	// __CLIENT
	m_dwItemType	= ITYPE_ITEM;

#ifdef __UPGRADEBASE
    m_bItemResist = SAI79::NO_PROP;
	m_nResistAbilityOption = 0;	
#endif // __UPGRADEBASE
	
#ifdef __S1201_NEW_SM_CODE
	m_nResistSMItemId = 0;
#endif // __S1201_NEW_SM_CODE


#ifdef __J0519
#ifdef __WORLDSERVER
	m_bOnQuerying	= FALSE;
#endif	// __WORLDSERVER
#endif	// __J0519

#ifdef __PIERCING_SM_TIME
	memset( &m_piercingInfo, 0, sizeof(m_piercingInfo) );
#endif	// __PIERCING_SM_TIME
#ifdef __PIERCING_SM_TIME
	m_bCharged	= FALSE;
#endif	// __PIERCING_SM_TIME
}

CItemElem::~CItemElem()
{
}

// 돈의 양을 얻는다. 
int	CItemElem::GetGold()
{
#ifdef __NPP_050308
	ASSERT( GetProp()->dwItemKind1 == IK1_GOLD );
	return m_nHitPoint;		// int형으로 돈을 버리게 하기 위해서 이 변수를 사용 
#else
	return m_nItemNum;
#endif
}

void CItemElem::UseItem()
{
	if( GetProp()->bPermanence != TRUE )
	{
		m_nItemNum--;
		if( m_nItemNum == 0 )
		{

		}
	}
}

CItemElem& CItemElem::operator =( CItemElem & ie )
{
	CItemBase::operator =( ie );

	m_pTexture	= ie.m_pTexture;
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
#ifndef __J0205
	m_dwSerialNumber	= ie.m_dwSerialNumber;
#endif	// __J0205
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

#ifdef __PIERCING_SM_TIME
	memcpy( &m_piercingInfo, &ie.m_piercingInfo, sizeof(PIERCINGINFO) );
	m_bCharged	= ie.m_bCharged;
#endif	// __PIERCING_SM_TIME
	
	return *this;
}

//////////////////////////////////////////////////////////////////////
// CCardElem 
//////////////////////////////////////////////////////////////////////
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

	m_dwItemType	= ITYPE_CARD;
}

CCardElem& CCardElem::operator = ( CCardElem & ce )
{
	CItemBase::operator =( ce );

	m_dwSex 	= ce.m_dwSex;
	m_dwHairMesh = ce.m_dwHairMesh;
	m_dwSkinSet	= ce.m_dwSkinSet;
	memcpy( m_adwEquipment, ce.m_adwEquipment, sizeof(m_adwEquipment) );
	strcpy( m_szName, ce.m_szName );
	m_dwUserId	= ce.m_dwUserId;
	m_dwCardKeyId	= ce.m_dwCardKeyId;
	m_dwWorldId		= ce.m_dwWorldId;
	m_vTeleportPos	= ce.m_vTeleportPos;
	return *this;
}

//////////////////////////////////////////////////////////////////////
// CCubeElem
//////////////////////////////////////////////////////////////////////
CCubeElem::CCubeElem()
{
	memset( (void*)&m_Skill, 0, sizeof(SKILL) );
	m_dwItemType	= ITYPE_CUBE;
}

CCubeElem& CCubeElem::operator = ( CCubeElem & ce )
{
	CItemBase::operator = ( ce );
	memcpy( &m_Skill, &ce.m_Skill, sizeof(SKILL) );
	return *this;
}

#ifdef __WORLDSERVER
CItemPool*	CItem::m_pPool	= new CItemPool( 512 );
#else	// __WORLDSERVER
#ifndef __BEAST
CItemPool*	CItem::m_pPool	= new CItemPool( 128 );
#endif
#endif	// __WORLDSERVER

//////////////////////////////////////////////////////////////////////
// CItem - 이것은 게임 월드 상에 실제로 등장하는 오브젝트 아이템이다. 
//////////////////////////////////////////////////////////////////////
CItem::CItem()
{
	m_dwType = OT_ITEM;
	m_pItemBase = NULL;
	m_idHolder	= 0;
	m_idOwn = NULL_ID;
	m_dwDropTime = 0;
	m_bDropMob = 0;
#ifdef __WORLDSERVER
	memset(m_pkGroundEventId, 0, sizeof(m_pkGroundEventId));
    m_pkGroundExpiresUnixMs=0;
#endif
	m_dwDropTime = timeGetTime();
#ifdef __XITEMDROP0908
	m_fGroundY = 0;
	m_vDelta.x = m_vDelta.y = m_vDelta.z = 0;
#endif

#if !defined(__NPP_050308)						
	m_idFrom = NULL_ID;
#endif
}

#ifdef __WORLDSERVER
BOOL CItem::IsPkLedgerGround() const
{
	for (size_t i = 0; i < sizeof(m_pkGroundEventId); ++i)
		if (m_pkGroundEventId[i] != 0) return TRUE;
	return FALSE;
}
BOOL CItem::IsPkLedgerGroundActive() const
{
    return IsPkLedgerGround()&&PkJournalTimeV1::Active(m_pkGroundExpiresUnixMs,ExpBoxExpiryV1::UtcNowMs());
}
BOOL CItem::SetPkLedgerGroundEvent(const BYTE* eventId,int64_t expiresUnixMs)
{
    if(!eventId||IsPkLedgerGround()||!PkJournalTimeV1::Active(expiresUnixMs,ExpBoxExpiryV1::UtcNowMs()))return FALSE;
	BOOL nonzero = FALSE;
	for (size_t i = 0; i < sizeof(m_pkGroundEventId); ++i)
		if (eventId[i] != 0) nonzero = TRUE;
	if (!nonzero) return FALSE;
	memcpy(m_pkGroundEventId, eventId, sizeof(m_pkGroundEventId));
    m_pkGroundExpiresUnixMs=expiresUnixMs;
	return TRUE;
}
#endif

void CItem::SetOwner( OBJID id )
{
	m_idOwn = id;	// 이 아이템의 소유가 pAttacker(어태커)꺼란걸 표시.
	m_dwDropTime = ::timeGetTime();	// 드랍 했을당시의 시간을 기록함.
	m_bDropMob = TRUE;		// 몹이 죽어서 떨군 돈은 표시를 해둠.
}


CItem::~CItem()
{
	SAFE_DELETE( m_pItemBase );
#if !defined(__BEAST) && !defined(__ONLINE)
	if( GetWorld() )
	{
#ifdef __V050426_REMOVERESPAWN
	GetWorld()->m_respawner.Increment( GetRespawn(), m_nRespawnType, FALSE );
#else
//{{AFX
	GetWorld()->m_respawner.Increment( GetRespawn(), FALSE );
//}}AFX
#endif
	}
#endif
}

BOOL CItem::Read( CFileIO* pFile )
{
	CObj::Read( pFile );
/*
	m_pItemBase = new CItemElem;

	pFile->Read( m_szName, sizeof( m_szName ) );
	pFile->Read( szDialogFile, sizeof( szDialogFile ) );
	pFile->Read( m_szCharacterKey, sizeof( m_szCharacterKey ) );
	pFile->Read( &m_dwBelligerence, sizeof( m_dwBelligerence ) );
*/
	return TRUE;
}
BOOL CItem::Write( CFileIO* pFile )
{
	CObj::Write( pFile );
/*
	m_pItemBase = new CItemElem;

	pFile->Read( m_szName, sizeof( m_szName ) );
	pFile->Read( szDialogFile, sizeof( szDialogFile ) );
	pFile->Read( m_szCharacterKey, sizeof( m_szCharacterKey ) );
	pFile->Read( &m_dwBelligerence, sizeof( m_dwBelligerence ) );
*/
	return TRUE;
}
#ifdef __XITEMDROP0908
// 아이템을 생성시킬땐 이것을 불러줘야 중력에 의해 떨어진다.
void CItem::SetDelta( float fGroundY, D3DXVECTOR3 &vDelta )
{
	m_fGroundY = fGroundY;
	m_vDelta = vDelta;
}
#endif // xItemDrop0908

void CItem::Process( FLOAT fElapsedTime )
{
#ifdef __V050426_REMOVERESPAWN
	CCtrl::Process( fElapsedTime );
#else // __V050426_REMOVERESPAWN
//{{AFX
	CObj::Process( fElapsedTime );
//}}AFX
#endif // __V050426_REMOVERESPAWN
#ifdef __CLIENT
	AddAngle( 0.5f );
#ifdef __XITEMDROP0908
	D3DXVECTOR3 vPos = GetPos();

	//--- 비행몹에게 떨어진 좌표는 이처리를 해선 안된다. 
	if( m_fGroundY )	// 이게 0이면 중력처리를 해선 안된다.
	{
		if( vPos.y > m_fGroundY )		// 공중에 떠있느냐?
		{
	//		m_vDelta.y -= 0.005f;		// 이동벡터에 중력 벡터 더함.
			m_vDelta.y -= 0.0075f;		// 이동벡터에 중력 벡터 더함.
		} else
		{
//			m_fGroundY = GetWorld()->GetFullHeight( vPos );		// 땅에 떨어지고 나서 경사면에선 묻힐수가 있으니 한번더 계산.
//			m_fGroundY += 0.25f;
			vPos.y = m_fGroundY;		// 바닥에 닿은 상태면 지면좌표와 동일하게 맞춤.
			m_vDelta.x = m_vDelta.y = m_vDelta.z = 0;	// 이동벡터는 없어짐. 튀기게 하려면 이렇게 하면 안된다.
			SetPos( vPos );				// 최종 좌표 세팅.
		}

		// 이동벡터가 없으면 더해줄필요 없다.
		if( m_vDelta.x == 0 && m_vDelta.y == 0 && m_vDelta.z == 0 )
		{
			// 현재 좌표가 변경될 필요 없다.
		} else
		{
			m_vDelta.x = m_vDelta.z = 0;		// 여기에 값 넣지말것.
			vPos += m_vDelta;			// 이동 벡터를 더함.
			SetPos( vPos );
		}
	}
#endif // xItemDrop0908
#endif // Client

#ifdef __WORLDSERVER
    if(IsPkLedgerGround())
    {
        if(!IsPkLedgerGroundActive())Delete();
        return; // PK ledger uses its original absolute expiry, not native mob-loot TTL.
    }
#ifdef __SCHOOL0701
	if( g_eLocal.GetState( EVE_SCHOOL ) )
		return;
#endif	// __SCHOOL0701
#ifdef __XSKILL1206
	if( (int)g_tmCurrent - (int)m_dwDropTime > MIN( 10 ) )
#else
	if( timeGetTime() - m_dwDropTime > MIN( 10 ) )
#endif
		Delete();
#endif	// __WORLDSERVER
}

void CItem::Render( LPDIRECT3DDEVICE9 pd3dDevice )
{
	ItemProp *pItemProp = GetProp();
	if( pItemProp && pItemProp->nReflect > 0 )
	{
		// 주의!!! : m_pModel이 CModelObject라는것을 가정하고 한것이다. 아니라면 이렇게 쓰면 안된다.
		((CModelObject*)m_pModel)->SetEffect( 0, XE_REFLECT );	
	}

	CObj::Render( pd3dDevice );
	if( !(rand() % 50) )
		CreateSfx( pd3dDevice, XI_GEN_ITEM_SHINE01, GetPos() );
#ifdef __BEAST
	if( m_respawnInfo.m_dwIndex )
		RenderRect( pd3dDevice, m_respawnInfo.m_rect, RECTCOLOR_ITEM );
#endif
}

void CItem::RenderName( LPDIRECT3DDEVICE9 pd3dDevice, CD3DFont* pFont, DWORD dwColor )
{
#ifndef __WORLDSERVER
	// 월드 좌표를 스크린 좌표로 프로젝션 한다.
	D3DXVECTOR3 vOut, vPos = GetPos(), vPosHeight;
    D3DVIEWPORT9 vp;
	const BOUND_BOX* pBB = m_pModel->GetBBVector();
    pd3dDevice->GetViewport( &vp );
	D3DXMATRIX matTrans;
	D3DXMATRIX matWorld;
	D3DXMatrixIdentity(&matWorld);
	D3DXMatrixTranslation( &matTrans, vPos.x, vPos.y, vPos.z );
	D3DXMatrixMultiply( &matWorld, &matWorld, &m_matScale );
	D3DXMatrixMultiply( &matWorld, &matWorld, &m_matRotation );
	D3DXMatrixMultiply( &matWorld, &matWorld, &matTrans );
	
	vPosHeight = pBB->m_vPos[0];
	vPosHeight.x = 0;
	vPosHeight.z = 0;
	
	D3DXVec3Project( &vOut, &vPosHeight, &vp, &GetWorld()->m_matProj,
		&GetWorld()->m_pCamera->m_matView, &matWorld);
	vOut.x -= pFont->GetTextExtent( m_pItemBase->GetProp()->szName ).cx / 2;
	pFont->DrawText( vOut.x + 1, vOut.y + 1, 0xff000000, m_pItemBase->GetProp()->szName	);
	pFont->DrawText( vOut.x, vOut.y, dwColor, m_pItemBase->GetProp()->szName );
	return;
#endif	// __WORLDSERVER
}

#ifdef __PIERCING_SM_TIME
#include "SocketEffects173.h"
void CItemElem::GetPiercingAvail( PPIERCINGAVAIL pPiercingAvail )
{
    if( !pPiercingAvail ) return;
    SocketEffects173::Accumulate( m_piercingInfo, *pPiercingAvail );
}
#endif	// __PIERCING_SM_TIME