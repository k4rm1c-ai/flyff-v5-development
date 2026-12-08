#include "stdafx.h"
#include "WorldSaveDetachedRouteV1.h"
#include "SaveDeliveryV1.h"
#include "ExpBoxExpiryV1.h"
#include "ExpBoxChannelV1.h"
#include "BlueMoonEvent.h"
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include "defineText.h"
#include "defineObj.h"
#include "CreateObj.h"
#include "CommonCtrl.h"
#include "User.h"
#include "PetAibatt122.h"
#include "RequestValidation.h"
#include "AntiCheat.h"
#include "defineSkill.h"
#include "Party.h"
extern CPartyMng g_PartyMng;
#include "DPDatabaseClient.h"
#include "dpcoreclient.h"
#include "DPSrvr.h"
#include "WorldMng.h"
#include "..\_Common\Ship.h"

extern	CDPDatabaseClient	g_dpDBClient;
extern	CDPCoreClient	g_DPCoreClient;

#include "Environment.h"
extern	CEnvironment	g_Environment;

#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#ifdef __GUILDWAR
#include "guildwar.h"
extern	CGuildWarMng	g_GuildWarMng;
#endif	// __GUILDWAR
#endif	// __NEWGUILD

#ifdef __S0920_CHATTING
#include "Chatting.h"
extern	CChattingMng	g_ChattingMng;
#endif // __S0920_CHATTING

#ifdef _DEBUG
#define new new( __FILE__, __LINE__ )
#endif

#include "UserMacro.h"

