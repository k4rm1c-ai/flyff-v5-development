#include "stdafx.h"
#include "defineText.h"
#include "defineSkill.h"
#include "party.h"
#include "PartyScrollPortV1.h"
#include <memory>

#ifdef __CORESERVER
#include "dpcoresrvr.h"
extern	CDPCoreSrvr g_dpCoreSrvr;
#include "player.h"
extern	CPlayerMng	g_PlayerMng;
#endif // __CORESERVER

#ifdef __WORLDSERVER
#include "User.h"
extern	CUserMng	g_UserMng;
#include "dpcoreclient.h"
extern	CDPCoreClient	g_DPCoreClient;
#include "dpdatabaseclient.h"
extern	CDPDatabaseClient	g_dpDBClient;
#endif	// __WORLDSERVER



MemPooler<CParty>*	CParty::m_pPool		= new MemPooler<CParty>( 512 );
/*--------------------------------------------------------------------------------*/

CParty::CParty()
#ifdef __INFOCRITSECT_DEBUG__
: m_AddRemoveLock( "CParty::m_AddRemoveLock" )
#endif	// __INFOCRITSECT_DEBUG__
{
	m_uPartyId	= 0;
	m_nSizeofMember	= 0;
	memset( m_sParty, 0, sizeof(m_sParty) );
	m_nLevel = 1;
	m_nExp = m_nPoint = 0;
	m_nTroupsShareExp = m_nTroupeShareItem = 0;
	m_nKindTroup = 0;							// 단막극단
	m_nReferens = 0;
	m_nGetItemPlayerId = 0;
    m_dwRangeObservedTick=0;
	int i = 0;
for( i = 0 ; i < MAX_PARTYMODE ; i++ )
	{
		m_nModeTime[i] = 0;
	}
	m_idDuelParty = 0;
}

CParty::~CParty()
{
}

void CParty::InitParty()
{
	m_uPartyId	= 0;
	m_nSizeofMember	= 0;
	memset( m_sParty, 0, sizeof(m_sParty) );
	m_nLevel = 1;
	m_nExp = m_nPoint = 0;
	m_nTroupsShareExp = m_nTroupeShareItem = 0;
	m_nKindTroup = 0;							// 단막극단
	m_nReferens = 0;	
    m_nGetItemPlayerId=0;m_idDuelParty=0;m_dwRangeObservedTick=0;
    for(int i=0;i<MAX_PARTYMODE;++i)m_nModeTime[i]=0;
    for(int i=0;i<MAX_PTMEMBER_SIZE;++i)m_aMember[i]=PartyMember();
}

#ifndef __CORESERVER
CMover* CParty::GetLeader( void ) 
{ 
#ifdef __WORLDSERVER
	CMover *pLeader = (CMover *)g_UserMng.GetUserByPlayerID( m_aMember[0].m_uPlayerId );	// 리더의 포인터
	return pLeader;
#else
	CMover *pLeader = (CMover *)prj.GetUserByID( m_aMember[0].m_uPlayerId );	// 리더의 포인터
	return pLeader;
#endif
}
#endif // __CORESERVER

int CParty::FindMember( u_long uPlayerId )
{
//	CMclAutoLock	Lock( m_AddRemoveLock );

    if(!PartyGuildLifecycleV1::MemberId(uPlayerId)||m_nSizeofMember<0||m_nSizeofMember>MAX_PTMEMBER_SIZE)return -1;
	int i = 0;
for( i = 0; i < m_nSizeofMember && i < MAX_PTMEMBER_SIZE; i++ )
		if( m_aMember[i].m_uPlayerId == uPlayerId )
			return i;
	return -1;
}

BOOL CParty::NewMember( u_long uPlayerId, LONG nLevel, LONG nJob, BYTE nSex, LPSTR szName )
{
//	CMclAutoLock	Lock( m_AddRemoveLock );
	if(!szName||!szName[0]||!PartyGuildLifecycleV1::MemberId(uPlayerId)||m_nSizeofMember<0||m_nSizeofMember>=MAX_PTMEMBER_SIZE)
		return FALSE;
	
	if( IsMember( uPlayerId ) == FALSE && m_nSizeofMember < MAX_PTMEMBER_SIZE )
	{
        m_aMember[m_nSizeofMember]=PartyMember();
		m_aMember[m_nSizeofMember].m_uPlayerId = uPlayerId;
		m_aMember[m_nSizeofMember].m_nLevel = nLevel;
		m_aMember[m_nSizeofMember].m_nJob = nJob;
		m_aMember[m_nSizeofMember].m_nSex = nSex;
        m_aMember[m_nSizeofMember].m_bRemove = FALSE;
		lstrcpyn( m_aMember[m_nSizeofMember].m_szName, szName ? szName : "", _countof(m_aMember[m_nSizeofMember].m_szName) );
		m_nSizeofMember++;
        RecountDisconnected();
		return TRUE;
	}
	return FALSE;
}

BOOL CParty::DeleteMember( u_long uPlayerId )
{
	int Findid = FindMember( uPlayerId );
	if( Findid >= 0)
	{
		int i = 0;
for( i = Findid ; i < m_nSizeofMember-1 ; i++ )
		{
			memcpy( &m_aMember[i], &m_aMember[i+1], sizeof(PartyMember) );
		}
		m_nSizeofMember--;
        m_aMember[m_nSizeofMember]=PartyMember();
        if(Findid==0&&m_nSizeofMember>0&&m_aMember[0].m_bRemove)
            for(int i=1;i<m_nSizeofMember;++i)if(!m_aMember[i].m_bRemove){SwapPartyMember(0,i);break;}
        if(!IsMember((u_long)m_nGetItemPlayerId))
            m_nGetItemPlayerId=(int)GetPlayerId(0);
        RecountDisconnected();
		return TRUE;
	}
	return FALSE;
}

void CParty::ChangeLeader( u_long uLeaderId )
{
	int changeIndex = FindMember( uLeaderId );
    if(changeIndex>=0&&!m_aMember[changeIndex].m_bRemove)
    {
        if(changeIndex!=0)SetPartyMode(PARTY_PARSKILL_MODE,0);
        SwapPartyMember(0,changeIndex);
    }
}

