#include "stdafx.h"
#include <memory>
#include "defineText.h"
#include "defineSkill.h"
#include "defineSound.h"
#include "defineItem.h"
//#include "defineAttribute.h"
#include "ModelObject.h"
#include "authorization.h"
#include "CreateObj.h"
#include "lang.h"

#ifdef __CLIENT
 #include "DPClient.h"
 #include "DialogMsg.h"
 extern	CDPClient	g_DPlay;
 #include "GuildRender.h"
#else	// __CLIENT
 #ifdef __WORLDSERVER
  #include "User.h"
  #include "WorldMng.h"
  #include "DPSrvr.h"
  #include "DPCoreClient.h"
  #include "dpdatabaseclient.h"
  extern	CUserMng	g_UserMng;
  extern	CWorldMng	g_WorldMng;
  extern	CDPSrvr		g_DPSrvr;
  extern	CDPDatabaseClient	g_dpDBClient;
  extern	CDPCoreClient	g_DPCoreClient;
 #endif	// __WORLDSERVER
#endif	// __CLIENT
  
#include "party.h"
extern	CPartyMng	g_PartyMng;

#ifdef __NEWGUILD
 #include "guild.h"
 #include "guildwar.h"
 extern	CGuildMng	g_GuildMng;
 extern	CGuildWarMng	g_GuildWarMng;
#endif	// __NEWGUILD


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BYTE  nMaleHairColor[10][3] = { 
	{ 144,  99,  101 },
	{ 100, 107, 125 },
	{ 158,119,109 },
	{ 199,156,100 },
	{ 100,123,117 },
	{ 100,100,100 },
	{ 100,100,100 },
	{ 100,100,100 },
	{ 100,100,100 },
	{ 100,100,100 } 
};

BYTE  nFeMaleHairColor[10][3] = { 
	{ 250,250,90 },
	{ 250,250,90 },
	{ 147,118,103 },
	{ 125,67,59 },
	{ 213,130,100 },
	{ 100,100,100 },
	{ 100,100,100 },
	{ 100,100,100 },
	{ 100,100,100 },
	{ 100,100,100 } 
};

#define TEX_PART_HAIR( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleHair01.dds"  ) : _T( "Part_femaleHair01.dds"  ) )
//#define TEX_PART_HEAD( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleHead01.dds"  ) : _T( "Part_femaleHead01.dds"  ) )
#define TEX_PART_UPPER( nSex ) ( nSex == SEX_MALE ? _T( "Part_maleUpper01.dds" ) : _T( "Part_femaleUpper01.dds" ) )
#define TEX_PART_LOWER( nSex ) ( nSex == SEX_MALE ? _T( "Part_maleLower01.dds" ) : _T( "Part_femaleLower01.dds" ) )

#define PARTSMESH_HAIR( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleHair%02d.o3d" ) : _T( "Part_femaleHair%02d.o3d" ) )
#define PARTSMESH_HEAD( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleHead%02d.o3d" ) : _T( "Part_femaleHead%02d.o3d" ) )
#define PARTSMESH_UPPER( nSex ) ( nSex == SEX_MALE ? _T( "Part_maleUpper.o3d"    ) : _T( "Part_femaleUpper.o3d"    ) )
#define PARTSMESH_LOWER( nSex ) ( nSex == SEX_MALE ? _T( "Part_maleLower.o3d"    ) : _T( "Part_femaleLower.o3d"    ) )
#define PARTSMESH_HAND( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleHand.o3d"     ) : _T( "Part_femaleHand.o3d"     ) )
#define PARTSMESH_FOOT( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleFoot.o3d"     ) : _T( "Part_femaleFoot.o3d"     ) )

#define PARTSTEX_HAIR( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleHair%02d.dds"  ) : _T( "Part_femaleHair%02d.dds"  ) )
//#define PARTSTEX_HEAD( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleHead%02d.dds"  ) : _T( "Part_femaleHead%02d.dds"  ) )
#define PARTSTEX_UPPER( nSex ) ( nSex == SEX_MALE ? _T( "Part_maleUpper%02d.dds" ) : _T( "Part_femaleUpper%02d.dds" ) )
#define PARTSTEX_LOWER( nSex ) ( nSex == SEX_MALE ? _T( "Part_maleLower%02d.dds" ) : _T( "Part_femaleLower%02d.dds" ) )
#define PARTSTEX_HAND( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleHand.dds"      ) : _T( "Part_femaleHand.dds"      ) )
#define PARTSTEX_FOOT( nSex )  ( nSex == SEX_MALE ? _T( "Part_maleFoot.dds"      ) : _T( "Part_femaleFoot.dds"      ) )

// 머리카락 모양과 색 바꾸기  
void CMover::SetHair( int nHair )
{
	if( nHair < MAX_HAIR )
	{
		m_dwHairMesh = nHair;
		CModelObject* pModel = (CModelObject*)m_pModel;
		TCHAR lpszTemp[ 64 ];
		// Hair
		_stprintf( lpszTemp, PARTSMESH_HAIR( GetSex() ), m_dwHairMesh + 1 );
		pModel->LoadElement( lpszTemp, PARTS_HAIR );
		_stprintf( lpszTemp, PARTSTEX_HAIR( GetSex() ), 0 /*nHairColor*/ + 1 );
		pModel->ChangeTexture( PARTS_HAIR, TEX_PART_HAIR( GetSex() ), lpszTemp );
	}
}

void  CMover::SetHairColor( FLOAT r, FLOAT g, FLOAT b )
{ 
	if( ( r == 1.0f && g == 1.0f && b == 1.0f ) || 
		( fabs( r - 1.0f ) < 0.001f && fabs( g - 1.0f ) < 0.001f && fabs( b - 1.0f ) < 0.001f ) )
	{
		if( GetSex() == SEX_MALE )
		{
			m_fHairColorR = (nMaleHairColor[m_dwHairMesh][0])/255.f;
			m_fHairColorG = (nMaleHairColor[m_dwHairMesh][1])/255.f;
			m_fHairColorB = (nMaleHairColor[m_dwHairMesh][2])/255.f;
		}
		else
		{
			m_fHairColorR = (nFeMaleHairColor[m_dwHairMesh][0])/255.f;
			m_fHairColorG = (nFeMaleHairColor[m_dwHairMesh][1])/255.f;
			m_fHairColorB = (nFeMaleHairColor[m_dwHairMesh][2])/255.f;
		}
	}
	else
	{
		m_fHairColorR = ( r < 0.3f ) ? 0.3f : r;
		m_fHairColorG = ( g < 0.3f ) ? 0.3f : g;
		m_fHairColorB = ( b < 0.3f ) ? 0.3f : b;
	}
	
	m_dwHairColor = D3DCOLOR_COLORVALUE( m_fHairColorR, m_fHairColorG, m_fHairColorB, 1.0f );
}


void CMover::SetHairColor( DWORD dwHairColor )
{
	m_dwHairColor = dwHairColor;
	m_fHairColorR = ((dwHairColor>>16) & 0xff) / 255.f;
	m_fHairColorG = ((dwHairColor>>8) & 0xff)  / 255.f;
	m_fHairColorB = ((dwHairColor) & 0xff)     / 255.f;

	if( ( m_fHairColorR == 1.0f && m_fHairColorG == 1.0f && m_fHairColorB == 1.0f ) || 
		( fabs( m_fHairColorR - 1.0f ) < 0.001f && fabs( m_fHairColorG - 1.0f ) < 0.001f && fabs( m_fHairColorB - 1.0f ) < 0.001f ) )
	{
		if( GetSex() == SEX_MALE )
		{
			m_fHairColorR = (nMaleHairColor[m_dwHairMesh][0])/255.f;
			m_fHairColorG = (nMaleHairColor[m_dwHairMesh][1])/255.f;
			m_fHairColorB = (nMaleHairColor[m_dwHairMesh][2])/255.f;
		}
		else
		{
			m_fHairColorR = (nFeMaleHairColor[m_dwHairMesh][0])/255.f;
			m_fHairColorG = (nFeMaleHairColor[m_dwHairMesh][1])/255.f;
			m_fHairColorB = (nFeMaleHairColor[m_dwHairMesh][2])/255.f;
		}

	}

	m_dwHairColor = D3DCOLOR_COLORVALUE( m_fHairColorR, m_fHairColorG, m_fHairColorB, 1.0f );
}

// 표정 바꾸기 
void CMover::SetHead( int nHead )
{
	if( nHead < MAX_HEAD )
	{
		m_dwHeadMesh = nHead;
		CModelObject* pModel = (CModelObject*)m_pModel;
		TCHAR lpszTemp[ 64 ];
		// Hair
		_stprintf( lpszTemp, PARTSMESH_HAIR( GetSex() ), m_dwHeadMesh + 1 );
		pModel->LoadElement( lpszTemp, PARTS_HEAD );
	}
}
void CMover::SetSkinSet( int nSkinSet )
{
	if( nSkinSet < 2 )
	{
		m_dwSkinSet = nSkinSet;
#ifdef __CLIENT
		UpdateParts();
#endif
	}
}


// 이 함수는 전체 의상을 새로 완성하도록 한다.
// 보통 이 함수는 처음에 캐릭터를 생성할 때 한번 호출한다.
void CMover::UpdateParts( BOOL bFakeParts )
{
#ifdef __V050322_CACHEQUEST
	UpdateParts( GetSex(), m_dwSkinSet, m_dwFace, m_dwHairMesh, m_dwHeadMesh, 
				 m_adwEquipment, (CModelObject*)m_pModel, bFakeParts ? NULL : &m_Inventory, GetProp()->bIfParts, this );
#else // __V050322_CACHEQUEST
//{{AFX
	UpdateParts( GetSex(), m_dwSkinSet, m_dwFace, m_dwHairMesh, m_dwHeadMesh, 
				 m_adwEquipment, (CModelObject*)m_pModel, bFakeParts ? NULL : &m_Inventory, GetProp()->bIfParts );
//}}AFX
#endif // __V050322_CACHEQUEST
	((CModelObject*)m_pModel)->RestoreDeviceObjects();
	UpdateBoundBox();
	UpdateParam();
}

ItemProp* GetInventoryProp( LPDWORD padwEquipment, CItemContainer< CItemElem  >* pInventory, int nParts )
{
	CItemElem* pItemElem = NULL;
	ItemProp* pItemProp = NULL;

	if( pInventory == NULL ) // fake only
	{
		if( padwEquipment[ nParts ] != NULL_ID ) 
			pItemProp = prj.GetItemProp( padwEquipment[ nParts ] );
	}
	else
	{
#ifdef __VOPTEQUIP
		pItemElem = pInventory->GetEquip( nParts );
#else
		pItemElem = pInventory->GetAtId( padwEquipment[ nParts ] );
#endif
		if( pItemElem )
			pItemProp = pItemElem->GetProp();
	}

	return pItemProp;
}
static bool IsNonVisualJewelryV1(int part)
{
    return part==PARTS_NECKLACE1 || part==PARTS_RING1 || part==PARTS_RING2 ||
        part==PARTS_EARRING1 || part==PARTS_EARRING2;
}
#ifdef __YPARTS_EX
static void ApplyFashionLayerFlags(CModelObject* pModel,
    LPDWORD equipment, CItemContainer<CItemElem>* inventory, BOOL bIfParts )
{
	if(!pModel || !bIfParts || (!equipment && !inventory))return;
	// V15 costume layering: fashion replaces visible armor but keeps its effects.
	const int fashionParts[5] = { PARTS_HAT, PARTS_CLOTH, PARTS_GLOVE, PARTS_BOOTS, PARTS_CLOAK2 };
	const int armorParts[5] = { PARTS_CAP, PARTS_UPPER_BODY, PARTS_HAND, PARTS_FOOT, PARTS_CLOAK };
	for( int fashionIndex = 0; fashionIndex < 5; ++fashionIndex )
	{
		O3D_ELEMENT* armor = pModel->GetParts( armorParts[fashionIndex] );
		O3D_ELEMENT* fashion = pModel->GetParts( fashionParts[fashionIndex] );
        const bool visibleFashion=fashion && fashion->m_pObject3D;
        if(visibleFashion) fashion->m_nEffect &= ~XE_HIDE;
		if( armor && armor->m_pObject3D )
		{
			if( visibleFashion )
				armor->m_nEffect |= XE_HIDE;
			else
				armor->m_nEffect &= ~XE_HIDE;
		}
	}
#ifdef __CLIENT
    const int body=pModel->GetObject3D(PARTS_CLOTH)?PARTS_CLOTH:PARTS_UPPER_BODY;
    ItemProp* bodyProp=GetInventoryProp(equipment,inventory,body);
    if(bodyProp && bodyProp->dwExclusive==PARTS_LOWER_BODY)
        pModel->SetEffect(PARTS_LOWER_BODY,XE_HIDE);
    else pModel->SetEffectOff(PARTS_LOWER_BODY,XE_HIDE);
#ifdef __YHAIR_HIDE
    const int headPart=pModel->GetObject3D(PARTS_HAT)?PARTS_HAT:PARTS_CAP;
    ItemProp* headProp=GetInventoryProp(equipment,inventory,headPart);
    pModel->SetEffectOff(PARTS_HAIR,XE_HIDE);
    pModel->SetEffectOff(PARTS_HEAD,XE_HIDE);
    if(headProp)
    {
        if(headProp->dwBasePartsIgnore==PARTS_HEAD)
        {
            pModel->SetEffect(PARTS_HEAD,XE_HIDE);
            pModel->SetEffect(PARTS_HAIR,XE_HIDE);
        }
        else if(headProp->dwBasePartsIgnore==PARTS_HAIR)
            pModel->SetEffect(PARTS_HAIR,XE_HIDE);
    }
#endif
#endif
}