/*----------------------------------------------------------------------------------------------------------------------------------------------------------------*/
extern	CDPSrvr		g_DPSrvr;
#ifdef __VOICE_CONTROL_V1
#include "..\VoiceRelay\VoiceBindToken.h"
extern VoiceBindRegistry g_voiceBindRegistry;
#include "..\VoiceRelay\VoiceWorldControlWorker.h"
extern VoiceWorldControlWorker g_voiceWorldControlWorker;
#endif
extern	CWorldMng	g_WorldMng;
extern	CUserMng	g_UserMng;
/*----------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CUserPool*	CUser::m_pPool	= new CUserPool( 512 );

CUser::CUser()
{
	Init();
}

CUser::CUser( DPID dpidCache, DPID dpidUser )
{
	Init( dpidCache, dpidUser );
}

CUser::~CUser()
{
    if(m_expBoxObject && m_expBoxObject->GetWorld()) m_expBoxObject->Delete();
    m_expBoxObject=NULL; m_expClaimBefore=0; m_expClaimAfter=0;
    CMover* pet=prj.GetMover(m_idLooterPet);
    if(IsOwnedOriginalLooterPet129(pet,GetId())) pet->Delete();
	RemoveItFromView2();	// npc
}

void CUser::Init( DPID dpidCache, DPID dpidUser )
{
	CMover::m_bPlayer	= TRUE;
	m_dpidCache		= dpidCache;
	m_dpidUser		= dpidUser;
	m_dwAuthKey		= 0;
    m_commandSession=0;
    m_commandRevision=0;
#ifdef __VOICE_CONTROL_V1
    m_voiceOptIn=false;
    m_voiceLastPublishedTick=0;
    m_voiceLastPublishedParty=0;
#endif
    m_hasPendingGMCommand=FALSE;
    m_pendingGMCommand.Clear();
    m_lastGMFeedbackRequest=0;
    m_hasLastGMCommand=FALSE;
    m_lastGMCommand.Clear();
    m_idLooterPet = NULL_ID;
    m_looterSettings=LooterPetSettingsV1::Settings{};
    m_looterResume=LooterPetSettingsV1::Resume{};
    m_looterStats=LooterPetSettingsV1::Stats{};
    m_looterResumeTick=m_looterControlTick=0;
    m_looterPublished=LooterPetSettingsV1::Status{};
    m_collectionProgress=MonsterCollectionV1::Empty(0);
    m_collectionCommitted=MonsterCollectionV1::Empty(0);
    m_collectionCommitStates.clear();
    m_collectionPublished=MonsterCollectionV1::MakeStatus(MonsterCollectionV1::Empty(0),0,0);
    m_collectionSummonTick=0;
    m_partySummonToken=m_partySummonLeaderNonce=m_partySummonActiveToken=0;
    m_partySummonTick=m_partySummonActiveTick=m_partySummonLeader=0;
    m_partySummonParty=m_partySummonWorld=0;
    m_partyRangeReportTick=m_partyRangeReportedParty=0;
    m_idPendingTradeFrom = NULL_ID;
    m_dwPendingTradeTick = 0;
    m_dwLastMessengerSearchTick = 0;
    m_dwMessengerActivityTick = GetTickCount();
    m_dwMessengerPositionTick = 0;
    m_dwMessengerMovingTick = 0;
    m_dwMessengerPublishedState = 0xffffffff;
    m_dwMessengerPresenceSentTick = 0;
    m_nMessengerPublishedLevel = -1;
    m_nMessengerPublishedJob = -1;
    m_dwMessengerUpgradeTick = 0;
    m_dwMessengerLevelingTick = 0;
    m_nMessengerLastExp = 0;
    m_nMessengerLastLevel = 0;
    m_vMessengerPosition = D3DXVECTOR3( 0, 0, 0 );
    m_bBlinkPermit = FALSE;
    m_bPendingBlink = FALSE;
    m_dwPendingBlinkTick = 0;
    m_vPendingBlink = D3DXVECTOR3(0, 0, 0);
    m_dwBlinkPermitTick = 0;
    m_dwBlinkPermitWorld = 0;
    m_vBlinkPermitOrigin = D3DXVECTOR3(0, 0, 0);
    m_fBlinkPermitRange = 0;

	m_idSetTarget	= NULL_ID;
    m_expRevision=0; m_expBaseline=0; m_expCommittedRevision=0; m_expStateReady=FALSE; m_expStaleDiscard=FALSE;
    m_expActiveBox=ExpBoxJoin173::Empty(0,0);
    m_expBoxDeadlineMs=0;
    m_expBoxChannelKey=0;
    m_expBoxSyncTick=0;m_expBoxSyncPending=FALSE;
    m_expDeathTaggedGeneration=0; m_expDeathTaggedRevision=0;
    m_expBoxObject=NULL;
    m_expCollection.Reset();
    m_expClaimBefore=m_expClaimAfter=0;
    m_expSaveNonce=0; memset(m_expSaveId,0,sizeof(m_expSaveId));
    m_expRetiredCache=m_expRetiredUser=DPID_UNKNOWN;
    m_expJoinOwner=0;m_expAwaitingCommit=m_expPendingIsLogout=m_expFinalAckPending=FALSE;
    if(!BCRYPT_SUCCESS(BCryptGenRandom(NULL,(PUCHAR)&m_expSaveNonce,sizeof(m_expSaveNonce),BCRYPT_USE_SYSTEM_PREFERRED_RNG)) || !m_expSaveNonce)
        m_expSaveNonce=0; // fail closed: no v4 save may be sent
    m_expAwaitingReceipt=FALSE; m_expDirty=FALSE; m_expLogoutPending=FALSE;
    m_expPendingRevision=0; m_expPendingAfter=0; m_expRetryTick=0;
    m_expDirtyWorld=0; m_expDirtyPos=D3DXVECTOR3(0,0,0); m_expDirtyLogout=FALSE;
    m_expPendingPacket.clear();
	m_dwTimeout4Save = SEC_SAVEPLAYER;
	m_nOverHeal		= 0;
	*m_szPartyName	= '\0';

	memset( (void*)m_szBankPass, 0, sizeof(char) * 5 );
	memset( &m_playAccount, 0, sizeof(PLAY_ACCOUNT) );
	m_2npc.SetSize( 32, 64, 32 );
	m_upgradeNpcId=NULL_ID; m_upgradeNpcMode=0; m_upgradeNpcOpenedAt=0;
    m_lastNpcUpgradeRequest=0;

#ifdef __SCHOOL0701
	m_bSchool	= FALSE;
#endif	// __SCHOOL0701

	m_idTargetCollect = NULL_ID;	
	m_nCollect = 0;					
	m_tmCollect = 0;
#ifdef __S0920_CHATTING
	m_idChatting = 0;
#endif // __S0920_CHATTING
#ifdef __XSKILL1216
	memset( m_pWall, 0, sizeof(m_pWall) );
#endif
	m_dwLeavePenatyTime = 0;
	m_dwDestroyTime = 0;
	m_tmEscape = 0;
#ifdef __J0601
	m_idSnoop		= 0;
#endif	// __J0601
}

void CUser::AuthorizeBlink(float range)
{
    m_bBlinkPermit = FALSE;
    if (!GetWorld() || !FlyffRequestValidation::Finite(range) || range <= 0 || range > 256.0f)
        return;
    m_dwBlinkPermitTick = GetTickCount();
    m_dwBlinkPermitWorld = GetWorld()->GetID();
    m_vBlinkPermitOrigin = GetPos();
    m_fBlinkPermitRange = range;
    m_bBlinkPermit = TRUE;
    // The client and server complete casting on separate ticks. Hold an early
    // request until this server-confirmed success instead of dropping valid casts.
    if (m_bPendingBlink)
    {
        m_bPendingBlink = FALSE;
        if (FlyffRequestValidation::Fresh(GetTickCount(), m_dwPendingBlinkTick, 5000))
            TryAuthorizedBlink(m_vPendingBlink);
    }
}

BOOL CUser::ConsumeBlinkPermit(const D3DXVECTOR3& destination)
{
    if (!m_bBlinkPermit)
        return FALSE;
    // One successful server cast permits one request, including rejected requests.
    m_bBlinkPermit = FALSE;
    if (!GetWorld() || IsDie() || GetWorld()->GetID() != m_dwBlinkPermitWorld ||
        !FlyffRequestValidation::Fresh(GetTickCount(), m_dwBlinkPermitTick, 5000))
        return FALSE;
    return FlyffRequestValidation::InRange(
        m_vBlinkPermitOrigin.x, m_vBlinkPermitOrigin.y, m_vBlinkPermitOrigin.z,
        destination.x, destination.y, destination.z, m_fBlinkPermitRange + 0.5f);
}

BOOL CUser::TryAuthorizedBlink(const D3DXVECTOR3& destination)
{
    if (!ConsumeBlinkPermit(destination)) return FALSE;
    CWorld* world = GetWorld();
    if (!world->VecInWorld(destination)) return FALSE;
    D3DXVECTOR3 start = GetPos();
    start.y += 1.0f;
    if (world->IntersectObjLine(NULL, start, destination, FALSE, FALSE)) return FALSE;
    D3DXVECTOR3 position = destination;
#ifdef __MSVR
    BOOL replaced = Replace(g_uIdofMulti, world->GetID(), position);
#else
    BOOL replaced = Replace(world->GetID(), position);
#endif
    // A full deferred-move queue did not move the player; allow retry within the same cast lifetime.
    if (!replaced && GetWorld() == world && !IsDie() &&
        FlyffRequestValidation::Fresh(GetTickCount(), m_dwBlinkPermitTick, 5000))
        m_bBlinkPermit = TRUE;
    return replaced;
}

void CUser::QueueBlinkIfCasting(const D3DXVECTOR3& destination)
{
    if (m_bPendingBlink || !GetWorld() || IsDie() || !IsCastingSkill(SI_MAG_MAG_BLINKPOOL) ||
        !FlyffRequestValidation::Finite(destination.x) ||
        !FlyffRequestValidation::Finite(destination.y) ||
        !FlyffRequestValidation::Finite(destination.z)) return;
    m_vPendingBlink = destination;
    m_dwPendingBlinkTick = GetTickCount();
    m_bPendingBlink = TRUE;
}

void CUser::RemoveItFromView2( BOOL bRemoveall )
{
	CCtrlBucket* pBucket;
	CCtrl* pCtrl;

	m_2npc.Lock();	// lock1

	pBucket		= m_2npc.GetFirstActive();
	while( pBucket )
	{
		pCtrl	= pBucket->m_value;
		pCtrl->PCRemoveKey( GetId() );
		pBucket		= pBucket->pNext;
	}
	if( bRemoveall )
		m_2npc.RemoveAll();

	m_2npc.Unlock();	// unlock1
}

void CUser::Open( void )
{
//	prj.m_AddRemoveLock.Enter();
	AddItToGlobalId();
//	prj.m_AddRemoveLock.Leave();
	PCSetAt( GetId(), (CCtrl*)this );
	m_Snapshot.SetSnapshot( m_dpidCache, m_dpidUser, GetId(),  PACKETTYPE_JOIN );
	AddAddObj( (CCtrl*)this );
	AddGameTimer( g_GameTimer.GetCurrentTime() );
	AddTaskBar();
	AddEnvironment();
	AddFriendGameJoin();
	AddPartyName();
	ADDGameJoin();
#ifdef __NEWGUILD
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
	AddAllGuilds();
	AddMyGuild();
#ifdef __GUILDWAR
	AddMyGuildWar();
#endif	// __GUILDWAR
	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
#endif	// __NEWGUILD

#ifdef __J0204
	AddFlyffEvent();
#endif	// __J0204
		
	CItemElem *pShield = GetEquipItem( PARTS_SHIELD );
	if( pShield )	// ���и� ���� �ֳ�
	{
		ItemProp *pHandItemProp = GetActiveHandItemProp();
		if( pHandItemProp->dwHanded == HD_TWO )	// �տ��� ���Ⱑ ��չ����.
		{
			DoEquip( pShield, 0 );	// ���и� ���ܳ�;
			AddDoEquip( pShield->m_dwObjId, pShield->m_dwItemId, 0 );
		}
	}
}

void CUser::TickPartyRangeScroll(DWORD now)
{
#ifdef __SM_CODE_0729
    if(!m_idparty||m_commandSession<=0||!m_commandRevision||!GetWorld())
    {m_partyRangeReportedParty=0;return;}
    const bool active=IsSMMode(SM_PARTYSKILL1)||IsSMMode(SM_PARTYSKILL15)||IsSMMode(SM_PARTYSKILL30);
    if(!active&&!m_partyRangeReportedParty)return;
    if(m_partyRangeReportTick&&DWORD(now-m_partyRangeReportTick)<PartyScrollPortV1::RangeRefreshMs&&
       ((active&&m_partyRangeReportedParty==m_idparty)||(!active&&!m_partyRangeReportedParty)))return;
    bool leader=false;
    {
        CMclAutoLock lock(g_PartyMng.m_AddRemoveLock);
        CParty* party=g_PartyMng.GetParty(m_idparty);
        leader=party&&party->m_nKindTroup==1&&party->IsLeader(m_idPlayer)&&!party->m_aMember[0].m_bRemove;
    }
    if(!leader){m_partyRangeReportedParty=0;return;}
    g_DPCoreClient.SendUserPartySkill(m_idPlayer,PARTY_PARSKILL_MODE,
       active?PartyScrollPortV1::RangeLeaseMs:0,0,FALSE);
    m_partyRangeReportTick=now;
    m_partyRangeReportedParty=active?m_idparty:0;
#endif
}

void CUser::Notify( void )
{
	if( TRUE == IsDelete() )
		return;
#ifdef __NPP_050308
	if( m_dpidCache == DPID_UNKNOWN )			// ���� ����Ǹ� Notify���� �ʴ´�.
		return;
#endif //__NPP_050308

	static u_int uOffset	= sizeof(DPID)+sizeof(DWORD)+sizeof(OBJID)+sizeof(short);
	LPBYTE lpBuf;
	int nBufSize;

	const DWORD now = GetTickCount();
    TickExpBoxSync(now);
    TickExpBoxCollection(now);
    g_dpDBClient.TickPkGroundPickup181(this,now);
    TickLooterPetResume129(this,now);
    PublishLooterPetStatus();
    PublishCollectionStatus();
    TickPartyRangeScroll(now);
	if( m_idPlayer && m_dpidCache != DPID_UNKNOWN && now - m_dwMessengerPositionTick >= 1000 )
	{
		const D3DXVECTOR3 pos = GetPos();
		if( m_dwMessengerPositionTick )
		{
			if( m_nExp1 > m_nMessengerLastExp || m_nLevel > m_nMessengerLastLevel )
				m_dwMessengerLevelingTick = now;
			const D3DXVECTOR3 delta = pos - m_vMessengerPosition;
			if( D3DXVec3LengthSq( &delta ) > 0.04f ) { m_dwMessengerMovingTick = now; m_dwMessengerActivityTick = now; }
		}
		m_vMessengerPosition = pos;
		m_dwMessengerPositionTick = now;
		m_nMessengerLastExp = m_nExp1;
		m_nMessengerLastLevel = m_nLevel;
		DWORD state = FRS_ONLINE;
		if( IsDie() ) state = FRS_DIE;
		else if( *m_szPVendor ) state = FRS_VENDING;
		else if( m_pTrader && IsValidObj( (CObj*)m_pTrader ) && m_pTrader->m_pTrader == this ) state = FRS_TRADING;
		else if( m_dwMessengerUpgradeTick && now - m_dwMessengerUpgradeTick < 5000 ) state = FRS_UPGRADING;
		else if( m_dwMessengerLevelingTick && now - m_dwMessengerLevelingTick < 3000 ) state = FRS_LEVELING;
		else if( IsFly() ) state = FRS_FLYING;
		else if( m_dwMessengerMovingTick && now - m_dwMessengerMovingTick < 3000 ) state = FRS_MOVE;
		else if( now - m_dwMessengerActivityTick >= 60000 ) state = FRS_AUTOABSENT;
		if( state != m_dwMessengerPublishedState || m_nLevel != m_nMessengerPublishedLevel ||
            m_nJob != m_nMessengerPublishedJob || !m_dwMessengerPresenceSentTick ||
            now - m_dwMessengerPresenceSentTick >= 15000 )
		{
			g_DPCoreClient.SendMessengerPresence( this, state );
			m_dwMessengerPublishedState = state;
            m_nMessengerPublishedLevel = m_nLevel;
            m_nMessengerPublishedJob = m_nJob;
            m_dwMessengerPresenceSentTick = now;
		}
	}
	m_Snapshot.Lock( theLineFile );
	if( m_Snapshot.cb > 0 )
	{
		lpBuf	= m_Snapshot.ar.GetBuffer( &nBufSize );
		*(UNALIGNED WORD*)( lpBuf + sizeof(DPID) + sizeof(DWORD) + sizeof(OBJID) )	= m_Snapshot.cb;
		g_DPSrvr.Send( (LPVOID)lpBuf, nBufSize, m_Snapshot.dpidCache );
		*(UNALIGNED DWORD*)( lpBuf + sizeof(DPID) )		= PACKETTYPE_SNAPSHOT;
		m_Snapshot.cb	= 0;
		m_Snapshot.ar.ReelIn( uOffset );
	}
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddBlock( LPBYTE lpBlock, u_long uBlockSize )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar.Write( lpBlock, uBlockSize );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddHdr( OBJID objid, BYTE nHdr )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << nHdr;
	m_Snapshot.Unlock( theLineFile );
}

//this: ��, pCtrl: �� 
static bool CollectionGmNaturalQaEnabled()
{
#ifdef __FV5_ISOLATED_PORTS
    char value[2]={0,0};
    return GetEnvironmentVariableA("FV5_COLLECTION_GM_QA",value,sizeof(value))==1 && value[0]=='1';
#else
    return false;
#endif
}
// Only the native combat-death path can call this method. No Neuz command
// or item grants progression. A natural region spawn can be counted once.
void CUser::RecordCollectionKill(CMover* victim)
{
    if(!victim || victim->IsPlayer() || !victim->m_collectionNaturalRegion ||
       !GetWorld() || victim->GetWorld()!=GetWorld() ||
       (m_dwAuthorization>=AUTH_GAMEMASTER && !CollectionGmNaturalQaEnabled()) || IsDie())return;
    Lock(theLineFile);
    if(!m_expStateReady || m_expStaleDiscard || m_expLogoutPending ||
       !MonsterCollectionV1::Valid(m_collectionProgress,m_idPlayer))
    {Unlock(theLineFile);return;}
    MonsterCollectionV1::State next=m_collectionProgress;
    const MonsterCollectionV1::Credit result=MonsterCollectionV1::Count(next,m_idPlayer,
        victim->GetIndex(),GetWorld()->GetID(),MonsterCollectionV1::NaturalRegion);
    if(result==MonsterCollectionV1::Ignored ||
       InterlockedCompareExchange(&victim->m_collectionDeathCredited,1,0)!=0)
    {Unlock(theLineFile);return;}
    m_collectionProgress=next;
    if(m_dwAuthorization>=AUTH_GAMEMASTER)
        WriteLog("COLLECTION_GM_QA_NATURAL_KILL owner=%u mover=%u",m_idPlayer,victim->GetIndex());
    const DWORD world=GetWorld()->GetID();
    const D3DXVECTOR3 position=GetPos();
    Unlock(theLineFile);
    // Native ordered save coalesces concurrent activity and retains immutable
    // retry bytes. Unlock notification is emitted only after SQL commit.
    g_dpDBClient.SavePlayer(this,world,position);
}

// A private absolute snapshot, not a reusable stat-delta buff. New
// clients receive it after their own AddObj, and repeated messages cannot
// stack the bonus. The server getter independently derives eligibility.
void CUser::PublishLooterPetStatus()
{
    if(IsDelete()||!GetWorld()||!m_idPlayer||m_dpidCache==DPID_UNKNOWN||
       !m_expStateReady||m_expStaleDiscard||m_expLogoutPending)return;
    Lock(theLineFile);
    CMover* pet=prj.GetMover(m_idLooterPet);
    const DWORD active=IsOwnedOriginalLooterPet129(pet,GetId())&&pet->GetWorld()==GetWorld()?pet->GetId():0;
    const auto status=LooterPetSettingsV1::MakeStatus(m_idPlayer,active,m_looterSettings,m_looterStats);
    if(!memcmp(&status,&m_looterPublished,sizeof(status))){Unlock(theLineFile);return;}
    m_looterPublished=status;
    m_Snapshot.Lock(theLineFile);
    ++m_Snapshot.cb;
    m_Snapshot.ar<<GetId()<<SNAPSHOTTYPE_LOOTER_PET_STATUS_V1;
    m_Snapshot.ar.Write(&status,sizeof(status));
    m_Snapshot.Unlock(theLineFile);
    Unlock(theLineFile);
}
void CUser::PublishCollectionStatus(BOOL force)
{
    if(IsDelete() || !GetWorld() || m_dpidCache==DPID_UNKNOWN)return;
    Lock(theLineFile);
    const unsigned bonus=GetActiveCollectionBonus129(this);
    const MonsterCollectionV1::PetStatusV1 next=
        MonsterCollectionV1::MakeStatus(m_collectionCommitted,m_idLooterPet,bonus);
    if(!MonsterCollectionV1::ValidStatus(next,m_idPlayer) ||
        (!force && !memcmp(&next,&m_collectionPublished,sizeof(next))))
    {Unlock(theLineFile);return;}
    const bool reduced=m_collectionPublished.bonus>next.bonus;
    m_collectionPublished=next;
    m_Snapshot.Lock(theLineFile);
    ++m_Snapshot.cb;
    m_Snapshot.ar << GetId() << SNAPSHOTTYPE_MONSTER_COLLECTION_V1;
    m_Snapshot.ar.Write(&next,sizeof(next));
    m_Snapshot.Unlock(theLineFile);
    Unlock(theLineFile);
    // Removing the pet must not leave vitals above the new native maxima.
    // Never refill health or mana as a result of toggling the pet.
    if(reduced && !IsDie())
    {
        if(GetHitPoint()>GetMaxHitPoint())SetPointParam(DST_HP,GetMaxHitPoint());
        if(GetManaPoint()>GetMaxManaPoint())SetPointParam(DST_MP,GetMaxManaPoint());
        if(GetFatiguePoint()>GetMaxFatiguePoint())SetPointParam(DST_FP,GetMaxFatiguePoint());
    }
}

void CUser::ShowCollectionStatus()
{
    Lock(theLineFile);
    const MonsterCollectionV1::State committed=m_collectionCommitted;
    const bool ready=m_expStateReady&&!m_expStaleDiscard&&!m_expLogoutPending &&
        MonsterCollectionV1::Valid(committed,m_idPlayer);
    const bool pending=memcmp(&committed,&m_collectionProgress,sizeof(committed))!=0;
    const unsigned bonus=GetActiveCollectionBonus129(this);
    Unlock(theLineFile);
    if(!ready){AddText("Collection unavailable until character state is ready.");return;}
    char text[240];
    sprintf_s(text,sizeof(text),"Monster Pet Collection: Baby Aibatt. Small %u/50, normal %u/30, captain %u/20 OR giant %u/25.",
        committed.smallCount,committed.normalCount,committed.captainCount,committed.giantCount);
    AddText(text);
    if(pending)AddText("New kills are awaiting a character save.");
    if(committed.unlocked)
    {
        AddText(bonus?"Collection Baby Aibatt summoned: +1 STR/STA/DEX/INT.":
            "Baby Aibatt entitlement unlocked. /collection summon to summon.");
        AddText("Later collection stages are not yet enabled.");
    }
    else AddText("Complete either hunt route to unlock the character-bound Baby Aibatt.");
}

// Caller holds the user lock. A submitted claim keeps its row until
// SQL resolves it, even when its visual deadline has elapsed.
BOOL CUser::ExpireExpBoxIfDue()
{
    if(!m_expActiveBox.hasBox || m_expPendingClaim.active ||
       ExpBoxExpiryV1::Active(m_expBoxDeadlineMs,ExpBoxExpiryV1::UtcNowMs()))return FALSE;
    WriteLog("EXP_BOX_EXPIRED owner=%u event=%I64u",m_idPlayer,m_expActiveBox.event);
    m_expActiveBox=ExpBoxJoin173::Empty(m_idPlayer,m_expActiveBox.stateRevision);
    m_expBoxDeadlineMs=0;
    m_expBoxChannelKey=0;
    return TRUE;
}

void CUser::SendExpBoxMarker()
{
    if(!GetWorld()) return;
    const BOOL active=m_expActiveBox.hasBox &&
        ExpBoxChannelV1::Same(m_expBoxChannelKey,g_uKey) &&
        ExpBoxJoin173::Valid(m_expActiveBox,m_idPlayer,m_expActiveBox.stateRevision);
    BEFORESENDSOLE(ar,PACKETTYPE_EXP_BOX_MARKER_V1,m_dpidUser);
    ar << m_idPlayer << active;
    ar << (active ? m_expActiveBox.world : (DWORD)0);
    ar << (active ? D3DXVECTOR3(m_expActiveBox.x,m_expActiveBox.y,m_expActiveBox.z) : D3DXVECTOR3(0,0,0));
    SEND(ar,&g_DPSrvr,m_dpidCache);
}

// Called from the serialized native notification thread. The durable
// receipt may arrive before the character has returned to the death map.
void CUser::TickExpBoxSync(DWORD now)
{
    if(uint32_t(now-m_expBoxSyncTick)<1000)return;
    m_expBoxSyncTick=now;
    Lock(theLineFile);
    if(m_expStateReady&&!m_expStaleDiscard&&!m_expLogoutPending&&GetWorld()&&
       (m_expBoxSyncPending||
        (m_expActiveBox.hasBox&&ExpBoxChannelV1::Same(m_expBoxChannelKey,g_uKey)&&
         GetWorld()->GetID()==m_expActiveBox.world&&!m_expBoxObject)||
        (m_expBoxObject&&m_expBoxObject->GetWorld()!=GetWorld())))
    {
        m_expBoxSyncPending=FALSE;
        SyncExpBoxObject();
    }
    else if(m_expStateReady&&!m_expStaleDiscard&&!m_expLogoutPending&&GetWorld()&&
            m_expActiveBox.hasBox&&ExpBoxChannelV1::Same(m_expBoxChannelKey,g_uKey))
    {
        // Refresh the owner-only marker during the normal one-second sync.
        // A join/map change must not permanently lose the marker packet.
        SendExpBoxMarker();
    }
    Unlock(theLineFile);
}
void CUser::SyncExpBoxObject()
{
    Lock(theLineFile);
    ExpireExpBoxIfDue();
    Unlock(theLineFile);
    SendExpBoxMarker();
    if(m_expBoxObject)
    {
        if(!m_expBoxObject->IsDelete() && m_expBoxObject->GetWorld() && m_expBoxObject->GetWorld()==GetWorld() && m_expActiveBox.hasBox &&
           ExpBoxChannelV1::Same(m_expBoxChannelKey,g_uKey) &&
           m_expBoxObject->m_expBoxOwner==m_idPlayer &&
           m_expBoxObject->m_expBoxEvent==m_expActiveBox.event) return;
        CancelExpBoxCollection();
        if(m_expBoxObject->GetWorld()) m_expBoxObject->Delete();
        m_expBoxObject=NULL;
    }
    if(!GetWorld() || !m_expActiveBox.hasBox ||
       !ExpBoxChannelV1::Same(m_expBoxChannelKey,g_uKey) ||
       !ExpBoxJoin173::Valid(m_expActiveBox,m_idPlayer,m_expActiveBox.stateRevision) ||
       GetWorld()->GetID()!=m_expActiveBox.world) return;
    CObj* raw=CreateObj(D3DDEVICE,OT_CTRL,CI_EXPBOX);
    if(!raw) { WriteLog("EXP_BOX_OBJECT_CREATE_FAILED");return; }
    CCommonCtrl* box=(CCommonCtrl*)raw;
    box->m_expBoxOwner=m_idPlayer; box->m_expBoxEvent=m_expActiveBox.event;
    box->SetPos(D3DXVECTOR3(m_expActiveBox.x,m_expActiveBox.y,m_expActiveBox.z));
    GetWorld()->AddObj(box,TRUE);
    if(box->GetWorld()==GetWorld())
    {
        m_expBoxObject=box;
        WriteLog("EXP_BOX_OBJECT_QUEUED owner=%u event=%I64u world=%u channel=%u",m_idPlayer,m_expActiveBox.event,m_expActiveBox.world,g_uKey);
    }
    else
    {
        WriteLog("EXP_BOX_OBJECT_ADMISSION_FAILED");
        SAFE_DELETE(box);
    }
}

// The donor starts its collection on authoritative object arrival. Use the
// existing V5 model-aware arrival radius (the ordinary control's zero range).
BOOL CUser::CanCollectExpBox(CCommonCtrl* box)
{
    return box && box==m_expBoxObject && !box->IsDelete() &&
        box->m_expBoxOwner==m_idPlayer && box->m_expBoxEvent==m_expActiveBox.event &&
        m_expActiveBox.hasBox && ExpBoxChannelV1::Same(m_expBoxChannelKey,g_uKey) &&
        ExpBoxExpiryV1::Active(m_expBoxDeadlineMs,ExpBoxExpiryV1::UtcNowMs()) &&
        GetWorld() && box->GetWorld()==GetWorld() &&
        !IsDie() && !IsFly() && GetModel() && box->GetModel() && box->IsRangeObj(this,0.0f);
}

void CUser::SendExpBoxCollection(DWORD remaining)
{
    if(!m_expCollection.active || m_dpidCache==DPID_UNKNOWN || IsDelete()) return;
    BEFORESENDSOLE(ar,PACKETTYPE_EXP_BOX_COLLECTION_V1,m_dpidUser);
    ar << m_idPlayer << (OBJID)m_expCollection.object;
    ar.Write(&m_expCollection.event,sizeof(m_expCollection.event));
    ar << remaining;
    SEND(ar,&g_DPSrvr,m_dpidCache);
}

void CUser::ClearExpBoxCollection()
{
    if(!m_expCollection.active) return;
    SendExpBoxCollection(0);
    m_expCollection.Reset();
}

void CUser::CancelExpBoxCollection(OBJID id,ULONGLONG event)
{
    Lock(theLineFile);
    // A client cancellation is bound to the exact active box. Once the
    // durable claim is submitted, it is too late to revoke the transaction.
    if((id==0 && event==0) ||
       (m_expCollection.Matches(id,event) && !m_expCollection.submitted))
        ClearExpBoxCollection();
    Unlock(theLineFile);
}

BOOL CUser::IsExpBoxCollecting(OBJID id)
{
    Lock(theLineFile);
    const BOOL result=m_expCollection.active && m_expCollection.object==id;
    Unlock(theLineFile);
    return result;
}

BOOL CUser::BeginExpBoxCollection(CCommonCtrl* box)
{
    Lock(theLineFile);
    if(g_dpDBClient.HasPkReservation179(m_idPlayer) || g_dpDBClient.HasPkClaim180(m_idPlayer))
    {
        Unlock(theLineFile);
        AddText("Finish the pending PK item transaction before collecting the EXP Box.");
        return FALSE;
    }
    if(!CanCollectExpBox(box) || !m_expStateReady || m_expStaleDiscard ||
       m_expPendingClaim.active || m_expDeath.awaitingLoss || m_expDeath.resolved)
    { Unlock(theLineFile); return FALSE; }
    if(m_expCollection.Matches(box->GetId(),box->m_expBoxEvent))
    { Unlock(theLineFile); return TRUE; }
    if(!m_expCollection.Begin(box->GetId(),box->m_expBoxEvent,GetTickCount()))
    { Unlock(theLineFile); return FALSE; }
    // Publish unsaved EXP normally during the donor's ten-second cast.
    // The eventual claim still requires the exact committed baseline.
    if(!m_expAwaitingReceipt && !m_expAwaitingCommit && m_nExp1>=0 && (uint64_t)m_nExp1!=m_expBaseline)
        m_dwTimeout4Save=1;
    SendExpBoxCollection(ExpBoxCollectionV1::DURATION_MS);
    WriteLog("EXP_BOX_COLLECTION_BEGIN owner=%u event=%I64u",m_idPlayer,m_expCollection.event);
    Unlock(theLineFile);
    return TRUE;
}

void CUser::TickExpBoxCollection(DWORD now)
{
    Lock(theLineFile);
    if(ExpireExpBoxIfDue())
    {
        SyncExpBoxObject();
        Unlock(theLineFile);return;
    }
    if(!m_expCollection.active || m_expCollection.submitted)
    { Unlock(theLineFile); return; }
    CCommonCtrl* box=m_expBoxObject;
    if(!m_expStateReady || m_expStaleDiscard || !CanCollectExpBox(box) ||
       !m_expCollection.Matches(box->GetId(),box->m_expBoxEvent) ||
       m_expDeath.awaitingLoss || m_expDeath.resolved ||
       g_dpDBClient.HasPkReservation179(m_idPlayer) || g_dpDBClient.HasPkClaim180(m_idPlayer) || !m_pActMover ||
       !m_pActMover->IsState(OBJSTA_STAND) || m_pActMover->GetMoveState()==OBJSTA_BMOVE)
    {
        WriteLog("EXP_BOX_COLLECTION_CANCEL owner=%u event=%I64u",m_idPlayer,m_expCollection.event);
        ClearExpBoxCollection(); Unlock(theLineFile); return;
    }
    if(!m_expAwaitingReceipt && !m_expAwaitingCommit && m_expCommittedRevision==m_expRevision &&
       m_nExp1>=0 && (uint64_t)m_nExp1!=m_expBaseline)
    {
        // The regular save thread serializes the earned EXP first. Never
        // project a claim against an uncommitted or different EXP value.
        m_dwTimeout4Save=1;
        Unlock(theLineFile); return;
    }
    if(!m_expCollection.Ready(now) || m_expAwaitingReceipt || m_expAwaitingCommit ||
       m_expCommittedRevision!=m_expRevision || m_expPendingClaim.active)
    { Unlock(theLineFile); return; }
    if(TryClaimExpBox(box))
    {
        m_expCollection.submitted=true;
        WriteLog("EXP_BOX_COLLECTION_SUBMITTED owner=%u event=%I64u",m_idPlayer,m_expCollection.event);
        // SyncExpBoxObject clears the gauge only after the SQL claim result.
    }
    else
    {
        WriteLog("EXP_BOX_COLLECTION_CLAIM_REJECTED owner=%u event=%I64u",m_idPlayer,m_expCollection.event);
        ClearExpBoxCollection();
    }
    Unlock(theLineFile);
}

BOOL CUser::TryClaimExpBox(CCommonCtrl* box)
{
    Lock(theLineFile);
    if(!CanCollectExpBox(box) || !m_expCollection.Matches(box->GetId(),box->m_expBoxEvent) ||
       !m_expCollection.Ready(GetTickCount()) ||
       !m_expStateReady || m_expAwaitingReceipt || m_expAwaitingCommit || m_expPendingClaim.active ||
       m_expCommittedRevision!=m_expRevision ||
       !ExpBoxJoin173::Valid(m_expActiveBox,m_idPlayer,m_expRevision) ||
       !m_expActiveBox.hasBox || m_expActiveBox.amount>0x7fffffffffffffffULL ||
       m_nExp1<0 || (uint64_t)m_nExp1!=m_expBaseline ||
       m_expBaseline>0x7fffffffffffffffULL-m_expActiveBox.amount ||
       !ExpBoxClaim174::Begin(m_expActiveBox,m_expRevision,m_expSaveNonce,m_expPendingClaim))
    { Unlock(theLineFile); return FALSE; }
    const ULONGLONG before=m_expBaseline, after=before+m_expActiveBox.amount;
    // A claim must not silently cross a level boundary: that would require the
    // full AddExperience level-up side effects in the same durable save.
    if(m_nLevel>=MAX_LEVEL || after >= (uint64_t)prj.m_aExpCharacter[m_nLevel+1].nExp1)
    {
        m_expPendingClaim=ExpBoxClaim174::Pending(); Unlock(theLineFile);
        AddText(m_nLevel>=MAX_LEVEL ? "This EXP Box cannot be claimed at maximum level." :
            "This EXP Box would cross a level boundary. Gain the next level before collecting it.");
        return FALSE;
    }
    ExpBox125::Tag tag=ExpBox125::Make(ExpBox125::CLAIM,m_idPlayer,m_expActiveBox.event,
        m_expRevision,m_expActiveBox.world,m_expActiveBox.layer,
        m_expActiveBox.x,m_expActiveBox.y,m_expActiveBox.z,m_expActiveBox.amount,
        before,after,0,m_nLevel,m_nLevel,0,0);
    m_expClaimBefore=before; m_expClaimAfter=after;
    m_nExp1=(EXPINTEGER)after;
    g_dpDBClient.SavePlayer(this,GetWorld()->GetID(),GetPos(),FALSE,&tag);
    m_nExp1=(EXPINTEGER)before; // expose credit only after SQL commit and journal retirement
    const BOOL queued=m_expAwaitingReceipt && m_expPendingRevision==tag.revision;    if(!queued) { m_expPendingClaim=ExpBoxClaim174::Pending(); m_expClaimBefore=m_expClaimAfter=0; }
    Unlock(theLineFile);
    return queued;
}

void CUser::AddAddObj( CCtrl * pCtrl )
{
	if( IsDelete() )	return;
	if( pCtrl && pCtrl->GetType()==OT_CTRL && pCtrl->GetIndex()==CI_EXPBOX &&
	    ((CCommonCtrl*)pCtrl)->m_expBoxOwner!=m_idPlayer ) return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << pCtrl->GetId() << SNAPSHOTTYPE_ADD_OBJ << (BYTE)pCtrl->GetType() << pCtrl->GetIndex();
	CObj::LockMethod( pCtrl == this ? METHOD_NONE : METHOD_EXCLUDE_ITEM, __LINE__, __FILE__ );
	pCtrl->Serialize( m_Snapshot.ar );
	CObj::UnlockMethod( __LINE__, __FILE__ );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddText( LPCSTR lpsz )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_TEXT;
	m_Snapshot.ar.WriteString( lpsz );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddReplace( DWORD dwWorldID, D3DXVECTOR3 & vPos )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_REPLACE;
	m_Snapshot.ar << dwWorldID;
	m_Snapshot.ar << vPos;
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __ITEMNUM1025
void CUser::AddCreateItem( CItemBase* pItemBase, BYTE* pnId, short* pnNum, BYTE nCount )
#else	// __ITEMNUM1025
void CUser::AddCreateItem( CItemBase* pItemBase, BYTE* pnId, BYTE* pnNum, BYTE nCount )
#endif	// __ITEMNUM1025
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CREATEITEM;
	m_Snapshot.ar << (BYTE)pItemBase->m_dwItemType;
	pItemBase->Serialize( m_Snapshot.ar );
	m_Snapshot.ar << nCount;
	m_Snapshot.ar.Write( (void*)pnId, sizeof(BYTE) * nCount );
#ifdef __ITEMNUM1025
	m_Snapshot.ar.Write( (void*)pnNum, sizeof(short) * nCount );
#else	// __ITEMNUM1025
	m_Snapshot.ar.Write( (void*)pnNum, sizeof(BYTE) * nCount );
#endif	// __ITEMNUM1025
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddMoveItem( BYTE nItemType, BYTE nSrcIndex, BYTE nDestIndex )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_MOVEITEM;
	m_Snapshot.ar << nItemType << nSrcIndex << nDestIndex;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSyncItem( CMover* pMover )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GETID( pMover );
	m_Snapshot.ar << SNAPSHOTTYPE_SYNCITEM;
	pMover->m_Inventory.Serialize( m_Snapshot.ar );
#	ifndef __OPTIMIZEMOVERITEM1203
	pMover->m_Card.Serialize( m_Snapshot.ar );
	pMover->m_Cube.Serialize( m_Snapshot.ar );
#	endif	// __OPTIMIZEMOVERITEM1203

#ifdef __SSVRBANK
	int i = 0;
for( i = 0 ; i < 3 ; ++i )
	{
		pMover->m_Bank[i].Serialize( m_Snapshot.ar );
	}
#else // __SSVRBANK
	pMover->m_Bank.Serialize( m_Snapshot.ar );
#endif // __SSVRBANK
	if( pMover == this )
		m_Snapshot.ar.Write( pMover->m_adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddTrade( CUser* pTrader, u_long uidPlayer )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GETID( pTrader );
	m_Snapshot.ar << SNAPSHOTTYPE_TRADE;
	m_Snapshot.ar << uidPlayer;

	pTrader->m_Inventory.Serialize( m_Snapshot.ar );
#	ifndef __OPTIMIZEMOVERITEM1203
	pTrader->m_Card.Serialize( m_Snapshot.ar );
	pTrader->m_Cube.Serialize( m_Snapshot.ar );
#	endif	// __OPTIMIZEMOVERITEM1203
//	m_Snapshot.ar.Write( pMover->m_adwEquipment, sizeof(DWORD) * MAX_HUMAN_PARTS );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddComfirmTrade( OBJID objid )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_CONFIRMTRADE;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddComfirmTradeCancel( OBJID objid )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_CONFIRMTRADECANCEL;
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __DUNGEON_1118
void CUser::AddCommonSkill( DWORD dwSkill, DWORD dwLevel )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_COMMONSKILL;
	m_Snapshot.ar << dwSkill << dwLevel;
	m_Snapshot.Unlock( theLineFile );
}
#endif //__DUNGEON_1118

#ifdef __ITEMNUM1025
void CUser::AddTradePut( OBJID objid, BYTE i , BYTE nItemType, BYTE nId, short nItemNum )
#else	// __ITEMNUM1025
void CUser::AddTradePut( OBJID objid, BYTE i , BYTE nItemType, BYTE nId, BYTE nItemNum )
#endif	// __ITEMNUM1025
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_TRADEPUT;
	m_Snapshot.ar << i << nItemType << nId << nItemNum;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddTradePutError( void )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_TRADEPUTERROR;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddTradePull( OBJID objid, BYTE i )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_TRADEPULL;
	m_Snapshot.ar << i;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddTradePutGold( OBJID objid, DWORD dwGold )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_TRADEPUTGOLD;
	m_Snapshot.ar << dwGold;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddTradeClearGold( OBJID objid )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_TRADECLEARGOLD;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddTradeCancel( OBJID objid, u_long uidPlayer, int nMode )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_TRADECANCEL;
	m_Snapshot.ar << uidPlayer;
	m_Snapshot.ar << nMode;
	m_Snapshot.Unlock( theLineFile );
}



void CUser::AddOpenShopWnd( CMover* pVendor )
{
	chASSERT( pVendor );

	int i;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << pVendor->GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_OPENSHOPWND;
	for( i = 0; i < MAX_VENDOR_INVENTORY_TAB; i++ )
		pVendor->m_ShopInventory[i]->Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddUnregisterPVendorItem( BYTE iIndex )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_UNREGISTER_PVENDOR_ITEM;
	m_Snapshot.ar << iIndex;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddRegisterPVendorItem( BYTE iIndex, BYTE nType, BYTE nId, short nNum, int nCost )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_REGISTER_PVENDOR_ITEM;
	m_Snapshot.ar << iIndex << nType << nId << nNum << nCost;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPVendorClose( OBJID objidVendor )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objidVendor;
	m_Snapshot.ar << SNAPSHOTTYPE_PVENDOR_CLOSE;
	m_Snapshot.ar << (BYTE)0;
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __S0113_CLOSECHATTINGROOM
void CUser::AddPVendorItem( CUser* pUser, BOOL bState )
#else // __S0113_CLOSECHATTINGROOM
void CUser::AddPVendorItem( CUser* pUser )
#endif // __S0113_CLOSECHATTINGROOM
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << pUser->GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PVENDOR_ITEM;

	u_long uOffset	= m_Snapshot.ar.GetOffset();
	BYTE nVendorItem	= 0;
	m_Snapshot.ar << (BYTE)0;	// nVendorItem
	int i = 0;
for( i = 0; i < MAX_VENDITEM; i++ )
	{
		if( pUser->m_apItemVd[i] != NULL )
		{
			m_Snapshot.ar << (BYTE)i;
			m_Snapshot.ar << (BYTE)pUser->m_apItemVd[i]->m_dwItemType;
			if( pUser->m_apItemVd[i]->m_dwItemType == ITYPE_ITEM )
			{
#ifdef __J0326
				m_Snapshot.ar << ( (CItemElem*)pUser->m_apItemVd[i] )->m_nHitPoint;
#endif	// __J0326
				m_Snapshot.ar << (BYTE)( (CItemElem*)pUser->m_apItemVd[i] )->GetAbilityOption();
#ifdef __YATTR_TIP
				m_Snapshot.ar << (BYTE)( (CItemElem*)pUser->m_apItemVd[i] )->m_bItemResist;
				m_Snapshot.ar << (BYTE)( (CItemElem*)pUser->m_apItemVd[i] )->m_nResistAbilityOption;
#endif //__YATTR_TIP
				
#ifdef __ITEMNUM1025
				m_Snapshot.ar << (short)pUser->m_apItemVd[i]->m_nVend;
#else	// __ITEMNUM1025
				m_Snapshot.ar << (BYTE)pUser->m_apItemVd[i]->m_nVend;
#endif	// __ITEMNUM1025
			}
			m_Snapshot.ar << pUser->m_apItemVd[i]->m_dwItemId;
			m_Snapshot.ar << (BYTE)pUser->m_apItemVd[i]->m_dwObjId;
			m_Snapshot.ar << pUser->m_apItemVd[i]->m_nCost;
			nVendorItem++;
		}
	}
	GETBLOCK( m_Snapshot.ar, lpBlock, nBlockSize );
	*(UNALIGNED BYTE*)( lpBlock + uOffset )	= nVendorItem;

#ifdef __S0113_CLOSECHATTINGROOM
	m_Snapshot.ar << bState;
#endif // __S0113_CLOSECHATTINGROOM
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __NEWGUILD
void CUser::AddPutItemGuildBank( CItemElem* pItemElem )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PUTITEMGUILDBANK;
	m_Snapshot.ar << (BYTE)1; // �������� �޴� ���
	pItemElem->Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddGetItemGuildBank( CItemElem* pItemElem )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_GETITEMGUILDBANK;
	m_Snapshot.ar << (BYTE)1; // �������� ������ ���
	pItemElem->Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}


 
void CUser::AddGetGoldGuildBank( DWORD p_Gold, BYTE p_Mode, u_long playerID, BYTE cbCloak )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_GETITEMGUILDBANK;
	m_Snapshot.ar << (BYTE)p_Mode; // Gold�� ������ ���(0, 2�� ���´�.)
	m_Snapshot.ar << p_Gold;
	m_Snapshot.ar << playerID;	   // ��嵷�� ������ ���
	m_Snapshot.ar << cbCloak;	   // ���並 ���� (= 1)

	m_Snapshot.Unlock( theLineFile );
}

#endif


#ifdef __SSVRBANK
void CUser::AddPutItemBank( BYTE nSlot, CItemElem* pItemElem )
#else // __SSVRBANK
void CUser::AddPutItemBank( CItemElem* pItemElem )
#endif // __SSVRBANK
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PUTITEMBANK;
#ifdef __SSVRBANK
	m_Snapshot.ar << nSlot;
#endif // __SSVRBANK
	pItemElem->Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddGetItemBank( CItemElem* pItemElem )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_GETITEMBANK;
	pItemElem->Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}


#ifdef __SSVRBANK
void CUser::AddPutGoldBank( BYTE nSlot, DWORD dwGold, DWORD dwGoldBank )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PUTGOLDBANK;
	m_Snapshot.ar << nSlot << dwGold << dwGoldBank;
	m_Snapshot.Unlock( theLineFile );
}
#else // __SSVRBANK
void CUser::AddPutGoldBank( DWORD dwGold, DWORD dwGoldBank )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PUTGOLDBANK;
	m_Snapshot.ar << dwGold << dwGoldBank;
	m_Snapshot.Unlock( theLineFile );
}
#endif // __SSVRBANK

void CUser::AddMoveBankItem( BYTE nSrcIndex, BYTE nDestIndex )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_MOVEBANKITEM;
	m_Snapshot.ar << nSrcIndex << nDestIndex;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddBankIsFull( void )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_BANKISFULL;
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __XITEMBUFF
void CUser::AddRemoveSkillInfluence( WORD wType, WORD wID )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_REMOVESKILLINFULENCE;
	m_Snapshot.ar << wType;
	m_Snapshot.ar << wID;
	
	m_Snapshot.Unlock( theLineFile );
}
#else
void CUser::AddRemoveSkillInfluence( DWORD dwSkillInflunce )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_REMOVESKILLINFULENCE;
	m_Snapshot.ar << dwSkillInflunce;
	
	m_Snapshot.Unlock( theLineFile );
}
#endif

void CUser::AddBankWindow( int nMode )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_BANKWINDOW;
	m_Snapshot.ar << nMode;
	m_Snapshot.Unlock( theLineFile );
}
#ifdef __NEWGUILD
void CUser::AddGuildBankWindow( int nMode )
{
	if( IsDelete() )	return;
	
	g_GuildMng.m_AddRemoveLock.Enter( theLineFile );

	CGuild* pGuild = GetGuild();
	if (pGuild)
	{
		m_Snapshot.Lock( theLineFile );
		m_Snapshot.cb++;
		m_Snapshot.ar << GetId();
		m_Snapshot.ar << SNAPSHOTTYPE_GUILD_BANK_WND;
		m_Snapshot.ar << nMode;
		
		m_Snapshot.ar << pGuild->m_nGoldGuild;
		pGuild->m_GuildBank.Serialize(m_Snapshot.ar);

		m_Snapshot.Unlock( theLineFile );
	}

	g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
}
#endif

void CUser::AddChangeBankPass( int nMode )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CHANGEBANKPASS;
	m_Snapshot.ar << nMode;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddconfirmBankPass( int nMode )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CONFIRMBANKPASS;
	m_Snapshot.ar << nMode;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddUpdateItem( CHAR cType, BYTE nId, CHAR cParam, DWORD dwValue )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_UPDATE_ITEM;
	m_Snapshot.ar << cType << nId << cParam << dwValue;
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __SSVRBANK
void CUser::AddUpdateBankItem( BYTE nSlot, BYTE nId, CHAR cParam, DWORD dwValue )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_UPDATE_BANKITEM;
	m_Snapshot.ar << nSlot << nId << cParam << dwValue;
	m_Snapshot.Unlock( theLineFile );
}
#else // __SSVRBANK
void CUser::AddUpdateBankItem( BYTE nId, CHAR cParam, DWORD dwValue )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_UPDATE_BANKITEM;
	m_Snapshot.ar << nId << cParam << dwValue;
	m_Snapshot.Unlock( theLineFile );
}
#endif // __SSVRBANK

//#ifdef __VREVIVAL
void CUser::AddSetExperience( EXPINTEGER nExp1, EXPINTEGER nExp2, WORD wLevel, EXPINTEGER nDeathExp, WORD wDeathLevel )
//#else // __VREVIVAL
//void CUser::AddSetExperience( DWORD dwExp1, DWORD dwExp2, WORD wLevel )
//#endif // __VREVIVAL
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETEXPERIENCE;
	m_Snapshot.ar << nExp1 << nExp2 << wLevel;
	m_Snapshot.ar << nDeathExp << wDeathLevel;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetFxp( int nFxp, int nFlightLv )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETFXP;
	m_Snapshot.ar << (WORD)nFxp << (WORD)nFlightLv;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetSkillExp( int nType, int nId, EXPINTEGER nExp2, DWORD dwExp )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETSKILLEXP;
	m_Snapshot.ar << nType << nId << nExp2 << dwExp;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetGrowthLearningPoint( long nRemainGP, long nRemainLP )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SET_GROWTH_LEARNING_POINT;
	m_Snapshot.ar << nRemainGP << nRemainLP;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetStatLevel( CHAR chID, long nValue, long nRemainGP )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SET_STAT_LEVEL;
	m_Snapshot.ar << chID << nValue << nRemainGP;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetJobLevel( CHAR chID, long nValue, long nRemainLP )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SET_JOB_LEVEL;
	m_Snapshot.ar << chID << nValue << nRemainLP;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetChangeJob( int nJob )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SET_JOB_SKILL;
	m_Snapshot.ar << nJob;
#ifdef __11_MONTH_JOB_PRO
	m_Snapshot.ar.Write( (void*)&m_aJobSkill[0], sizeof(SKILL) *  ( MAX_JOB_SKILL + MAX_EXPERT_SKILL + MAX_PRO_SKILL ) );
#else // __11_MONTH_JOB_PRO
	m_Snapshot.ar.Write( (void*)&m_aJobSkill[MAX_JOB_SKILL], sizeof(SKILL) *  ( MAX_EXPERT_SKILL ) );
#endif // __11_MONTH_JOB_PRO
	m_Snapshot.ar.Write( (void*)m_aJobLv, sizeof(DWORD) * MAX_JOB );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddReturnSay( int ReturnFlag, const CHAR* lpszPlayer )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_RETURNSAY;
	m_Snapshot.ar << ReturnFlag;
	m_Snapshot.ar.WriteString( lpszPlayer );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddGameTimer( double dCurrentTime )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_GAMETIMER;
	m_Snapshot.ar << dCurrentTime;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddDoEquip( BYTE nId, DWORD dwItemId, BYTE fEquip )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DOEQUIP;
	m_Snapshot.ar << nId << dwItemId << fEquip;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddTaskBar()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_TASKBAR;
	m_playTaskBar.Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSendErrorParty( DWORD dw, DWORD dwSkill )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ERRORPARTY;
	m_Snapshot.ar << dw;
	if( dw == ERROR_NOTTARGET )
	{
		m_Snapshot.ar << dwSkill;
	}
	m_Snapshot.Unlock( theLineFile );	
}

void CUser::AddSetPartyMemberParam( u_long idPlayer, BYTE nParam, int nVal )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SET_PARTY_MEMBER_PARAM;
	m_Snapshot.ar << idPlayer << nParam << nVal;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyMember( CParty *pParty, u_long uPlayerId )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYMEMBER;
	m_Snapshot.ar << uPlayerId;
	if( pParty )
	{
		m_Snapshot.ar << pParty->m_nSizeofMember;
		pParty->Serialize( m_Snapshot.ar );
	}
	else
	{
		m_Snapshot.ar << (int)0;
	}
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyMemberJob( int nMemberIndex, int nJob)
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYMEMBERJOB;
	m_Snapshot.ar << nMemberIndex;
	m_Snapshot.ar << nJob;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyMemberLevel( int nMemberIndex, int nLevel)
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYMEMBERLEVEL;
	m_Snapshot.ar << nMemberIndex;
	m_Snapshot.ar << nLevel;
	m_Snapshot.Unlock( theLineFile );
}


void CUser::AddPartyExpLevel( int Exp, int Level, int nPoint )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYEXP;
	m_Snapshot.ar << Exp;
	m_Snapshot.ar << Level;
	m_Snapshot.ar << nPoint;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartySummonInvite(DWORD leader,DWORD party,ULONGLONG token)
{
    if(IsDelete() || !token)return;
    m_Snapshot.Lock(theLineFile);
    ++m_Snapshot.cb;
    m_Snapshot.ar << GetId() << SNAPSHOTTYPE_PARTY_SUMMON_INVITE_V1;
    m_Snapshot.ar << leader << party;
    m_Snapshot.ar.Write(&token,sizeof(token));
    m_Snapshot.Unlock(theLineFile);
}

void CUser::AddSetPartyMode( int nMode, BOOL bOnOff, LONG nPoint,DWORD duration )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETPARTYMODE;
	m_Snapshot.ar << nMode;
	m_Snapshot.ar << bOnOff << duration;
	if( bOnOff == TRUE )
	{
		m_Snapshot.ar << nPoint;
	}
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyChangeItemMode( int nItemMode )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYCHANGEITEMMODE;
	m_Snapshot.ar << nItemMode;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyChangeExpMode( int nExpMode )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYCHANGEEXPMODE;
	m_Snapshot.ar << nExpMode;
	m_Snapshot.Unlock( theLineFile );
}


void CUser::AddPartyChangeName( const char * szPartyName )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYCHANGENAME;
	m_Snapshot.ar.WriteString( szPartyName );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyChangeTroup( const char * szPartyName )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYCHANGETROUP;
	m_Snapshot.ar.WriteString( szPartyName );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyRequest( CUser * pLeader, CUser * pMember, BOOL bTroup )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYREQEST;
	m_Snapshot.ar << pLeader->m_idPlayer << pLeader->m_nLevel << pLeader->m_nJob << pLeader->GetSex();
	m_Snapshot.ar << pMember->m_idPlayer << pMember->m_nLevel << pMember->m_nJob << pMember->GetSex();
	m_Snapshot.ar.WriteString( pLeader->m_szName );
	m_Snapshot.ar << bTroup;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyRequestCancel( u_long uLeaderid, u_long uMemberid, int nMode )
{
	// nMode
	// 0 : ������ ĵ��
	// 1 : �̹� �شܿ� ���ԵǾ� ����
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYREQESTCANCEL;
	m_Snapshot.ar << uLeaderid << uMemberid;
	m_Snapshot.ar << nMode;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyName()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDPARTYNAME;
	m_Snapshot.ar.WriteString( m_szPartyName );
	m_Snapshot.Unlock( theLineFile );
}

// nSkill : ��Ƽ��ų ID
// vLeader : ������ ��ǥ.
void CUser::AddPartySkillCall( const D3DXVECTOR3 &vLeader )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYSKILL_CALL;
	m_Snapshot.ar << vLeader;
	m_Snapshot.Unlock( theLineFile );	
}

void	CUser::AddPartySkillBlitz( OBJID idTarget )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYSKILL_BLITZ;
	m_Snapshot.ar << idTarget;
	m_Snapshot.Unlock( theLineFile );	
}

void CUser::AddFriendGameJoin()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDFRIENDGAMEJOIN;
	m_Messenger.Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPartyChangeLeader( u_long uidChangeLeader )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDPARTYCHANGELEADER;
	m_Snapshot.ar << uidChangeLeader;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddRemoveQuest( DWORD dwQuestCancelID )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
#ifdef __V050322_CACHEQUEST
	m_Snapshot.ar << SNAPSHOTTYPE_REMOVEQUEST;
	m_Snapshot.ar << 0 << dwQuestCancelID;
#else
//{{AFX
	m_Snapshot.ar << SNAPSHOTTYPE_QUESTCANCEL;
	m_Snapshot.ar << dwQuestCancelID;
//}}AFX
#endif
	m_Snapshot.Unlock( theLineFile );
}
#ifdef __V050322_CACHEQUEST
void CUser::AddRemoveAllQuest()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_REMOVEQUEST;
	m_Snapshot.ar << 1 << 0;
	m_Snapshot.Unlock( theLineFile );
}
void CUser::AddRemoveCompleteQuest()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_REMOVEQUEST;
	m_Snapshot.ar << 2 << 0;
	m_Snapshot.Unlock( theLineFile );
}
#endif
void CUser::ADDGameJoin( void )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDGAMEJOIN;
	m_Snapshot.ar << m_dwSavePlayerTime;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddFriendReqest( u_long uLeader, LONG nJob, BYTE nSex, const char * szName )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDFRIENDREQEST;
	m_Snapshot.ar << uLeader;
	m_Snapshot.ar << nSex;
	m_Snapshot.ar << nJob;
	m_Snapshot.ar.WriteString( szName );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddFriendCancel()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDFRIENDCANCEL;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddFriendError( BYTE nError, const char * szName )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDFRIENDERROR;
	m_Snapshot.ar << nError;
	m_Snapshot.ar.WriteString( szName );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSkillFlag( int nSkill, BOOL bFlag )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SKILLFLAG;
	m_Snapshot.ar << nSkill;
	m_Snapshot.ar << bFlag;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddGetFriendName( int nCount, FRIEND* aFriend )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDGETFRIENDNAME;
	m_Snapshot.ar << nCount;

	int i = 0;
for( i = 0 ; i < nCount ; i++ )
	{
		m_Snapshot.ar << aFriend[i].dwUserId;
		m_Snapshot.ar.WriteString( aFriend[i].szName );
	}

	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddFriendChangeJob( u_long uidPlayer, int nJob )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDFRIENDCHANGEJOB;
	m_Snapshot.ar << uidPlayer;
	m_Snapshot.ar << nJob;
	
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddEnvironment( void )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ENVIRONMENT;
	g_Environment.Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}
#ifdef __YDIALOGBOX_COLOR0309
void CUser::AddPartyChat( const CHAR* lpName, const CHAR* lpString, OBJID objid )
#else // __YDIALOGBOX_COLOR0309
void CUser::AddPartyChat( const CHAR* lpName, const CHAR* lpString )
#endif // __YDIALOGBOX_COLOR0309
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYCHAT;
#ifdef __YDIALOGBOX_COLOR0309
	m_Snapshot.ar << objid;
#endif // __YDIALOGBOX_COLOR0309
	m_Snapshot.ar.WriteString( lpName );
	m_Snapshot.ar.WriteString( lpString );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddAddFriend( u_long idPlayer, LONG nJob, DWORD dwSex, const char* lpszPlayer )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_ADDFRIEND;
	m_Snapshot.ar << idPlayer;
	m_Snapshot.ar << nJob;
	m_Snapshot.ar << (BYTE)dwSex;
	m_Snapshot.ar.WriteString( lpszPlayer );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddRemoveFriend( u_long uidSender )
{
	if( IsDelete() ) return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_REMOVEFRIEND;
	m_Snapshot.ar << uidSender;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddDuelRequest( u_long uidSrc, u_long uidDst )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELREQUEST;
	m_Snapshot.ar << uidSrc << uidDst;
	m_Snapshot.Unlock( theLineFile );	
}

void CUser::AddDuelStart( u_long uidTarget, int bStart )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELSTART;
	m_Snapshot.ar << uidTarget;
#ifdef __NPP_050308
	m_Snapshot.ar << bStart;
#endif // __NPP_050308
	m_Snapshot.Unlock( theLineFile );	
}

#ifdef __NPP_050308
void CUser::AddDuelCount( int nCount )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELCOUNT;
	m_Snapshot.ar << nCount;
	m_Snapshot.Unlock( theLineFile );	
}
#endif // __NPP_050308

void CUser::AddDuelNo( OBJID idTarget )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELNO;
	m_Snapshot.ar << idTarget;
	m_Snapshot.Unlock( theLineFile );	
}

void CUser::AddDuelCancel( OBJID idTarget )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELCANCEL;
	m_Snapshot.ar << idTarget;
	m_Snapshot.Unlock( theLineFile );	
}
// ��Ƽ���--------------------------------------------------------------------
void CUser::AddDuelPartyRequest( u_long uidSrc, u_long uidDst )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELPARTYREQUEST;
	m_Snapshot.ar << uidSrc << uidDst;
	m_Snapshot.Unlock( theLineFile );	
}

void CUser::AddDuelPartyStart( LPCTSTR szPartyName, int nMax, OBJID *pMembers, u_long idParty, int bFlag )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELPARTYSTART;
	m_Snapshot.ar << nMax;
	m_Snapshot.ar << idParty;
	m_Snapshot.ar.WriteString( szPartyName );
	int		i;
	for( i = 0; i < nMax; i ++ )
		m_Snapshot.ar << pMembers[i];
#ifdef __NPP_050308
	m_Snapshot.ar << bFlag;
#endif // __NPP_050308
	m_Snapshot.Unlock( theLineFile );	
}

void CUser::AddDuelPartyNo( OBJID idTarget )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELPARTYNO;
	m_Snapshot.ar << idTarget;
	m_Snapshot.Unlock( theLineFile );	
}

#ifdef __NPP_050308
void CUser::AddDuelPartyCancel( CParty *pDuelOther )
#else // __NPP_050308
void CUser::AddDuelPartyCancel( u_long idDstParty )
#endif // __NPP_050308
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELPARTYCANCEL;
#ifdef __NPP_050308
	if( pDuelOther )
	{
		int		i, nSize = pDuelOther->GetSizeofMember();	// ��� ��Ƽ�����
		m_Snapshot.ar << nSize;
		for( i = 0; i < nSize; i ++ )	
		{
			m_Snapshot.ar << pDuelOther->m_aMember[i].m_uPlayerId;		// ��� ��Ƽ�� �������̵�.
		}
	}
	else
	{
		m_Snapshot.ar << 0;
	}
#else // __NPP_050308
	m_Snapshot.ar << idDstParty;
#endif // __NPP_050308
	m_Snapshot.Unlock( theLineFile );	
}

void CUser::AddDuelPartyResult( CParty *pDuelOther, BOOL bWin )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DUELPARTYRESULT;
	m_Snapshot.ar << bWin;
#ifdef	__XDUELPARTY0531

	int		i, nSize = pDuelOther->GetSizeofMember();	// ��� ��Ƽ�����
	m_Snapshot.ar << nSize;
	for( i = 0; i < nSize; i ++ )	
	{
		m_Snapshot.ar << pDuelOther->m_aMember[i].m_uPlayerId;		// ��� ��Ƽ�� �������̵�.
	}
#endif
	
	m_Snapshot.Unlock( theLineFile );	
}

void CUser::AddQueryPlayerString( u_long idPlayer, LPCSTR lpszPlayer, BYTE nQuery )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_QUERYPLAYERSTRING;
	m_Snapshot.ar << idPlayer;
	m_Snapshot.ar.WriteString( lpszPlayer );
	m_Snapshot.ar << nQuery;
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __NEWGUILD
#ifdef __GUILD0712
void CUser::AddGuildInvite( u_long idGuild, u_long idMaster )
#else	// __GUILD0712
void CUser::AddGuildInvite( u_long idGuild )
#endif	// __GUILD0712
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_INVITE;
	m_Snapshot.ar << idGuild;
#ifdef __GUILD0712
	m_Snapshot.ar << idMaster;
#endif	// __GUILD0712
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddAllGuilds( void )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_ALL_GUILDS;
	g_GuildMng.Serialize( m_Snapshot.ar, TRUE );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddMyGuild( void )
{
	if( IsDelete() )	return;

	CGuild* pGuild	= GetGuild();
	if( !pGuild )
		return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD;
	m_Snapshot.ar << pGuild->m_idGuild;
	pGuild->Serialize( m_Snapshot.ar, FALSE );
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __GUILDWAR
void CUser::AddMyGuildWar( void )
{
	if( IsDelete() )	return;

	CGuildWar* pWar	= GetWar();
	if( !pWar )
		return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_WAR;
	m_Snapshot.ar << pWar->m_idWar;
	pWar->Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}
#endif	// __GUILDWAR

void CUser::AddContribution( CONTRIBUTION_CHANGED_INFO& info )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_CONTRIBUTION;
	m_Snapshot.ar << info;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddInsertedVote( VOTE_INSERTED_INFO& info )
{
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_ADDVOTE;
	m_Snapshot.ar << info;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddModifyVote( u_long idVote, BYTE cbOperation, BYTE cbExtra )
{
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_MODIFYVOTE;
	m_Snapshot.ar << idVote;
	m_Snapshot.ar << cbOperation;
	m_Snapshot.ar << cbExtra;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetNotice( u_long idGuild, const char* szNotice )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_NOTICE;
	m_Snapshot.ar << idGuild;
	m_Snapshot.ar.WriteString( szNotice );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetGuildAuthority( DWORD dwAuthority[] )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_AUTHORITY;
	m_Snapshot.ar.Write( dwAuthority, sizeof(DWORD) * MAX_GM_LEVEL );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetGuildPenya( DWORD dwType, DWORD dwPenya )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_PENYA;
	m_Snapshot.ar << dwType << dwPenya;	
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddGuildRealPenya( int nGoldGuild, int nType )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_REAL_PENYA;
	m_Snapshot.ar << nGoldGuild;	
	m_Snapshot.ar << nType;	
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddChangeGuildJobLevel( u_long uidPlayer, LONG nJob, LONG nLevel )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_GUILD_CHANGEJOBLEVEL;
	m_Snapshot.ar << uidPlayer;
	m_Snapshot.ar << nJob;	
	m_Snapshot.ar << nLevel;	
	m_Snapshot.Unlock( theLineFile );
}

#endif	// __NEWGUILD

#if defined(__NEWGUILD) && defined(__H0621_GUILDRANK__)
void CUser::SendGuildRank()
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_REQUEST_GUILDRANK;
	CGuildRank::Instance()->Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}
#endif

#ifdef __SM_CODE_0729
void CUser::AddSMMode( int nType, DWORD dwTime )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_SM_MODE;

	DWORD BufSMTime = 0;
	if( dwTime != 0 )
	{
		if( g_AddSMMode.bSMModetime[nType] )
		{
			CTime tSMtime( m_dwSMTime[nType] );
			CTimeSpan ct = tSMtime - CTime::GetCurrentTime();
			BufSMTime = ct.GetTotalSeconds();
		}
		else
		{
			BufSMTime = m_dwSMTime[nType];
		}
	}
	else
	{
		BufSMTime = 0;
	}

	m_Snapshot.ar << nType;
	m_Snapshot.ar << BufSMTime;
	
	if( nType < 0 || SM_MAX <= nType )
	{
		WriteLog( "SMMODE OVERFLOW nType : %d", nType );
	}
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSMModeAll()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_SM_MODE_ALL;

	u_long uOffset	= m_Snapshot.ar.GetOffset();
	m_Snapshot.ar << (short)0;
	short nReal = 0;

	int i = 0;
for( i = 0 ; i < SM_MAX ; ++i )
	{
		DWORD BufSMTime = 0;
		if( 0 < m_dwSMTime[i] )
		{
			if( g_AddSMMode.bSMModetime[i] )
			{
				CTime tSMtime( m_dwSMTime[i] );
				CTimeSpan ct = tSMtime - CTime::GetCurrentTime();
				BufSMTime = ct.GetTotalSeconds();
			}
			else
			{
				BufSMTime = m_dwSMTime[i];
			}
			m_Snapshot.ar << i;
			m_Snapshot.ar << BufSMTime;
			++nReal;
		}
	}
	
	GETBLOCK( m_Snapshot.ar, lpBlock, nBlockSize );
	*(UNALIGNED short*)( lpBlock + uOffset ) = nReal;

	m_Snapshot.Unlock( theLineFile );
}

#ifdef __S1201_NEW_SM_CODE
void CUser::AddResistSMMode( BYTE nAttackResistLeft, BYTE nAttackResistRight, BYTE nDefenceResist )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_RESISTSMMODE;
	m_Snapshot.ar << nAttackResistLeft;
	m_Snapshot.ar << nAttackResistRight;
	m_Snapshot.ar << nDefenceResist;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddCommercialElem( DWORD dwItemId, int nResistSMItemId )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_COMMERCIALELEM;
	m_Snapshot.ar << dwItemId;
	m_Snapshot.ar << nResistSMItemId;
	m_Snapshot.Unlock( theLineFile );
}
#endif // __S1201_NEW_SM_CODE

#endif // __SM_CODE_0729

#ifdef __J0204
void CUser::AddFlyffEvent( void )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_FLYFF_EVENT;
	g_eLocal.Serialize( m_Snapshot.ar );
	m_Snapshot.Unlock( theLineFile );
}
#endif	// __J0204


void CUser::AddGoldText( int nPlus )
{
	char szPlus[64];
	char szGold[64];

	sprintf( szPlus, "%d", nPlus );
	sprintf( szGold, "%d", GetGold() );
#ifdef __NPP_050308
	CString strPlus = GetNumberFormatEx( szPlus );
	CString strGold = GetNumberFormatEx( szGold );
#endif
	AddDefinedText( TID_GAME_REAPMONEY, "%s %s", strPlus, strGold );
}

void CUser::AddDefinedText( int dwText, LPCSTR lpszFormat, ... )
{
	if( IsDelete() )	return;

	TCHAR szBuffer[1024];

	va_list args;
	va_start( args, lpszFormat );
	int nBuf = _vsntprintf( szBuffer, sizeof(szBuffer)-1, lpszFormat, args );
	va_end( args );

	if( nBuf < 0 )
		return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DEFINEDTEXT;
	m_Snapshot.ar << dwText;
	m_Snapshot.ar.WriteString( szBuffer );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddDefinedText( int dwText )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DEFINEDTEXT1;
	m_Snapshot.ar << dwText;
	m_Snapshot.Unlock( theLineFile );	
}

#ifdef __GUILDQUEST0826
void CUser::AddSetGuildQuest( int nQuestId, int nState )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETGUILDQUEST;
	m_Snapshot.ar << nQuestId << nState;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddRemoveGuildQuest( int nQuestId )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_REMOVEGUILDQUEST;
	m_Snapshot.ar << nQuestId;
	m_Snapshot.Unlock( theLineFile );
}
#endif	// __GUILDQUEST0826
#ifdef __V050322_CACHEQUEST
void CUser::AddSetQuest( LPQUEST lpQuest )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETQUEST;
	m_Snapshot.ar.Write( lpQuest, sizeof( QUEST ) );//ar << nQuestIdx << nState;
	m_Snapshot.Unlock( theLineFile );
}
#else // __V050322_CACHEQUEST
//{{AFX
void CUser::AddSetQuest( int nQuestIdx, int nState )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETQUEST;
	m_Snapshot.ar << nQuestIdx << nState;
	m_Snapshot.Unlock( theLineFile );
}
void CUser::AddScriptRemoveQuest( int nQuestId )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SCRIPT_REMOVEQUEST;
	m_Snapshot.ar << nQuestId;
	m_Snapshot.Unlock( theLineFile );
}
//}}AFX
#endif // __V050322_CACHEQUEST
#ifdef __J0309
void CUser::AddQueryGetDestObj( OBJID idFrom )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_QUERYGETDESTOBJ;
	m_Snapshot.ar << idFrom;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddGetDestObj( OBJID objid, OBJID objidDest, FLOAT fRange )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_GETDESTOBJ;
	m_Snapshot.ar << objidDest;
#ifdef __XBOSS1
	m_Snapshot.ar << fRange;
#endif
	m_Snapshot.Unlock( theLineFile );
}
#endif	// __J0309

void CUser::AddQueryGetPos( OBJID idFrom )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_QUERYGETPOS;
	m_Snapshot.ar << idFrom;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddGetPos( OBJID objid, const D3DXVECTOR3 & vPos, float fAngle )
{
// locked
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_GETPOS;
	m_Snapshot.ar << vPos << fAngle;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddResurrectionMessage()
{
	// locked
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_RESURRECTION_MESSAGE;
	m_Snapshot.Unlock( theLineFile );
}

// ���������� ���δ�.  ���õ� ������ ��ǥ���� ������ Ŭ��� ������.
void CUser::AddCorrReq( CMover *pMover )
{
	// locked
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << pMover->GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CORRREQ;
	m_Snapshot.ar << pMover->GetPos();
	m_Snapshot.ar << pMover->m_idAttacker;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetFuel( int nFuel, DWORD tmAccFuel )
{
	if( IsDelete() )	return;
	
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETFUEL;
	m_Snapshot.ar << nFuel << tmAccFuel;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetState( LONG nStr, LONG nSta, LONG nDex, LONG nInt, LONG nLP, LONG nGP )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETSTATE;
	m_Snapshot.ar << nStr << nSta << nDex << nInt;
	m_Snapshot.ar << nLP << nGP;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddSetSkill( DWORD dwSkill, DWORD dwSkillLevel )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CMDSETSKILLLEVEL;
	m_Snapshot.ar << dwSkill << dwSkillLevel;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddMotionError( void )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_MOTION;
	m_Snapshot.ar << (DWORD)OBJMSG_NONE;
	m_Snapshot.Unlock( theLineFile );
}




// Ŭ���̾�Ʈ���� ������ ������.
void CUser::AddTag( short nTagCount, const TAG_ENTRY* tags )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_TAG;

	u_long uOffset	= m_Snapshot.ar.GetOffset();
	m_Snapshot.ar << (short)0;
	
	short nReal = 0;
	for( short i=0; i<nTagCount; ++i )
	{
		LPCTSTR lpszName = prj.GetPlayerString( tags[i].idFrom );
		if( lpszName )
		{
			TRACE("TAG:%s %d %s\n", lpszName, tags[i].dwDate, tags[i].szString);

			m_Snapshot.ar.WriteString( lpszName );				// �������Լ� 
			m_Snapshot.ar << tags[i].dwDate;					// ���� 
			m_Snapshot.ar.WriteString( tags[i].szString );		// ���� ���� 

			nReal++;
		}
	}
	GETBLOCK( m_Snapshot.ar, lpBlock, nBlockSize );
	*(UNALIGNED short*)( lpBlock + uOffset ) = nReal;

	m_Snapshot.Unlock( theLineFile );
}


// ������ų ������¸� Ŭ�� ����
void CUser::AddSetSkillState( CMover *pMover, DWORD dwSkill, DWORD dwLevel, DWORD dwTime )
{
	// locked
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << pMover->GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETSKILLSTATE;
	m_Snapshot.ar << dwSkill;
	m_Snapshot.ar << dwLevel;
	m_Snapshot.ar << dwTime;
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __SCRIPTFUNC0917
void CUser::AddPlayMusic( u_long idMusic )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_PLAYMUSIC;
	m_Snapshot.ar << idMusic;
	m_Snapshot.Unlock( theLineFile );
}
#endif	// __SCRIPTFUNC0917

void CUser::AddPlaySound( u_long idSound )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_PLAYSOUND;
	m_Snapshot.ar << (BYTE)0;
	m_Snapshot.ar << idSound;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddPlaySound2( const char* szSound )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_PLAYSOUND;
	m_Snapshot.ar << (BYTE)1;
	m_Snapshot.ar.WriteString( szSound );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddMoverFocus( CMover *pMover )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_MOVERFOCUS;
	m_Snapshot.ar << pMover->m_idPlayer;
	m_Snapshot.ar << pMover->GetGold();
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __S1005_PARTY_MAP
void CUser::AddPartyMapInfo( int nIndex, D3DXVECTOR3 vPos )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_PARTYMAPINFO;
	m_Snapshot.ar << nIndex;
	m_Snapshot.ar << vPos;
	m_Snapshot.Unlock( theLineFile );	
}
#endif // __S1005_PARTY_MAP

#ifdef __N_NAVIMARKING_050105
void CUser::AddSetNaviPoint( const NaviPoint & nv, OBJID objid, const char* Name )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << objid;
	m_Snapshot.ar << SNAPSHOTTYPE_SETNAVIPOINT;
	m_Snapshot.ar << nv.Pos;// << nv.On;
	m_Snapshot.ar.WriteString( Name );
	m_Snapshot.Unlock( theLineFile );
}
#endif	// __N_NAVIMARKING_050105

#ifdef __NPP_050308
void CUser::AddSetDuel( CMover* pMover )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_SETDUEL;
	m_Snapshot.ar << pMover->GetId() << pMover->m_nDuel << pMover->m_nDuelState << pMover->m_idDuelOther << pMover->m_idDuelParty;
	m_Snapshot.Unlock( theLineFile );
}
#endif	// __NPP_050308

void CUser::UpdatePlayerEnemy( BYTE byType, OBJID objid )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_UPDATE_PLAYER_ENEMY;
	m_Snapshot.ar << byType;
	m_Snapshot.ar << objid;
	m_Snapshot.Unlock( theLineFile );
}


void CUser::ScheduleDestory( DWORD dwDestoryTime  )
{
    // Preserve the old endpoint only for DB save and claim results.
    WorldSaveDetachedRouteV1::Route retired={m_expRetiredCache,m_expRetiredUser};
    const WorldSaveDetachedRouteV1::Route current={m_dpidCache,m_dpidUser};
    if(WorldSaveDetachedRouteV1::Remember(current,retired))
    {m_expRetiredCache=retired.cache;m_expRetiredUser=retired.user;}
	m_dpidCache		= DPID_UNKNOWN;		// �ٸ� �÷��̾�� �����Ǵ� ���� ������Ų��.
	m_dpidUser		= DPID_UNKNOWN;

	m_dwDestroyTime = dwDestoryTime ? dwDestoryTime : 1; // zero is reserved for unscheduled
}

#ifdef __J0601
void CUser::AddSnoop( const char* lpString )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << NULL_ID;
	m_Snapshot.ar << SNAPSHOTTYPE_SNOOP;
	m_Snapshot.ar.WriteString( lpString );
	m_Snapshot.Unlock( theLineFile );
}
#endif	// __J0601
/*----------------------------------------------------------------------------------------------------------------------------------------------------------------*/
CUserMng::CUserMng()
#ifdef __INFOCRITSECT_DEBUG__
: m_AddRemoveLock( "CUserMng::m_AddRemoveLock" )
#endif	// __INFOCRITSECT_DEBUG__
{
	m_mapCache.SetSize( MAX_CACHE_SERVER, MAX_CACHE_SERVER );
	int i = 0;
for( i = 0; i < MAX_CACHE_SERVER; i++ )
		m_mapUser[i].SetSize( 1024, 1024, 1024 );
	m_lCount	= 0;
}