void CParty::RecountDisconnected()
{
    m_nReferens=0;
    for(int i=0;i<m_nSizeofMember&&i<MAX_PTMEMBER_SIZE;++i)
        if(m_aMember[i].m_uPlayerId&&m_aMember[i].m_bRemove)++m_nReferens;
}
bool CParty::SetMemberConnection(u_long id,bool disconnected)
{
    const int i=FindMember(id);
    if(i<0)return false;
    PartyMember& member=m_aMember[i];
    if((member.m_bRemove!=FALSE)==disconnected){RecountDisconnected();return false;}
    member.m_bRemove=disconnected?TRUE:FALSE;
    if(disconnected)member.m_tTime=CTime::GetCurrentTime();
    RecountDisconnected();
    return true;
}
#ifdef __CORESERVER
void CParty::ClearLeaderModes()
{
    for(int i=0;i<MAX_PARTYMODE;++i)if(m_nModeTime[i])
    {m_nModeTime[i]=0;g_dpCoreSrvr.SendSetPartyMode(m_uPartyId,i,FALSE);}
}
#endif

void CParty::Serialize( CAr & ar )
{
//	CMclAutoLock Lock( m_AddRemoveLock );
	
	if( ar.IsStoring() )
	{
		ar << m_uPartyId << m_nKindTroup << m_nSizeofMember;
		ar << m_nLevel << m_nExp << m_nPoint;
		ar << m_nTroupsShareExp << m_nTroupeShareItem;
		ar << m_idDuelParty;
		int i = 0;
		for( i = 0 ; i < MAX_PARTYMODE  ; i++ )
		{
			ar << (i==PARTY_PARSKILL_MODE?(int)RangeRemaining():m_nModeTime[i]);
		}
		if( m_nKindTroup )
			ar.WriteString( m_sParty );
		for( i = 0 ; i < m_nSizeofMember ; i++ )
		{
			ar << m_aMember[i].m_uPlayerId;
			ar << m_aMember[i].m_nLevel;
			ar << m_aMember[i].m_nJob;
			ar << m_aMember[i].m_bRemove;
			ar << m_aMember[i].m_nSex;
			ar.WriteString( m_aMember[i].m_szName );
		}
	}
	else
	{
		u_long partyId = 0, duelId = 0;
		int kind = 0, count = 0, shareExp = 0, shareItem = 0;
		LONG level = 0, exp = 0, point = 0;
		int modeTime[MAX_PARTYMODE] = { 0 };
		TCHAR name[33];
		ZeroMemory(name,sizeof(name));
		PartyMember members[MAX_PTMEMBER_SIZE];
		ar >> partyId >> kind >> count;
		if(ar.IsOverrun()||count<0||count>MAX_PTMEMBER_SIZE||(kind!=0&&kind!=1)||(count>0&&!PartyGuildLifecycleV1::MemberId(partyId)))
		{ ar.OnOverrun(NULL, 0); return; }
		ar >> level >> exp >> point >> shareExp >> shareItem >> duelId;
		for( int i = 0; i < MAX_PARTYMODE; ++i )
			ar >> modeTime[i];
		if( kind )
			ar.ReadString( name, sizeof(name) / sizeof(name[0]) );
        if(ar.IsOverrun()||level<1||exp<0||point<0||
           !PartyGuildLifecycleV1::SnapshotExpMode(shareExp)||!PartyGuildLifecycleV1::ItemMode(shareItem))
        {ar.OnOverrun(NULL,0);return;}
        for(int i=0;i<MAX_PARTYMODE;++i)if(modeTime[i]<0||!PartyScrollPortV1::ValidModeDuration(i,(unsigned)modeTime[i])){ar.OnOverrun(NULL,0);return;}
		for( int i = 0; i < count; ++i )
		{
			ar >> members[i].m_uPlayerId >> members[i].m_nLevel >> members[i].m_nJob;
			ar >> members[i].m_bRemove >> members[i].m_nSex;
			ar.ReadString( members[i].m_szName, sizeof(members[i].m_szName) / sizeof(members[i].m_szName[0]) );
            if(ar.IsOverrun()||!PartyGuildLifecycleV1::MemberId(members[i].m_uPlayerId)||
               (members[i].m_bRemove!=TRUE&&members[i].m_bRemove!=FALSE))
            {ar.OnOverrun(NULL,0);return;}
            for(int j=0;j<i;++j)if(members[j].m_uPlayerId==members[i].m_uPlayerId)
            {ar.OnOverrun(NULL,0);return;}
            // Preserve non-wire state by character identity, never slot.
            const int old=(partyId==m_uPartyId)?FindMember(members[i].m_uPlayerId):-1;
            if(old>=0)
            {
                if(m_aMember[old].m_bRemove==members[i].m_bRemove)members[i].m_tTime=m_aMember[old].m_tTime;
#if defined(__WORLDSERVER)||defined(__CLIENT)
                members[i].m_vPos=m_aMember[old].m_vPos;
#endif
            }
		}
        const bool sameParty=partyId==m_uPartyId;
		m_uPartyId = partyId; m_nKindTroup = kind; m_nSizeofMember = count;
		m_nLevel = level; m_nExp = exp; m_nPoint = point;
		m_nTroupsShareExp = shareExp; m_nTroupeShareItem = shareItem; m_idDuelParty = duelId;
		memcpy( m_nModeTime, modeTime, sizeof(modeTime) );
        m_dwRangeObservedTick=GetTickCount();
		memcpy( m_sParty, name, sizeof(name) );
        for(int i=0;i<MAX_PTMEMBER_SIZE;++i)m_aMember[i]=members[i];
        if(!sameParty||!IsMember((u_long)m_nGetItemPlayerId))m_nGetItemPlayerId=(int)GetPlayerId(0);
        RecountDisconnected();
	}
}

void CParty::SwapPartyMember( int first, int Second )
{
	if( first < 0 || Second < 0 || first >= m_nSizeofMember || Second >= m_nSizeofMember || first >= MAX_PTMEMBER_SIZE || Second >= MAX_PTMEMBER_SIZE )
		return;
	PartyMember PartyMemberBuf;

	memcpy( &PartyMemberBuf, &m_aMember[first], sizeof(PartyMember) );
	memcpy( &m_aMember[first], &m_aMember[Second], sizeof(PartyMember) );
	memcpy( &m_aMember[Second], &PartyMemberBuf, sizeof(PartyMember) );
}