static void ApplyFashionVisibility(CModelObject* pModel,int nSex,int nSkinSet,
    LPDWORD equipment,CItemContainer<CItemElem>* inventory,BOOL bIfParts)
{
    if(!pModel)return;
#ifdef __CLIENT
    if(bIfParts && (equipment || inventory))
    {
        const int body=pModel->GetObject3D(PARTS_CLOTH)?PARTS_CLOTH:PARTS_UPPER_BODY;
        ItemProp* bodyProp=GetInventoryProp(equipment,inventory,body);
        const bool covered=bodyProp && bodyProp->dwExclusive==PARTS_LOWER_BODY;
        if(!covered && !pModel->GetObject3D(PARTS_LOWER_BODY) &&
           !GetInventoryProp(equipment,inventory,PARTS_LOWER_BODY))
        {
            pModel->LoadElement(PARTSMESH_LOWER(nSex),PARTS_LOWER_BODY);
            TCHAR skin[64];
            _stprintf(skin,PARTSTEX_LOWER(nSex),nSkinSet+1);
            pModel->ChangeTexture(PARTS_LOWER_BODY,TEX_PART_LOWER(nSex),skin);
        }
    }
#endif
    ApplyFashionLayerFlags(pModel,equipment,inventory,bIfParts);
}
#ifdef __CLIENT
void CMover::PrepareFashionForRender(CModelObject* model)
{
    if(!IsPlayer() || !GetProp() || !GetProp()->bIfParts)return;
    ApplyFashionLayerFlags(model,m_adwEquipment,
        IsActiveMover()?&m_Inventory:NULL,TRUE);
}
#endif
#endif
#ifdef __V050322_CACHEQUEST
void CMover::UpdateParts( int nSex, int nSkinSet, int nFace, int nHairMesh, int nHeadMesh, LPDWORD padwEquipment, CModelObject* pModel, CItemContainer< CItemElem  >* pInventory, BOOL bIfParts, CMover* pMover )
#else // __V050322_CACHEQUEST
//{{AFX
void CMover::UpdateParts( int nSex, int nSkinSet, int nFace, int nHairMesh, int nHeadMesh, LPDWORD padwEquipment, CModelObject* pModel, CItemContainer< CItemElem  >* pInventory, BOOL bIfParts )
//}}AFX
#endif // __V050322_CACHEQUEST
{
#ifdef __XDEBUG
	if( pModel == NULL )
	{
		LPCTSTR szErr = Error( "CMover::UpdateParts : pModel이 NULL" );
		ADDERRORMSG( szErr );
		return;
	}
#endif
	// 기본 부위(속살, 헤어, 등등)을 세팅한다.
	//LPSKINSET lpSkinset = prj.m_PartsMng.GetSkinSet( nSex, nSkinSet );
	//LPCTSTR lpHair = prj.m_PartsMng.GetHairMeshName( nSex, nHairMesh );
	TCHAR lpszTemp[ 64 ];
	if( bIfParts )
	{
		// Hair
		_stprintf( lpszTemp, PARTSMESH_HAIR( nSex ), nHairMesh + 1 );
		pModel->LoadElement( lpszTemp, PARTS_HAIR );
		// Head
		_stprintf( lpszTemp, PARTSMESH_HEAD( nSex ), nHeadMesh + 1 );
		pModel->LoadElement( lpszTemp, PARTS_HEAD );
	}
	// 먼저 익스크루시브 오브젝트를 TakeOff한다.
	BOOL abExclusiveParts[ MAX_HUMAN_PARTS ];
	ZeroMemory( abExclusiveParts, sizeof( abExclusiveParts ) );
	int i = 0;
	for( i = 0; i < MAX_HUMAN_PARTS; i++ )
	{
		if( i == PARTS_HAIR || i == PARTS_HEAD  )//|| i == PARTS_CAP || i == PARTS_HAND || i == PARTS_FOOT )
			continue;
		DWORD dwParts = -1;
		CItemElem* pItemElem = NULL;
		ItemProp* pItemProp = NULL;
		// 프로퍼티 꺼냄
		pItemProp = GetInventoryProp( padwEquipment, pInventory, i );

		// 익스클루시브가 있을때
		if( pItemProp && pItemProp->dwExclusive != NULL_ID )
		{
			pModel->TakeOffParts( pItemProp->dwExclusive );	// 익스클루시브를 제거
//#ifdef __NPP_050308
//			ItemProp *pExProp = GetInventoryProp( padwEquipment, pInventory, pItemProp->dwExclusive );
//			if( pExProp && pExProp->dwItemKind3 == IK3_YOYO )		// 제거될 익스클루시브가 요요면 추가처리.
//			{
//				pModel->TakeOffParts( PARTS_LWEAPON );		// 왼손에 있던 요요모델까지 없앰.
//			}
//#endif
			abExclusiveParts[ pItemProp->dwExclusive ] = TRUE;		// 익스클루시브 된넘을 기억.
		}
	}
	// 장착부위를 세팅한다.
	for( i = 0; i < MAX_HUMAN_PARTS; i++ )
	{
		if( i == PARTS_HAIR || i == PARTS_HEAD  )//|| i == PARTS_CAP || i == PARTS_HAND || i == PARTS_FOOT )
			continue;
		DWORD dwParts = -1;
		CItemElem* pItemElem = NULL;
		ItemProp* pItemProp = NULL;
		if( pInventory == NULL ) // fake only
		{
			if( padwEquipment[ i ] != NULL_ID ) 
				pItemProp = prj.GetItemProp( padwEquipment[ i ] );
		}
		else
		{
#ifdef __VOPTEQUIP
			pItemElem = pInventory->GetEquip( i );//AtId( padwEquipment[ i ] );
#else
			pItemElem = pInventory->GetAtId( padwEquipment[ i ] );
#endif
			if( pItemElem )
				pItemProp = pItemElem->GetProp();
		}
        if(IsNonVisualJewelryV1(i)) {
            pModel->TakeOffParts(i);
            continue;
        }
		TCHAR szPartsName[ 128 ];

		// 각 파츠의 o3d를 로딩.
		if( pItemProp )
		{
			if( pItemProp->bPartsFile == TRUE )
				prj.m_modelMng.MakePartsName( szPartsName, _T( "part" ), pItemProp->dwID, nSex );
			else
				prj.m_modelMng.MakeModelName( szPartsName, OT_ITEM, pItemProp->dwID );
			//prj.m_modelMng.MakePartsName( szPartsName, _T( "item" ), pItemProp->dwID );
			if( bIfParts || ( i == PARTS_RWEAPON || i == PARTS_LWEAPON || i == PARTS_SHIELD ) )
			{
#ifdef __11_MONTH_JOB_PRO
				pModel->LoadElement( szPartsName, i /*pItemProp->dwParts*/ );
#else
				pModel->LoadElement( szPartsName, pItemProp->dwParts );
#endif
			}
		}


		if( abExclusiveParts[ i ] == FALSE )
		{
			switch( i )
			{
			case PARTS_RWEAPON: 
#ifdef  __V050322_CACHEQUEST
				// 변신 캐릭터는 장착 무기를 볼 수 없게 하자(파츠 장착만 못함. 수치 계산은 적용됨)
				if( pItemProp && ( pMover == NULL || ( pMover && pMover->IsDisguise() == FALSE ) ) )
#else
//{{AFX
				if( pItemProp )	
//}}AFX
#endif
				{
					switch( pItemProp->dwItemKind3 )
					{
					case IK3_KNUCKLEHAMMER:
						((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRArmIdx() );
						break;
#ifdef __ACROBAT_0504
					case IK3_BOW:
						((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
						break;
					case IK3_YOYO:
						((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
						pModel->LoadElement( szPartsName, PARTS_LWEAPON );
						((CModelObject*)pModel)->SetParent( PARTS_LWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
						break;
#endif // ACROBAT_0504
					default:
						((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
					}
//					if( pItemProp->dwItemKind3 == IK3_KNUCKLEHAMMER )
//						((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRArmIdx() );
//					else
//						((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
				}
				else 
					pModel->TakeOffParts( i );
				break;
			case PARTS_LWEAPON: 
#ifdef  __V050322_CACHEQUEST
				// 변신 캐릭터는 장착 무기를 볼 수 없게 하자(파츠 장착만 못함. 수치 계산은 적용됨)
				if( pItemProp && ( pMover == NULL || ( pMover && pMover->IsDisguise() == FALSE ) ) )
#else
//{{AFX
				if( pItemProp )	
//}}AFX
#endif
				{
					((CModelObject*)pModel)->SetParent( PARTS_LWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
				}
				else 
					pModel->TakeOffParts( i );
				break;
			case PARTS_SHIELD: 
#ifdef  __V050322_CACHEQUEST
				// 변신 캐릭터는 장착 무기를 볼 수 없게 하자(파츠 장착만 못함. 수치 계산은 적용됨)
				if( pItemProp && ( pMover == NULL || ( pMover && pMover->IsDisguise() == FALSE ) ) )
#else
//{{AFX
				if( pItemProp )	
//}}AFX
#endif
					((CModelObject*)pModel)->SetParent( PARTS_SHIELD, ((CModelObject*)pModel)->GetLArmIdx() );
				else 
					pModel->TakeOffParts( i );
				break;
			case PARTS_UPPER_BODY:
				if( bIfParts )
					if( pItemProp == NULL )	
						pModel->LoadElement( PARTSMESH_UPPER( nSex ), PARTS_UPPER_BODY );
				break;
			case PARTS_LOWER_BODY:
				if( bIfParts )
					if( pItemProp == NULL ) 
						pModel->LoadElement( PARTSMESH_LOWER( nSex ), PARTS_LOWER_BODY );
				break;
			case PARTS_HAND:
				if( bIfParts )
					if( pItemProp == NULL ) 
						pModel->LoadElement( PARTSMESH_HAND( nSex ), PARTS_HAND );
				break;
			case PARTS_FOOT:
				if( bIfParts )
					if( pItemProp == NULL ) 
						pModel->LoadElement( PARTSMESH_FOOT( nSex ), PARTS_FOOT );
				break;
			default:
				if( bIfParts )
				{
					if( pItemProp == NULL ) 
						pModel->TakeOffParts( i );
				}

			}
		}
	}
#ifdef __YPARTS_EX
	ApplyFashionVisibility( pModel, nSex, nSkinSet, padwEquipment, pInventory, bIfParts );
#endif
} 
// 장비를 장착한다. 여기서 의상 교체 작업을 해준다.
// nOption은 Fake아이템 장착때만 쓰인다. - xuzhu -
#ifdef __XOPT0617
BOOL CMover::DoEquip( int nSex, int nSkinSet, 
					  CItemElem* pItemElem, int nPart, DWORD dwItemIndex, int nOption, CItemContainer< CItemElem  >* pInventory, 
					  LPDWORD padwEquipment, CModelObject* pModel, BOOL bEquip, CMover *pMover ) 
#else
BOOL CMover::DoEquip( int nSex, int nSkinSet, 
					  CItemElem* pItemElem, int nPart, DWORD dwItemIndex, int nOption, CItemContainer< CItemElem  >* pInventory, 
					  LPDWORD padwEquipment, int *paEquipOption, CModelObject* pModel, BOOL bEquip, CMover *pMover ) 
#endif
{
	ItemProp* pItemProp = pItemElem ? pItemElem->GetProp() : prj.GetItemProp( dwItemIndex );
	DWORD dwIndex = pItemElem ? pItemElem->m_dwObjIndex : 0;
	DWORD dwParts = pItemProp->dwParts;
	BOOL bIfParts = pMover ? pMover->GetProp()->bIfParts : 0;
	TCHAR lpszTemp[ 64 ];
	BOOL bFake = (pInventory == NULL) ? TRUE : FALSE;
	if( dwParts == NULL_ID )
		return FALSE;

	// 반지/귀걸이 벗을때 처리.
	if( !bEquip )
	{
		if( dwParts == PARTS_RING1 || dwParts == PARTS_EARRING1 )
		{
			CItemElem *pItemElemTemp;
			
			if( pInventory )
			{
				pItemElemTemp = (CItemElem*)pInventory->GetEquip( dwParts );
				if( pItemElemTemp != pItemElem )
					dwParts = pItemProp->dwPartsub;
			}
		}
	}
	// 쌍칼(이도류) 처리.
	if( pItemProp && pItemProp->dwHanded == HD_ONE && pItemProp->dwParts == PARTS_RWEAPON )	// 원핸드 무기를 차려고 하는가?
	{
		if( bEquip )
		{
			// 디폴트는 장착위치 오른손
			// 왼손에 무기가 가야하는 상황을 검사
			ItemProp *pProp = pMover->GetEquipItemProp( pInventory, padwEquipment, PARTS_RWEAPON );
			if( pMover->GetJob() == JOB_BLADE )	// 쌍칼속성
			{
				if( pItemProp->dwID != II_WEA_KNU_ISHOFIST )
				{
					if( pProp && pProp->dwHanded == HD_ONE )	// 오른손에 무기가 있냐? 그 무기가 원핸드냐
					{
						if( pMover->GetEquipItemProp( pInventory, padwEquipment, PARTS_SHIELD ) == NULL )	//왼손에 방패없냐?
							dwParts = PARTS_LWEAPON;		// 장착위치를 왼손으로 바꿈
					} 
				}
			}

#ifdef __NPP_050308
			if( pProp && pProp->dwItemKind3 == IK3_YOYO )		// 오른손에 무기가 요요였으면
				pModel->TakeOffParts( PARTS_LWEAPON );			// 왼손에 요요모델도 삭제함. 오른손모델은 밑에서 자동으로 
#endif
			
		} else
		{
			// 해제시도.
#ifdef __XDUALEQUIP
			if( nPart >= 0  )		// 파츠를 직접 지정했을때만
				dwParts = nPart;	// 해제하라고 한 부위를 해제시킨다.
#else
			// 왼손에 무기가 있다면 왼손먼저 해제
			if( pMover->GetEquipItemProp( pInventory, padwEquipment, PARTS_LWEAPON ) )		// 왼손에 무기 있냐?
				dwParts = PARTS_LWEAPON;
#endif
		}
	}
	
#ifndef __WORLDSERVER	// <<<< 월드에서 처리안하면 메모리 리크 나지 않나? -xuzhu-
	((CModelObject*)pModel)->TakeOffParts( dwParts );	
#endif
#ifdef __NPP_050308
	if( pItemProp && pItemProp->dwItemKind3 == IK3_YOYO )	// 벗으려던 무기가 요요였으면
		pModel->TakeOffParts( PARTS_LWEAPON );		// 왼손에 있던 요요모델도 없애준다.
#endif


	if( bEquip )	// 장착하려 할때만...
	{
		ItemProp *pHandItemProp	= NULL;
		ItemProp *pLHandItemProp = NULL;

		// 들고있는 무기 프로퍼티 꺼냄.
		pHandItemProp = pMover->GetEquipItemProp( pInventory, padwEquipment, PARTS_RWEAPON );		// 오른손 무기 프로퍼티.
		pLHandItemProp = pMover->GetEquipItemProp( pInventory, padwEquipment, PARTS_LWEAPON );		// 왼손 무기 프로퍼티.
		
		// 조건검사.
		if( pItemProp->dwItemKind3 == IK3_SHIELD )	// 방패류를 착용하려 했을때
		{
			if( pHandItemProp && pHandItemProp->dwHanded == HD_TWO )		// 손에 쥐고 있는게 투핸드면.
			{
				if( pInventory )
				{
					CItemElem *pItemElemOld = pInventory->GetEquip( PARTS_RWEAPON );
					if( pInventory->UnEquip( PARTS_RWEAPON ) == FALSE )	
						return FALSE;
#ifdef __WORLDSERVER
					// 투핸드 무기벗김
					if( pItemElemOld )
					{
						ItemProp *pOldItemProp = pItemElemOld->GetProp();
						pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );
						g_UserMng.AddDoEquip( pMover, -1, pItemElemOld->m_dwObjId, pItemElemOld->m_dwItemId, pItemElemOld->GetAttrOption(), (BYTE)FALSE );
					}
#endif // worldserver
					if( padwEquipment ) padwEquipment[ PARTS_RWEAPON ] = NULL_ID;
				} else
				{
					if( padwEquipment )
						padwEquipment[ PARTS_RWEAPON ] = NULL_ID;
				}
				pModel->TakeOffParts( PARTS_RWEAPON );
#ifdef __NPP_050308
				if( pHandItemProp->dwItemKind3 == IK3_YOYO )	// 들고 있던 무기가 요요였으면
					pModel->TakeOffParts( PARTS_LWEAPON );		// 왼손에 있던 요요모델도 없애준다.
#endif
			}
			else
			if( pLHandItemProp && pLHandItemProp->dwParts == PARTS_RWEAPON )	// 왼손에 무기가 쥐어져있으면. 왼손에 드는 무기도 PARTS이름은 모두 RWEAPON이다.
			{
				if( pInventory )
				{
					CItemElem *pItemElemOld = pInventory->GetEquip( PARTS_LWEAPON );
					if( pInventory->UnEquip( PARTS_LWEAPON ) == FALSE )	
						return FALSE;
#ifdef __WORLDSERVER
					// 왼손 무기벗김
					if( pItemElemOld )
					{
						ItemProp *pOldItemProp = pItemElemOld->GetProp();
						pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );
						g_UserMng.AddDoEquip( pMover, PARTS_LWEAPON, pItemElemOld->m_dwObjId, pItemElemOld->m_dwItemId, pItemElemOld->GetAttrOption(), (BYTE)FALSE );
					}
#endif // worldserver
					
					if( padwEquipment ) padwEquipment[ PARTS_LWEAPON ] = NULL_ID;
				} else
				{
					if( padwEquipment )
						padwEquipment[ PARTS_LWEAPON ] = NULL_ID;
				}
				pModel->TakeOffParts( PARTS_LWEAPON );
			}
		} // IK3_SHIELD
		if( pItemProp->dwHanded == HD_TWO )		// 장착하려는 무기가 투핸드 였을때
		{
#ifdef __NPP_050308
			if( pHandItemProp && pHandItemProp->dwItemKind3 == IK3_YOYO )	// 들고 있던 무기가 요요였으면
				pModel->TakeOffParts( PARTS_LWEAPON );		// 왼손에 있던 요요모델도 없애준다.
#endif
			if( pInventory == NULL )
			{
				if( padwEquipment[ PARTS_SHIELD ] != NULL_ID )		// 방패가 있었는가 검사해서 있으면 벗김.
				{
					pModel->TakeOffParts( PARTS_SHIELD );
					if( padwEquipment )
						padwEquipment[ PARTS_SHIELD ] = NULL_ID;
				}
				if( padwEquipment[ PARTS_RWEAPON ] != NULL_ID )		// 무기가 있었는가 검사해서 벗김.
				{
					pModel->TakeOffParts( PARTS_RWEAPON );
					if( padwEquipment )
						padwEquipment[ PARTS_RWEAPON ] = NULL_ID;
				}
			}
			else
			{
				CItemElem *pItemElemOld = pInventory->GetEquip( PARTS_SHIELD );
				if( pItemElemOld )
				{
					if( pInventory->UnEquip( PARTS_SHIELD ) == FALSE )	// 방패 벗김
						return FALSE;	// 인벤이 꽉차면 걍 취소
#ifdef __WORLDSERVER
					if( pItemElemOld )	// 기존장비가 있었다면
					{
						ItemProp *pOldItemProp = pItemElemOld->GetProp();
						pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );
						g_UserMng.AddDoEquip( pMover, -1, pItemElemOld->m_dwObjId, pItemElemOld->m_dwItemId, pItemElemOld->GetAttrOption(), (BYTE)FALSE );
					}
#endif
					pModel->TakeOffParts( PARTS_SHIELD );
					if( padwEquipment ) padwEquipment[ PARTS_SHIELD ] = NULL_ID;
				}
				
				pItemElemOld = pInventory->GetEquip( PARTS_RWEAPON );
				if( pInventory->GetEquip( PARTS_RWEAPON ) )
				{
					if( pInventory->UnEquip( PARTS_RWEAPON ) == FALSE )	// 무기벗김
						return FALSE;	// 인벤이 꽉차면 걍 취소
#ifdef __WORLDSERVER
					if( pItemElemOld )	// 기존장비가 있었다면
					{
						ItemProp *pOldItemProp = pItemElemOld->GetProp();
						pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );
						g_UserMng.AddDoEquip( pMover, -1, pItemElemOld->m_dwObjId, pItemElemOld->m_dwItemId, pItemElemOld->GetAttrOption(), (BYTE)FALSE );
					}
#endif
					pModel->TakeOffParts( PARTS_RWEAPON );
					if( padwEquipment ) padwEquipment[ PARTS_RWEAPON ] = NULL_ID;
				}
			}
		} // HD_TWO
	} // bEquip == TRUE

	if( bEquip )
	{
		if( pInventory == NULL )
		{
			// 익스크루시브 아이템 제거 
			if( pItemProp->dwExclusive != NULL_ID )
			{
				pModel->TakeOffParts( pItemProp->dwExclusive );
				if( padwEquipment )
					padwEquipment[ pItemProp->dwExclusive ] = NULL_ID;
			}
			// 페이크 장착 
			if( padwEquipment )
			{
				padwEquipment[ dwParts ] = dwItemIndex;
#ifdef __XOPT0617
#else
				paEquipOption[ dwParts ] = nOption;			// 페이크 아이템의 옵션을 넣어줌.
#endif
			}
		}
		else
		{
			// 익스크루시브 아이템 제거 
			if( pItemProp->dwExclusive != NULL_ID )
			{
				if( pInventory->GetEquip( pItemProp->dwExclusive ) )
					if( pInventory->UnEquip( pItemProp->dwExclusive ) == FALSE )
						return FALSE;
				pModel->TakeOffParts( pItemProp->dwExclusive );
			}
			// 기존 장비 제거 
			if( dwParts == PARTS_RING1 || dwParts == PARTS_EARRING1 )
			{
				DWORD dwElem1 = NULL_ID, dwElem2 = NULL_ID;
#ifdef __VOPTEQUIP
				CItemElem* pItemElemTemp1 = (CItemElem*)pInventory->GetEquip( dwParts );
				CItemElem* pItemElemTemp2 = (CItemElem*)pInventory->GetEquip( dwParts + 1 );
				if( pItemElemTemp1 ) dwElem1 = pItemElemTemp1->m_dwItemId;
				if( pItemElemTemp2 ) dwElem2 = pItemElemTemp2->m_dwItemId;
#else
  				dwElem1 = padwEquipment[dwParts];
				dwElem2 = padwEquipment[dwParts+1];
#endif
				if( dwElem1 != NULL_ID && dwElem2 == NULL_ID )
					dwParts = pItemProp->dwPartsub;
			}

			CItemElem *pItemElemOld = pInventory->GetEquip( dwParts );
			
			if( pItemElemOld )
			{
				//if( pInventory->UnEquip(MAX_INVENTORY + dwParts ) == FALSE )
				if( pInventory->UnEquip( dwParts ) == FALSE )
					return FALSE;
#ifdef __WORLDSERVER
				if( pItemElemOld )	// 기존장비가 있었다면
				{
					ItemProp *pOldItemProp = pItemElemOld->GetProp();

					pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );					

#ifdef __S1201_NEW_SM_CODE
					if( pItemElemOld->m_nResistSMItemId != 0 )	// 유료화 아이템이 셑팅되어 있다면
					{
						pMover->DoSMItemUnEquip( pItemElemOld, dwParts );
					}
#endif // __S1201_NEW_SM_CODE
					
				}
#endif // worldserver
				
			}
			// 새 장비 장착 
			if( TRUE == pInventory->DoEquip( dwIndex, /*MAX_INVENTORY +*/ dwParts ) )
			{
				if( padwEquipment )
					padwEquipment[ dwParts ] = pItemElem->m_dwObjId;

#ifdef __WORLDSERVER
#ifdef __S1201_NEW_SM_CODE
				if( pItemElem && pItemElem->m_nResistSMItemId != 0 ) // 유료화 아이템이 셑팅되어 있다면
				{
					pMover->DoSMItemEquip( pItemElem, dwParts );
				}
#endif // __S1201_NEW_SM_CODE
#endif // __WORLDSERVER
			}
			else
			{
				WriteError( "%s %d", __FILE__, __LINE__ );
				return FALSE;
			}
		}

#ifndef __WORLDSERVER
		TCHAR szPartsName[ 128 ];
		if( pItemProp->bPartsFile == TRUE )
			prj.m_modelMng.MakePartsName( szPartsName, _T( "part" ), pItemProp->dwID, nSex );
		else
			prj.m_modelMng.MakeModelName( szPartsName, OT_ITEM, pItemProp->dwID );
			//prj.m_modelMng.MakePartsName( szPartsName, _T( "item" ), pItemProp->dwID );
		switch( dwParts )
		{
		case PARTS_RWEAPON: 
#ifdef  __V050322_CACHEQUEST
			// 변신 캐릭터는 장착 무기를 볼 수 없게 하자(파츠 장착만 못함. 수치 계산은 적용됨)
			if( pMover == NULL || ( pMover && pMover->IsDisguise() == FALSE ) )
#endif
			{
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
				switch( pItemProp->dwItemKind3 )
				{
				case IK3_KNUCKLEHAMMER:
					((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRArmIdx() );
					break;
	#ifdef __ACROBAT_0504
				case IK3_BOW:
					((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
					break;
				case IK3_YOYO:
					((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
					((CModelObject*)pModel)->LoadElement( szPartsName, PARTS_LWEAPON );
					((CModelObject*)pModel)->SetParent( PARTS_LWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
					break;
	#endif
				default:
					((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
				}
	//			if( pItemProp->dwItemKind3 == IK3_KNUCKLEHAMMER )
	//				((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRArmIdx() );
	//			else
	//				((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
			}
			break;
		case PARTS_LWEAPON: 
#ifdef  __V050322_CACHEQUEST
			// 변신 캐릭터는 장착 무기를 볼 수 없게 하자(파츠 장착만 못함. 수치 계산은 적용됨)
			if( pMover == NULL || ( pMover && pMover->IsDisguise() == FALSE ) )
#endif
			{
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
				((CModelObject*)pModel)->SetParent( PARTS_LWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
			}
			break;
		case PARTS_SHIELD: 
#ifdef  __V050322_CACHEQUEST
			// 변신 캐릭터는 장착 무기를 볼 수 없게 하자(파츠 장착만 못함. 수치 계산은 적용됨)
			if( pMover == NULL || ( pMover && pMover->IsDisguise() == FALSE ) )
#endif
			{
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
				((CModelObject*)pModel)->SetParent( PARTS_SHIELD, ((CModelObject*)pModel)->GetLArmIdx() );
			}
			break;
		case PARTS_UPPER_BODY:
			if( bIfParts )
			{
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
				_stprintf( lpszTemp, PARTSTEX_UPPER( nSex ), nSkinSet + 1 );
				pModel->ChangeTexture( PARTS_UPPER_BODY, TEX_PART_UPPER( nSex ), lpszTemp );
			}
			break;
		case PARTS_LOWER_BODY:
			if( bIfParts )
			{
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
				_stprintf( lpszTemp, PARTSTEX_LOWER( nSex ), nSkinSet + 1 );
				pModel->ChangeTexture( PARTS_LOWER_BODY, TEX_PART_LOWER( nSex ), lpszTemp );
			}
			break;
		default:
			if( bIfParts && !IsNonVisualJewelryV1(dwParts) )
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
			break;
		}
#endif // not WorldServer
	} // 장착.
	else
	// 탈착.
	{
		if( bIfParts )
		{
			if( pItemProp->dwExclusive != NULL_ID )
			{
				switch( pItemProp->dwExclusive )
				{
				case PARTS_UPPER_BODY:
					pModel->LoadElement( PARTSMESH_UPPER( nSex ), PARTS_UPPER_BODY );
					_stprintf( lpszTemp, PARTSTEX_UPPER( nSex ), nSkinSet + 1 );
					pModel->ChangeTexture( PARTS_UPPER_BODY, TEX_PART_UPPER( nSex ), lpszTemp );
					break;
				case PARTS_LOWER_BODY:
					pModel->LoadElement( PARTSMESH_LOWER( nSex ), PARTS_LOWER_BODY );
					_stprintf( lpszTemp, PARTSTEX_LOWER( nSex ), nSkinSet + 1 );
					pModel->ChangeTexture( PARTS_LOWER_BODY, TEX_PART_LOWER( nSex ), lpszTemp );
					break;
				case PARTS_HAND:
					pModel->LoadElement( PARTSMESH_HAND( nSex ), PARTS_HAND );
					break;
				case PARTS_FOOT:
					pModel->LoadElement( PARTSMESH_FOOT( nSex ), PARTS_FOOT );
					break;
				}
			}
		}
		if( pInventory && pInventory->GetEquip( dwParts ) )
		{
			if( pInventory->UnEquip( dwParts ) == FALSE )
			{
#ifdef __WORLDSERVER
				if( TRUE == pMover->IsPlayer() )
					( (CUser*)pMover )->AddDefinedText(TID_GAME_LACKSPACE, "" );
#endif	// __WORLDSERVER				
				return FALSE;
			}

#ifdef __WORLDSERVER
#ifdef __S1201_NEW_SM_CODE
			if( pItemElem && pItemElem->m_nResistSMItemId != 0 )	// 유료화 아이템이 셑팅되어 있다면
			{
				pMover->DoSMItemUnEquip( pItemElem, dwParts );
			}
#endif // __S1201_NEW_SM_CODE
#endif // __WORLDSERVER
		}
		
		if( padwEquipment ) 
		{
			padwEquipment[ dwParts ] = NULL_ID;
#ifdef __XOPT0617
#else
			paEquipOption[ dwParts ] = 0;
#endif
		}

#ifndef __WORLDSERVER
		if( bIfParts )
		{
			switch( dwParts )
			{
			case PARTS_UPPER_BODY:
				pModel->LoadElement( PARTSMESH_UPPER( nSex ), PARTS_UPPER_BODY );
				_stprintf( lpszTemp, PARTSTEX_UPPER( nSex ), nSkinSet + 1 );
				pModel->ChangeTexture( PARTS_UPPER_BODY, TEX_PART_UPPER( nSex ), lpszTemp );
				break;
			case PARTS_LOWER_BODY:
				pModel->LoadElement( PARTSMESH_LOWER( nSex ), PARTS_LOWER_BODY );
				_stprintf( lpszTemp, PARTSTEX_LOWER( nSex ), nSkinSet + 1 );
				pModel->ChangeTexture( PARTS_LOWER_BODY, TEX_PART_LOWER( nSex ), lpszTemp );
				break;
			case PARTS_HAND:
				pModel->LoadElement( PARTSMESH_HAND( nSex ), PARTS_HAND );
				break;
			case PARTS_FOOT:
				pModel->LoadElement( PARTSMESH_FOOT( nSex ), PARTS_FOOT );
				break;
			}
		}
#endif
	} // 탈착
#ifdef __XDUALEQUIP
	// 벗길때
	if( bEquip == FALSE )
	{
		// 위에서 오른손 무기를 해제 했었다. 
		if( nPart == PARTS_RWEAPON )
		{
			if( pInventory )
			{
				if( pInventory->GetEquip( PARTS_LWEAPON ) )	// 왼손에 무기가 남아있다.
				{
					//오른손으로 옮겨줌.

#ifdef __S1201_NEW_SM_CODE
#ifdef __WORLDSERVER
					if( pMover->IsSMMode( SM_RESIST_ATTACK_LEFT ) )
					{
						pMover->m_nAttackResistRight = pMover->m_nAttackResistLeft;
						pMover->m_nAttackResistLeft = 0xff;
						DWORD dwSMTime = pMover->m_dwSMTime[SM_RESIST_ATTACK_LEFT];
						pMover->SetSMMode( SM_RESIST_ATTACK_LEFT, 1 );
						pMover->SetSMMode( SM_RESIST_ATTACK_RIGHT, dwSMTime );
						((CUser*)pMover)->AddResistSMMode( pMover->m_nAttackResistLeft, pMover->m_nAttackResistRight, pMover->m_nDefenseResist );
					}
#endif // __WORLDSERVER
#endif // __S1201_NEW_SM_CODE
					
					int nInvenSize = pInventory->GetSize();
					pInventory->Swap( nInvenSize + PARTS_LWEAPON, nInvenSize + PARTS_RWEAPON );	

 #ifdef __CLIENT
					((CModelObject*)pModel)->MovePart( PARTS_RWEAPON, PARTS_LWEAPON );
					((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
 #endif
				}
			} else
			{	// fake
				if( padwEquipment )
				{
					if( padwEquipment[ PARTS_LWEAPON ] != NULL_ID )
					{
						padwEquipment[ PARTS_RWEAPON ] = padwEquipment[ PARTS_LWEAPON ];	// 왼손걸 오른손으로 옮기고
						padwEquipment[ PARTS_LWEAPON ] = NULL_ID;	// 왼손은 지워주고
 #ifdef __XOPT0617
 #else
						paEquipOption[ PARTS_RWEAPON ] = paEquipOption[ PARTS_LWEAPON ];			// 페이크 아이템의 옵션을 넣어줌.
						paEquipOption[ PARTS_LWEAPON ] = 0;			// 페이크 아이템의 옵션을 넣어줌.
 #endif
 #ifdef __CLIENT
						((CModelObject*)pModel)->MovePart( PARTS_RWEAPON, PARTS_LWEAPON );
						((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
 #endif
						
					}
				}
			}
		}
	}
#endif				
#ifdef __YPARTS_EX
	ApplyFashionVisibility( pModel, nSex, nSkinSet, padwEquipment, pInventory, bIfParts );
#endif
	return TRUE;
}

#if 0
//{{AFX
// static DoEquip의 새버전.
BOOL CMover::DoEquip( CItemElem* pItemElem, DWORD dwItemIndex, int nOption, CItemContainer< CItemElem  >* pInventory, 
					  LPDWORD padwEquipment, CModelObject* pModel, BOOL bEquip, CMover *pMover ) 
{
	ItemProp* pItemProp = pItemElem ? pItemElem->GetProp() : prj.GetItemProp( dwItemIndex );
	DWORD dwIndex = pItemElem ? pItemElem->m_dwObjIndex : 0;
	DWORD dwParts = pItemProp->dwParts;
	BOOL bIfParts = pMover ? pMover->GetProp()->bIfParts : 0;
	TCHAR lpszTemp[ 64 ];
	BOOL bFake = (pInventory == NULL) ? TRUE : FALSE;
	if( dwParts == NULL_ID )
		return FALSE;

	// 반지/귀걸이 벗을때 처리.
	if( !bEquip )
	{
		if( dwParts == PARTS_RING1 || dwParts == PARTS_EARRING1 )
		{
			CItemElem *pItemElemTemp;
			
			if( pInventory )
			{
#ifdef __VOPTEQUIP
				pItemElemTemp = (CItemElem*)pInventory->GetEquip( dwParts );
#else
				pItemElemTemp = (CItemElem*)pInventory->GetAtId(padwEquipment[dwParts]);
#endif				
				if( pItemElemTemp != pItemElem )
					dwParts = pItemProp->dwPartsub;
			}
		}
	}
#ifdef __11_MONTH_JOB_PRO
	if( bEquip )
	{
		// 쌍칼(이도류) 처리.
		if( pItemProp && pItemProp->dwHanded == HD_ONE && pItemProp->dwParts == PARTS_RWEAPON )	// 원핸드 무기를 차려고 하는가?
		{
			// 디폴트는 장착위치 오른손
 #ifdef __XUZHU
			//if( 직업이 블레이드냐? )	// 쌍칼속성
 #else
			if( 0 /*직업이 블레이드냐?*/ )	// 쌍칼속성
 #endif
			{
				if( pMover->GetEquipItemProp( bFake, PARTS_RWEAPON ) )	// 오른손에 무기가 있냐?
				{
					if( pMover->GetEquipItemProp( bFake, PARTS_SHIELD ) == NULL )	//왼손에 방패없냐?
						dwParts = PARTS_LWEAPON;		// 장착위치를 왼손으로 바꿈
				} 
			}
		}
	} else
	{
		// 해제.
		CItemElem *pLHandElem = pInventory->Get&Equip( PARTS_LWEAPON );
		if( pItemElem == pLHandElem )	// 왼손에 장착한 것과 해제하려고 요청한 아이템이 같을때.
			dwParts = PARTS_LWEAPON;	// 파츠 이름을 이걸로 바꿔주자.
	}

#endif // 11MonJobPro
	
#ifndef __WORLDSERVER
	((CModelObject*)pModel)->TakeOffParts( dwParts );
#endif

	if( bEquip )	// 장착하려 할때만...
	{
		ItemProp *pHandItemProp	= NULL;
		ItemProp *pLHandItemProp = NULL;

		// 들고있는 무기 프로퍼티 꺼냄.
/*
		pHandItemProp = pMover->GetEquipItem( bFake, PARTS_RWEAPON );		// 오른손 무기 프로퍼티.
#ifdef __11_MONTH_JOB_PRO
		pLHandItemProp = pMover->GetEquipItem( bFake, PARTS_LWEAPON );		// 왼손 무기 프로퍼티.
#endif
*/
		if( pInventory == NULL )
		{
			if( padwEquipment[PARTS_RWEAPON] != NULL_ID )
				pHandItemProp = prj.GetItemProp( padwEquipment[PARTS_RWEAPON] );
		} else
		{
			CItemElem *pItemElem = pInventory->GetEquip( PARTS_RWEAPON );		
			if( pItemElem )
				pHandItemProp = pItemElem->GetProp();
		}
#ifdef __11_MONTH_JOB_PRO
		if( pInventory == NULL )
		{
			if( padwEquipment[PARTS_LWEAPON] != NULL_ID )
				pLHandItemProp = prj.GetItemProp( padwEquipment[PARTS_LWEAPON] );
		} else
		{
			CItemElem *pItemElem = pInventory->GetEquip( PARTS_LWEAPON );		
			if( pItemElem )
				pLHandItemProp = pItemElem->GetProp();
		}
#endif
		
		// 조건검사.
		if( pItemProp->dwItemKind3 == IK3_SHIELD )	// 방패류를 착용하려 했을때
		{
			if( pHandItemProp )
			{
				if( pHandItemProp->dwHanded == HD_TWO )		// 손에 쥐고 있는게 투핸드면.
				{
//					pModel->TakeOffParts( PARTS_RWEAPON );	// 실패할 수 있으므로 아래로 이동
					if( pInventory )
					{
						CItemElem *pItemElemOld = pInventory->GetEquip( PARTS_RWEAPON );
						if( pInventory->UnEquip( PARTS_RWEAPON ) == FALSE )	
							return FALSE;
//							ASSERT( 0 );
#ifdef __WORLDSERVER
						// 투핸드 무기벗김
						if( pItemElemOld )
						{
							ItemProp *pOldItemProp = pItemElemOld->GetProp();
							pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );
							g_UserMng.AddDoEquip( pMover, pItemElemOld->m_dwObjId, pItemElemOld->m_dwItemId, pItemElemOld->GetAttrOption(), (BYTE)FALSE );
						}
#endif // worldserver
						if( padwEquipment ) padwEquipment[ PARTS_RWEAPON ] = NULL_ID;
					} else
					{
						if( padwEquipment )
							padwEquipment[ PARTS_RWEAPON ] = NULL_ID;
					}
					pModel->TakeOffParts( PARTS_RWEAPON );
				}
#ifdef __11_MONTH_JOB_PRO
				else
				if( pLHandItemProp && pLHandItemProp->dwParts == PARTS_RWEAPON )	// 왼손에 무기가 쥐어져있으면. 왼손에 드는 무기도 PARTS이름은 모두 RWEAPON이다.
				{
					if( pInventory )
					{
						CItemElem *pItemElemOld = pInventory->GetEquip( PARTS_LWEAPON );
						if( pInventory->UnEquip( PARTS_LWEAPON ) == FALSE )	
							return FALSE;
 #ifdef __WORLDSERVER
						// 왼손 무기벗김
						if( pItemElemOld )
						{
							ItemProp *pOldItemProp = pItemElemOld->GetProp();
							pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );
							g_UserMng.AddDoEquip( pMover, pItemElemOld->m_dwObjId, pItemElemOld->m_dwItemId, pItemElemOld->GetAttrOption(), (BYTE)FALSE );
						}
 #endif // worldserver
						
						if( padwEquipment ) padwEquipment[ PARTS_LWEAPON ] = NULL_ID;
					} else
					{
						if( padwEquipment )
							padwEquipment[ PARTS_LWEAPON ] = NULL_ID;
					}
					pModel->TakeOffParts( PARTS_LWEAPON );
				}
#endif // 11Month
			}
		}
		if( pItemProp->dwHanded == HD_TWO )		// 장착하려는 무기가 투핸드 였을때
		{
			if( pInventory == NULL )
			{
				if( padwEquipment[ PARTS_SHIELD ] != NULL_ID )		// 방패가 있었는가 검사해서 있으면 벗김.
				{
					pModel->TakeOffParts( PARTS_SHIELD );
					if( padwEquipment )
						padwEquipment[ PARTS_SHIELD ] = NULL_ID;
				}
				if( padwEquipment[ PARTS_RWEAPON ] != NULL_ID )		// 무기가 있었는가 검사해서 벗김.
				{
					pModel->TakeOffParts( PARTS_RWEAPON );
					if( padwEquipment )
						padwEquipment[ PARTS_RWEAPON ] = NULL_ID;
				}
			}
			else
			{
				CItemElem *pItemElemOld = pInventory->GetEquip( PARTS_SHIELD );
				if( pItemElemOld )
				{
					if( pInventory->UnEquip( PARTS_SHIELD ) == FALSE )	// 방패 벗김
						return FALSE;	// 인벤이 꽉차면 걍 취소
#ifdef __WORLDSERVER
					if( pItemElemOld )	// 기존장비가 있었다면
					{
						ItemProp *pOldItemProp = pItemElemOld->GetProp();
						
						pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );

						g_UserMng.AddDoEquip( pMover, pItemElemOld->m_dwObjId, pItemElemOld->m_dwItemId, pItemElemOld->GetAttrOption(), (BYTE)FALSE );
					}
#endif
					pModel->TakeOffParts( PARTS_SHIELD );
					if( padwEquipment ) padwEquipment[ PARTS_SHIELD ] = NULL_ID;
				}
				
				pItemElemOld = pInventory->GetEquip( PARTS_RWEAPON );
				if( pInventory->GetEquip( PARTS_RWEAPON ) )
				{
					if( pInventory->UnEquip( PARTS_RWEAPON ) == FALSE )	// 무기벗김
						return FALSE;	// 인벤이 꽉차면 걍 취소
#ifdef __WORLDSERVER
					if( pItemElemOld )	// 기존장비가 있었다면
					{
						ItemProp *pOldItemProp = pItemElemOld->GetProp();
						
						pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );

						g_UserMng.AddDoEquip( pMover, pItemElemOld->m_dwObjId, pItemElemOld->m_dwItemId, pItemElemOld->GetAttrOption(), (BYTE)FALSE );
					}
#endif
					pModel->TakeOffParts( PARTS_RWEAPON );
					if( padwEquipment ) padwEquipment[ PARTS_RWEAPON ] = NULL_ID;
				}
			}
		}
	}

	if( bEquip )
	{
		if( pInventory == NULL )
		{
			// 익스크루시브 아이템 제거 
			if( pItemProp->dwExclusive != NULL_ID )
			{
				pModel->TakeOffParts( pItemProp->dwExclusive );
				if( padwEquipment )
					padwEquipment[ pItemProp->dwExclusive ] = NULL_ID;
			}
			// 페이크 장착 
			if( padwEquipment )
			{
				padwEquipment[ dwParts ] = dwItemIndex;
#ifdef __XOPT0617
#else
				paEquipOption[ dwParts ] = nOption;			// 페이크 아이템의 옵션을 넣어줌.
#endif
			}
		}
		else
		{
			// 익스크루시브 아이템 제거 
			if( pItemProp->dwExclusive != NULL_ID )
			{
				//if( pInventory->GetAt( MAX_INVENTORY + pItemProp->dwExclusive ) )
				if( pInventory->GetEquip( pItemProp->dwExclusive ) )
					if( pInventory->UnEquip( pItemProp->dwExclusive ) == FALSE )
						return FALSE;
					//if( pInventory->UnEquip( MAX_INVENTORY + pItemProp->dwExclusive ) == FALSE )
//						ASSERT( 0 );
				pModel->TakeOffParts( pItemProp->dwExclusive );
			}
			// 기존 장비 제거 
			//if( pInventory->GetAt( MAX_INVENTORY + dwParts ) )
			if( bEquip )
			{
				if( dwParts == PARTS_RING1 || dwParts == PARTS_EARRING1 )
				{
					DWORD dwElem1 = NULL_ID, dwElem2 = NULL_ID;
#ifdef __VOPTEQUIP
					CItemElem* pItemElemTemp1 = (CItemElem*)pInventory->GetEquip( dwParts );
					CItemElem* pItemElemTemp2 = (CItemElem*)pInventory->GetEquip( dwParts + 1 );
					if( pItemElemTemp1 ) dwElem1 = pItemElemTemp1->m_dwItemId;
					if( pItemElemTemp2 ) dwElem2 = pItemElemTemp2->m_dwItemId;
#else
  					dwElem1 = padwEquipment[dwParts];
					dwElem2 = padwEquipment[dwParts+1];
#endif
					if( dwElem1 != NULL_ID && dwElem2 == NULL_ID )
						dwParts = pItemProp->dwPartsub;
				}
			}

			CItemElem *pItemElemOld = pInventory->GetEquip( dwParts );
			
			if( pItemElemOld )
			{
				//if( pInventory->UnEquip(MAX_INVENTORY + dwParts ) == FALSE )
				if( pInventory->UnEquip( dwParts ) == FALSE )
					return FALSE;
#ifdef __WORLDSERVER
				if( pItemElemOld )	// 기존장비가 있었다면
				{
					ItemProp *pOldItemProp = pItemElemOld->GetProp();

					pMover->ResetDestParamEquip( pOldItemProp, pItemElemOld );					
				}
#endif // worldserver
				
			}
			// 새 장비 장착 
			if( TRUE == pInventory->DoEquip( dwIndex, /*MAX_INVENTORY +*/ dwParts ) )
			{
				if( padwEquipment )
					padwEquipment[ dwParts ] = pItemElem->m_dwObjId;
			}
			else
			{
				WriteError( "%s %d", __FILE__, __LINE__ );
				return FALSE;
			}
		}

#ifndef __WORLDSERVER
		TCHAR szPartsName[ 128 ];
		if( pItemProp->bPartsFile == TRUE )
			prj.m_modelMng.MakePartsName( szPartsName, _T( "part" ), pItemProp->dwID, nSex );
		else
			prj.m_modelMng.MakeModelName( szPartsName, OT_ITEM, pItemProp->dwID );
			//prj.m_modelMng.MakePartsName( szPartsName, _T( "item" ), pItemProp->dwID );
		switch( dwParts )
		{
		case PARTS_RWEAPON: 
			((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
			switch( pItemProp->dwItemKind3 )
			{
			case IK3_KNUCKLEHAMMER:
				((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRArmIdx() );
				break;
#ifdef __ACROBAT_0504
			case IK3_BOW:
				((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
				break;
			case IK3_YOYO:
				((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
				((CModelObject*)pModel)->LoadElement( szPartsName, PARTS_LWEAPON );
				((CModelObject*)pModel)->SetParent( PARTS_LWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
				break;
#endif
			default:
				((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
			}
//			if( pItemProp->dwItemKind3 == IK3_KNUCKLEHAMMER )
//				((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRArmIdx() );
//			else
//				((CModelObject*)pModel)->SetParent( PARTS_RWEAPON, ((CModelObject*)pModel)->GetRHandIdx() );
			break;
		case PARTS_LWEAPON: 
			((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
			((CModelObject*)pModel)->SetParent( PARTS_LWEAPON, ((CModelObject*)pModel)->GetLHandIdx() );
			break;
		case PARTS_SHIELD: 
			((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
			((CModelObject*)pModel)->SetParent( PARTS_SHIELD, ((CModelObject*)pModel)->GetLArmIdx() );
			break;
		case PARTS_UPPER_BODY:
			if( bIfParts )
			{
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
				_stprintf( lpszTemp, PARTSTEX_UPPER( nSex ), nSkinSet + 1 );
				pModel->ChangeTexture( PARTS_UPPER_BODY, TEX_PART_UPPER( nSex ), lpszTemp );
			}
			break;
		case PARTS_LOWER_BODY:
			if( bIfParts )
			{
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
				_stprintf( lpszTemp, PARTSTEX_LOWER( nSex ), nSkinSet + 1 );
				pModel->ChangeTexture( PARTS_LOWER_BODY, TEX_PART_LOWER( nSex ), lpszTemp );
			}
			break;
		default:
			if( bIfParts && !IsNonVisualJewelryV1(dwParts) )
				((CModelObject*)pModel)->LoadElement( szPartsName, dwParts );
			break;
		}
#endif // not WorldServer
	} // 장착.
	else
	// 탈착.
	{
		if( bIfParts )
		{
			if( pItemProp->dwExclusive != NULL_ID )
			{
				switch( pItemProp->dwExclusive )
				{
				case PARTS_UPPER_BODY:
					pModel->LoadElement( PARTSMESH_UPPER( nSex ), PARTS_UPPER_BODY );
					_stprintf( lpszTemp, PARTSTEX_UPPER( nSex ), nSkinSet + 1 );
					pModel->ChangeTexture( PARTS_UPPER_BODY, TEX_PART_UPPER( nSex ), lpszTemp );
					break;
				case PARTS_LOWER_BODY:
					pModel->LoadElement( PARTSMESH_LOWER( nSex ), PARTS_LOWER_BODY );
					_stprintf( lpszTemp, PARTSTEX_LOWER( nSex ), nSkinSet + 1 );
					pModel->ChangeTexture( PARTS_LOWER_BODY, TEX_PART_LOWER( nSex ), lpszTemp );
					break;
				case PARTS_HAND:
					pModel->LoadElement( PARTSMESH_HAND( nSex ), PARTS_HAND );
					break;
				case PARTS_FOOT:
					pModel->LoadElement( PARTSMESH_FOOT( nSex ), PARTS_FOOT );
					break;
				}
			}
		}
		//if( pInventory && pInventory->GetAt( MAX_INVENTORY + dwParts ) )
		if( pInventory && pInventory->GetEquip( dwParts ) )
		{
			//if( pInventory->UnEquip( MAX_INVENTORY + dwParts ) == FALSE )
			if( pInventory->UnEquip( dwParts ) == FALSE )
			{
#ifdef __WORLDSERVER
				if( TRUE == pMover->IsPlayer() )
					( (CUser*)pMover )->AddDefinedText(TID_GAME_LACKSPACE, "" );
#endif	// __WORLDSERVER				
				return FALSE;
			}
		}
		
		if( padwEquipment ) 
		{
			padwEquipment[ dwParts ] = NULL_ID;
#ifdef __XOPT0617
#else
			paEquipOption[ dwParts ] = 0;
#endif
		}

#ifndef __WORLDSERVER
		if( bIfParts )
		{
			switch( dwParts )
			{
			case PARTS_UPPER_BODY:
				pModel->LoadElement( PARTSMESH_UPPER( nSex ), PARTS_UPPER_BODY );
				_stprintf( lpszTemp, PARTSTEX_UPPER( nSex ), nSkinSet + 1 );
				pModel->ChangeTexture( PARTS_UPPER_BODY, TEX_PART_UPPER( nSex ), lpszTemp );
				break;
			case PARTS_LOWER_BODY:
				pModel->LoadElement( PARTSMESH_LOWER( nSex ), PARTS_LOWER_BODY );
				_stprintf( lpszTemp, PARTSTEX_LOWER( nSex ), nSkinSet + 1 );
				pModel->ChangeTexture( PARTS_LOWER_BODY, TEX_PART_LOWER( nSex ), lpszTemp );
				break;
			case PARTS_HAND:
				pModel->LoadElement( PARTSMESH_HAND( nSex ), PARTS_HAND );
				break;
			case PARTS_FOOT:
				pModel->LoadElement( PARTSMESH_FOOT( nSex ), PARTS_FOOT );
				break;
			}
		}
#endif
	} // 탈착
	return TRUE;
}
//}}AFX
#endif // 0


//
//
// pItemElem이 장착 가능한가를 검사.
BOOL CMover::IsEquipAble( /*CItemElem* pItemElem,*/ ItemProp *pItemProp, OBJID dwObjid )
{
	// 빗자루류 검사.
	if( pItemProp->dwParts == PARTS_RIDE )
	{
		int nLimitLv = pItemProp->dwFlightLimit;
		if( nLimitLv == NULL_ID )
			nLimitLv = 1;
		
		CWorld* pWorld = GetWorld();
//		if( pWorld == NULL )
//			return FALSE;
		if( pWorld )
		{
			int nAttr	= pWorld->GetHeightAttribute( GetPos().x, GetPos().z );
			
			if( GetFlightLevel() < nLimitLv )		// 비행레벨이 안되면 못탄다.
			{
#ifdef __WORLDSERVER
				if( TRUE == IsPlayer() )
					( (CUser*)this )->AddDefinedText( TID_GAME_USEAIRCRAFT, "" );	// 잠시만 기다려주세요.
#else // __WORLDSERVER
				g_WndMng.PutString( prj.GetText( TID_GAME_USEAIRCRAFT ), NULL, prj.GetTextColor( TID_GAME_USEAIRCRAFT ) );
#endif // __WORLDSERVER
				return FALSE;
			}
			
			if( !pWorld->m_bFly )
			{
#ifdef __WORLDSERVER
				( (CUser*)this )->AddDefinedText( TID_ERROR_NOFLY, "" );	// 비행금지구역입니다.
#else // __WORLDSERVER
				g_WndMng.PutString( prj.GetText( TID_ERROR_NOFLY ), NULL, prj.GetTextColor( TID_ERROR_NOFLY ) );
#endif // __WORLDSERVER
				return FALSE;
			}
			
#ifdef __J0324	// 장착 이전에 검사하여야 한다.
			if( nAttr == HATTR_NOFLY )		// 비행금지구역에선 못탄다.
				return FALSE;
#endif	// __J0324
		
#ifdef __WORLDSERVER
#ifdef __S0504_FLY
			if( m_pActMover->IsState( OBJSTA_STAND ) == FALSE )
				return FALSE;
#else // __S0504_FLY
#endif // __WORLDSERVER
			if( m_pActMover->IsSit() || m_pActMover->IsAction() || m_pActMover->IsActAttack() )
				return FALSE;
 #ifdef __WORLDSERVER
			float fSec = ((float)pItemProp->dwSkillReadyType / 1000.0f);
			if( m_nAtkCnt && m_nAtkCnt < (int)(SEC1 * fSec) )
			{
				if( TRUE == IsPlayer() )
					( (CUser*)this )->AddDefinedText( TID_GAME_NOT_FLY, "" );	// 잠시만 기다려주세요.
				return FALSE;
			}
 #endif // __WORLDSERVER
			
 #ifdef __XDUELPARTY0531
			if( m_nDuel )
			{
				// 듀얼중 빗자루 탈 수 없다.
  #ifdef __WORLDSERVER
				if( TRUE == IsPlayer() )
					((CUser*)this)->AddDefinedText( TID_GAME_PPVP_UESFLYITEM, "" );	// 극단 PvP중에는 비행체를 사용할 수 없습니다.
  #endif // __WORLDSERVER
				return FALSE;
			}
 #endif	// __XDUELPARTY0531
#endif // __S0504_FLY
		}
	}

	// 무기류가 아닌것(방어구)는 성별을 확인한다.
	{
		// 성별 확인( 무기는 빠짐 )
		if( pItemProp->dwItemSex != NULL_ID && pItemProp->dwItemSex != GetSex() )
		{
#ifdef __WORLDSERVER
			if( TRUE == IsPlayer() )
				( (CUser*)this )->AddDefinedText( TID_GAME_WRONGSEX, "\"%s\"", pItemProp->szName );
#endif	// __WORLDSERVER
			return FALSE;
		} // 성별
	}// 무기
	
	// 방어구 입을때 직업확인.
	if( pItemProp->dwItemKind1 != IK1_WEAPON )
	{
		if( pItemProp->dwItemJob != NULL_ID && FALSE == IsInteriorityJob( pItemProp->dwItemJob ) ) {
#ifdef __WORLDSERVER
			if( TRUE == IsPlayer() )
				( (CUser*)this )->AddDefinedText( TID_GAME_WRONGJOB, "\"%s\"", pItemProp->szName );
#endif	// __WORLDSERVER
			return FALSE;
		}
	}

	// 아이템 필요직업검사.
	if( pItemProp->dwItemKind1 == IK1_WEAPON )		// 무기류를 장착하려할때
	{
		if( pItemProp->dwItemJob != NULL_ID && FALSE == IsInteriorityJob( pItemProp->dwItemJob ) )	// 아이템에 필요직업이 지정되어 있고
		{
#ifdef __WORLDSERVER
			if( TRUE == IsPlayer() )
				( (CUser*)this )->AddDefinedText( TID_GAME_WRONGJOB, "\"%s\"", pItemProp->szName );
#endif	// __WORLDSERVER
			return FALSE;
		}
	}

//	if( prj.m_nLanguage	!= LANG_CHI && prj.m_nLanguage != LANG_TWN )
#ifdef __TAIWAN__
	if( GetLevel() >= 60 )
#endif	// __TAIWAN
	{
#ifdef __SCHOOL0701
	if( !g_eLocal.GetState( EVE_SCHOOL ) )
	{
#endif	// __SCHOOL0701

		// 아이템 필요레벨 검사.
		if( pItemProp->dwLimitLevel1 != 0xffffffff )	// 필요레벨이 지정되어 있고
		{
			if( m_nLevel < pItemProp->dwLimitLevel1 )	// 아이템을 찰 레벨이 안되었으면 못참.
			{
#	ifdef __WORLDSERVER
				if( TRUE == IsPlayer() )
					( (CUser*)this )->AddDefinedText( TID_GAME_REQLEVEL, "\"%d\"", pItemProp->dwLimitLevel1 );
#	endif	// __WORLDSERVER
				return FALSE;
			}
		}
		// 보석류를 장착
		if( pItemProp->dwItemKind2 == IK2_JEWELRY )
		{
			if( pItemProp->dwLimitLevel1 != 0xffffffff )	// 제한레벨이 걸려있고
			{
				if( m_nLevel < pItemProp->dwLimitLevel1 )	// 레벨이 안되면 못참.
				{
#	ifdef __WORLDSERVER
					if( TRUE == IsPlayer() )
						( (CUser*)this )->AddDefinedText( TID_GAME_REQLEVEL, "\"%d\"", pItemProp->dwLimitLevel1 );
#	endif	// __WORLDSERVER
					return FALSE;
				}
			}
		}

#ifdef __SCHOOL0701
	}
#endif	// __SCHOOL0701
	}

#ifdef __NPP_050308 
	//카오용 아이템을 선한자가 장착할 수 없다.
	if( (pItemProp->nEvildoing < 0) && IsChaotic() == FALSE )
	{
	#ifdef __WORLDSERVER
		if( IsPlayer() )
			( (CUser*)this )->AddDefinedText( TID_PK_ITEM_MESSAGE1 , "" );	// 카오 아이템은 카오상태에서만...
	#endif	// __WORLDSERVER
			
		return FALSE;
	}
#endif // __NPP_050308 

#ifdef __ACROBAT_0504
	ItemProp *pHandItemProp	= NULL;
	ItemProp *pLHandItemProp = NULL;
	
	// 들고있는 무기 프로퍼티 꺼냄.
	CItemElem *pItemElem = m_Inventory.GetEquip( PARTS_RWEAPON );		
	if( pItemElem )
		pHandItemProp = pItemElem->GetProp();

	pItemElem = m_Inventory.GetEquip( PARTS_LWEAPON );		
	if( pItemElem )
		pLHandItemProp = pItemElem->GetProp();

	// 화살을 착용하려 했을때 보우일때만 착용돼야 함
	if( pItemProp->dwItemKind3 == IK3_ARROW && ( pHandItemProp == NULL || pHandItemProp->dwItemKind3 != IK3_BOW ) )
		return FALSE;			
#endif // __ACROBAT_0504

	return TRUE;
}

//
//
// pItemElem이 벗는게 가능한가를 검사.
BOOL CMover::IsUnEquipAble( /*CItemElem* pItemElem,*/ ItemProp *pItemProp )
{
	if( pItemProp->dwParts == PARTS_RIDE )
	{
		if( m_pActMover->IsSit() )	// 빗자루는 앉은 상태에서는 탈착 금지
		{
			return FALSE;
		}
		if( GetWorld() )	// RedoEquip에서 불렀을때 NULL인경우 있음. NULL이면 걍 벗김
		{
			int nAttr = GetWorld()->GetHeightAttribute( GetPos().x, GetPos().z );		// 이동할 위치의 속성 읽음.
			// 비행금지 or 걷기금지 or 이동금지 지역에서 는 못내림.
			if( (nAttr == HATTR_NOFLY || nAttr == HATTR_NOWALK || nAttr == HATTR_NOMOVE ) )		
				return FALSE;
		}
	}

#ifdef __SCHOOL0701
	if( g_eLocal.GetState( EVE_SCHOOL ) && pItemProp->dwItemKind3 == IK3_CLOAK )
		return FALSE;
#endif	// __SCHOOL0701
	
	return TRUE;
}

#if !defined(__CLIENT) || defined(__ONLINE)		// 온라인(클라) || 비클라
//
//
// 정상적인 아이템 장착, 탈착 
BOOL CMover::DoEquip( CItemElem* pItemElem, BOOL bEquip, int nPart )
{
	ItemProp* pItemProp = pItemElem->GetProp();

	if( IsDie() )	// 죽은 상태에서는 장/탈착 금지
	{
		return FALSE;
	}

	if( bEquip )
	{
		if( pItemProp->dwParts == PARTS_RIDE && m_Inventory.GetEquip( PARTS_RIDE ) )
			return FALSE;
		if( IsEquipAble( pItemProp, pItemElem->m_dwObjId ) == FALSE )
			return FALSE;
	}
	else
	{
		if( IsUnEquipAble( pItemProp ) == FALSE )
			return FALSE;
	}

	#ifdef __VOPTEQUIP
	#ifdef __XOPT0617
		BOOL bResult = DoEquip( GetSex(), m_dwSkinSet, pItemElem, nPart, 0, pItemElem->GetAttrOption(), &m_Inventory, NULL, (CModelObject*)m_pModel, bEquip, this );
	#else	
		BOOL bResult = DoEquip( GetSex(), m_dwSkinSet, pItemElem, nPart, 0, pItemElem->GetAttrOption(), &m_Inventory, NULL, m_anEquipOption, (CModelObject*)m_pModel, bEquip, this );
	#endif
	#else
	#ifdef __XOPT0617
		BOOL bResult = DoEquip( GetSex(), m_dwSkinSet, pItemElem, nPart, 0, pItemElem->GetAttrOption(), &m_Inventory, m_adwEquipment, (CModelObject*)m_pModel, bEquip, this );
	#else	
		BOOL bResult = DoEquip( GetSex(), m_dwSkinSet, pItemElem, nPart, 0, pItemElem->GetAttrOption(), &m_Inventory, m_adwEquipment, m_anEquipOption, (CModelObject*)m_pModel, bEquip, this );
	#endif
	#endif
		
	if( !bResult )	// 2004/04/27
		return FALSE;

#ifndef __ONLINE
	if( bEquip )
	{
		SetDestParamEquip( pItemProp, pItemElem );		// 장착한 장비의 DestParam설정
	}
	else
	if( bEquip == FALSE )
	{
		ResetDestParamEquip( pItemProp, pItemElem );	// 해제하는 장비의 DestParam리셋

		if( pItemProp->dwItemKind1 == IK1_WEAPON ) 
		{
			if( m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) )
				SendActMsg( OBJMSG_MODE_PEACE );
		}

	}
#endif	// __ONLINE

	if( pItemProp->dwParts == PARTS_RIDE )
	{
		if( bEquip )
		{
#ifdef __CLIENT	
			if( IsPlayer() )
			{
				if( g_WndMng.m_pWndWorld->m_bFirstFlying == FALSE )
				{
					PlayMusic(BGM_TH_FLYING);
					g_WndMng.m_pWndWorld->m_bFirstFlying = TRUE;
				}
				else
				{
					PlayMusic(BGM_EV_LIGHTWING);
				}
				g_WndMng.m_bAutoRun = FALSE;
			}
#endif//__CLIENT				
			SendActMsg( OBJMSG_MODE_FLY, pItemProp->dwID, 0, 1 );
		}
		else
		{
			SendActMsg( OBJMSG_MODE_GROUND, 0, 0, 1 );
		}
		ClearDest();	// 2004/04/30
		ClearDestAngle();
		memset( &m_CorrAction, 0, sizeof(CORR_ACTION) );
	}

	// 망토 입을때 처리.
	if( bEquip )
	{
#ifdef __NEWGUILD
		if( pItemProp->dwID == II_ARM_S_CLO_CLO_BLANK )		// 길드전용 민짜 망토.
		{
			m_idGuildCloak = pItemElem->m_idGuild;			// 망토에 박혀있던 길드아이디를 받음.
#ifdef __XCLOAK
			m_pCloakTexture = g_GuildTexture.LoadGuildTexture( pItemElem->m_idGuild );
#endif
		} else
		{
#ifdef __XCLOAK
			m_pCloakTexture = NULL;
			m_idGuildCloak = 0;			// 망토에 박혀있던 길드아이디를 받음.
#endif
		}
#endif
	}

#ifdef __XOPT0617
	if( pItemProp->dwParts == PARTS_RWEAPON )
	{
		if( bEquip )
		{
#ifdef __XEFFECT1006
			m_nWeaponOption = pItemElem->GetAttrOption();
#else
			m_nWeaponOption = pItemElem->GetAbilityOption();
#endif
		}
		else
			m_nWeaponOption = 0;
	}

#endif
	
	UpdateBoundBox();
	UpdateParam();

	return bResult;
}
#else // 온라인버전
//{{AFX
// 싱글 클라이언트 버젼 (디버깅 및 데모용)
// 정상적인 아이템 장착, 탈착 
BOOL CMover::DoEquip( CItemElem* pItemElem, BOOL bEquip, int nPart )
{
	ItemProp* pItemProp = pItemElem->GetProp();
#ifdef __VOPTEQUIP
#ifdef __XOPT0617
	BOOL bResult = DoEquip( GetSex(), m_dwSkinSet, pItemElem, 0, 0, &m_Inventory, NULL, (CModelObject*)m_pModel, bEquip, this );
#else	
 //tatic BOOL	   	   DoEquip( int nSex, int nSkinSe, pItemElem, p, i, int nOption, CItemContainer< CItemElem  >* pInventory, LPDWORD padwEquipment, int *paEquipOption, CModelObject* pModel, BOOL bEquip, CMover *pMover );
	BOOL bResult = DoEquip( GetSex(), m_dwSkinSet, pItemElem, 0, 0, 0, &m_Inventory, NULL, m_anEquipOption, (CModelObject*)m_pModel, bEquip, this );
#endif
#else	
#ifdef __XOPT0617
	BOOL bResult = DoEquip( GetSex(), m_dwSkinSet, pItemElem, 0, 0, &m_Inventory, m_adwEquipment, (CModelObject*)m_pModel, bEquip, this );
#else	
	BOOL bResult = DoEquip( GetSex(), m_dwSkinSet, pItemElem, 0, 0, &m_Inventory, m_adwEquipment, m_anEquipOption, (CModelObject*)m_pModel, bEquip, this );
#endif
#endif
	if( bEquip )
	{
		if( pItemProp->dwDestParam1 != -1 )
			SetDestParam( pItemProp->dwDestParam1, pItemProp->nAdjParamVal1, pItemProp->dwChgParamVal1, 1 );
		if( pItemProp->dwDestParam2 != -1 )
			SetDestParam( pItemProp->dwDestParam2, pItemProp->nAdjParamVal2, pItemProp->dwChgParamVal2, 1 );
#ifdef __Y0128
		if( pItemProp->dwParts == PARTS_RIDE )
		{
			SendActMsg( OBJMSG_MODE_FLY, pItemProp->dwID );
//			SendActMsg( ( IsEmptyDest()? OBJMSG_ACC_STOP: OBJMSG_ACC_START ) );
			ClearDest();
		}
#endif	// __Y0128
	}
	else
	{
		if( pItemProp->dwDestParam1 != -1 )
			ResetDestParam( pItemProp->dwDestParam1, pItemProp->nAdjParamVal1, 1 );
		if( pItemProp->dwDestParam2 != -1 )
			ResetDestParam( pItemProp->dwDestParam2, pItemProp->nAdjParamVal2, 1 );
		if( pItemProp->dwItemKind1 == IK1_WEAPON ) 
		{
			if( m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) )
				SendActMsg( OBJMSG_MODE_PEACE );
		}
#ifdef __Y0128
		if( pItemProp->dwParts == PARTS_RIDE )
		{
			SendActMsg( OBJMSG_MODE_GROUND );
			ClearDest();
		}
#endif	// __Y0128
	}
	UpdateBoundBox();
	UpdateParam();

	return bResult;
}
//}}AFX
// 싱글버전 끝
#endif  //  싱글버전 

#ifdef __CLIENT
// 장착시 dwItemIndex만을 사용하는 이 Method는 Fake 아이템을 위해 사용 
// pModel에 값이 있는 경우는 좀 특별한 경우다. 그 경우는 장착/탈착 후에도 내부 장착에 관한 세팅에 변경이 없게 된다.
BOOL CMover::DoFakeEquip( DWORD dwItemIndex, int nOption, BOOL bEquip, int nPart, CModelObject* pModel )
{
	BOOL bResult;
#ifdef __XOPT0617
	if( pModel )
		bResult = CMover::DoEquip( GetSex(), m_dwSkinSet, NULL, nPart, dwItemIndex, nOption, NULL,			 NULL, (CModelObject*)pModel, bEquip, this );
	else
		bResult = CMover::DoEquip( GetSex(), m_dwSkinSet, NULL, nPart, dwItemIndex, nOption, NULL, m_adwEquipment, (CModelObject*)m_pModel, bEquip, this );
#else
	if( pModel )
		bResult = CMover::DoEquip( GetSex(), m_dwSkinSet, NULL, nPart, dwItemIndex, nOption, NULL,			 NULL, m_anEquipOption, (CModelObject*)pModel, bEquip, this );
	else
		bResult = CMover::DoEquip( GetSex(), m_dwSkinSet, NULL, nPart, dwItemIndex, nOption, NULL, m_adwEquipment, m_anEquipOption, (CModelObject*)m_pModel, bEquip, this );
#endif

	if( !bResult )	// 2004/04/27
	{
		Error( "DoFakeEquip() return FALSE" );
		return FALSE;
	}

	UpdateBoundBox();
	UpdateParam();

	ItemProp* pProp
		= prj.GetItemProp( dwItemIndex );
#ifndef __ONLINE
	if( pProp && pProp->dwItemKind1 >= IK2_WEAPON_DIRECT && pProp->dwItemKind1 <= IK2_WEAPON_MAGIC )
	{
		if( bEquip ) {
			if( !m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) )
				SendActMsg( OBJMSG_MODE_COMBAT );
		}
		else {
			if( m_pActMover->IsStateFlag( OBJSTAF_COMBAT ) )
				SendActMsg( OBJMSG_MODE_PEACE );
		}
	}
#endif	// __ONLINE
	
	
	if( pProp->dwParts == PARTS_RIDE )
	{
		if( bEquip )
		{
#ifdef __J0401
			SendActMsg( OBJMSG_MODE_FLY, pProp->dwID, 0, 1 );
#else	// __J0401
			SendActMsg( OBJMSG_MODE_FLY, pProp->dwID );
#endif	// __J0401
//			SendActMsg( ( IsEmptyDest()? OBJMSG_ACC_STOP: OBJMSG_ACC_START ) );
			ClearDest();
		}
		else
		{
#ifdef __J0401
			SendActMsg( OBJMSG_MODE_GROUND, 0, 0, 1 );
#else	// __J0401
			SendActMsg( OBJMSG_MODE_GROUND );
#endif	// __J0401
			ClearDest();
		}
	}
	// 망토 입을때 처리.
	if( bEquip )
	{
#ifdef __NEWGUILD		
		if( pProp->dwID == II_ARM_S_CLO_CLO_BLANK )		// 길드전용 민짜 망토.
		{
#ifdef __XCLOAK
			m_pCloakTexture = g_GuildTexture.LoadGuildTexture( m_idGuildCloak );
#endif
		} else
		{
#ifdef __XCLOAK
			m_pCloakTexture = NULL;
#endif
		}
#endif // __NEWGUILD
	}
#ifdef __XOPT0617
	if( pProp->dwParts == PARTS_RWEAPON )
	{
		if( bEquip )
			m_nWeaponOption = nOption;
		else
			m_nWeaponOption = 0;
	}
	
#endif
	
	

	return bResult;
}
#endif // CLIENT

void CMover::RedoEquip( BOOL fFakeParts )
{
	CItemElem* pItemElem = NULL;
	ItemProp* pItemProp	= NULL;
#ifdef __VOPTEQUIP
	BOOL bEquip;
#endif	// __VOPTEQUIP

	// 장착될 아이템의 선 처리 
	int i = 0;
for( i = 0; i < MAX_HUMAN_PARTS; i++ )
	{
#ifdef __VOPTEQUIP
		bEquip	= fFakeParts? ( m_adwEquipment[i] != NULL_ID ): ( m_Inventory.GetEquip( i ) != NULL );
		if( bEquip )
#else	// __VOPTEQUIP
		if( m_adwEquipment[i] != NULL_ID )	// 장착될게 있음.
#endif	// __VOPTEQUIP
		{
			pItemElem = NULL;			pItemProp = NULL;
			
			// 장착된 아이템의 프로퍼티 꺼냄.
			if( !fFakeParts )	// 진짜 장비냐.
			{
#ifdef __VOPTEQUIP
				pItemElem	= m_Inventory.GetEquip( i );//At.GetAtId( m_adwEquipment[i] );
#else
				pItemElem	= m_Inventory.GetAtId( m_adwEquipment[i] );
#endif
				if( NULL != pItemElem )
					pItemProp	= pItemElem->GetProp();	

#ifdef __WORLDSERVER
#ifdef __TESTSERVER
				if( pItemProp )
				{
					if( pItemProp->dwParts == i || pItemProp->dwPartsub == i || 
						( pItemProp->dwParts == PARTS_RWEAPON && i == PARTS_LWEAPON ) )
					{
					}
					else
					{
						WriteError( "PARTS//%s//%d", GetName(), i );
						CItemElem itemElem	= *pItemElem;
						RemoveItemId( ITYPE_ITEM, pItemElem->m_dwObjId );
						AddItem( &itemElem );
						continue;
					}
				}
#endif	// __TESTSERVER
#endif	// __WORLDSERVER
			}
			else
			{
				pItemProp		= prj.GetItemProp( m_adwEquipment[i] );		// Fake 장비
			}

			
				
#ifdef __11_MONTH_JOB_PRO
			if( ( pItemProp != NULL && pItemProp->dwID > 0 && 
				( pItemProp->dwParts == i || pItemProp->dwPartsub == i || 
				  (pItemProp->dwParts == PARTS_RWEAPON && i == PARTS_LWEAPON) )		// RWEAPON은 LWEAPON과 같은것으로 친다.
				) &&
				( fFakeParts || m_Inventory.IsEquip( pItemElem->m_dwObjId ) ) )
#else
			// 
			if( ( pItemProp != NULL && pItemProp->dwID > 0 && 
				( pItemProp->dwParts == i || pItemProp->dwPartsub == i ) ) &&
				( fFakeParts || m_Inventory.IsEquip( pItemElem->m_dwObjId ) ) )
#endif
			{
				// 빗자루를 장착할껀데
				if( i == PARTS_RIDE )
				{
					if( FALSE == m_pActMover->IsFly() )	// 비행중이 아니면
					{
						WriteLog( "RedoEquip(): OBJSTAF_FLY" );
						SendActMsg( OBJMSG_MODE_FLY, pItemProp->dwID, 0, 1 );	// 비행모드로 전환
					}
					if( m_dwRideItemIdx == 0 )	// 빗자루 ID가 없으면
					{
						WriteLog( "RedoEquip(): m_dwRideItemIdx	= pItemProp->dwID" );
						m_dwRideItemIdx	= pItemProp->dwID;	// 값 보정.
					}
				} 
#ifdef __NEWGUILD
				if( pItemProp->dwID == II_ARM_S_CLO_CLO_BLANK )		// 길드전용 민짜 망토.
				{
					if( pItemElem )		// 서버 / 클라(액티브무버)
						m_idGuildCloak = pItemElem->m_idGuild;
 #ifdef __XCLOAK
					m_pCloakTexture = g_GuildTexture.LoadGuildTexture( m_idGuildCloak );
 #endif
				}
#endif // NEWGUILD
#ifdef __XOPT0617					
				if( i == PARTS_RWEAPON && pItemElem )
				{
 #ifdef __XEFFECT1006
					m_nWeaponOption = pItemElem->GetAttrOption();
 #else
					m_nWeaponOption = pItemElem->GetAbilityOption();
 #endif
				}
#else // xOpt0617
 #ifdef __11_MONTH_JOB_PRO
				if( (i == PARTS_RWEAPON || i == PARTS_LWEAPON) && pItemElem )
					m_anEquipOption[i] = pItemElem->GetAttrOption();
 #endif
#endif // not XOPT0617
			
#ifdef __J0608
				SetDestParamEquip( pItemProp, pItemElem, TRUE );
#else	// __J0608
				// 장착한 아이템의 DestParam설정.
				SetDestParamEquip( pItemProp, pItemElem );
#endif	// __J0608
			}
			else
			{
				WriteLog( "RedoEquip(): Illegal dwParts, %s, %d", m_szName, i );
				m_adwEquipment[i]	= NULL_ID;
			}
		}
		else 
		{	// 장착될게 없음.
			if( i == PARTS_RIDE )	// 빗자루가 장착되어 있지 않은데
			{
				if( m_pActMover->IsFly() )	// 비행중이다.
				{
					WriteLog( "RedoEquip(): OBJSTAF_GROUND" );
					SendActMsg( OBJMSG_MODE_GROUND, 0, 0, 1 );	// 그러면 지상모드로 변환 시켜야지.
				}
				if( m_dwRideItemIdx != 0 )		// 빗자루 인덱스도 0이어야 하는데 뭔가 있다.
				{
					WriteLog( "RedoEquip(): m_dwRideItemIdx	= 0" );
					m_dwRideItemIdx		= 0;	// 그러면 0으로 클리어.
				}
				if( m_Inventory.GetEquip( i ) )
				{
					WriteLog( "RedoEquip(): pRide is not null" );
					m_Inventory.UnEquip( i );
				}
			}
		}
	}

#ifdef __11_MONTH_JOB_PRO
	pItemElem	= m_Inventory.GetEquip( PARTS_RWEAPON );		// 위에 루프에서 모든파츠를 이렇게 일괄적으로 넣어도 될듯 싶다.
	if( pItemElem )
		m_adwEquipment[ PARTS_RWEAPON ] = pItemElem->GetAttrOption();
	pItemElem	= m_Inventory.GetEquip( PARTS_LWEAPON );
	if( pItemElem )
		m_adwEquipment[ PARTS_LWEAPON ] = pItemElem->GetAttrOption();
#else // 11Month
	
 #ifdef __XEFFECT1006
	pItemElem	= m_Inventory.GetEquip( PARTS_RWEAPON );
	if( pItemElem )
		m_nWeaponOption = pItemElem->GetAttrOption();
 #endif				
#endif // not 11Month
	// 아이템이 실제 장착.
	UpdateParts( fFakeParts );

#ifdef __XUNEQ1006
	// 장착되어설 안될 장비가 장착되어 있다면 벗김
	InvalidEquipOff( fFakeParts );
#endif

#ifdef __J0608
	int nAbilityOption	= GetSetItem();
	if( nAbilityOption > 0 )
		SetSetItemAvail( nAbilityOption );
#endif	// __J0608
}

//
//
// 장착되어설 안될 장비가 장착되어 있다면 벗김
int	CMover::InvalidEquipOff( BOOL bFakeParts )
{
	CItemElem* pItemElem = NULL;
	ItemProp* pItemProp	= NULL;
	int		i;

	for( i = 0; i < MAX_HUMAN_PARTS; i ++ )
	{
//		if( m_adwEquipment[i] == NULL_ID )		continue;

		pItemElem = NULL;		pItemProp = NULL;

		// 장착된 아이템의 프로퍼티 꺼냄.
		if( bFakeParts )	// // Fake 장비
		{
			if( m_adwEquipment[i] == NULL_ID )		continue;
			pItemProp		= prj.GetItemProp( m_adwEquipment[i] );		
		}
		else
		{
#ifdef __VOPTEQUIP
			pItemElem	= m_Inventory.GetEquip( i );//At.GetAtId( m_adwEquipment[i] );
#else
			if( m_adwEquipment[i] == NULL_ID )		continue;
			pItemElem	= m_Inventory.GetAtId( m_adwEquipment[i] );
#endif
			if( NULL != pItemElem )
				pItemProp	= pItemElem->GetProp();	
		}

		if( pItemProp == NULL )	continue;	// 프로퍼티 없으면 실패.

		// 조건검사.
		if( IsEquipAble( pItemProp, pItemElem->m_dwObjId ) == FALSE )	// 장착할 수 없는 아이템이다.
		{
			if( pItemElem )
			{
				if( DoEquip( pItemElem, FALSE ) == FALSE )		// 벗김.
				{
#ifdef __WORLDSERVER
					// 벗기는데 실패함. 인벤이 꽉찼다거나 기타등등 이유
 #ifndef _DEBUG
					Message( "아템 벗기는데 실패:%s", GetName() );
 #endif
#endif
				}
			} else
			{
			}
		}

		
	} // for
	
	return FALSE;
}

#ifdef __J0608
void CMover::SetDestParamEquip( ItemProp* pItemProp, CItemElem* pItemElem, BOOL bIgnoreSetItem )
#else	// __J0608
void CMover::SetDestParamEquip( ItemProp* pItemProp, CItemElem* pItemElem )
#endif	// __J0608
{
	if( pItemProp->dwDestParam[0] != -1 )
		SetDestParam( 0, pItemProp, 1 );
	if( pItemProp->dwDestParam[1] != -1 )
		SetDestParam( 1, pItemProp );
	
#ifdef __H0531_PROP_OPT		
	// 원소별 속성이 붙은 아이템일경우 세팅함.
	
#ifdef __UPGRADEBASE
	// 방어구이고 속성옵션값이 있으면...
	if( pItemElem && pItemElem->m_nResistAbilityOption && pItemElem->GetProp()->dwItemKind1 == IK1_ARMOR )
	{
#ifdef __THAILAND_RESIST			
		float fResult = ((float)pItemElem->m_nResistAbilityOption+1.2f) * (0.7f+(float)(pItemElem->m_nResistAbilityOption*0.01f));
		int nResult;
		nResult = fResult * fResult;
#endif //__THAILAND_RESIST
		
		if( pItemElem->m_bItemResist == SAI79::FIRE )
		{
#ifdef __THAILAND_RESIST			
			SetDestParam( DST_RESIST_FIRE, nResult, 0, 1 );
			SetDestParam( DST_RESIST_WATER, -nResult/2, 0, 1 );
			SetDestParam( DST_RESIST_WIND, nResult/2, 0, 1 );
#else //__THAILAND_RESIST
			SetDestParam( DST_RESIST_WATER, -pItemElem->m_nResistAbilityOption*2, 0, 1 );
			SetDestParam( DST_RESIST_WIND, pItemElem->m_nResistAbilityOption*2, 0, 1 );
#endif //__THAILAND_RESIST
		}
		else
		if( pItemElem->m_bItemResist == SAI79::WATER )
		{
#ifdef __THAILAND_RESIST			
			SetDestParam( DST_RESIST_WATER, nResult, 0, 1 );
			SetDestParam( DST_RESIST_ELECTRICITY, -nResult/2, 0, 1 );
			SetDestParam( DST_RESIST_FIRE, nResult/2, 0, 1 );
#else //__THAILAND_RESIST
			SetDestParam( DST_RESIST_ELECTRICITY, -pItemElem->m_nResistAbilityOption*2, 0, 1 );
			SetDestParam( DST_RESIST_FIRE, pItemElem->m_nResistAbilityOption*2, 0, 1 );
#endif //__THAILAND_RESIST
		}
		else
		if( pItemElem->m_bItemResist == SAI79::ELECTRICITY )
		{
#ifdef __THAILAND_RESIST			
			SetDestParam( DST_RESIST_ELECTRICITY, nResult, 0, 1 );
			SetDestParam( DST_RESIST_EARTH, -nResult/2, 0, 1 );
			SetDestParam( DST_RESIST_WATER, nResult/2, 0, 1 );
#else //__THAILAND_RESIST
			SetDestParam( DST_RESIST_EARTH, -pItemElem->m_nResistAbilityOption*2, 0, 1 );
			SetDestParam( DST_RESIST_WATER, pItemElem->m_nResistAbilityOption*2, 0, 1 );
#endif //__THAILAND_RESIST
		}
		else
		if( pItemElem->m_bItemResist == SAI79::EARTH )
		{
#ifdef __THAILAND_RESIST			
			SetDestParam( DST_RESIST_EARTH, nResult, 0, 1 );
			SetDestParam( DST_RESIST_WIND, -nResult/2, 0, 1 );
			SetDestParam( DST_RESIST_ELECTRICITY, nResult/2, 0, 1 );
#else //__THAILAND_RESIST
			SetDestParam( DST_RESIST_WIND, -pItemElem->m_nResistAbilityOption*2, 0, 1 );
			SetDestParam( DST_RESIST_ELECTRICITY, pItemElem->m_nResistAbilityOption*2, 0, 1 );
#endif //__THAILAND_RESIST
		}
		else
		if( pItemElem->m_bItemResist == SAI79::WIND )
		{
#ifdef __THAILAND_RESIST			
			SetDestParam( DST_RESIST_WIND, nResult, 0, 1 );
			SetDestParam( DST_RESIST_FIRE, -nResult/2, 0, 1 );
			SetDestParam( DST_RESIST_EARTH, nResult/2, 0, 1 );
#else //__THAILAND_RESIST
			SetDestParam( DST_RESIST_FIRE, -pItemElem->m_nResistAbilityOption*2, 0, 1 );
			SetDestParam( DST_RESIST_EARTH, pItemElem->m_nResistAbilityOption*2, 0, 1 );
#endif //__THAILAND_RESIST
		}
	}
	else
#endif //__UPGRADEBASE
	{
		if( pItemProp->nItemResistElecricity )
			SetDestParam( DST_RESIST_ELECTRICITY, pItemProp->nItemResistElecricity, 0, 1 );
		if( pItemProp->nItemResistFire )
			SetDestParam( DST_RESIST_FIRE, pItemProp->nItemResistFire, 0, 1 );
		if( pItemProp->nItemResistWind )
			SetDestParam( DST_RESIST_WIND, pItemProp->nItemResistWind, 0, 1 );
		if( pItemProp->nItemResistWater )
			SetDestParam( DST_RESIST_WATER, pItemProp->nItemResistWater, 0, 1 );
		if( pItemProp->nItemResistEarth )
			SetDestParam( DST_RESIST_EARTH, pItemProp->nItemResistEarth, 0, 1 );
	}
#endif // __H0531_PROP_OPT

#ifdef __J0608
	if( !bIgnoreSetItem )
	{
		int nAbilityOption	= GetSetItem( pItemElem );
		if( nAbilityOption > 0 )
			SetSetItemAvail( nAbilityOption );
	}
#endif	// __J0608
#ifdef __PIERCING_SM_TIME
	if( pItemElem )
		SetDestParamPiercingAvail( pItemElem );
#endif	// __PIERCING_SM_TIME
}

void CMover::ResetDestParamEquip( ItemProp* pItemProp, CItemElem* pItemElem )
{
	if( pItemProp->dwDestParam1 != -1 )
		ResetDestParam( pItemProp->dwDestParam1, pItemProp->nAdjParamVal1, 1 );
	if( pItemProp->dwDestParam2 != -1 )
		ResetDestParam( pItemProp->dwDestParam2, pItemProp->nAdjParamVal2, 1 );
	
#ifdef __H0531_PROP_OPT
#ifdef __UPGRADEBASE
	if( pItemElem && pItemElem->m_nResistAbilityOption && pItemElem->GetProp()->dwItemKind1 == IK1_ARMOR )
	{
#ifdef __THAILAND_RESIST			
		float fResult = ((float)pItemElem->m_nResistAbilityOption+1.2f) * (0.7f+(float)(pItemElem->m_nResistAbilityOption*0.01f));
		int nResult;
		nResult = fResult * fResult;
#endif //__THAILAND_RESIST

		if( pItemElem->m_bItemResist == SAI79::FIRE )
		{
#ifdef __THAILAND_RESIST			
			ResetDestParam( DST_RESIST_FIRE, nResult, 1 );
			ResetDestParam( DST_RESIST_WATER, -nResult/2, 1 );
			ResetDestParam( DST_RESIST_WIND, nResult/2, 1 );
#else //__THAILAND_RESIST
			ResetDestParam( DST_RESIST_WATER, -pItemElem->m_nResistAbilityOption*2, 1 );
			ResetDestParam( DST_RESIST_WIND, pItemElem->m_nResistAbilityOption*2, 1 );
#endif //__THAILAND_RESIST
		}
		else
		if( pItemElem->m_bItemResist == SAI79::WATER )
		{
#ifdef __THAILAND_RESIST			
			ResetDestParam( DST_RESIST_WATER, nResult, 1 );
			ResetDestParam( DST_RESIST_ELECTRICITY, -nResult/2, 1 );
			ResetDestParam( DST_RESIST_FIRE, nResult/2, 1 );
#else //__THAILAND_RESIST
			ResetDestParam( DST_RESIST_ELECTRICITY, -pItemElem->m_nResistAbilityOption*2, 1 );
			ResetDestParam( DST_RESIST_FIRE, pItemElem->m_nResistAbilityOption*2, 1 );
#endif //__THAILAND_RESIST
		}
		else
		if( pItemElem->m_bItemResist == SAI79::ELECTRICITY )
		{
#ifdef __THAILAND_RESIST			
			ResetDestParam( DST_RESIST_ELECTRICITY, nResult, 1 );
			ResetDestParam( DST_RESIST_EARTH, -nResult/2, 1 );
			ResetDestParam( DST_RESIST_WATER, nResult/2, 1 );
#else //__THAILAND_RESIST
			ResetDestParam( DST_RESIST_EARTH, -pItemElem->m_nResistAbilityOption*2, 1 );
			ResetDestParam( DST_RESIST_WATER, pItemElem->m_nResistAbilityOption*2, 1 );
#endif //__THAILAND_RESIST
		}
		else
		if( pItemElem->m_bItemResist == SAI79::EARTH )
		{
#ifdef __THAILAND_RESIST			
			ResetDestParam( DST_RESIST_EARTH, nResult, 1 );
			ResetDestParam( DST_RESIST_WIND, -nResult/2, 1 );
			ResetDestParam( DST_RESIST_ELECTRICITY, nResult/2, 1 );
#else //__THAILAND_RESIST
			ResetDestParam( DST_RESIST_WIND, -pItemElem->m_nResistAbilityOption*2, 1 );
			ResetDestParam( DST_RESIST_ELECTRICITY, pItemElem->m_nResistAbilityOption*2, 1 );
#endif //__THAILAND_RESIST
		}
		else
		if( pItemElem->m_bItemResist == SAI79::WIND )
		{
#ifdef __THAILAND_RESIST			
			ResetDestParam( DST_RESIST_WIND, nResult, 1 );
			ResetDestParam( DST_RESIST_FIRE, -nResult/2, 1 );
			ResetDestParam( DST_RESIST_EARTH, nResult/2, 1 );
#else //__THAILAND_RESIST
			ResetDestParam( DST_RESIST_FIRE, -pItemElem->m_nResistAbilityOption*2, 1 );
			ResetDestParam( DST_RESIST_EARTH, pItemElem->m_nResistAbilityOption*2, 1 );
#endif //__THAILAND_RESIST
		}
	} else
#endif //__UPGRADEBASE
	{	
		if( pItemProp->nItemResistElecricity )
			ResetDestParam( DST_RESIST_ELECTRICITY, pItemProp->nItemResistElecricity, 1 );
		if( pItemProp->nItemResistFire )
			ResetDestParam( DST_RESIST_FIRE, pItemProp->nItemResistFire, 1 );
		if( pItemProp->nItemResistWind )
			ResetDestParam( DST_RESIST_WIND, pItemProp->nItemResistWind, 1 );
		if( pItemProp->nItemResistWater )
			ResetDestParam( DST_RESIST_WATER, pItemProp->nItemResistWater, 1 );
		if( pItemProp->nItemResistEarth )
			ResetDestParam( DST_RESIST_EARTH, pItemProp->nItemResistEarth, 1 );
	}
#endif // __H0531_PROP_OPT

#ifdef __J0608
	int nAbilityOption	= GetSetItem( pItemElem );
	if( nAbilityOption > 0 )
		ResetSetItemAvail( nAbilityOption );
#endif	// __J0608

#ifdef __PIERCING_SM_TIME
	if( pItemElem )
		ResetDestParamPiercingAvail( pItemElem );
#endif	// __PIERCING_SM_TIME
}

#ifdef __S1201_NEW_SM_CODE
#ifdef __WORLDSERVER
void CMover::DoSMItemEquip( CItemElem* pItemElem, DWORD dwParts )
{
	BYTE nResistAttackLeft = (BYTE)0xff;
	BYTE nResistAttackRight = (BYTE)0xff;
	BYTE nResistDefense = (BYTE)0xff;
	BYTE nResist = 0;
	switch( pItemElem->m_nResistSMItemId )
	{
	case II_CHR_SYS_SCR_FIREASTONE:
		nResist = SAI79::FIRE;
		break;
	case II_CHR_SYS_SCR_WATEILSTONE:
		nResist = SAI79::WATER;
		break;
	case II_CHR_SYS_SCR_WINDYOSTONE:
		nResist = SAI79::WIND;
		break;
	case II_CHR_SYS_SCR_LIGHTINESTONE:
		nResist = SAI79::ELECTRICITY;
		break;
	case II_CHR_SYS_SCR_EARTHYSTONE:
		nResist = SAI79::EARTH;
		break;
	case II_CHR_SYS_SCR_DEFIREASTONE:
		nResist = SAI79::FIRE;
		break;
	case II_CHR_SYS_SCR_DEWATEILSTONE:
		nResist = SAI79::WATER;
		break;
	case II_CHR_SYS_SCR_DEWINDYOSTONE:
		nResist = SAI79::WIND;
		break;
	case II_CHR_SYS_SCR_DELIGHTINESTONE:
		nResist = SAI79::ELECTRICITY;
		break;
	case II_CHR_SYS_SCR_DEEARTHYSTONE:
		nResist = SAI79::EARTH;
		break;
	}

	if( dwParts == PARTS_LWEAPON )
	{
		nResistAttackLeft = nResist;
	}
	else if( dwParts == PARTS_RWEAPON )
	{
		nResistAttackRight = nResist;
	}
	else
	{
		nResistDefense = nResist;
	}

	ItemProp* pItemProp = NULL;
	pItemProp = prj.GetItemProp( pItemElem->m_nResistSMItemId );
	if( pItemProp )
	{
		if( nResistAttackLeft != (BYTE)0xff )
		{
			m_nAttackResistLeft = nResistAttackLeft;
			((CUser*)this)->AddResistSMMode( m_nAttackResistLeft, m_nAttackResistRight, m_nDefenseResist );
			SetSMMode( SM_RESIST_ATTACK_LEFT, pItemProp->dwCircleTime );
			g_dpDBClient.SendLogSMItemUse( "1", (CUser*)this, pItemElem, pItemElem->GetProp() );
			g_dpDBClient.SendLogSMItemUse( "1", (CUser*)this, NULL, pItemProp );
		}
		else
		if( nResistAttackRight != (BYTE)0xff )
		{
			m_nAttackResistRight = nResistAttackRight;
			((CUser*)this)->AddResistSMMode( m_nAttackResistLeft, m_nAttackResistRight, m_nDefenseResist );
			SetSMMode( SM_RESIST_ATTACK_RIGHT, pItemProp->dwCircleTime );
			g_dpDBClient.SendLogSMItemUse( "1", (CUser*)this, pItemElem, pItemElem->GetProp() );
			g_dpDBClient.SendLogSMItemUse( "1", (CUser*)this, NULL, pItemProp );
		}
		else
		if( nResistDefense != (BYTE)0xff )
		{
			m_nDefenseResist = nResistDefense;
			((CUser*)this)->AddResistSMMode( m_nAttackResistLeft, m_nAttackResistRight, m_nDefenseResist );
			SetSMMode( SM_RESIST_DEFENSE, pItemProp->dwCircleTime );
			g_dpDBClient.SendLogSMItemUse( "1", (CUser*)this, pItemElem, pItemElem->GetProp() );
			g_dpDBClient.SendLogSMItemUse( "1", (CUser*)this, NULL, pItemProp );
		}
	}
}

void CMover::DoSMItemUnEquip( CItemElem* pItemElem, DWORD dwParts )
{
//	BYTE nResist = (BYTE)0xff;
	if( pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_FIREASTONE || pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_WATEILSTONE ||
		pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_WINDYOSTONE || pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_LIGHTINESTONE ||
		pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_EARTHYSTONE
		)
	{
		if( dwParts == PARTS_LWEAPON )
		{
//			m_nAttackResistLeft = nResist;
			SetSMMode( SM_RESIST_ATTACK_LEFT, 1 );
			g_dpDBClient.SendLogSMItemUse( "2", (CUser*)this, pItemElem, pItemElem->GetProp() );
		}
		else
		{
//			m_nAttackResistRight = nResist;
			SetSMMode( SM_RESIST_ATTACK_RIGHT, 1 );
		}
		pItemElem->m_nResistSMItemId = 0;
		((CUser*)this)->AddCommercialElem( pItemElem->m_dwObjId, 0 );
		g_dpDBClient.SendLogSMItemUse( "2", (CUser*)this, pItemElem, pItemElem->GetProp() );
	}
	else
	if( pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_DEFIREASTONE || pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_DEWATEILSTONE ||
		pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_DEWINDYOSTONE || pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_DELIGHTINESTONE ||
		pItemElem->m_nResistSMItemId == II_CHR_SYS_SCR_DEEARTHYSTONE
		)
	{
//		m_nDefenseResist = nResist;
		SetSMMode( SM_RESIST_DEFENSE, 1 );
		pItemElem->m_nResistSMItemId = 0;
		((CUser*)this)->AddCommercialElem( pItemElem->m_dwObjId, 0 );
		g_dpDBClient.SendLogSMItemUse( "2", (CUser*)this, pItemElem, pItemElem->GetProp() );
	}
}
#endif // __WORLDSERVER
#endif // __S1201_NEW_SM_CODE


// 돈획득 	
BOOL CMover::PickupGold( int nGold, BOOL bDropMob, BOOL requireFullCredit )
{
	ASSERT( nGold > 0 );
	if( nGold <= 0 )
	{
		Error( "PickupGold" );
		return FALSE;
	}

#ifdef __WORLDSERVER
//	CMclAutoLock	Lock2( g_PartyMng.m_AddRemoveLock );
	g_PartyMng.m_AddRemoveLock.Enter( theLineFile );	// lock2

	CParty *pParty	= g_PartyMng.GetParty( m_idparty );
	if( pParty && pParty->IsMember( m_idPlayer ) && bDropMob )	// 파티가 있고 몹이 떨군 돈만 분배된다.
	{
		// 파티가 있는 상태에서 돈을 집으려면 돈이 분배된다.
		// 몬스터가 드롭한돈만 분배되어야 한다.
		int nNumInsideMember = 1;		// 돈 줍는사람 중심으로 반경 xx미터 이내있는사람이 몇명이나 되는지 검사. 
		CUser *pListMember[MAX_PTMEMBER_SIZE];
		int	nMaxListMember = 0;
		CUser* pMember	= NULL;
		int i;
		float fDist;
		D3DXVECTOR3	vDist;

		// 돈줍는사람 반경안에 드는 멤버들만 추려낸다.
		memset( pListMember, 0, sizeof(pListMember) );
		for( i = 0; i < pParty->m_nSizeofMember && i < MAX_PTMEMBER_SIZE; i++ )
		{
			pMember	= g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
			if( IsValidObj( pMember ) && pMember->GetWorld()==GetWorld() )
			{
				vDist = pMember->GetPos() - GetPos();
				fDist = D3DXVec3LengthSq( &vDist );		// 돈 줍는사람과 멤버간의 거리.
				if( fDist < 32.0f * 32.0f )				// xx미터보다 작으면
				{
					pListMember[ nMaxListMember++ ] = pMember;
				}
			}
		}

        if(requireFullCredit)
        {
            bool safe=nMaxListMember>0&&pParty->m_nSizeofMember<=MAX_PTMEMBER_SIZE;
            if(safe)
            {
                const int maxShare=nGold/nMaxListMember+nGold%nMaxListMember;
                for(i=0;i<nMaxListMember;++i)
                    if(maxShare>0&&(pListMember[i]->GetGold()<0||maxShare>INT_MAX-pListMember[i]->GetGold()))safe=false;
            }
            if(!safe){g_PartyMng.m_AddRemoveLock.Leave(theLineFile);return FALSE;}
        }
		if( nMaxListMember > 0 )
		{
			int nShare = nGold / nMaxListMember;		// 멤버 각각의 몫
			int nRest  = nGold % nMaxListMember;		// 나누고난 후 나머지.
			if( nShare )	// 몫이 있을때.
			{
				for( i = 0; i < nMaxListMember; i++ )
				{
					pMember = pListMember[i];
					pMember->PickupGoldCore( nShare );
				}
			}

			// 나머지는 랜덤으로 한사람이 가짐.
			if( nRest )
			{
				pMember = pListMember[ random(nMaxListMember) ];	
				pMember->PickupGoldCore( nRest );
			}
		}
		else
		{
		#ifdef __XDEBUG
			FILEOUT( "..\\PartyError.txt", "파티돈줍기에러:%s %d %d", GetName(), pParty->m_nSizeofMember, nMaxListMember );
			for( i = 0; i < pParty->m_nSizeofMember; i ++ )
			{
				pMember		= g_UserMng.GetUserByPlayerID( pParty->m_aMember[i].m_uPlayerId );
				if( IsValidObj( pMember ) )
				{
					FILEOUT( "..\\PartyError.txt", "%d %s", i, pMember->GetName() );
				}
			}
		#endif // __XDEBUG
		}
	} 
	else
#endif // WORLDSERVER	
	{
		// 파티 없을때
        if(requireFullCredit&&(GetGold()<0||nGold>INT_MAX-GetGold()))
        {
#ifdef __WORLDSERVER
            g_PartyMng.m_AddRemoveLock.Leave(theLineFile);
#endif
            return FALSE;
        }
		PickupGoldCore( nGold );
	}

#ifdef __WORLDSERVER
	g_PartyMng.m_AddRemoveLock.Leave( theLineFile );	// unlock2
#endif	// __WORLDSERVER
    return TRUE;
}


void CMover::PickupGoldCore( int nGold )
{
	AddGold( nGold );

#ifdef __WORLDSERVER
	if( IsPlayer() )
	{
		//((CUser*)this)->AddDefinedText( TID_GAME_REAPMONEY, "%d %d", nGold, GetGold() );
		((CUser*)this)->AddGoldText( nGold );
		if( nGold >= 500 )
		{
			LogItemInfo aLogItem;
			aLogItem.Action = "R";
			aLogItem.SendName = "GROUND";
			aLogItem.RecvName = GetName();
			aLogItem.WorldId = GetWorld()->GetID();
			aLogItem.Gold = GetGold() - nGold;
			aLogItem.Gold2 = GetGold();
			aLogItem.ItemName = "SEED";
			aLogItem.itemNumber = nGold;
			g_DPSrvr.OnLogItem( aLogItem );
		}										
	}
#endif	// __WORLDSERVER
}


#ifdef __WORLDSERVER
// 돈을 땅에 떨군다.  bPK - PK당한 경우 
CItem* CMover::DropGold( DWORD dwGold, const D3DXVECTOR3& vPos, BOOL bPK )
{
	if( IsDropableState( bPK ) == FALSE )
		return NULL;

	CWorld *pWorld = GetWorld();
	if( !pWorld ) return NULL;

	int nGold	= (int)dwGold;
	if( nGold > 0 && nGold <= (int)GetGold() )
	{
		LogItemInfo aLogItem;
		const bool logDrop = nGold >= 500;
		if( logDrop )
		{
			aLogItem.Action = "D";
			aLogItem.SendName = GetName();
			aLogItem.RecvName = "GROUND";	// 땅에 버린것
			aLogItem.WorldId = pWorld->GetID();
			aLogItem.Gold = GetGold();
			aLogItem.Gold2 = GetGold() - nGold;
			aLogItem.ItemName = "SEED";
			aLogItem.itemNumber = nGold;

		}

//		SetPointParam( DST_GOLD, GetGold() - nGold );
		std::unique_ptr<CItem> pending(new CItem);
		CItem* pItem = pending.get();
		CItemElem* pItemElem = new CItemElem;
		pItem->m_pItemBase = pItemElem;
		pItemElem->m_dwItemType		= ITYPE_ITEM;
		
		if( nGold <= (int)prj.GetItemProp( II_GOLD_SEED1 )->dwAbilityMax )
			pItemElem->m_dwItemId	= II_GOLD_SEED1;
		else if( nGold <= (int)prj.GetItemProp( II_GOLD_SEED2 )->dwAbilityMax )
			pItemElem->m_dwItemId	= II_GOLD_SEED2;
		else if( nGold <= (int)prj.GetItemProp( II_GOLD_SEED3 )->dwAbilityMax )
			pItemElem->m_dwItemId	= II_GOLD_SEED3;
		else
			pItemElem->m_dwItemId	= II_GOLD_SEED4;

		pItemElem->m_nItemNum	= (short)nGold;				// __NPP_050308 이후에는 사용하지 않을 것
		pItemElem->m_nHitPoint  = nGold;					// int형으로 돈을 버리게 하기 위해서 이 변수를 사용 

		pItem->SetIndex( D3DDEVICE, pItemElem->m_dwItemId );
		pItem->SetPos( vPos );
		pItem->SetAngle( (float)xRandom( 360 ) );
		pItem->m_dwDropTime		= timeGetTime();	

		pWorld->AddObj( pItem, TRUE );
		if( pItem->GetWorld() != pWorld ) return NULL;
		pending.release();
		AddGold( -nGold );
		if( logDrop ) g_DPSrvr.OnLogItem( aLogItem );
		return pItem;
	}
	
	return NULL;
}
#endif // __WORLDSERVER