CUserMng::~CUserMng()
{

}
 
BOOL CUserMng::AddCache( DPID dpidCache )
{
    CMclAutoLock lock(m_AddRemoveLock);
    if(!dpidCache || dpidCache==DPID_UNKNOWN || GetCache(dpidCache)!=INVALID_CACHE_SERVER)return FALSE;
    bool used[MAX_CACHE_SERVER]={};
    for(CMyBucket<UINT>* b=m_mapCache.GetFirstActive();b;b=b->pNext)
    {
        if(b->m_value>=MAX_CACHE_SERVER)return FALSE;
        used[b->m_value]=true;
    }
    for(UINT i=0;i<MAX_CACHE_SERVER;++i)
        if(!used[i] && m_mapUser[i].GetCount()==0)
        {m_mapCache.SetAt(dpidCache,i);return TRUE;}
    return FALSE;
}

BOOL CUserMng::RemoveCache( DPID dpidCache )
{
	UINT uIndex;

//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	if( ( uIndex = GetCache( dpidCache ) ) == INVALID_CACHE_SERVER )
	{
		m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return FALSE;
	}

	CMyBucket<CUser*>* pBucket	= m_mapUser[uIndex].GetFirstActive();
	while( pBucket )
	{
		DestroyPlayer( pBucket->m_value );
		pBucket		= pBucket->pNext;
	}
	m_lCount	-= m_mapUser[uIndex].GetCount();
	m_mapUser[uIndex].RemoveAll();
	m_mapCache.RemoveKey( dpidCache );

	m_AddRemoveLock.Leave( theLineFile );	// unlock1
	return TRUE;
}