void CParty::SetPartyMode( int nMode, DWORD dwSkillTime )
{
	if(!PartyScrollPortV1::ValidModeDuration(nMode,dwSkillTime))
		return;
	m_nModeTime[nMode] = (int)dwSkillTime;
    if(nMode==PARTY_PARSKILL_MODE)m_dwRangeObservedTick=GetTickCount();	
}

#ifdef __WORLDSERVER
void CParty::SetPartyLevel( CUser* pUser, DWORD dwLevel, DWORD dwPoint )
{
	g_DPCoreClient.SendPartyLevel( pUser, dwLevel, dwPoint );
}
#endif // __WORLDSERVER

void CParty::GetPoint( int nTotalLevel, int nMemberSize, int nDeadLeavel )
{
#ifdef __WORLDSERVER
    if(nMemberSize<=0||nMemberSize>MAX_PTMEMBER_SIZE||m_nSizeofMember<=0||m_nSizeofMember>MAX_PTMEMBER_SIZE)return;
    unsigned flags=0;
#ifdef __SM_CODE_0729
    CMover* leader=GetLeader();
    if(IsValidObj(leader)){
        if(leader->IsSMMode(SM_PARTYBLESS))flags|=PartyScrollPortV1::Bless;
        if(leader->IsSMMode(SM_PARTYEXP1)||leader->IsSMMode(SM_PARTYEXP7)||leader->IsSMMode(SM_PARTYEXP15))flags|=PartyScrollPortV1::ExpUp;
    }
#endif
#ifndef __PARTYDEBUG
	if( (nTotalLevel / nMemberSize) - nDeadLeavel < 5 )
#endif // __PARTYDEBUG
	{
		if( m_nKindTroup == 0 ) // 단막극단
		{
			if( m_nLevel < MAX_PARTYLEVEL )
			{
				g_DPCoreClient.SendAddPartyExp( m_uPartyId, nDeadLeavel, flags );
			}	
		}
		else // 순회극단
		{
			g_DPCoreClient.SendAddPartyExp( m_uPartyId, nDeadLeavel, flags );
		}
	}
#endif // __WORLDSERVER
}

