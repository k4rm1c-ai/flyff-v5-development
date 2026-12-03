#include "stdafx.h"
#include "defineText.h"
#include "defineItem.h"
#include "defineSkill.h"
#include "dpcoreclient.h"
#include "dpdatabaseclient.h"
#include "dpsrvr.h"
#include "user.h"
#include "worldmng.h"
#include "misc.h"
#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#endif	// __NEWGUILD

#ifdef __INFOCRITSECT_DEBUG__
#include "threadmng.h"
#endif	// __INFOCRITSECT_DEBUG__

#include "..\_Common\Ship.h"

#include "Party.h"
extern	CPartyMng			g_PartyMng;
extern	CUserMng			g_UserMng;
extern	CDPDatabaseClient	g_dpDBClient;
extern	CDPCoreClient		g_DPCoreClient;
extern	CWorldMng			g_WorldMng;

#include "..\_Network\ErrorCode.h"

#ifdef __XCOLLECT0705

void CDPSrvr::OnDoCollect( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	OBJID idTarget;
	ar >> idTarget;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
	{
#ifdef __DEADLOCK__
		if( pUser->GetIndex() == 0 )
		{
			WriteError( "PACKETTYPE_DO_COLLECT" );
			return;
		}
#endif	// __DEADLOCK__
		prj.m_AddRemoveLock.Enter( theLineFile );
		CMover *pTarget = prj.GetMover( idTarget );
		if( IsValidObj( pTarget ) )
		{
			BOOL bSuccess = FALSE;
			if( pTarget->IsDie() && pTarget->GetProp() && pTarget->GetProp()->dwClass == RANK_MATERIAL )
			{
				pUser->Lock( theLineFile );
				bSuccess = pUser->DoCollect( pTarget );
				pUser->Unlock( theLineFile );
			}

			if( bSuccess )	// 성공판정났으면 클라에도 보내줌.
				g_UserMng.AddDoCollect( pUser, idTarget );
		}
		prj.m_AddRemoveLock.Leave( theLineFile );
	}
}
#endif // xCollect0705

// 클라이언트로 부터 받은 에러코드를 로그로 남긴다.
void CDPSrvr::OnError( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize)
{
	int		nCode, nData;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
	{
		ar >> nCode >> nData;
		switch( nCode )
		{
		case FE_GENERAL:
#ifdef _DEBUG
			{
				//			CShip *pObj = new CShip;
				CObj *pObj	= CreateObj( D3DDEVICE, OT_SHIP, 4 );
				pObj->SetPos( pUser->GetPos() );
				//			pObj->SetIndex( D3DDEVICE, 11, TRUE );
				pUser->GetWorld()->AddObj( pObj, TRUE );
			}
#endif
			break;
		case FE_INVALIDATTACKER:	// 클라이언트에서 어태커가 invalid한경우(유령몹 버그)
			{
#ifndef _DEBUG
				OBJID idAttacker = (OBJID)nData;
				prj.m_AddRemoveLock.Enter( theLineFile );
				CMover *pAttacker = prj.GetMover( idAttacker );
				if( IsValidObj(pAttacker) )
				{
					Error( "2OnError : FE_INVALIDATTACKER 피해자:%s(%f,%f,%f), 공격자:%s(%f,%f,%f)", pUser->GetName(), pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z,
						pAttacker->GetName(), pAttacker->GetPos().x, pAttacker->GetPos().y, pAttacker->GetPos().z );
					pUser->AddCorrReq( pAttacker );	// 요청한 클라에게 인밸리드한 어태커를 다시 보내줌.
				}
				else
					Error( "2OnError : FE_INVALIDATTACKER 피해자:%s(%f,%f,%f) 이런젠장 서버에서도 pAttacker는 Invalid다. 0x%08x", 
					pUser->GetName(), pUser->GetPos().x, pUser->GetPos().y, pUser->GetPos().z,
					nData );
				
				prj.m_AddRemoveLock.Leave( theLineFile );
#endif // not debug
				//		case NEXT:
				
			}
			break;
		}
	} else
		Message( "2CDPSrvr::OnError 이런 젠장 pUser마저 Invalid다. %d %d", dpidCache, dpidUser );
}

void CDPSrvr::OnShipActMsg( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	DWORD dwMsg;
	OBJID idShip;
	int nParam1, nParam2;
	ar >> dwMsg >> nParam1 >> nParam2 >> idShip;
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( pUser ) )
	{
		if( IsInvalidObj( pUser->GetIAObjLink() ) )		return;
		if( idShip != pUser->GetIAObjLink()->GetId() )
		{
			Error( "OnShipActMsg : 클라에서 보내온 아이디(%d)와 서버에서의 아이디(%d)가 다르다", idShip, pUser->GetIAObjLink()->GetId() );
			return;
		}
		
		CShip *pShip = prj.GetShip( idShip );
		if( IsValidObj( pShip ) )
		{
			pShip->SendActMsg( (OBJMSG)dwMsg, nParam1, nParam2, 0 );
			//			g_DPCoreClient.SendShipActMsg( pUser, dwMsg, nParam1, nParam2 );
			g_UserMng.AddShipActMsg( pUser, pShip, dwMsg, nParam1, nParam2 );
		}
	}
}