UINT CUserMng::GetCache( DPID dpidCache )
{
	UINT uIndex;

	if( !m_mapCache.Lookup( dpidCache, uIndex ) )
		return INVALID_CACHE_SERVER;

	return uIndex;
}

CUser* CUserMng::AddUser( DPID dpidCache, DPID dpidUser )
{
	UINT uIndex;

//	CMclAutoLock	Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	if( ( uIndex = GetCache( dpidCache ) ) == INVALID_CACHE_SERVER )
	{
		m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return NULL;
	}

	CUser *pUser;
	if( m_mapUser[uIndex].Lookup( dpidUser, pUser ) )
	{
		m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return NULL;
	}

	pUser	= new CUser( dpidCache, dpidUser );

	m_mapUser[uIndex].SetAt( dpidUser, pUser );
	InterlockedIncrement( &m_lCount );

	m_AddRemoveLock.Leave( theLineFile );	// unlock1

	return pUser;
}

BOOL CUserMng::RemoveUser( DPID dpidCache, DPID dpidUser, BOOL bFromCache )
{
	UINT uIndex=INVALID_CACHE_SERVER;
	CUser* pUser=NULL;
	
	Lock( theLineFile );
	
	if( ( uIndex = GetCache( dpidCache ) ) != INVALID_CACHE_SERVER && m_mapUser[uIndex].Lookup( dpidUser, pUser ) )
	{
#ifdef __VOICE_CONTROL_V1
        VoiceSessionKey voiceKey={pUser->m_idPlayer,g_uKey,static_cast<uint64_t>(pUser->m_commandSession),pUser->m_commandRevision};
        g_voiceBindRegistry.RevokeIfMatches(voiceKey);
        if(pUser->m_voiceOptIn) g_voiceWorldControlWorker.Revoke(voiceKey);
        pUser->m_voiceOptIn=false;
#endif
#ifdef __NPP_050308
		m_mapUser[uIndex].RemoveKey( dpidUser );
		InterlockedDecrement( &m_lCount );
		Unlock( theLineFile );
		
		if( bFromCache )	// ĳ�������� ���� PACKETTYPE_LEAVE�� ���� ��쿡��  
		{			
			// ���������̸� ��� ����, �ݴ��� ���� ���Ό�� 
			if( pUser->m_pWorld == NULL )
				DestroyPlayer( pUser );
			else 
			{
				ASSERT( pUser->m_dwDestroyTime == 0 );
				if( pUser->IsRegionAttr(RA_SAFETY) )								// ��������?
					DestroyPlayer( pUser );												// ���� 
				else if( pUser->m_dwLeavePenatyTime == 0 )							// ���Ƽ �ð��� ���� �ȵǾ����� 
					pUser->ScheduleDestory( ::timeGetTime() + TIMEWAIT_CLOSE * 1000 );	//  ���Ό�� 
				else if( (LONG)(::timeGetTime() - pUser->m_dwLeavePenatyTime) > 0  )			// ���Ƽ �ð��� �ߵ������ 
					DestroyPlayer( pUser );												// ���� 
				else																// ���Ƽ �ð��� �ߵ��� ��������
					pUser->ScheduleDestory( pUser->m_dwLeavePenatyTime );				//  ���Ό�� 
			}
		}
		else				// _replace or ĳ������ �ٿ��� ���� ������ ���� 
			DestroyPlayer( pUser );
		
		return TRUE;
#else
		UNUSED_ALWAYS(bFromCache);
		
		m_mapUser[uIndex].RemoveKey( dpidUser );
		InterlockedDecrement( &m_lCount );
		Unlock( theLineFile );
		DestroyPlayer( pUser );
		return TRUE;
#endif
	}
	else
	{
		Unlock( theLineFile );
		Error( "CUserMng::RemoveUser uIndex:%d pUser:%x", uIndex, pUser );
		return FALSE;
	}
}
/*
BOOL CUserMng::AddUser2( CUser* pUser )
{
	UINT uIndex;
	pUser->m_Snapshot.Lock( theLineFile );
	pUser->m_Snapshot.SetSnapshot( pUser->m_dpidCache, pUser->m_dpidUser, pUser->GetId(), PACKETTYPE_SNAPSHOT );
	pUser->m_Snapshot.Unlock( theLineFile );

//	CMclAutoLock	Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	if( ( uIndex = GetCache( pUser->m_dpidCache ) ) == INVALID_CACHE_SERVER )
	{
		m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return FALSE;
	}

	if( m_mapUser[uIndex].Lookup( pUser->m_dpidUser, pUser ) )
	{
		m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return FALSE;
	}

	m_mapUser[uIndex].SetAt( pUser->m_dpidUser, pUser );
	InterlockedIncrement( &m_lCount );

	m_AddRemoveLock.Leave( theLineFile );	// unlock1

	return TRUE;
}

BOOL CUserMng::RemoveUser2( CUser* pUser )
{
	UINT uIndex;
	pUser->Flush();

//	CMclAutoLock	Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	if( ( uIndex = GetCache( pUser->m_dpidCache ) ) != INVALID_CACHE_SERVER && m_mapUser[uIndex].Lookup( pUser->m_dpidUser, pUser ) )
	{
		m_mapUser[uIndex].RemoveKey( pUser->m_dpidUser );
		InterlockedDecrement( &m_lCount );
		m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return TRUE;
	}
	m_AddRemoveLock.Leave( theLineFile );	// unlock1
	return FALSE;
}
*/
CUser* CUserMng::GetUser( DPID dpidCache, DPID dpidUser )
{
	UINT uIndex;
	CUser* pUser;
	
	if( ( uIndex = GetCache( dpidCache ) ) != INVALID_CACHE_SERVER && m_mapUser[uIndex].Lookup( dpidUser, pUser ) )
		return pUser;
	return NULL;
}