void CParty::DoUsePartySkill( u_long uPartyId, u_long uLeaderid, int nSkill )
{
#ifdef __WORLDSERVER
	CUser* pMember	= NULL;
	int		i;
    if(nSkill<ST_CALL||nSkill>ST_GIFTBOX||m_nSizeofMember<=0||m_nSizeofMember>MAX_PTMEMBER_SIZE)return;
    BOOL stack=FALSE;
#ifdef __SM_CODE_0729
    CMover* leader=GetLeader();
    if(!IsValidObj(leader))return;
    stack=leader->IsSMMode(SM_PARTYEXTEND1)||leader->IsSMMode(SM_PARTYEXTEND7)||leader->IsSMMode(SM_PARTYEXTEND15);
#endif
	
	if( IsLeader( uLeaderid ) && m_nKindTroup == 1 )
	{
		ItemProp* pItemProp =  prj.GetPartySkill( nSkill );
		if( pItemProp )
		{
#ifndef __PARTYDEBUG
			if( int( GetLevel() - pItemProp->dwReqDisLV ) >= 0 )
#endif // __PARTYDEBUG
			{
#ifndef __PARTYDEBUG
				if( int( GetPoint() - pItemProp->dwExp) >= 0 )
#endif // __PARTYDEBUG
				{

					switch( nSkill )
					{
					case ST_CALL:
						{
							g_DPCoreClient.SendRemovePartyPoint( uPartyId, pItemProp->dwExp );
							CUser *pLeader = g_UserMng.GetUserByPlayerID( m_aMember[0].m_uPlayerId );	// 리더의 포인터
							if( IsValidObj( pLeader ) == FALSE )
								break;

							// 단장 중심으로 모여달라는 표시
							for( i = 0; i < m_nSizeofMember; i ++ )		// 단장(0)에게는 보낼필요 없다.
							{
								pMember		= g_UserMng.GetUserByPlayerID( m_aMember[i].m_uPlayerId );
									// 단장 어라운드 지역에 있는 사람에게만 보낸다
//								if( IsValidObj( (CObj*)pMember ) && pLeader->IsNearPC( pMember ) && pMember->IsOrigin() )
								if( IsValidObj( (CObj*)pMember ) )
								{
									pMember->AddPartySkillCall( pLeader->GetPos() );		// 각 멤버들에게 단장이 좌표를 전송함.
								}
							}
						}
						break;
					case ST_BLITZ:
						{
							CUser *pLeader = g_UserMng.GetUserByPlayerID( m_aMember[0].m_uPlayerId );	// 리더의 포인터
							if( IsValidObj( pLeader ) == FALSE )
								break;

							if( pLeader->m_idSetTarget != NULL_ID )
							{
								CMover *pT = prj.GetMover( pLeader->m_idSetTarget );
								if( pT && !pT->IsPlayer() )
								{
									g_DPCoreClient.SendRemovePartyPoint( uPartyId, pItemProp->dwExp );
									// 단장이 타겟으로 집중공격 표시
									for( i = 0; i < m_nSizeofMember; i ++ )
									{
										pMember		= g_UserMng.GetUserByPlayerID( m_aMember[i].m_uPlayerId );
#ifdef __SM_PARTYSKILL_0728
										if( IsValidObj( (CObj*)pMember ) )
										{
											if( m_nModeTime[PARTY_GIFTBOX_MODE] || m_nModeTime[PARTY_FORTUNECIRCLE_MODE] )
											{
												pMember->AddPartySkillBlitz( pLeader->m_idSetTarget );		// 각 멤버들에게 단장타겟으로 잡은 무버의 아이디를 보냄.
											}
											else
											{
												if( pLeader->IsNearPC( pMember ) && pMember->IsOrigin() )
													pMember->AddPartySkillBlitz( pLeader->m_idSetTarget );		// 각 멤버들에게 단장타겟으로 잡은 무버의 아이디를 보냄.
											}
										}
#else // __SM_PARTYSKILL_0728
										if( IsValidObj( (CObj*)pMember ) && pLeader->IsNearPC( pMember ) && pMember->IsOrigin() )
										{
											pMember->AddPartySkillBlitz( pLeader->m_idSetTarget );		// 각 멤버들에게 단장타겟으로 잡은 무버의 아이디를 보냄.
										}
#endif // __SM_PARTYSKILL_0728
									}
								}
								else
								{
									pLeader->AddSendErrorParty( ERROR_NOTTARGET, ST_BLITZ );
								}
							}
							else
							{
								pLeader->AddSendErrorParty( ERROR_NOTTARGET, ST_BLITZ );
								// 타겟을 안잡았다.
							}
						}
						break;
					case ST_RETREAT:
						{
							g_DPCoreClient.SendRemovePartyPoint( uPartyId, pItemProp->dwExp );
							// 후퇴 표시
							CUser *pLeader = g_UserMng.GetUserByPlayerID( m_aMember[0].m_uPlayerId );	// 리더의 포인터
							if( IsValidObj( pLeader ) == FALSE )
								break;

							for( i = 0; i < m_nSizeofMember; i ++ )
							{
								pMember		= g_UserMng.GetUserByPlayerID( m_aMember[i].m_uPlayerId );
#ifdef __SM_PARTYSKILL_0728
								if( IsValidObj( (CObj*)pMember ) )
								{
									if( m_nModeTime[PARTY_GIFTBOX_MODE] || m_nModeTime[PARTY_FORTUNECIRCLE_MODE] )
									{
										pMember->AddHdr( pMember->GetId(), SNAPSHOTTYPE_PARTYSKILL_RETREAT );
									}
									else
									{
										if( pLeader->IsNearPC( pMember ) && pMember->IsOrigin() )
											pMember->AddHdr( pMember->GetId(), SNAPSHOTTYPE_PARTYSKILL_RETREAT );
									}
								}
#else // __SM_PARTYSKILL_0728
								if( IsValidObj( (CObj*)pMember ) && pLeader->IsNearPC( pMember ) && pMember->IsOrigin() )
								{
									pMember->AddHdr( pMember->GetId(), SNAPSHOTTYPE_PARTYSKILL_RETREAT );
								}
#endif // __SM_PARTYSKILL_0728
							}
						}
						break;
					case ST_SPHERECIRCLE:
						{
							// 크리티컬 확률
							CUser *pLeader = g_UserMng.GetUserByPlayerID( m_aMember[0].m_uPlayerId );	// 리더의 포인터
							if( IsValidObj( pLeader ) == FALSE )
								break;
							
							if( pLeader->m_idSetTarget != NULL_ID )
							{
								CMover * pT = prj.GetMover( pLeader->m_idSetTarget );
								if( pT && !pT->IsPlayer() )
								{
									g_DPCoreClient.SendRemovePartyPoint( uPartyId, pItemProp->dwExp );
									for( i = 0; i < m_nSizeofMember; i ++ )
									{
										pMember		= g_UserMng.GetUserByPlayerID( m_aMember[i].m_uPlayerId );
#ifdef __SM_PARTYSKILL_0728
										if( IsValidObj( (CObj*)pMember ) )
										{
											if( m_nModeTime[PARTY_GIFTBOX_MODE] || m_nModeTime[PARTY_FORTUNECIRCLE_MODE] )
											{
												pMember->AddHdr( pLeader->m_idSetTarget, SNAPSHOTTYPE_PARTYSKILL_SPHERECIRCLE );
												pMember->m_dwFlag |= MVRF_CRITICAL;
											}
											else
											{
												if( pLeader->IsNearPC( pMember ) && pMember->IsOrigin() )
												{
													pMember->AddHdr( pLeader->m_idSetTarget, SNAPSHOTTYPE_PARTYSKILL_SPHERECIRCLE );
													pMember->m_dwFlag |= MVRF_CRITICAL;
												}
											}
										}
#else // __SM_PARTYSKILL_0728
										if( IsValidObj( (CObj*)pMember ) && pLeader->IsNearPC( pMember ) && pMember->IsOrigin() )
										{
											pMember->AddHdr( pLeader->m_idSetTarget, SNAPSHOTTYPE_PARTYSKILL_SPHERECIRCLE );
											pMember->m_dwFlag |= MVRF_CRITICAL;
										}
#endif // __SM_PARTYSKILL_0728
									}
								}
								else
								{
									pLeader->AddSendErrorParty( ERROR_NOTTARGET, ST_SPHERECIRCLE );
									// 타겟이 몬스터가 아니다
								}
							}
							else
							{
								pLeader->AddSendErrorParty( ERROR_NOTTARGET, ST_SPHERECIRCLE );
								// 타겟을 안잡았다.
							}
//							g_DPCoreClient.SendSetPartyExp( uLeaderid, m_nPoint );
						}
						break;
					case ST_LINKATTACK:
						{
							// 데미지 증가
							g_DPCoreClient.SendUserPartySkill( uLeaderid, PARTY_LINKATTACK_MODE, pItemProp->dwSkillTime, pItemProp->dwExp, stack );
//							SetPartyMode( PARTY_LINKATTACK_MODE );
						}
						break;
					case ST_FORTUNECIRCLE:
						{
							// 유니크 아이템 발생확률 증가
							g_DPCoreClient.SendUserPartySkill( uLeaderid, PARTY_FORTUNECIRCLE_MODE, pItemProp->dwSkillTime, pItemProp->dwExp, stack );
//							SetPartyMode( PARTY_FORTUNECIRCLE_MODE );
						}
						break;
					case ST_STRETCHING:
						{
							// 쉬는경우 회복속도 높여줌
							g_DPCoreClient.SendUserPartySkill( uLeaderid, PARTY_STRETCHING_MODE, pItemProp->dwSkillTime, pItemProp->dwExp, stack );
//							SetPartyMode( PARTY_STRETCHING_MODE );
						}
						break;
					case ST_GIFTBOX:
						{
							// 아이템 양이 두배
							g_DPCoreClient.SendUserPartySkill( uLeaderid, PARTY_GIFTBOX_MODE, pItemProp->dwSkillTime, pItemProp->dwExp, stack );
//							SetPartyMode( PARTY_GIFTBOX_MODE );
						}
						break;
					default:
						break;
					}
				}
#ifndef __PARTYDEBUG
				else
				{
					CUser *pLeader = g_UserMng.GetUserByPlayerID( m_aMember[0].m_uPlayerId );	// 리더의 포인터
					if( IsValidObj( pLeader ) )
					{
						pLeader->AddSendErrorParty( ERROR_NOTPARTYPOINT );
					}
					//포인트가 모자라 스킬을사용할수 없습니다.
					
				}
#endif // __PARTYDEBUG
			}
#ifndef __PARTYDEBUG
			else
			{
				CUser *pLeader = g_UserMng.GetUserByPlayerID( m_aMember[0].m_uPlayerId );	// 리더의 포인터
				if( IsValidObj( pLeader ) )
				{
					pLeader->AddSendErrorParty( ERROR_NOTPARTYSKILL );
				}
				//이 스킬은 배우지를 못했습니다.
			}
#endif // __PARTYDEBUG
		}
	}
	else
	{
		// 리더가 아니거나 순회극단이 아닌경우
	}
#endif	// __WORLDSERVER
}

//
//
// idDstParty가 this파티가 결투를 시작했다는걸 모든 멤버들에게 알림.
#ifdef __WORLDSERVER
void CParty::DoDuelPartyStart( CParty *pDst )
{
	int		i, j;
	OBJID	pDstMember[ MAX_PTMEMBER_SIZE ];
	memset( pDstMember, 0xff, sizeof(pDstMember) );
	
	m_idDuelParty = pDst->m_uPartyId;		// this파티의 상대
	
	CMover *pMember, *pMember2;

#ifdef __NPP_050308
	LPCSTR pszLeader;
	if( pDst->m_nKindTroup )	// 순회극단 극단 이름 보냄
	{
		pszLeader = pDst->m_sParty;
	}
	else	// 단막극단 일때는 리더이름을 보냄
	{
		pszLeader	= prj.GetPlayerString( pDst->GetPlayerId( 0 ) );
	}
	
#else // __NPP_050308
	LPCSTR pszLeader	= prj.GetPlayerString( pDst->GetPlayerId( 0 ) );
#endif // __NPP_050308
	if( !pszLeader )
	{
		Error( "Error Party PVP 1" );
		return;
	}

	for( i = 0; i < m_nSizeofMember; i ++ )		// 극단원들 루프.
	{
		pMember	= (CMover *)g_UserMng.GetUserByPlayerID( m_aMember[i].m_uPlayerId );
		if( IsValidObj( pMember ) )
		{
			pMember->m_nDuel = 2;		// 2는 파티듀얼중.
			pMember->m_idDuelParty = m_idDuelParty;
#ifdef __NPP_050308
			pMember->m_nDuelState = 104;
#endif // __NPP_050308
			// 상대방 파티의 멤버아이디를 다 꺼냄.
//			CMover *pLeader = (CMover *)g_UserMng.GetUserByPlayerID( pDst->m_aMember[0].m_uPlayerId );	// 리더
			
			for( j = 0; j < pDst->m_nSizeofMember; j ++ )
			{
				pMember2 = (CMover *)g_UserMng.GetUserByPlayerID( pDst->m_aMember[j].m_uPlayerId );
				if( IsValidObj(pMember2) )
					pDstMember[j] = pMember2->GetId();
			}
			// 상대 파티에 대한 정보를 우리멤버들에게 보냄
			((CUser *)pMember)->AddDuelPartyStart( pszLeader , pDst->m_nSizeofMember, pDstMember, pDst->m_uPartyId );		// 상대방 멤버의 ID를 다보낸다.
		}
	}
}	

//
// 파티원들에게 bWin에 따라 승/패 사실을 알리고 듀얼을 종료시킴.
//
void CParty::DoDuelResult( CParty *pDuelOther, BOOL bWin, int nAddFame, float fSubFameRatio )
{
	CUser *pMember;
	int		i;
	
	for( i = 0; i < m_nSizeofMember; i ++ )
	{
		pMember = g_UserMng.GetUserByPlayerID( m_aMember[i].m_uPlayerId );
		if( IsValidObj( pMember ) )
		{
			pMember->AddDuelPartyResult( pDuelOther, bWin );		// 각 멤버들에게 승/패 사실을 알림. / 상대파티원 리스트도 보냄.
			pMember->ClearDuelParty();

			if( bWin )
			{
				pMember->m_nFame += nAddFame;	// 이긴측이면 명성 증가
				pMember->AddDefinedText( TID_GAME_GETFAMEPOINT, "%d", nAddFame );	// xxx 명성 포인트가 증가
#ifdef __WORLDSERVER
				g_dpDBClient.SendLogPkPvp( pMember, NULL, nAddFame, 'E' );
#endif // __WORLDSERVER
			} 
			else
			{
				int nDecVal;
				fSubFameRatio = fSubFameRatio / 100.0f;	// 비율로 환산.
				nDecVal = (int)(pMember->m_nFame * fSubFameRatio);
				if( nDecVal == 0 )	nDecVal = 1;
				pMember->m_nFame -= nDecVal;
				if( pMember->m_nFame < 0 )	pMember->m_nFame = 0;
				pMember->AddDefinedText( TID_GAME_DECFAMEPOINT, "%d", nDecVal );	// xxx 명성 포인트가 감소.
#ifdef __WORLDSERVER
				g_dpDBClient.SendLogPkPvp( NULL, pMember, nAddFame, 'E' );
#endif // __WORLDSERVER
			}
			
			// 바뀐 명성치를 pMember의 주위에 날려줌.
			g_UserMng.AddSetFame( pMember, pMember->m_nFame );
		}
	}
	m_idDuelParty = 0;
}
#endif // worldserver

//
// 극단 듀얼 해제
// 
#ifdef __NPP_050308
void CParty::DoDuelPartyCancel( CParty* pDuelParty )
#else // __NPP_050308
void CParty::DoDuelPartyCancel( void )
#endif // __NPP_050308
{
#ifndef __CORESERVER
	int		i;
	
	CMover *pMember;
	for( i = 0; i < m_nSizeofMember; i ++ )		// 극단원 모두에게 듀얼 해제를 세팅하고 클라에도 알림.
	{
#ifdef __WORLDSERVER
		pMember	= (CMover *)g_UserMng.GetUserByPlayerID( m_aMember[i].m_uPlayerId );
#else
#ifdef __CLIENT
		pMember	= prj.GetUserByID( m_aMember[i].m_uPlayerId );
#endif
#endif // worldserver
		if( IsValidObj( pMember ) )
		{
#ifdef __WORLDSERVER
	#ifdef __NPP_050308
			if( pDuelParty )
				((CUser *)pMember)->AddDuelPartyCancel( pDuelParty );		// 각 멤버들에게 듀얼이 취소되었다고 알림.
			else
				((CUser *)pMember)->AddDuelPartyCancel( NULL );		// 각 멤버들에게 듀얼이 취소되었다고 알림.
	#else // __NPP_050308
			((CUser *)pMember)->AddDuelPartyCancel( m_idDuelParty );		// 각 멤버들에게 듀얼이 취소되었다고 알림.
	#endif // __NPP_050308
			if( pMember->m_idDuelParty != m_idDuelParty )
				Message( "CParty::DoDuelPartyCancel : 파티멤버 %s의 정보이상. %d %d", pMember->GetName(), pMember->m_idDuelParty, m_idDuelParty );
			pMember->ClearDuelParty();
#endif // worldserver
		}
	}
	m_idDuelParty = 0;		// 파티 해제
#endif	// __CORESERVER
}	