//CUser* CUserMng::GetUser( OBJID objid )
//{
//	return	prj.GetUser( objid );
//}

CUser* CUserMng::GetUserByPlayerID( u_long idPlayer )
{
	return (CUser*)prj.GetUserByID( idPlayer );
}

CUser* CUserMng::GetUserByPlayerName( const TCHAR* lpszPlayer )
{
	return NULL;
}

BOOL CUserMng::AddPlayer( CUser *pUser, DWORD dwWorldID )
{
	pUser->Open();	// Including set id
    BOOL added=g_WorldMng.AddObj(pUser,dwWorldID,FALSE);
    if (added) { pUser->SyncExpBoxObject(); pUser->SendCommandWorldReady(); }
    pUser->CompleteGMCommandMove(added);
    return added;
}

void CUserMng::WaitForExpSaveAcceptance()
{
    DWORD polls=0;
    for(;;)
    {
        size_t pending=0;
        {
            CMclAutoLock lock(m_AddRemoveLock);
            pending=m_expPendingDeletes.size();
            for(std::map<DWORD,CUser*>::iterator it=m_expPendingDeletes.begin();
                it!=m_expPendingDeletes.end();++it)
            {
                CUser* owner=it->second;
                if(polls%300==0)
                {
                    owner->Lock(theLineFile);
                    WriteLog("LOGOUT_PENDING_V1 owner=%u state=%u receipt=%u commit=%u final=%u dirty=%u pkClaim=%u pkDrop=%u revision=%I64u committed=%I64u",
                        it->first,(unsigned)owner->m_expStateReady,(unsigned)owner->m_expAwaitingReceipt,
                        (unsigned)owner->m_expAwaitingCommit,(unsigned)owner->m_expFinalAckPending,
                        (unsigned)owner->m_expDirty,(unsigned)g_dpDBClient.HasPkClaim180(it->first),
                        (unsigned)g_dpDBClient.HasPkReservation179(it->first),
                        owner->m_expRevision,owner->m_expCommittedRevision);
                    owner->Unlock(theLineFile);
                }
                g_dpDBClient.RetryPendingSave(owner);
            }
        }
        if(!pending) return;
        if(++polls%300==0)
            WriteLog("World shutdown: waiting for %u logout save completion(s)",(unsigned)pending);
        Sleep(100);
    }
}

CUser* CUserMng::FindSaveResultUser(DPID cache,DPID route,DWORD owner,ULONGLONG session)
{
    if(!owner || owner==NULL_ID || !session)return NULL;
    const auto matches=[&](CUser* user) {
        if(!user || user->IsDelete())return false;
        const WorldSaveDetachedRouteV1::Route current={user->m_dpidCache,user->m_dpidUser};
        const WorldSaveDetachedRouteV1::Route retired={user->m_expRetiredCache,user->m_expRetiredUser};
        const WorldSaveDetachedRouteV1::Route received={cache,route};
        return WorldSaveDetachedRouteV1::Matches(user->m_idPlayer,user->m_expSaveNonce,
            current,retired,owner,session,received);
    };
    CUser* active=GetUser(cache,route);
    if(matches(active))return active;
    std::map<DWORD,CUser*>::iterator pending=m_expPendingDeletes.find(owner);
    if(pending!=m_expPendingDeletes.end() && matches(pending->second))
        return pending->second;
#ifdef __NPP_050308
    CUser* departing=GetUserByPlayerID(owner);
    if(matches(departing) && departing->m_dwDestroyTime)return departing;
#endif
    return NULL;
}

BOOL CUserMng::HandleExpSaveReceipt(DPID dpidCache,DPID dpidUser,DWORD owner,
    ULONGLONG revision,ULONGLONG expAfter,ULONGLONG sessionId,BOOL accepted,const BYTE saveId[16])
{
    CMclAutoLock managerLock(m_AddRemoveLock);
    if(!sessionId)return FALSE;
    CUser* user=FindSaveResultUser(dpidCache,dpidUser,owner,sessionId);
    if(!user)return FALSE;
    user->Lock(theLineFile);
    if((!user->m_expAwaitingReceipt&&!user->m_expAwaitingCommit) ||
       user->m_expPendingRevision!=revision || user->m_expPendingAfter!=expAfter ||
       !saveId || memcmp(user->m_expSaveId,saveId,16))
    {user->Unlock(theLineFile);return FALSE;}
    if(accepted && user->m_expAwaitingReceipt)
    {
        // Preserve the native durable-admission baseline for gameplay.
        // Retain the exact packet and UUID; no new ordinary save or logout
        // retirement until the matching terminal SQL result.
        user->m_expAwaitingReceipt=FALSE;user->m_expAwaitingCommit=TRUE;
        user->m_expRevision=revision+1;user->m_expBaseline=expAfter;
    }
    user->m_expRetryTick=GetTickCount()+(accepted?2000:1000);
    user->Unlock(theLineFile);
    return TRUE;
}

static bool CanRetireDelivery(CUser* user)
{
    return user->m_expStateReady&&!user->m_expStaleDiscard&&
        SaveDeliveryV1::CanRetire(true,user->m_expPendingIsLogout!=FALSE,
        user->m_expFinalAckPending!=FALSE,user->m_expAwaitingReceipt||user->m_expAwaitingCommit,
        user->m_expDirty!=FALSE,user->m_expPendingClaim.active,
        user->m_expDeath.awaitingLoss||user->m_expDeath.resolved,
        g_dpDBClient.HasPkReservation179(user->m_idPlayer)||g_dpDBClient.HasPkClaim180(user->m_idPlayer),
        user->m_expCommitIds.size(),user->m_expRevision,user->m_expCommittedRevision);
}

void CUserMng::TryRetireCommittedLogout(CUser* user,DPID cache,DPID route)
{
    if(!user)return;
    CMclAutoLock managerLock(m_AddRemoveLock);
    auto pending=m_expPendingDeletes.find(user->m_idPlayer);
    if(pending==m_expPendingDeletes.end()||pending->second!=user)return;
    user->Lock(theLineFile);
    if(CanRetireDelivery(user))
    {
        user->m_expRetryTick=GetTickCount()+2000;
        g_dpDBClient.SendSaveDeliveryRelease(cache,route,user->m_idPlayer,user->m_expSaveNonce,
            user->m_expPendingRevision,user->m_expPendingAfter,user->m_expSaveId,1);
    }
    user->Unlock(theLineFile);
}

void CUserMng::ConfirmCommittedLogout(DPID cache,DPID route,DWORD owner,ULONGLONG session,
    ULONGLONG revision,ULONGLONG after,const BYTE* saveId)
{
    CMclAutoLock managerLock(m_AddRemoveLock);
    CUser* user=FindSaveResultUser(cache,route,owner,session);
    auto pending=m_expPendingDeletes.find(owner);
    if(!user||pending==m_expPendingDeletes.end()||pending->second!=user)return;
    user->Lock(theLineFile);
    if(!CanRetireDelivery(user)||user->m_expPendingRevision!=revision||user->m_expPendingAfter!=after||
       !saveId||memcmp(user->m_expSaveId,saveId,16))
    {user->Unlock(theLineFile);return;}
    user->m_expFinalAckPending=FALSE;
    user->m_expPendingPacket.clear();memset(user->m_expSaveId,0,16);
    user->Unlock(theLineFile);
    m_expPendingDeletes.erase(pending);
    CWorld* world=user->GetWorld();
    if(world && !world->DoNotAdd(user))user->Delete();
    else SAFE_DELETE(user);
}

void CUserMng::DestroyPlayer( CUser* pUser )
{
	if( !pUser )
	{
		WriteLog( "%s%d", __FILE__, __LINE__ );
		return;
	}

	CWorld* pWorld = pUser->GetWorld();
    { CMclAutoLock pendingLock(m_AddRemoveLock); if(pWorld && m_expPendingDeletes.count(pUser->m_idPlayer)) return; }
	if( !pWorld ) 	
	{
        if(pUser->m_expJoinOwner && pUser->m_expSaveNonce)
            g_dpDBClient.SendSaveDeliveryRelease(pUser->m_dpidCache,pUser->m_dpidUser,
                pUser->m_expJoinOwner,pUser->m_expSaveNonce,0,0,NULL,0);
		SAFE_DELETE( pUser );   // ??raiders
		return;
	}

	D3DXVECTOR3 vPos;
	DWORD		dwWorldId;

	if( pUser->IsDie() && !pUser->m_expStaleDiscard ) 	
	{
	#ifdef __BUGFIX_REVIVAL0407
		float fRate		= pUser->SubDieDecExp( FALSE );
		pUser->SetHitPoint( (int)(pUser->GetMaxHitPoint() * fRate) );	// hp ȸ��
		int nVal	= (int)(pUser->GetMaxManaPoint() * fRate);			// mp ȸ��
		if( pUser->GetManaPoint() < nVal )
			pUser->SetManaPoint( nVal );
		nVal	= (int)(pUser->GetMaxFatiguePoint() * fRate);			// fp ȸ��
		if( pUser->GetFatiguePoint() < nVal )
			pUser->SetFatiguePoint( nVal );
	#else	// __BUGFIX_REVIVAL0407
		pUser->SubDieDecExp( FALSE );	// do not transfer
	#endif	// __BUGFIX_REVIVAL0407
		

		PRegionElem pRgnElem	= NULL;
#ifdef __NPP_050308
		if( pUser->IsChaotic() )
			pRgnElem	= g_WorldMng.GetNearRevivalPosChao( pWorld->GetID(), pUser->GetPos() );
		else
#endif // __NPP_050308
		{
			if( pWorld->GetID() != pWorld->m_dwIdWorldRevival && pWorld->m_dwIdWorldRevival != 0 )
				pRgnElem	= g_WorldMng.GetRevivalPos( pWorld->m_dwIdWorldRevival, pWorld->m_szKeyRevival );
			
			if( NULL == pRgnElem )
				pRgnElem	= g_WorldMng.GetNearRevivalPos( pWorld->GetID(), pUser->GetPos() );
		}
		if( pRgnElem )
		{
			dwWorldId	= pRgnElem->m_dwWorldId;
			vPos	= pRgnElem->m_vPos;
		}
		else
		{
			dwWorldId	= pWorld->GetID();
			vPos	= pUser->GetPos();
		}
	}
	else 
	{
		dwWorldId	= pWorld->GetID();
		vPos	= pUser->GetPos();
	#ifdef __X0906
		if( pUser->IsFly() )	// �������̾����� ��ž��Ŵ.
			pUser->SendActMsg( OBJMSG_STOP );
	#endif

	#ifdef __NPP_050308
		pUser->RemoveAllEnemies();
	#endif
	}
	
#ifdef __S0920_CHATTING
	CChatting* pChatting = g_ChattingMng.GetChttingRoom( pUser->m_idChatting );
	if( pChatting )
	{
		CUser * pUserBuf;
		int i = 0;
for( i = 0 ; i < pChatting->GetChattingMember() ; ++i )
		{
			pUserBuf = (CUser*)prj.GetUserByID( pChatting->m_idMember[i] );
			if( pUserBuf )
			{
				// ä�ÿ��� ����
				pUserBuf->AddRemoveChatting( pUser->m_idPlayer );
			}
		}
		pChatting->RemoveChattingMember( pUser->m_idPlayer );
		pUser->m_idChatting = 0;
	}
#endif // __S0920_CHATTING
	
    if(pUser->m_expStaleDiscard)
    {
        // SQL is authoritative after a stale commit. No death EXP, logout
        // snapshot, dirty save, or pending-delete receipt may originate here.
        WriteLog("SAVE_DELIVERY_STALE_REJOIN_HELD owner=%u",pUser->m_idPlayer);
        WriteLog("DiscardStale172: player %u; old World snapshot retired without save",pUser->m_idPlayer);
        if(pWorld && !pWorld->DoNotAdd(pUser)) pUser->Delete();
        else SAFE_DELETE(pUser);
        return;
    }
    // Register before the save can produce a receipt.
    {
        CMclAutoLock pendingLock(m_AddRemoveLock);
        if(m_expPendingDeletes.count(pUser->m_idPlayer))return;
        m_expPendingDeletes[pUser->m_idPlayer]=pUser;
        pUser->m_expLogoutPending=TRUE;
        pUser->CancelExpBoxCollection();
        g_dpDBClient.SavePlayer(pUser,dwWorldId,vPos,TRUE);
        g_dpDBClient.SendLogConnect(pUser);
        if(!pUser->m_expStateReady)
            WriteLog("DestroyPlayer: no EXP revision for player %u; deletion deferred",pUser->m_idPlayer);
    }
    return;
}

void CUserMng::Notify( void )
{
	CUser* pUser;
	CMyBucket<UINT>* pCacheBucket;
	CMyBucket<CUser*>* pUserBucket;
	DWORD dwCurrent = ::timeGetTime();

//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	pCacheBucket	= m_mapCache.GetFirstActive();
	while( pCacheBucket )
	{
		pUserBucket		= m_mapUser[pCacheBucket->m_value].GetFirstActive();
		
		int __loop =  0;		// __VERIFY_LOOP041010
		while( pUserBucket )
		{
			if( __loop++ == 2000 ) { Error("CUserMng::Notify"); }	// __VERIFY_LOOP041010

			pUser	= pUserBucket->m_value;
			pUser->Notify();
			pUserBucket		= pUserBucket->pNext;
		}
		pCacheBucket	= pCacheBucket->pNext;
	}

	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}


#ifdef __SCHOOL0701
void CUserMng::ModifyMode( DWORD dwMode )
{
	CUser* pUser;
	CMyBucket<UINT>* pCacheBucket;
	CMyBucket<CUser*>* pUserBucket;

//	m_AddRemoveLock.Enter( theLineFile );	// lock1

	pCacheBucket	= m_mapCache.GetFirstActive();
	while( pCacheBucket )
	{
		pUserBucket		= m_mapUser[pCacheBucket->m_value].GetFirstActive();
		while( pUserBucket )
		{
			pUser	= pUserBucket->m_value;
			if( pUser->m_dwAuthorization < AUTH_GAMEMASTER )
			{
				pUser->SetMode( dwMode );
				AddModifyMode( pUser );
			}
			pUserBucket		= pUserBucket->pNext;
		}
		pCacheBucket	= pCacheBucket->pNext;
	}

//	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}
#endif	// __SCHOOL0701

void CUserMng::SavePlayerSeparately( void )
{
	CUser* pUser;
	CWorld* pWorld;
	CMyBucket<UINT>* pCacheBucket;
	CMyBucket<CUser*>* pUserBucket;

//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	pCacheBucket	= m_mapCache.GetFirstActive();
	while( pCacheBucket )
	{
		pUserBucket		= m_mapUser[pCacheBucket->m_value].GetFirstActive();
		while( pUserBucket )
		{
			pUser	= pUserBucket->m_value;
            g_dpDBClient.RetryPendingSave(pUser);
			if( ( pWorld = pUser->GetWorld() ) )
			{
#ifdef __SM_CODE_0729
				pUser->SubSMMode();
#endif // __SM_CODE_0729
				if( --pUser->m_dwTimeout4Save == 0 )
				{
//					TRACE( "SEPARATELY\n" );
					g_dpDBClient.SavePlayer( pUser, pWorld->GetID(), pUser->GetPos() );
				}
			}
			pUserBucket		= pUserBucket->pNext;
		}
		pCacheBucket	= pCacheBucket->pNext;
	}
	
    for(std::map<DWORD,CUser*>::iterator it=m_expPendingDeletes.begin();it!=m_expPendingDeletes.end();++it)
        g_dpDBClient.RetryPendingSave(it->second);
    m_AddRemoveLock.Leave(theLineFile);
}

#ifdef __S0420
void CUserMng::AddEventMessage( CCtrl* pCtrl, const TCHAR* szChat, int nFlag, DWORD dwItemId )
{
	CAr ar;
	
	ar << GETID( pCtrl ) << SNAPSHOTTYPE_EVENTMESSAGE;
	ar.WriteString( szChat );
	ar << nFlag;
	ar << dwItemId;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pCtrl )
	if( USERPTR->IsOrigin() )
		USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pCtrl )
}
#endif // __S0420

void	CUserMng::AddDlgEmoticon( CCtrl* pCtrl, int nIdx )
{
#ifdef __VDIALOGMSGTEXTURE
	CHAR szString[32] = "!";
	CHAR szNum[32];
	//strcpy( szString, "!
	itoa( nIdx, szNum, 10 );
	strcat( szString, szNum );
	AddChat( pCtrl, szString );
#endif
}
void CUserMng::AddChat( CCtrl* pCtrl, const TCHAR* szChat )
{
	CAr ar;

	ar << GETID( pCtrl ) << SNAPSHOTTYPE_CHAT;
	ar.WriteString( szChat );
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pCtrl )
		if( USERPTR->IsOrigin() )
		{
			USERPTR->AddBlock( lpBuf, nBufSize );
#ifdef __J0601
			if( USERPTR->m_idSnoop > 0 && pCtrl->GetType() == OT_MOVER && ( (CMover*)pCtrl )->IsPlayer() )
				g_DPCoreClient.SendChat( ( (CMover*)pCtrl )->m_idPlayer, USERPTR->m_idPlayer, szChat );
#endif	// __J0601
		}
	NEXT_VISIBILITYRANGE( pCtrl )
}

void CUserMng::AddActMsg( CMover* pMover, DWORD dwMsg, int nParam1, int nParam2, BOOL f )
{
	CAr ar;

	ar << GETID( pMover ) << SNAPSHOTTYPE_ACTMSG;
	ar << dwMsg << nParam1 << nParam2;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( ( f || USERPTR != pMover ) && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddShipActMsg( CMover* pMover, CShip *pShip, DWORD dwMsg, int nParam1, int nParam2 )
{
	CAr ar;
	
	ar << GETID( pMover ) << SNAPSHOTTYPE_SHIP_ACTMSG;
	ar << dwMsg << nParam1 << nParam2 << pShip->GetId();
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

#ifdef __J0324
void CUserMng::AddMotion( CMover* pMover, DWORD dwMsg )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOTION;
	ar << dwMsg;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}
#endif	// __J0324

void CUserMng::AddRemoveAllSkillInfluence( CMover* pMover )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_REMOVEALLSKILLINFULENCE;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
		NEXT_VISIBILITYRANGE( pMover )
}


void CUserMng::AddDamage( CMover* pMover, OBJID objidAttacker, DWORD dwHit, DWORD dwAtkFlags )
{
#ifdef __XUZHU
	if( dwAtkFlags & AF_FLYING )
	{
		int a=0;
	}
#endif
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_DAMAGE;
	ar << objidAttacker << dwHit;
	ar << dwAtkFlags;
//#ifdef __XUZHU
	if( dwAtkFlags & AF_FLYING )
	{
		ar << pMover->GetPos();
		ar << pMover->GetAngle();
	}
//#endif


	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddDisguise( CMover* pMover, DWORD dwMoverIdx )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_DISGUISE << dwMoverIdx;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}
void CUserMng::AddNoDisguise( CMover* pMover )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_NODISGUISE;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}
void CUserMng::AddMoverDeath( CMover* pMover, CMover* pAttacker, DWORD dwMsg )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERDEATH;
	ar << GETID( pAttacker ) << dwMsg;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

#ifdef __OPTIMIZETHAI0805
void CUserMng::AddUseSkill( CMover* pMover, DWORD dwSkill, DWORD dwLevel, OBJID objid, int nUseType, int nCastingTime )
#else	// __OPTIMIZETHAI0805
void CUserMng::AddUseSkill( CMover* pMover, WORD wType, WORD wIdx, OBJID objid, int nUseType, int nCastingTime )
#endif	// __OPTIMIZETHAI0805
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_USESKILL;
#ifdef __OPTIMIZETHAI0805
	ar << dwSkill << dwLevel;
#else	// __OPTIMIZETHAI0805
	ar << wType << wIdx;
#endif	// __OPTIMIZETHAI0805
	ar << objid << nUseType << nCastingTime;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( /*USERPTR != pMover &&*/ USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddElementChangedV1(CMover* pMover,int part,DWORD item,int option)
{
    CAr ar;ar<<GETID(pMover)<<SNAPSHOTTYPE_ELEMENT_CHANGE_V1<<part<<item<<option;
    GETBLOCK(ar,lpBuf,nBufSize);
    FOR_VISIBILITYRANGE(pMover)
        if(USERPTR->IsOrigin())USERPTR->AddBlock(lpBuf,nBufSize);
    NEXT_VISIBILITYRANGE(pMover)
}

void CUserMng::AddDoEquip( CMover* pMover, int nPart, BYTE nId, DWORD dwItemId, int nOption, BYTE fEquip )
{
	CAr ar;
	DWORD	idGuild = 0;

	ar << GETID( pMover ) << SNAPSHOTTYPE_DOEQUIP;
#ifdef __NEWGUILD
	ar  << nId << dwItemId << nOption << idGuild << fEquip;
#else
	ar  << nId << dwItemId << nOption << fEquip;
#endif
#ifdef __XDUALEQUIP
	ar << nPart;
#endif

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddDoEquip( CMover* pMover, int nPart, CItemElem *pItemElem, BYTE fEquip )
{
	AddDoEquip( pMover, nPart, (BYTE)pItemElem->m_dwObjId, pItemElem->m_dwItemId, pItemElem->GetAttrOption(), fEquip );
}


void CUserMng::AddVendor( CMover* pVendor )
{
	CAr ar;
	ar << GETID( pVendor ) << SNAPSHOTTYPE_VENDOR;

	int i = 0;
for( i = 0; i < MAX_VENDOR_INVENTORY_TAB; i++ )
		pVendor->m_ShopInventory[i]->Serialize( ar );

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pVendor )
		if( USERPTR->IsOrigin() && USERPTR->m_pVendor == pVendor )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pVendor )
}

#ifdef __ITEMNUM1025
void CUserMng::AddUpdateVendor( CMover* pVendor, CHAR cTab, BYTE nId, short nNum )
#else	// __ITEMNUM1025
void CUserMng::AddUpdateVendor( CMover* pVendor, CHAR cTab, BYTE nId, BYTE nNum )
#endif	// __ITEMNUM1025
{
	CAr ar;
	ar << GETID( pVendor ) << SNAPSHOTTYPE_UPDATE_VENDOR;

	ar << cTab << nId << nNum;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pVendor )
		if( USERPTR->IsOrigin() && USERPTR->m_pVendor == pVendor )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pVendor )
}

void CUserMng::AddSetDestParam( CMover* pMover, int nDstParameter, int nAdjParameterValue, int nChgParameterValue )
{
	CAr ar;

	ar << GETID( pMover );
	ar << SNAPSHOTTYPE_SETDESTPARAM;

	ar << nDstParameter << nAdjParameterValue << nChgParameterValue;

	GETBLOCK( ar, lpBuf, nBufSize );

    bool ownerNotified=false;
    FOR_VISIBILITYRANGE(pMover)
        if(USERPTR->IsOrigin()){
            if(USERPTR==pMover){
                if(ownerNotified){pBucket=pBucket->pNext;continue;}
                ownerNotified=true;
            }
            USERPTR->AddBlock(lpBuf,nBufSize);
        }
    NEXT_VISIBILITYRANGE(pMover)
    if(!ownerNotified&&IsValidObj(pMover)&&pMover->IsPlayer()&&((CUser*)pMover)->IsOrigin())
        ((CUser*)pMover)->AddBlock(lpBuf,nBufSize);
}

void CUserMng::AddResetDestParam( CMover* pMover, int nDstParameter, int nAdjParameterValue )
{
	CAr ar;

	ar << GETID( pMover );
	ar << SNAPSHOTTYPE_RESETDESTPARAM;

	ar << nDstParameter << nAdjParameterValue;

	GETBLOCK( ar, lpBuf, nBufSize );

    bool ownerNotified=false;
    FOR_VISIBILITYRANGE(pMover)
        if(USERPTR->IsOrigin()){
            if(USERPTR==pMover){
                if(ownerNotified){pBucket=pBucket->pNext;continue;}
                ownerNotified=true;
            }
            USERPTR->AddBlock(lpBuf,nBufSize);
        }
    NEXT_VISIBILITYRANGE(pMover)
    if(!ownerNotified&&IsValidObj(pMover)&&pMover->IsPlayer()&&((CUser*)pMover)->IsOrigin())
        ((CUser*)pMover)->AddBlock(lpBuf,nBufSize);
}

void CUserMng::AddSetPointParam( CMover* pMover, int nDstParameter, int nValue )
{
	CAr ar;

	ar << GETID( pMover );
	ar << SNAPSHOTTYPE_SETPOINTPARAM;

	ar << nDstParameter << nValue;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddSetPos( CCtrl* pCtrl, D3DXVECTOR3 & vPos )
{
	// Server-authorized position (summon, teleport, Blink, revival, corrections): new anti-cheat baseline.
	if( pCtrl && pCtrl->GetType() == OT_MOVER && ( (CMover*)pCtrl )->IsPlayer() )
		AntiCheat_OnServerMove( (CUser*)pCtrl, vPos );
	CAr ar;

	ar << GETID( pCtrl ) << SNAPSHOTTYPE_SETPOS;
	ar << vPos;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pCtrl )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pCtrl )
}