CParty g_Party;
/*--------------------------------------------------------------------------------*/
#ifndef __CLIENT

CPartyMng::CPartyMng()
#ifdef __INFOCRITSECT_DEBUG__
: m_AddRemoveLock( "CPartyMng::m_AddRemoveLock" )
#endif	// __INFOCRITSECT_DEBUG__
{
	m_id	= 0;
#ifdef __WORLDSERVER
	m_nSecCount = 0;
#endif // __WORLDSERVER
//	m_2Party.SetSize( 1024, 4096, 1024 );
#ifdef __CORESERVER
	m_hWorker	= m_hCloseWorker	= NULL;
#endif // __CORESERVER
}

CPartyMng::~CPartyMng()
{
//	CPartyBucket* pBucket	= m_2Party.GetFirstActive();
//	while( pBucket )
//	{
//		delete pBucket->m_value;
//		pBucket		= pBucket->pNext;
//	}
//	m_2Party.RemoveAll();
	Clear();
}

void CPartyMng::Clear( void )
{
#ifdef __CORESERVER
    // Join the worker before acquiring a lock it may be waiting for.
    CloseWorkers();
#endif
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	for( C2PartyPtr::iterator i	= m_2PartyPtr.begin(); i != m_2PartyPtr.end(); ++i )
		delete( i->second );

	m_2PartyPtr.clear();
	

	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

// 극단 생성
// uLeaderPlayerId : 단장, uPartyId : 1번째 단원
// 극단를 생설할때는 2명으로 생성함( 혼자서는 극단를 생성할수 없음 )
u_long	CPartyMng::NewParty( u_long uLeaderId, LONG nLeaderLevel, LONG nLeaderJob, BYTE nLeaderSex, LPSTR szLeaderName, u_long uMemberId, LONG nMemberLevel, LONG nMemberJob, BYTE nMemberSex, LPSTR szMembername, u_long uPartyId )
{
//	CMclAutoLock	Lock( m_AddRemoveLock );
//	locked

	if( 0 == uPartyId )
	{
		m_id++;
	}
	else
	{
		m_id = uPartyId;
	}

	
	if( NULL == GetParty( m_id ) ) // NULL 이면 극단이 없으므로 만들어야 한다
	{
		CParty* pParty	= new CParty;
		
//		pParty->Lock();
		pParty->SetPartyId( m_id );
		if( TRUE == pParty->NewMember( uLeaderId, nLeaderLevel, nLeaderJob, nLeaderSex, szLeaderName ) && TRUE == pParty->NewMember( uMemberId, nMemberLevel, nMemberJob, nMemberSex, szMembername ) )
		{
//			m_2Party.SetAt( m_id, pParty );
			m_2PartyPtr.insert( C2PartyPtr::value_type( m_id, pParty ) );
			pParty->m_nGetItemPlayerId = pParty->m_aMember[0].m_uPlayerId;
//			pParty->Unlock();
			return m_id;
		}
		else // 극단에 소속되어 있다
		{
//			pParty->Unlock();
			delete pParty;
		}
	}
	return 0;
}

// 극단 해체
// 해체는 사람이 부족하여 자동으로 해체
// 단독적으로 해체할수 없음
BOOL CPartyMng::DeleteParty( u_long uPartyId )
{
//	CMclAutoLock	Lock( m_AddRemoveLock );

	CParty* pParty = GetParty( uPartyId );
	if( pParty )
	{
#ifdef __XDUELPARTY0531
		if( pParty->m_idDuelParty )		// 극단듀얼중일때 극단이 해체되었으면
		{
			CParty *pDstParty = GetParty( pParty->m_idDuelParty );		// 상대 파티원들에게도 this파티가 해체되어 듀얼이해제됐다는걸 알림.
			if( pDstParty )
			{
#ifdef __NPP_050308
				pDstParty->DoDuelPartyCancel( pParty );
#else // __NPP_050308
				pDstParty->DoDuelPartyCancel();
#endif // __NPP_050308
			} else
				Error( "CPartyMng::DeleteParty : 상대파티를 찾을 수 없음 %d", pParty->m_idDuelParty );

#ifdef __NPP_050308
	#ifdef __WORLDSERVER
			g_DPCoreClient.SendSetPartyDuel( pParty->m_uPartyId, pParty->m_idDuelParty, FALSE );
	#endif // __WORLDSERVER
			pParty->DoDuelPartyCancel( pDstParty );	// this파티원들에게도 듀얼해제됐다는걸 알림.
#else // __NPP_050308
			pParty->DoDuelPartyCancel();	// this파티원들에게도 듀얼해제됐다는걸 알림.
#endif // __NPP_050308
		}
#endif		
//		delete pParty;
//		m_2Party.RemoveKey( uPartyId );
		delete pParty;
		m_2PartyPtr.erase( uPartyId );
		return TRUE;
	}
	return FALSE;
}

CParty* CPartyMng::GetParty( u_long uPartyId )
{
//	CParty* pParty;
//	if( m_2Party.Lookup( uPartyId, pParty ) )
//	{
//		return pParty;
//	}
	C2PartyPtr::iterator i		= m_2PartyPtr.find( uPartyId );
	if( i != m_2PartyPtr.end() )
		return i->second;
	return NULL;
}

void CPartyMng::Serialize( CAr & ar )
{
//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	if( ar.IsStoring() )
	{
		ar << m_id;
		int nCount	= 0;
		u_long uOffset	= ar.GetOffset();
		ar << nCount;
		for( C2PartyPtr::iterator i	= m_2PartyPtr.begin(); i != m_2PartyPtr.end(); ++i )
		{
			CParty* pParty = (CParty*)i->second;
			pParty->Serialize( ar );
			nCount++;
		}
		int nBufSize1;
		LPBYTE lpBuf1	= ar.GetBuffer( &nBufSize1 );
		*(UNALIGNED int*)( lpBuf1 + uOffset )	= nCount;
	}
	else
	{
        u_long nextId=0;int nCount=0;
        ar>>nextId>>nCount;
        if(ar.IsOverrun()||nCount<0||(unsigned)nCount>ar.GetRemaining()/48u)
        {ar.OnOverrun(NULL,0);m_AddRemoveLock.Leave(theLineFile);return;}
        C2PartyPtr staged;
        std::vector<std::unique_ptr<CParty> > owners;
        for(int i=0;i<nCount;++i)
        {
            std::unique_ptr<CParty> party(new CParty);
            party->Serialize(ar);
            if(ar.IsOverrun()||!party->m_uPartyId||party->GetSizeofMember()<2||
               !staged.insert(C2PartyPtr::value_type(party->m_uPartyId,party.get())).second)
            {ar.OnOverrun(NULL,0);m_AddRemoveLock.Leave(theLineFile);return;}
            owners.push_back(std::move(party));
        }
        m_2PartyPtr.swap(staged);m_id=nextId;
        for(auto& owner:owners)owner.release();
        for(auto& old:staged)delete old.second;
	}

	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

#ifdef __CORESERVER
BOOL CPartyMng::IsPartyNameId( u_long uidPlayer )
{
	if( m_2PartyNameLongPtr.end() != m_2PartyNameLongPtr.find( uidPlayer ) )
	{
		return TRUE;
	}
	return FALSE;
}
BOOL CPartyMng::IsPartyName( const char* szPartyName )
{
	if( m_2PartyNameStringPtr.end() != m_2PartyNameStringPtr.find( szPartyName ) )
	{
		return TRUE;
	}
	return FALSE;
}

LPCSTR CPartyMng::GetPartyString( u_long uidPlayer )
{
	ULONG2STRING::iterator i	= m_2PartyNameLongPtr.find( uidPlayer );
	if( i != m_2PartyNameLongPtr.end() )
		return( i->second.data() );
	return NULL;
}

u_long CPartyMng::GetPartyID( const char* szPartyName )
{
	STRING2ULONG::iterator i	= m_2PartyNameStringPtr.find( szPartyName );
	if( i != m_2PartyNameStringPtr.end() )
		return( i->second );
	return 0;
}



void CPartyMng::AddPartyName( u_long uidPlayer, const char* szPartyName )
{
    if(!uidPlayer||!szPartyName||!szPartyName[0]||strlen(szPartyName)>=33)return;
    const auto taken=m_2PartyNameStringPtr.find(szPartyName);
    if(taken!=m_2PartyNameStringPtr.end()&&taken->second!=uidPlayer)return;
    const auto old=m_2PartyNameLongPtr.find(uidPlayer);
    if(old!=m_2PartyNameLongPtr.end())
    {
        auto inverse=m_2PartyNameStringPtr.find(old->second);
        if(inverse!=m_2PartyNameStringPtr.end()&&inverse->second==uidPlayer)m_2PartyNameStringPtr.erase(inverse);
    }
    m_2PartyNameLongPtr[uidPlayer]=szPartyName;
    m_2PartyNameStringPtr[szPartyName]=uidPlayer;
}

void CPartyMng::RemovePartyName( u_long uidPlayer, const char* szPartyName )
{
	ULONG2STRING::iterator iter = m_2PartyNameLongPtr.find( uidPlayer );
	STRING2ULONG::iterator iter1 = m_2PartyNameStringPtr.find( szPartyName );

	if( iter != m_2PartyNameLongPtr.end() )
		m_2PartyNameLongPtr.erase( iter );

	if( iter1 != m_2PartyNameStringPtr.end() )
		m_2PartyNameStringPtr.erase( iter1 );
//	m_2PartyNameLongPtr.insert(  map<u_long, string>::value_type( uidPlayer, szPartyName ) );
//	m_2PartyNameStringPtr.insert(  map<string, u_long>::value_type(szPartyName, uidPlayer ) );
}

BOOL CPartyMng::CreateWorkers( void )
{
	DWORD dwThreadId;
	m_hCloseWorker	= CreateEvent( NULL, FALSE, FALSE, NULL );
	m_hWorker	= chBEGINTHREADEX( NULL, 0, _Worker, this, 0, &dwThreadId );
	if( m_hWorker == NULL )
		return FALSE;
	return TRUE;
}

void CPartyMng::CloseWorkers( void )
{
	CLOSE_THREAD( m_hWorker, m_hCloseWorker );
}

UINT CPartyMng::_Worker( LPVOID pParam )
{
	CPartyMng* pPartyMng	= (CPartyMng*)pParam;
	pPartyMng->Worker();
	return 0;
}

bool CPartyMng::ExpireDisconnected(CParty* party,const CTime& now)
{
    if(!party)return false;
    party->RecountDisconnected();
    for(int j=1;j<party->GetSizeofMember();)
    {
        const PartyMember& member=party->m_aMember[j];
        if(!member.m_bRemove||!PartyGuildLifecycleV1::Expired(now.GetTime(),member.m_tTime.GetTime()))
        {++j;continue;}
        const u_long id=member.m_uPlayerId,partyId=party->m_uPartyId,leader=party->GetPlayerId(0);
        if(!party->DeleteMember(id)){++j;continue;}
        if(CPlayer* departed=g_PlayerMng.GetPlayer(id))
            if(departed->m_uPartyId==partyId)departed->m_uPartyId=0;
        g_dpCoreSrvr.SendRemoveParty(partyId,leader,id);
        if(party->GetSizeofMember()<2)
        {
            if(CPlayer* last=g_PlayerMng.GetPlayer(party->GetPlayerId(0)))
                if(last->m_uPartyId==partyId)last->m_uPartyId=0;
            DeleteParty(partyId);
            return false; // do not access the deleted party or its timers
        }
        // Deletion shifted the next member into j; inspect it now.
    }
    return true;
}

void CPartyMng::Worker( void )
{
	HANDLE hHandle	= m_hCloseWorker;
	while( WaitForSingleObject( hHandle, 1000 ) == WAIT_TIMEOUT )	// 10초	= 1000 * 10 //1000 * 60 * 5
	{
		CTime timeCurr	= CTime::GetCurrentTime();

		CMclAutoLock	Lock( g_PlayerMng.m_AddRemoveLock );
		CMclAutoLock	Lock2( m_AddRemoveLock );

#ifdef __DBL_PARTYEXP
		if( timeCurr > CTime( 2004, 12, 27, 0, 0, 0 ) )
			s_bDblPartyExp	= FALSE;
#endif	// __DBL_PARTYEXP

		for( C2PartyPtr::iterator i	= m_2PartyPtr.begin(); i != m_2PartyPtr.end(); )
		{
			CParty* pParty = (CParty*)i->second;
			++i;
            if(!ExpireDisconnected(pParty,timeCurr))continue;
			int j = 0;
	for( j = 0 ; j < MAX_PARTYMODE ; j++ )
			{
				if( pParty->m_nModeTime[j] )
				{
                    if(j==PARTY_PARSKILL_MODE)
                    {
                        if(pParty->RangeRemaining())continue;
                        pParty->SetPartyMode(j,0);
                        g_dpCoreSrvr.SendSetPartyMode(pParty->m_uPartyId,j,FALSE);
                        continue;
                    }
					pParty->m_nModeTime[j] -= 1000;
					if( pParty->m_nModeTime[j] <= 0 )
					{
						pParty->m_nModeTime[j] = 0;
						g_dpCoreSrvr.SendSetPartyMode( pParty->m_uPartyId, j, FALSE );
					}
				}
			}
		}	// for
//		TRACE( "Worker Party\n" );
	}
}

void CPartyMng::AddConnection( CPlayer* pPlayer )
{
	CParty* pParty;
	CMclAutoLock	Lock( m_AddRemoveLock );
	
	pParty	= GetParty( pPlayer->m_uPartyId );
	if( pParty )
	{
		int i	= pParty->FindMember( pPlayer->uKey );
		if( i < 0 )
		{
			pPlayer->m_uPartyId		= 0;
			return;
		}

        if(!pParty->SetMemberConnection(pPlayer->uKey,false))return;

		BEFORESENDDUAL( ar, PACKETTYPE_ADDPLAYERPARTY, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << pPlayer->m_uPartyId << pPlayer->uKey;
		SEND( ar, &g_dpCoreSrvr, DPID_ALLPLAYERS );
	}
	else
		pPlayer->m_uPartyId		= 0;
}

void CPartyMng::RemoveConnection( CPlayer* pPlayer )
{
	if( pPlayer->m_uPartyId == 0 )
		return;

	CParty* pParty;
	CMclAutoLock	Lock( m_AddRemoveLock );
	
	pParty	= GetParty( pPlayer->m_uPartyId );
	if( pParty )
	{
		int i	= pParty->FindMember( pPlayer->uKey );
		if( i < 0 )
			return;
        if(!pParty->SetMemberConnection(pPlayer->uKey,true))return;
        if(i==0)pParty->ClearLeaderModes();

		BEFORESENDDUAL( ar, PACKETTYPE_REMOVEPLAYERPARTY, DPID_UNKNOWN, DPID_UNKNOWN );
		ar << pPlayer->m_uPartyId << pPlayer->uKey;
		SEND( ar, &g_dpCoreSrvr, DPID_ALLPLAYERS );

		if( i == 0 )
		{
			bool fRemoveParty	= true;
			int j = 0;
	for( j = 1; j < pParty->m_nSizeofMember; j++ )
			{
				if( pParty->m_aMember[j].m_bRemove == FALSE )
				{
					fRemoveParty	= false;
					pParty->SwapPartyMember( 0, j );
					break;
				}
			}
			if( fRemoveParty )
			{
				CPlayer* pPlayer;
				for( j = 0; j < pParty->m_nSizeofMember; j++ )
				{
					pPlayer		= g_PlayerMng.GetPlayer( pParty->GetPlayerId( j ) );
					if( pPlayer )
						pPlayer->m_uPartyId		= 0;
				}
				DeleteParty( pParty->m_uPartyId );
			}
		}
	}
}
#endif // __CORESERVER

#ifdef __WORLDSERVER
#ifdef __S1005_PARTY_MAP
void CPartyMng::PartyMapInfo( )
{
	if( m_nSecCount < PARTY_MAP_SEC )
	{
		prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
		m_AddRemoveLock.Enter( theLineFile );		// lock2
		D3DXVECTOR3 vPosBuf;
		float fDist;
		for( C2PartyPtr::iterator i	= m_2PartyPtr.begin(); i != m_2PartyPtr.end(); ++i )
		{
			CParty* pParty = (CParty*)i->second;
            if(!pParty || pParty->GetSizeofMember()<1 || pParty->GetSizeofMember()>MAX_PTMEMBER_SIZE)continue;
			int j = 0;
	for( j = 0 ; j < pParty->GetSizeofMember() ; ++j )
			{
				CMover* pMover = prj.GetUserByID( pParty->GetPlayerId( j ) );
				if( IsValidObj( pMover ) )
				{
					vPosBuf = pMover->GetPos() - pParty->GetPos( j );
					fDist = D3DXVec3LengthSq( &vPosBuf );
					if( fDist >= (float)PARTY_MAP_LENGTH * PARTY_MAP_LENGTH )
					{
						pParty->SetPos( j, pMover->GetPos() );
						CMover* pSendMover;
						for( int k = 0 ; k < pParty->GetSizeofMember() ; ++k )
						{
							if( k != j )
							{
								pSendMover = prj.GetUserByID( pParty->GetPlayerId( k ) );
								if( IsValidObj( pSendMover ) )
								{
									vPosBuf = pSendMover->GetPos() - pMover->GetPos();
									fDist = D3DXVec3LengthSq( &vPosBuf );
									if( fDist >= (float)PARTY_MAP_AROUND * PARTY_MAP_AROUND )
									{
										((CUser*)pSendMover)->AddPartyMapInfo( j, pMover->GetPos() );		
									}
								}
							}
						}
					}
				}
			}
		}
		m_AddRemoveLock.Leave( theLineFile );		// unlock2
		prj.m_AddRemoveLock.Leave( theLineFile );	// unlock2
		++m_nSecCount;
	}
	else
	{
		m_nSecCount = 0;
	}
}
#endif // __S1005_PARTY_MAP
#endif // __WORLDSERVER

CPartyMng	g_PartyMng;
#endif // not client