void CUserMng::AddSetLevel( CMover* pMover, WORD wLevel )
{
	CAr ar;

	ar << GETID( pMover ) << SNAPSHOTTYPE_SETLEVEL;
	ar << wLevel;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddSetFlightLevel( CMover* pMover, int nFlightLv )
{
	CAr ar;
	
	ar << GETID( pMover ) << SNAPSHOTTYPE_SETFLIGHTLEVEL;
	ar << (WORD)nFlightLv;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}


void CUserMng::AddSetSkillLevel( CMover* pMover, DWORD dwSkill, DWORD dwLevel )
{
	CAr ar;

	ar << GETID( pMover ) << SNAPSHOTTYPE_SETSKILLLEVEL;
	ar << dwSkill << dwLevel;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

#ifdef __J0520
void CUserMng::AddSetDestPos( CMover* pMover, const VECTOR & v1 )
{
	CAr ar;

	ar << GETID( pMover ) << SNAPSHOTTYPE_DESTPOS;
	ar.Write( &v1, sizeof(VECTOR) );

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}
#endif	// __J0520

void CUserMng::AddSetDestPos( CMover* pMover, CONST D3DXVECTOR3 & vPos, BYTE fForward )
{
	CAr ar;

	ar << GETID( pMover ) << SNAPSHOTTYPE_DESTPOS;
#ifdef __J0520
	VECTOR v1;
	v1.x	= vPos.x * 100;
	v1.y	= vPos.y * 100;
	v1.z	= vPos.z * 100;
	v1.r	= fForward;
	ar.Write( &v1, sizeof(VECTOR) );
#else	// __J0520
	ar << vPos << fForward;
#endif	// __J0520

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddSetMovePattern( CMover* pMover, int nPattern, const D3DXVECTOR3 &vPos, FLOAT fAngle, FLOAT fAngleX )
{
	CAr ar;
	
	ar << GETID( pMover ) << SNAPSHOTTYPE_SETMOVEPATTERN;
	ar << nPattern << vPos << fAngle << fAngleX;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddSetDestAngle( CMover* pMover, float fAngle, BYTE fLeft )
{
	CAr ar;

	ar << GETID( pMover ) << SNAPSHOTTYPE_DESTANGLE;
	ar << fAngle << fLeft;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddMovingActMsg( CMover* pMover, CONST D3DXVECTOR3 & vPos, float fAngle, BYTE fMoving, BYTE fForward,
															DWORD dwMsg, int nParam1, int nParam2 )
{
	CAr ar;

	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVINGACTMSG;
	ar << vPos << fAngle << fMoving << fForward << dwMsg << nParam1 << nParam2;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddMoverSetDestObj( CMover* pMover, OBJID objid, float fRange )
{
	CAr ar;

	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERSETDESTOBJ;
	ar << objid << fRange;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddMeleeAttack( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3 )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MELEE_ATTACK;
	ar << dwAtkMsg << objid << nParam2 << nParam3;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddMeleeAttack2( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3 )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MELEE_ATTACK2;
	ar << dwAtkMsg << objid << nParam2 << nParam3;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
		NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddMagicAttack( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3, int nMagicPower, int idSfxHit )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MAGIC_ATTACK;
	ar << dwAtkMsg << objid << nParam2 << nParam3 << nMagicPower << idSfxHit;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddRangeAttack( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3, int idSfxHit )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_RANGE_ATTACK;
	ar << dwAtkMsg << objid << nParam2 << nParam3 << idSfxHit;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddAttackSP( CMover* pMover, DWORD dwAtkMsg, OBJID objid, int nParam2, int nParam3 )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_SP_ATTACK;
	ar << dwAtkMsg << objid << nParam2 << nParam3 ;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
		NEXT_VISIBILITYRANGE( pMover )
}

#ifdef __J0520
void CUserMng::AddMoverMoved( CMover* pMover, VECTOR & v1, VECTOR & v2, float f,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount )
#else	// __J0520
void CUserMng::AddMoverMoved( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount )
#endif	// __J0520
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERMOVED;
#ifdef __J0520
	ar.Write( &v1, sizeof(VECTOR) );
	ar.Write( &v2, sizeof(VECTOR) );
	short nf	= (short)f;
	ar << nf;
	ar << dwState << dwStateFlag << (short)dwMotion << (short)nMotionEx;
#else	// __J0520
	ar << v << vd << f;
	ar << dwState << dwStateFlag << dwMotion << nMotionEx;
#endif	// __J0520
	ar << nLoop << dwMotionOption << nTickCount;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

#ifdef __J0520
void CUserMng::AddMoverBehavior( CMover* pMover, VECTOR & v1, VECTOR & v2, float f,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount )
#else	// __J0520
void CUserMng::AddMoverBehavior( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount )
#endif	// __J0520
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERBEHAVIOR;
#ifdef __J0520
	ar.Write( &v1, sizeof(VECTOR) );
	ar.Write( &v2, sizeof(VECTOR) );
	short nf	= (short)f;
	ar << nf;
	ar << dwState << dwStateFlag << (short)dwMotion << (short)nMotionEx;
#else	// __J0520
	ar << v << vd << f;
	ar << dwState << dwStateFlag << dwMotion << nMotionEx;
#endif	// __J0520
	ar << nLoop << dwMotionOption << nTickCount;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

#ifdef __J0520
void CUserMng::AddMoverMoved2( CMover* pMover, VECTOR & v1, VECTOR & v2, FVPACK & fvp,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount, BYTE nFrame )
#else	// __J0520
void CUserMng::AddMoverMoved2( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
		float fAngleX, float fAccPower, float fTurnAngle,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount, BYTE nFrame )
#endif	// __J0520
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERMOVED2;
#ifdef __J0520
	ar.Write( &v1, sizeof(VECTOR) );
	ar.Write( &v2, sizeof(VECTOR) );
	ar.Write( &fvp, sizeof(FVPACK) );
	ar << dwState << dwStateFlag << (short)dwMotion << (short)nMotionEx;
#else	// __J0520
	ar << v << vd << f << fAngleX << fAccPower << fTurnAngle;
	ar << dwState << dwStateFlag << dwMotion << nMotionEx;
#endif	// __J0520
	ar << nLoop << dwMotionOption << nTickCount;
	ar << nFrame;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddMoverBehavior2( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
		float fAngleX, float fAccPower, float fTurnAngle,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount, BOOL fTransferToMe )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERBEHAVIOR2;
	ar << v << vd << f << fAngleX << fAccPower << fTurnAngle;
	ar << dwState << dwStateFlag << dwMotion << nMotionEx;
	ar << nLoop << dwMotionOption << nTickCount;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( ( fTransferToMe || USERPTR != pMover ) && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

#ifdef __J0518
#ifdef __J0520
void CUserMng::AddMoverAngle( CMover* pMover, VECTOR & v1, VECTOR & v2, FVPACK & fvp, __int64 nTickCount )
#else	// __J0520
void CUserMng::AddMoverAngle( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 & vd,
										float f, float fAngleX, float fAccPower, float fTurnAngle, __int64 nTickCount )
#endif	// __J0520
#else	// __J0518
void CUserMng::AddMoverAngle( CMover* pMover, float f, float fAngleX )
#endif	// __J0518
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERANGLE;
#ifdef __J0518
#ifdef __J0520
	ar.Write( &v1, sizeof(VECTOR) );
	ar.Write( &v2, sizeof(VECTOR) );
	ar.Write( &fvp, sizeof(FVPACK) );
	ar << nTickCount;
#else	// __J0520
	ar << v << vd << f << fAngleX << fAccPower << fTurnAngle << nTickCount;
#endif	// __J0520
#else	// __J0518
	ar << f << fAngleX;
#endif	// __J0518
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( (USERPTR != pMover) && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}


#ifdef __J0703


#	ifdef __J0520
void CUserMng::AddMoverCorr( CMover* pMover, VECTOR & v1, VECTOR &v2, float f,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount )
{
	if( pMover )
	{
		if( (pMover->m_pActMover->GetState() & OBJSTA_DMG_FLY) )
		{
			return;
		}
	}
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERCORR;
	ar.Write( &v1, sizeof(VECTOR) );
	ar.Write( &v2, sizeof(VECTOR) );
	short nf	= (short)f;
	ar << nf;
	ar << dwState << dwStateFlag << (short)dwMotion << (short)nMotionEx;
	ar << nLoop << dwMotionOption << nTickCount;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

#endif	// __J0520

void CUserMng::AddMoverCorr( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount )
{
	if( pMover )
	{
		if( (pMover->m_pActMover->GetState() & OBJSTA_DMG_FLY) )
		{
			return;
		}
	}
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERCORR;
#ifdef __J0520
	VECTOR v1, v2;
	v1.x	= v.x * 100;	v1.y	= v.y * 100;	v1.z	= v.z * 100;
	v2.x	= vd.x * 100;	v2.y	= vd.y * 100;	v2.z	= vd.z * 100;
	ar.Write( &v1, sizeof(VECTOR) );	// 8
	ar.Write( &v2, sizeof(VECTOR) );	// 8
	short nf	= (short)f;
	ar << nf;	// 2
	ar << dwState << dwStateFlag << (short)dwMotion << (short)nMotionEx;
#else	// __J0520
	ar << v << vd << f;
	ar << dwState << dwStateFlag << dwMotion << nMotionEx;
#endif	// __J0520
	ar << nLoop << dwMotionOption << nTickCount;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

#ifdef __J0520
void CUserMng::AddMoverCorr2( CMover* pMover, VECTOR & v1, VECTOR & v2, FVPACK & fvp,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERCORR2;
	ar.Write( &v1, sizeof(VECTOR) );
	ar.Write( &v2, sizeof(VECTOR) );
	ar.Write( &fvp, sizeof(FVPACK) );
	ar << dwState << dwStateFlag << (short)dwMotion << (short)nMotionEx;
	ar << nLoop << dwMotionOption << nTickCount;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}
#endif	// __J0520

void CUserMng::AddMoverCorr2( CMover* pMover, D3DXVECTOR3 & v, D3DXVECTOR3 &vd, float f,
		float fAngleX, float fAccPower, float fTurnAngle,
		DWORD dwState, DWORD dwStateFlag, DWORD dwMotion, int nMotionEx,
		int nLoop, DWORD dwMotionOption, __int64 nTickCount )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_MOVERCORR2;
#ifdef __J0520
	VECTOR v1, v2;
	FVPACK fvp;
	v1.x	= v.x * 100;	v1.y	= v.y * 100;	v1.z	= v.z * 100;
	v2.x	= vd.x * 100;	v2.y	= vd.y * 100;	v2.z	= vd.z * 100;
	fvp.f	= f;	fvp.fAngleX		= fAngleX;	fvp.fAccPower	= fAccPower * 100;	fvp.fTurnAngle	= fTurnAngle * 1000000;
	ar.Write( &v1, sizeof(VECTOR) );	// 8
	ar.Write( &v2, sizeof(VECTOR) );	// 8
	ar.Write( &fvp, sizeof(FVPACK) );	// 8
	ar << dwState << dwStateFlag << (short)dwMotion << (short)nMotionEx;
#else	// __J0520
	ar << v << vd << f << fAngleX << fAccPower << fTurnAngle;
	ar << dwState << dwStateFlag << dwMotion << nMotionEx;
#endif	// __J0520
	ar << nLoop << dwMotionOption << nTickCount;
	
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}
#endif	// __J0703

// x, y, z ; ������ǥ�� ������Ʈ ����.
void CUserMng::AddCreateSfxObj( CCtrl* pCtrl, DWORD dwSfxObj, float x, float y, float z )
{
	CAr ar;
	ar << GETID( pCtrl ) << SNAPSHOTTYPE_CREATESFXOBJ;

	ar << dwSfxObj << x << y << z;

	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pCtrl )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pCtrl )
}

void	CUserMng::AddCreateSfxAllow( CMover *pMover, DWORD dwSfxObjArrow, DWORD dwSfxObjHit, D3DXVECTOR3 vPosDest, int idTarget )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_CREATESFXALLOW;
	ar << dwSfxObjArrow << dwSfxObjHit << vPosDest.x << vPosDest.y << vPosDest.z << idTarget;
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
		NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddNearSetChangeJob( CMover* pMover, int nJob, LPSKILL lpSkill )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_SET_NEAR_JOB_SKILL;
	ar << nJob;
	ar.Write( (void*)&pMover->m_aJobSkill[MAX_JOB_SKILL], sizeof(SKILL) *  ( MAX_EXPERT_SKILL ) );

	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR != pMover && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddModifyMode( CUser* pUser )
{
	CAr ar;
	ar << GETID( pUser ) << SNAPSHOTTYPE_MODIFYMODE;
	ar << pUser->m_dwMode;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pUser )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}

#ifdef __S0504_FLY
void CUserMng::AddStateMode( CUser* pUser, BYTE nFlag )
{
	CAr ar;
	ar << GETID( pUser ) << SNAPSHOTTYPE_STATEMODE;
	ar << pUser->m_dwStateMode;
	ar << nFlag;
	if( nFlag == STATEMODE_BASEMOTION_ON )
	{
		ItemProp* pItemProp = NULL;
		if( pUser->m_bItemFind )
		{
			CItemElem* pItemElem = ((CMover*)pUser)->m_Inventory.GetAtId( pUser->m_dwUseItemId );
			if( pItemElem )
			{
				pItemProp = pItemElem->GetProp();
			}
		}
		else
		{
			pItemProp = prj.GetItemProp( pUser->m_dwUseItemId );
		}

		if( pItemProp )
		{
			ar << pItemProp->dwID;
		}
		else
		{
			Error( "������ �ȵ�.. ����" );
			return;
		}
	}
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pUser )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}
#endif // __S0504_FLY

void CUserMng::AddSetSlaughterPoint( CMover* pMover, int nVal, int nNumKill )
{
	CAr ar;
	
	ar << GETID( pMover ) << SNAPSHOTTYPE_SET_SLAUGHTER_POINT;
	ar << nVal << nNumKill;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( /*USERPTR != pMover && */USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
		NEXT_VISIBILITYRANGE( pMover )
}

void CUserMng::AddSetFame( CMover* pMover, int nFame )
{
	CAr ar;
	
	ar << GETID( pMover ) << SNAPSHOTTYPE_SETFAME;
	ar << nFame;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
		NEXT_VISIBILITYRANGE( pMover )
}



#ifdef __J0204
void CUserMng::AddSetLocalEvent( short id, BYTE nState )
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_SET_LOCAL_EVENT;
	ar << id << nState;
	GETBLOCK( ar, lpBuf, uBufSize );

	AddBlock( lpBuf, uBufSize );	// all
}
#endif	// __J0204

#ifdef __S1012_SHOPCOST
void CUserMng::AddBlueMoonState( BOOL active, DWORD remainingSeconds )
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_BLUE_MOON << active << remainingSeconds;
	GETBLOCK( ar, lpBuf, uBufSize );
	AddBlock( lpBuf, uBufSize );
}

void CUserMng::AddGameRate( FLOAT fRate, BYTE nFlag )
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_GAMERATE;
	ar << fRate;
	ar << nFlag;
	GETBLOCK( ar, lpBuf, uBufSize );
	
	AddBlock( lpBuf, uBufSize );	// all
}
#endif // __S1012_SHOPCOST

#ifdef __S1020_CHANGEFACE
void CUserMng::AddChangeFace( u_long uidPlayer, DWORD dwFace )
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_CHANGEFACE;
	ar << uidPlayer << dwFace;
	GETBLOCK( ar, lpBuf, uBufSize );

	AddBlock( lpBuf, uBufSize );	// all
}
#endif // __S1020_CHANGEFACE

#ifdef __SCHOOL0701
#ifdef __SCHOOL0719
void CUserMng::AddSchoolReport( PSCHOOL_ENTRY pSchool, short nElapse )
#else	// __SCHOOL0719
void CUserMng::AddSchoolReport( PSCHOOL_ENTRY pSchool )
#endif	// __SCHOOL0719
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_SCHOOL_REPORT;
	ar.Write( pSchool, sizeof(SCHOOL_ENTRY) * MAX_SCHOOL );
#ifdef __SCHOOL0719
	ar << nElapse;
#endif	// __SCHOOL0719
	GETBLOCK( ar, lpBuf, uBufSize );
	AddBlock( lpBuf, uBufSize );	// all
}
#endif	// __SCHOOL0701

#ifdef __CHARGEDITEM0728
void CUserMng::AddSexChange( CMover* pMover )
{
	CAr ar;
	ar << GETID( pMover ) << SNAPSHOTTYPE_SEX_CHANGE;
	ar << (u_short)pMover->GetIndex();
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}
#endif	// __CHARGEDITEM0728

#ifdef __NEWGUILD
void CUserMng::AddCreateGuild( u_long idPlayer, const char* lpszPlayer, u_long idGuild, const char* szGuild )
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_CREATE_GUILD;
	ar << idPlayer << idGuild;
	ar.WriteString( lpszPlayer? lpszPlayer: "" );
	ar.WriteString( szGuild );
	GETBLOCK( ar, lpBuf, uBufSize );

	AddBlock( lpBuf, uBufSize );	// all
}

void CUserMng::AddDestroyGuild( const char* lpszPlayer, u_long idGuild )
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_DESTROY_GUILD;
	ar.WriteString( lpszPlayer? lpszPlayer: "" );
	ar << idGuild;
	GETBLOCK( ar, lpBuf, uBufSize );

	AddBlock( lpBuf, uBufSize );	// all
}

void CUserMng::AddSetGuild( CUser* pUser, u_long idGuild )
{
	CAr ar;
	ar << GETID( pUser ) << SNAPSHOTTYPE_SET_GUILD;
	ar << idGuild;
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pUser )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}

#ifdef __GUILDWAR
void CUserMng::AddSetWar( CUser* pUser, u_long idWar )
{
	CAr ar;
	ar << GETID( pUser ) << SNAPSHOTTYPE_SET_WAR;
	ar << idWar;
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pUser )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}
#endif	// __GUILDWAR

//��� �������� �˸��� ���� 
void CUserMng::AddSetLogo( u_long idGuild, DWORD dwLogo )
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_GUILD_LOGO;
	ar << idGuild << dwLogo;

	GETBLOCK( ar, lpBuf, uBufSize );
	AddBlock( lpBuf, uBufSize );	// all
}

void CUserMng::AddGetItemElem( CUser* pUser, CItemElem* pItemElem )
{
	CAr ar;

	ar << GETID( pUser ) << SNAPSHOTTYPE_GETITEMGUILDBANK;
	ar << (BYTE)3;
	pItemElem->Serialize( ar );
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pUser )
		if ( USERPTR->IsOrigin() && USERPTR != pUser && USERPTR->m_bGuildBank == TRUE && USERPTR->m_idGuild == pUser->m_idGuild)
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}

void CUserMng::AddPutItemElem( CUser* pUser, CItemElem* pItemElem )
{
	CAr ar;
	
	ar << GETID( pUser ) << SNAPSHOTTYPE_PUTITEMGUILDBANK;
	ar << (BYTE)3;
//	ar.Write( pItemElem, sizeof(CItemElem));
	pItemElem->Serialize( ar );
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pUser )
		if ( USERPTR->IsOrigin() && USERPTR != pUser && USERPTR->m_bGuildBank == TRUE && USERPTR->m_idGuild == pUser->m_idGuild)
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}

#endif	// __NEWGUILD

void CUserMng::AddPVendorOpen( CUser* pUser )
{
	CAr ar;
	ar << GETID( pUser ) << SNAPSHOTTYPE_PVENDOR_OPEN;
	ar.WriteString( pUser->m_szPVendor );
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pUser )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}

void CUserMng::AddPVendorClose( CUser* pUser )
{
	CAr ar;
	ar << GETID( pUser ) << SNAPSHOTTYPE_PVENDOR_CLOSE;
	ar << (BYTE)1;
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pUser )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}

void CUserMng::AddPVendorItemNum( CUser* pUser, BYTE nItem, short nVend )
{
	CAr ar;
	ar << GETID( pUser ) << SNAPSHOTTYPE_PVENDOR_ITEM_NUM;
	ar << nItem << nVend;
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pUser )
		if( ( USERPTR == pUser || USERPTR->m_pVendor == pUser ) && USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}

void CUserMng::AddSetHair( CUser* pUser, BYTE nHair, BYTE r, BYTE g, BYTE b )
{
	CAr ar;
	ar << GETID( pUser ) << SNAPSHOTTYPE_SET_HAIR;
	ar << nHair << r << g << b;
	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pUser )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pUser )
}

void CUserMng::AddHdr( CCtrl* pCtrl, BYTE nHdr )
{
	CAr ar;
	ar << GETID( pCtrl ) << nHdr;

	GETBLOCK( ar, lpBuf, nBufSize );

	FOR_VISIBILITYRANGE( pCtrl )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pCtrl )
}

void CUserMng::AddBlock( LPBYTE lpBlock, u_long uBlockSize )
{
	CUser* pUser;
	CMyBucket<UINT>* pCacheBucket;
	CMyBucket<CUser*>* pUserBucket;
	
//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	pCacheBucket	= m_mapCache.GetFirstActive();
	while( pCacheBucket )
	{
		pUserBucket		= m_mapUser[pCacheBucket->m_value].GetFirstActive();
		while( pUserBucket )
		{
			pUser	= pUserBucket->m_value;
			if( IsValidObj( (CObj*)pUser ) && pUser->GetWorld() && pUser->IsOrigin() )
				pUser->AddBlock( lpBlock, uBlockSize );
			pUserBucket		= pUserBucket->pNext;
		}
		pCacheBucket	= pCacheBucket->pNext;
	}

	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CUserMng::AddBlock( LPBYTE lpBlock, u_long uBlockSize, CWorld* pWorld )
{
	if( !pWorld )
		return;

	CUser* pUser;
	CMyBucket<UINT>* pCacheBucket;
	CMyBucket<CUser*>* pUserBucket;

//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	pCacheBucket	= m_mapCache.GetFirstActive();
	while( pCacheBucket )
	{
		pUserBucket		= m_mapUser[pCacheBucket->m_value].GetFirstActive();
		while( pUserBucket )
		{
			pUser	= pUserBucket->m_value;
			if( IsValidObj( (CObj*)pUser ) && pUser->GetWorld() == pWorld && pUser->IsOrigin() )
				pUser->AddBlock( lpBlock, uBlockSize );
			pUserBucket		= pUserBucket->pNext;
		}
		pCacheBucket	= pCacheBucket->pNext;
	}

	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

void CUserMng::AddBlock( CWorld* pWorld, const D3DXVECTOR3 & vPos, int nRange, LPBYTE lpBlock, u_long uBlockSize )
{
	if( !pWorld )
		return;

	float	d	= nRange * nRange;
	D3DXVECTOR3 vtmp;

	CUser* pUser;
	CMyBucket<UINT>* pCacheBucket;
	CMyBucket<CUser*>* pUserBucket;

//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	pCacheBucket	= m_mapCache.GetFirstActive();
	while( pCacheBucket )
	{
		pUserBucket		= m_mapUser[pCacheBucket->m_value].GetFirstActive();
		while( pUserBucket )
		{
			pUser	= pUserBucket->m_value;
			vtmp	= vPos - pUser->GetPos();
			if( IsValidObj( (CObj*)pUser ) && pUser->GetWorld() == pWorld && pUser->IsOrigin() && D3DXVec3LengthSq( &vtmp ) < d )
				pUser->AddBlock( lpBlock, uBlockSize );
			pUserBucket		= pUserBucket->pNext;
		}
		pCacheBucket	= pCacheBucket->pNext;
	}

	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

#ifdef __SM_SHOUT_0728
void CUserMng::AddShout( const D3DXVECTOR3 & vPos, int nRange, LPBYTE lpBlock, u_long uBlockSize )
{
	float	d	= nRange * nRange;
	D3DXVECTOR3 vtmp;
	
	CUser* pUser;
	CMyBucket<UINT>* pCacheBucket;
	CMyBucket<CUser*>* pUserBucket;
	
	//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	pCacheBucket	= m_mapCache.GetFirstActive();
	while( pCacheBucket )
	{
		pUserBucket		= m_mapUser[pCacheBucket->m_value].GetFirstActive();
		while( pUserBucket )
		{
			pUser	= pUserBucket->m_value;
			if( IsValidObj( (CObj*)pUser ) && pUser->GetWorld() && pUser->IsOrigin() )
			{
				vtmp	= vPos - pUser->GetPos();	// .masq//: CRASH-02 read the position after IsValidObj
				if( D3DXVec3LengthSq( &vtmp ) < d || nRange == 0 )
				{
					pUser->AddBlock( lpBlock, uBlockSize );
				}
			}
			pUserBucket		= pUserBucket->pNext;
		}
		pCacheBucket	= pCacheBucket->pNext;
	}
	
	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}
#endif // __SM_SHOUT_0728
#ifdef __V050322_CACHEQUEST
void CUserMng::AddWorldMsg( const CRect* pRect, LPCTSTR lpszString )
{
	CAr arBlock;
	arBlock << NULL_ID << SNAPSHOTTYPE_WORLDMSG;
	//arBlock.WriteString( pUser->GetName() );
	arBlock.WriteString( lpszString );
	GETBLOCK( arBlock, lpBlock, uBlockSize );

	//float	d	= nRange * nRange;
	D3DXVECTOR3 vtmp;
	
	CUser* pUser;
	CMyBucket<UINT>* pCacheBucket;
	CMyBucket<CUser*>* pUserBucket;
	
	//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1
	
	pCacheBucket	= m_mapCache.GetFirstActive();
	while( pCacheBucket )
	{
		pUserBucket		= m_mapUser[pCacheBucket->m_value].GetFirstActive();
		while( pUserBucket )
		{
			pUser	= pUserBucket->m_value;
			vtmp	= pUser->GetPos();
			if( IsValidObj( (CObj*)pUser ) && pUser->GetWorld() && pUser->IsOrigin() )
			{
				if( pRect == NULL )
					pUser->AddBlock( lpBlock, uBlockSize );
				else
				if( pRect->PtInRect( CPoint( (int) vtmp.x, (int) vtmp.y ) ) )
					pUser->AddBlock( lpBlock, uBlockSize );
			}
			pUserBucket		= pUserBucket->pNext;
		}
		pCacheBucket	= pCacheBucket->pNext;
	}
	m_AddRemoveLock.Leave( theLineFile );	// unlock1
}
#endif

// pMover�� fScalePercent�� ���δ�.
// ex)
// pMover�� Ŭ�󿡼� 2.0f 2.0f 2.0f ������ ���¿��µ� fScalePercent�� 0.5�� �Ѿ�ٸ�
// 2.0 * 0.5 = 1.0f     1.0, 1.0, 1.0���� ������ �����ȴ�
void CUserMng::AddSetScale( CMover* pMover, float fScalePercent )
{
	CAr ar;
	
	ar << GETID( pMover );
	ar << SNAPSHOTTYPE_SETSCALE;	
	ar << fScalePercent;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pMover )
		if( USERPTR->IsOrigin() )
			USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pMover )
}

// pCenter : �̳��� �߽����� �� �����鿡�� ������
// pTarget : SkillState�� ������ ���� ��󹫹�.
#ifdef __XITEMBUFF
void CUserMng::AddSetSkillState( CMover* pCenter, CMover *pTarget, WORD wType, WORD wID, DWORD dwLevel, DWORD dwTime  )
{
	CAr ar;
	
	ar << GETID( pCenter );
	ar << SNAPSHOTTYPE_SETSKILLSTATE;	
	ar << pTarget->GetId() << wType << wID << dwLevel << dwTime;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
    bool ownerNotified=false;
    FOR_VISIBILITYRANGE(pCenter)
        if(USERPTR->IsOrigin()){
            if(USERPTR==pTarget){
                if(ownerNotified){pBucket=pBucket->pNext;continue;}
                ownerNotified=true;
            }
            USERPTR->AddBlock(lpBuf,nBufSize);
        }
		NEXT_VISIBILITYRANGE( pCenter )
    if(!ownerNotified&&IsValidObj(pTarget)&&pTarget->IsPlayer()&&((CUser*)pTarget)->IsOrigin())
        ((CUser*)pTarget)->AddBlock(lpBuf,nBufSize);
}
#else
void CUserMng::AddSetSkillState( CMover* pCenter, CMover *pTarget, DWORD dwSkill, DWORD dwLevel, DWORD dwTime  )
{
	CAr ar;
	
	ar << GETID( pCenter );
	ar << SNAPSHOTTYPE_SETSKILLSTATE;	
	ar << pTarget->GetId() << dwSkill << dwLevel << dwTime;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
    bool ownerNotified=false;
    FOR_VISIBILITYRANGE(pCenter)
        if(USERPTR->IsOrigin()){
            if(USERPTR==pTarget){
                if(ownerNotified){pBucket=pBucket->pNext;continue;}
                ownerNotified=true;
            }
            USERPTR->AddBlock(lpBuf,nBufSize);
        }
	NEXT_VISIBILITYRANGE( pCenter )
    if(!ownerNotified&&IsValidObj(pTarget)&&pTarget->IsPlayer()&&((CUser*)pTarget)->IsOrigin())
        ((CUser*)pTarget)->AddBlock(lpBuf,nBufSize);
}
#endif // not xItemBuff

#ifdef __S1108_BACK_END_SYSTEM
void CUserMng::AddMonsterProp()
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_MONSTERPROP;

	ar << prj.m_nAddMonsterPropSize;
	int i = 0;
	for( i = 0 ; i < prj.m_nAddMonsterPropSize ; ++i )
	{
		ar.WriteString( prj.m_aAddProp[ i ].szMonsterName );
		ar << prj.m_aAddProp[ i ].nHitPoint;
		ar << prj.m_aAddProp[ i ].nAttackPower;
		ar << prj.m_aAddProp[ i ].nDefence;
		ar << prj.m_aAddProp[ i ].nExp;
		ar << prj.m_aAddProp[ i ].nItemDrop;
		ar << prj.m_aAddProp[ i ].nPenya;
	}
	
	ar << prj.m_nRemoveMonsterPropSize;
	for( i = 0 ; i < prj.m_nRemoveMonsterPropSize ; ++i )
	{
		ar.WriteString( prj.m_aRemoveProp[i] );
	}

	GETBLOCK( ar, lpBuf, uBufSize );
	AddBlock( lpBuf, uBufSize );	// all
}

void CUserMng::AddGMChat( int nSize )
{
	CAr ar;
	ar << NULL_ID << SNAPSHOTTYPE_GMCHAT;
	ar << nSize;
	int i = 0;
for( i = 0 ; i < nSize ; ++i )
	{
		ar.WriteString( prj.m_chGMChat[i] );
	}

	GETBLOCK( ar, lpBuf, uBufSize );
	AddBlock( lpBuf, uBufSize );	// all
}
#endif // __S1108_BACK_END_SYSTEM


void CUser::AddRunScriptFunc( const RunScriptFunc & runScriptFunc )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_RUNSCRIPTFUNC;
	m_Snapshot.ar << runScriptFunc.wFuncType;
	switch( runScriptFunc.wFuncType )
	{
		case FUNCTYPE_ADDKEY:
		case FUNCTYPE_ADDANSWER:
			{
				m_Snapshot.ar.WriteString( runScriptFunc.lpszVal1 );
				m_Snapshot.ar.WriteString( runScriptFunc.lpszVal2 );
				m_Snapshot.ar << runScriptFunc.dwVal1;
				m_Snapshot.ar << runScriptFunc.dwVal2;
				break;
			}
		case FUNCTYPE_REMOVEKEY:
			{
				m_Snapshot.ar.WriteString( runScriptFunc.lpszVal1 );
				break;
			}
		case FUNCTYPE_SAY:
#ifdef __V050322_CACHEQUEST
		case FUNCTYPE_SAYQUEST:
#endif // __V050322_CACHEQUEST
			{
				m_Snapshot.ar.WriteString( runScriptFunc.lpszVal1 );
				m_Snapshot.ar << runScriptFunc.dwVal2;
				break;
			}
		case FUNCTYPE_INITSTAT:
#ifdef __S0414_INITSTAT
		case FUNCTYPE_INITSTR:
		case FUNCTYPE_INITSTA:			
		case FUNCTYPE_INITDEX:
		case FUNCTYPE_INITINT:
#endif // __S0414_INITSTAT
			{
				m_Snapshot.ar << runScriptFunc.dwVal1;
				break;
			}
#ifdef __SCRIPTFUNC0917
		case FUNCTYPE_SETNAVIGATOR:
			{
				m_Snapshot.ar << runScriptFunc.dwVal1;
				m_Snapshot.ar << runScriptFunc.vPos;
				break;
			}
//		case FUNCTYPE_REMOVENAVIGATOR:
#endif	// __SCRIPTFUNC0917
		default:
			break;
	}
	m_Snapshot.Unlock( theLineFile );
}

#ifdef __S0920_CHATTING
void CUser::AddEnterChatting( CUser* pUser )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CHATTING;
	m_Snapshot.ar << CHATTING_ENTERMEMBER;
	m_Snapshot.ar << pUser->m_idPlayer;
	m_Snapshot.ar.WriteString( pUser->GetName() );
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddNewChatting( CChatting* pChatting )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CHATTING;
	m_Snapshot.ar << CHATTING_NEWCHATTING;
	m_Snapshot.ar << pChatting->GetChattingMember();
	int i = 0;
for( i = 0 ; i < pChatting->GetChattingMember() ; ++i )
	{
		m_Snapshot.ar << pChatting->m_idMember[i];
		if( NULL == prj.GetPlayerString( pChatting->m_idMember[i] ) )
		{
			Error( "AddNewChatting : MAX_ChattingMember = %d, GetMember = %d", pChatting->GetChattingMember(), pChatting->m_idMember[i] );
			m_Snapshot.ar.WriteString( "" );
		}
		else
		{
			m_Snapshot.ar.WriteString( prj.GetPlayerString( pChatting->m_idMember[i] ) );
		}		
	}
	m_Snapshot.Unlock( theLineFile );		
}

void CUser::AddRemoveChatting( u_long uidPlayer )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CHATTING;
	m_Snapshot.ar << CHATTING_REMOVEMEMBER;
	m_Snapshot.ar << uidPlayer;
	m_Snapshot.Unlock( theLineFile );		
}

void CUser::AddDeleteChatting()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CHATTING;
	m_Snapshot.ar << CHATTING_DELETECHATTING;
	m_Snapshot.Unlock( theLineFile );		
}

void CUser::AddChatting( u_long uidPlayer, char* pszChat )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CHATTING;
	m_Snapshot.ar << CHATTING_CHATTING;
	m_Snapshot.ar << uidPlayer;
	m_Snapshot.ar.WriteString( pszChat );
	m_Snapshot.Unlock( theLineFile );		
}

#ifdef __S0113_CLOSECHATTINGROOM
void CUser::AddChttingRoomState( BOOL bState )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_CHATTING;
	m_Snapshot.ar << CHATTING_CHATTINGROOMSTATE;
	m_Snapshot.ar << bState;
	m_Snapshot.Unlock( theLineFile );		
}
#endif // __S0113_CLOSECHATTINGROOM
#endif // __S0920_CHATTING

#ifdef __S1012_SHOPCOST
void CUser::AddGameRate( FLOAT fRate, BYTE nFlag )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_GAMERATE;
	m_Snapshot.ar << fRate;
	m_Snapshot.ar << nFlag;
	m_Snapshot.Unlock( theLineFile );		
}
#endif // __S1012_SHOPCOST

void CUser::AddBlueMoonState( BOOL active, DWORD remainingSeconds )
{
	if( IsDelete() ) return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId() << SNAPSHOTTYPE_BLUE_MOON << active << remainingSeconds;
	m_Snapshot.Unlock( theLineFile );
}

void CUser::AddGameSetting()
{
	AddBlueMoonState( (BOOL)BlueMoonEvent::ActiveKind(), BlueMoonEvent::RemainingSeconds() );
#ifdef __S1012_SHOPCOST
	AddGameRate( prj.m_fShopCost, GAME_RATE_SHOPCOST );
#endif // __S1012_SHOPCOST
	if( ((CMover*)this)->IsAuthHigher( AUTH_GAMEMASTER ) )
	{
#ifdef __S1012_SHOPCOST
		AddGameRate( prj.m_fItemDropRate, GAME_RATE_ITEMDROP );
		AddGameRate( prj.m_fGoldDropRate, GAME_RATE_GOLDDROP );
		AddGameRate( prj.m_fMonsterExpRate, GAME_RATE_MONSTEREXP );
		AddGameRate( prj.m_fMonsterHitRate, GAME_RATE_MONSTERHIT );
#endif // __S1012_SHOPCOST
		
#ifdef __S1108_BACK_END_SYSTEM
		AddGameRate( prj.m_fMonsterRebirthRate, GAME_RATE_REBIRTH );
		AddGameRate( prj.m_fMonsterHitpointRate, GAME_RATE_HITPOINT );
		AddGameRate( prj.m_fMonsterAggressiveRate, GAME_RATE_AGGRESSIVE );
#endif // __S1108_BACK_END_SYSTEM
#ifdef __S0420
		char chMessage[512] = {0,};
		sprintf( chMessage, "SetItemEvent %d/%d/%d %d ~ %d/%d/%d %d" , 
			prj.m_tReNewEventStartTime.GetYear(), prj.m_tReNewEventStartTime.GetMonth(), prj.m_tReNewEventStartTime.GetDay(), prj.m_tReNewEventStartTime.GetHour(),
			prj.m_tReNewEventEndTime.GetYear(), prj.m_tReNewEventEndTime.GetMonth(), prj.m_tReNewEventEndTime.GetDay(), prj.m_tReNewEventEndTime.GetHour() );
		AddText( chMessage );
#endif // __S0420
	}
}

#ifdef __S1108_BACK_END_SYSTEM
void CUser::AddMonsterProp()
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_MONSTERPROP;

	m_Snapshot.ar << prj.m_nMonsterPropSize;
	int i = 0;
	for( i = 0 ; i < prj.m_nMonsterPropSize ; ++i )
	{
		m_Snapshot.ar.WriteString( prj.m_aMonsterProp[ i ].szMonsterName );
		m_Snapshot.ar << prj.m_aMonsterProp[ i ].nHitPoint;
		m_Snapshot.ar << prj.m_aMonsterProp[ i ].nAttackPower;
		m_Snapshot.ar << prj.m_aMonsterProp[ i ].nDefence;
		m_Snapshot.ar << prj.m_aMonsterProp[ i ].nExp;
		m_Snapshot.ar << prj.m_aMonsterProp[ i ].nItemDrop;
		m_Snapshot.ar << prj.m_aMonsterProp[ i ].nPenya;
	}
	
	m_Snapshot.ar << prj.m_nRemoveMonsterPropSize;
	for( i = 0 ; i < prj.m_nRemoveMonsterPropSize ; ++i )
	{
		m_Snapshot.ar.WriteString( prj.m_aRemoveProp[i] );
	}

	m_Snapshot.Unlock( theLineFile );
}
#endif // __S1108_BACK_END_SYSTEM

void CUser::AddInitSkillExp()
{
#ifdef __11_MONTH_JOB_PRO
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_INITSKILLPOINT;
	m_Snapshot.ar << m_dwSkillPoint;
	m_Snapshot.Unlock( theLineFile );
#endif // __11_MONTH_JOB_PRO
}

void CUser::AddDoUseSkillPoint( SKILL aJobSkill[], LPSKILL pSkillBonus, int nActiveCount )
{
#ifdef __11_MONTH_JOB_PRO
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_DOUSESKILLPOINT;

	int i = 0;
for( i = MAX_JOB_SKILL; i < MAX_SKILL_JOB; i++ ) 
	{
		LPSKILL lpSkill;
		lpSkill = &aJobSkill[ i ];
		
		m_Snapshot.ar << lpSkill->dwSkill << lpSkill->dwLevel;
	}
	
	m_Snapshot.ar << pSkillBonus->dwSkill << pSkillBonus->dwExp << pSkillBonus->dwLevel << nActiveCount ;
	
	m_Snapshot.Unlock( theLineFile );
#endif // __11_MONTH_JOB_PRO
}

void CUser::AddWantedInfo( const D3DXVECTOR3& vPos, BYTE byOnline, DWORD dwWorldID, LPCTSTR lpszWorld )
{
	if( IsDelete() )	return;

	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_WANTED_INFO;
	m_Snapshot.ar << vPos;
	m_Snapshot.ar << byOnline;
	m_Snapshot.ar << dwWorldID;		
	m_Snapshot.ar.WriteString( lpszWorld );
	m_Snapshot.Unlock( theLineFile );
}


/*
void CUser::AddCommonPlace( BYTE nType, OBJID Objid )
{
	if( IsDelete() )	return;
	m_Snapshot.Lock( theLineFile );
	m_Snapshot.cb++;
	m_Snapshot.ar << GetId();
	m_Snapshot.ar << SNAPSHOTTYPE_COMMONPlACE;
	m_Snapshot.ar << nType;
	m_Snapshot.ar << Objid;
	m_Snapshot.Unlock( theLineFile );
}
*/

void CUserMng::AddCommonPlace( CCtrl* pCtrl, BYTE nType )
{
	CAr ar;
	
	ar << GETID( pCtrl ) << SNAPSHOTTYPE_COMMONPlACE;
	ar << nType;
	
	GETBLOCK( ar, lpBuf, nBufSize );
	
	FOR_VISIBILITYRANGE( pCtrl )
		USERPTR->AddBlock( lpBuf, nBufSize );
	NEXT_VISIBILITYRANGE( pCtrl )
}


CUserMng	g_UserMng;

void CUser::SendCommandWorldReady()
{
    if (m_commandSession<=0 || !m_commandRevision || !GetWorld()) return;
    BEFORESENDSOLE(out, PACKETTYPE_COMMAND_WORLD_READY, m_dpidUser);
    out << m_idPlayer << m_dwAuthKey << m_commandSession << m_commandRevision;
    SEND(out,&g_DPSrvr,m_dpidCache);
}

void CUser::NotifyGMCommandResult(BYTE kind,BYTE status,u_long)
{
    const char* command=kind==GMCommand::SUMMON?"Summon":kind==GMCommand::TELEPORT?"Teleport":kind==GMCommand::MODE?"GM mode":"Out";
    const char* detail="command failed";
    switch(status)
    {
    case GMCommand::RESULT_SUCCESS: detail=(kind==GMCommand::MODE)?"player state updated":"movement completed"; break;
    case GMCommand::NOT_FOUND: detail="player was not found"; break;
    case GMCommand::OFFLINE: detail="player is offline"; break;
    case GMCommand::UNAVAILABLE: detail="player session is unavailable; retry after login or transfer finishes"; break;
    case GMCommand::QUEUE_REJECTED: detail="movement could not be queued"; break;
    case GMCommand::SUPERSEDED: detail="a newer command replaced this request"; break;
    case GMCommand::STALE: detail="player session changed before completion"; break;
    case GMCommand::REQUESTED: detail="disconnect requested"; break;
    }
    char text[256];
    _snprintf(text,sizeof(text)-1,"%s %s: %s.",status==GMCommand::RESULT_SUCCESS?"SUCCESS":status==GMCommand::REQUESTED?"REQUESTED":"ERROR",command,detail);
    text[sizeof(text)-1]=0;
    AddText(text);
}

BOOL CUser::QueueGMCommandMove(const GMCommand::Context& context)
{
    if (!GMCommand::Valid(context,TRUE) || (context.kind!=GMCommand::SUMMON && context.kind!=GMCommand::TELEPORT)) return FALSE;
    CMclAutoLock lock(prj.m_AddRemoveLock);
    if (context.request>0)
    {
        if (m_hasPendingGMCommand && context.operatorId==m_pendingGMCommand.operatorId &&
            context.operatorSession==m_pendingGMCommand.operatorSession &&
            context.request<=m_pendingGMCommand.request) return TRUE;
        if (m_hasLastGMCommand && context.operatorId==m_lastGMCommand.operatorId &&
            context.operatorSession==m_lastGMCommand.operatorSession &&
            context.request<=m_lastGMCommand.request) return TRUE;
    }
    D3DXVECTOR3 destination=context.destination;
#ifdef __MSVR
    BOOL queued=Replace(context.multi,context.world,destination);
#else
    BOOL queued=Replace(context.world,destination);
#endif
    if (!queued)
    {
        if (context.request) { m_lastGMCommand=context; m_hasLastGMCommand=TRUE; }
        if (!context.request) NotifyGMCommandResult(context.kind,GMCommand::QUEUE_REJECTED,context.subjectId);
        else g_DPCoreClient.SendGMCommandResult(context,GMCommand::QUEUE_REJECTED,m_commandRevision);
        return FALSE;
    }
    if (m_hasPendingGMCommand)
    {
        if (!m_pendingGMCommand.request) NotifyGMCommandResult(m_pendingGMCommand.kind,GMCommand::SUPERSEDED,m_pendingGMCommand.subjectId);
        else g_DPCoreClient.SendGMCommandResult(m_pendingGMCommand,GMCommand::SUPERSEDED,m_commandRevision);
    }
    m_pendingGMCommand=context;
    m_hasPendingGMCommand=TRUE;
    return TRUE;
}

void CUser::CompleteGMCommandMove(BOOL applied)
{
    if (!m_hasPendingGMCommand) return;
    GMCommand::Context context=m_pendingGMCommand;
    m_hasPendingGMCommand=FALSE; m_pendingGMCommand.Clear();
    BOOL correct=applied && GetWorld() && GetWorld()->GetID()==context.world &&
        GetPos().x==context.destination.x && GetPos().z==context.destination.z;
#ifdef __MSVR
    correct=correct && context.multi==g_uIdofMulti;
#endif
    u_long mover=context.kind==GMCommand::TELEPORT?context.operatorId:context.subjectId;
    DWORD auth=context.kind==GMCommand::TELEPORT?context.operatorAuth:context.subjectAuth;
    __int64 session=context.kind==GMCommand::TELEPORT?context.operatorSession:context.subjectSession;
    correct=correct && m_idPlayer==mover && m_dwAuthKey==auth && m_commandSession==session;
    BYTE status=correct?GMCommand::RESULT_SUCCESS:GMCommand::FAILED;
    if (context.request) { m_lastGMCommand=context; m_hasLastGMCommand=TRUE; }
    if (!context.request) NotifyGMCommandResult(context.kind,status,context.subjectId);
    else g_DPCoreClient.SendGMCommandResult(context,status,m_commandRevision);
}

void CUser::AddQueryEquip(CUser* target)
{
    if (IsDelete() || !IsValidObj(target)) return;
    m_Snapshot.Lock(theLineFile);
    m_Snapshot.cb++;
    m_Snapshot.ar << target->GetId() << SNAPSHOTTYPE_QUERYEQUIP;
    u_long offset=m_Snapshot.ar.GetOffset(); int count=0;
    m_Snapshot.ar << count;
    for (int slot=0;slot<MAX_HUMAN_PARTS;++slot)
    {
        CItemElem* item=target->GetEquipItem(slot);
        if (!item) continue;
        m_Snapshot.ar << slot;
        item->Serialize(m_Snapshot.ar);
        ++count;
    }
    int bytes=0; LPBYTE buffer=m_Snapshot.ar.GetBuffer(&bytes);
    memcpy(buffer+offset,&count,sizeof(count));
    m_Snapshot.Unlock(theLineFile);
}

