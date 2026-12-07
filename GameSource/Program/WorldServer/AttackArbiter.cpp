#include "stdafx.h"
#include "StatPortV15.h"
#include "DefineObj.h"
#include "defineSkill.h"
#include "ActionMover.h"
#include "User.h"
#include "defineitem.h"
#include "AttackArbiter.h"
#include "DPDatabaseClient.h"
#ifdef __SCHOOL0719
	#include "guild.h"
	extern	CGuildMng			g_GuildMng;
#endif	// __SCHOOL0719

extern	CUserMng			g_UserMng;
extern CDPDatabaseClient g_dpDBClient;

#include "party.h"
extern	CPartyMng	g_PartyMng;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//////////////////////////////////////////////////////////////////////
// ATTACK_INFO
//////////////////////////////////////////////////////////////////////

ATK_TYPE ATTACK_INFO::GetAtkType() const
{
	ATK_TYPE type = ATK_GENERIC;

	if( dwAtkFlags & AF_MELEESKILL )
	{
		type = ATK_MELEESKILL;
	}
	else if( dwAtkFlags & AF_MAGICSKILL )
	{
		type = ATK_MAGICSKILL;
	}	
	else if( dwAtkFlags & AF_MAGIC )		// 일반 완드 공격
	{
		type = ATK_MAGIC;
	}
	else if( dwAtkFlags & AF_FORCE )		// 반사 데미지같은 경우 
	{
		type = ATK_FORCE;
	}

	return type;
}

// 방어력 무시의 경우인가?
BOOL ATTACK_INFO::CanIgnoreDEF() const		
{
	int nSkill = GetSkill();
	switch ( nSkill )
	{
	case SI_BIL_PST_ASALRAALAIKUM :
		return TRUE;
#ifdef __ACROBAT_0504
	case SI_JST_YOYO_HITOFPENYA :
		return TRUE;
#endif
	}

	if( dwAtkFlags & AF_FORCE )		// 미리계산 된 데미지의 경우, 방어력 무시 (예: 반사, 사이킥 월)  
		return TRUE;
	return FALSE;
}

int ATTACK_INFO::GetChargeLevel() const 
{
	if( IsSkillAttack( dwAtkFlags ) )
		return 0;
	
	return ( nParam & 0xFF);			// 완드충전량
}

int ATTACK_INFO::GetSkillLevel() const 
{
	ASSERT( IsSkillAttack( dwAtkFlags ) );
	return ( nParam & 0xFF);	
}

int ATTACK_INFO::GetAttackCount() const 
{
	return ( nParam >> 8) & 0xFF;		// 일반 0, 지속데미지 1이상 
}

int ATTACK_INFO::GetSkill() const
{
	if( IsSkillAttack( dwAtkFlags ) )
		return ( nParam >> 16) & 0xFFFF;	// 스킬이었다면 스킬ID
	else
		return 0;
}

BOOL ATTACK_INFO::IsRangeAttack() const
{
#ifdef __ACROBAT_0504
	return ( dwAtkFlags & AF_RANGE );
#else
	return FALSE;
#endif
}

//////////////////////////////////////////////////////////////////////
// CAttackArbiter
//////////////////////////////////////////////////////////////////////

CAttackArbiter::CAttackArbiter( DWORD dwMsg, CMover* pAttacker, CMover* pDefender, DWORD dwAtkFlags, int nParam, BOOL bTarget )
		: m_dwMsg( dwMsg ), 
		  m_pAttacker( pAttacker ), 
		  m_pDefender( pDefender ), 
		  m_dwAtkFlags( dwAtkFlags ), 
		  m_nParam( nParam ),
		  m_bTarget( bTarget )
{
}

CAttackArbiter::~CAttackArbiter()
{
}

int CAttackArbiter::OnDamageMsgW()
{
	if( !CheckValidDamageMsg() )
		return 0;

	ATTACK_INFO info;
	info.dwAtkFlags = m_dwAtkFlags;
	info.pAttacker  = m_pAttacker;
	info.pDefender  = m_pDefender;
	info.dwAtkFlags = m_dwAtkFlags;
	info.nParam     = m_nParam;
	info.nParts     = PARTS_RWEAPON;

	int nDamage = 0;
	BYTE cbHandFlag	= GetHandFlag();
	for( BYTE cbFlag = 0x01; cbFlag <= 0x02; ++cbFlag )	
	{
		if( cbHandFlag & cbFlag )
		{
			info.nParts = (cbFlag & 0x01) ? PARTS_RWEAPON : PARTS_LWEAPON;
			m_pDefender->Abrade( m_pAttacker, info.nParts );
			int n = CalcDamage( &info );					// 데미지를 구한다. (m_dwAtkFlags도 변경될 수 있다) 
			if( n > 0 )
			{
				ProcessAbnormal( n, &info );				// 스턴, 암흑, 독, 반사 상태처리 
				StealHP( n );
                if(info.GetAtkType()==ATK_GENERIC && !info.IsRangeAttack() && m_pAttacker->IsPlayer() && m_pAttacker->IsLive()){
                    const int available=max(0,m_pDefender->GetHitPoint()-nDamage);
                    const int amount=StatPortV15::PercentOf(min(n,available),m_pAttacker->GetParam(DST_MELEE_STEALHP,0));
                    const int credit=StatPortV15::Credit(m_pAttacker->GetHitPoint(),m_pAttacker->GetMaxHitPoint(),amount);
                    if(credit>0)m_pAttacker->SetDestParam(DST_HP,credit,0);
                }								// 흡혈 
				nDamage += n;
			}
		}
	}

	int nHP = MinusHP( &nDamage );							// HP 감소 시킴 

	if( m_pDefender->m_pActMover->IsSit() )					// 앉기해제 & 이동을 멈춤 
		m_pDefender->m_pActMover->ResetState( OBJSTA_MOVE_ALL );
	m_pDefender->m_pActMover->SendActMsg( OBJMSG_STAND );	
	
	m_pDefender->OnAttacked( m_pAttacker, nDamage, m_bTarget );		// 공격자 피격자 저장, 경험치 지급율 변경	
	if( nHP > 0 )
		OnDamaged( nDamage );								// 데미지 모션 취하기, 데미지 전송, 범죄자설정 
	else	
		OnDied();											// 경험치, 아이템 드랍 
	
	m_pDefender->m_nHitPoint = nHP;
    // All native death processing, including the final HP assignment, has
    // completed. The save scheduler now admits the PK inventory baseline;
    // neither Lodestar nor resurrection is required to begin this work.
    if(nHP<=0&&m_pDefender->IsPlayer())
    {
        CUser* owner=(CUser*)m_pDefender;
        if(owner->m_expDeath.awaitingLoss&&g_dpDBClient.HasPkReservation179(owner->m_idPlayer))
        {
            owner->Lock(theLineFile);
            owner->m_pkDeathBaseline.MarkReady(owner->m_expDeath.generation);
            owner->m_dwTimeout4Save=1;
            owner->Unlock(theLineFile);
        }
    }

	nDamage = max( nDamage, 1 );
	return nDamage;
}

// 데미지를 입기 위한 조건을 충족하는가? TRUE - 충족 
BOOL CAttackArbiter::CheckValidDamageMsg()
{
#ifdef __NPP_050308
	HITTYPE ht	= m_pAttacker->GetHitType( m_pDefender, m_bTarget );
	if( ht == HITTYPE_FAIL )
		return FALSE;
#else	// __NPP_050308
//{{AFX
	BOOL bValid = ( IsValidObj( (CObj*)m_pDefender ) && IsValidObj( (CObj*)m_pAttacker ) );
	if( !bValid )
		return FALSE;
	if( m_pDefender->m_pActMover->IsState( OBJSTA_DIE_ALL ) )
		return FALSE;
	if( m_pDefender->IsPlayer() && m_pDefender->m_nDead )	// 죽은 후 x초이내엔 무적임.
		return FALSE;
	if( m_pDefender->m_idWar == 0 || m_pAttacker->m_idWar == 0 )	// 전쟁중일땐 이리로 들어가면 안됨.
	{
		if( m_pDefender->m_nDuel != 2 && m_pAttacker->m_nDuel != 2 )	// 파티듀얼 중엔 이리로 들어가면 안됨.
		{
			if( m_pDefender->IsPlayer() && m_pAttacker->IsPlayer() )
					return FALSE;
		}
	}
//}}AFX
#endif	// __NPP_050308

	if( m_dwAtkFlags & AF_MISS ) 
	{
		g_UserMng.AddDamage( m_pDefender, GETID( m_pAttacker ), 0, m_dwAtkFlags );
		return FALSE;
	}

	// 맞는시점에도 스틸체크를 해야한다.
	// 동시에 스킬을 썼을때 발동하는시점에 스킬을 사용하기땜에 둘다 스틸상태가 아닌채로 들어오기 때문이다.
	// 발동하는 시점에도 역시 스틸체크를 해야하는것은 내몹을 딴놈이 공격하는 모션이 아예 나오지 않기 위해서 미리 체크 해야하기때문.
	if( !g_eLocal.GetState( EVE_STEAL ) )
	{
		if( m_pAttacker->IsSteal( m_pDefender ) )	// m_pAttacker가 스틸하려 하는가?
			return FALSE;					
	}
	return TRUE;
}

int CAttackArbiter::CalcATK( ATTACK_INFO* pInfo )
{
	int nATK = 0;
	int nCount = pInfo->GetAttackCount();		// 일반 0, 지속데미지 1이상 

	switch( pInfo->GetAtkType() )
	{
	case ATK_FORCE:								// 미리계산된 데미지 (반사, 사이킥 월)
		nATK = m_nParam;						
		nCount = 0;		
		break;
	case ATK_MELEESKILL:						// 밀리스킬 
		nATK = m_pAttacker->GetMeleeSkillPower( pInfo );
		break;
	case ATK_MAGICSKILL:						// 매직 스킬 
		nATK = m_pAttacker->GetMagicSkillPower( pInfo );
		break;
	case ATK_MAGIC:								// 완드 공격 
		nATK = m_pAttacker->GetMagicHitPower( pInfo->GetChargeLevel() );
		break;
	case ATK_GENERIC:							// 일반 공격 
		nATK = m_pAttacker->GetHitPower( pInfo );
		break;
	}

	nATK *= m_pAttacker->GetATKMultiplier( m_pDefender, pInfo->dwAtkFlags );	// 순수공격력을 증폭한다. 	
	if( nCount > 0 )															// 지속데미지는 계산된 ATK 10%
		nATK *= 0.1f;

	if(pInfo->GetAtkType()!=ATK_FORCE){
        nATK=StatPortV15::Add(nATK,m_pAttacker->GetParam(DST_ATKPOWER,0));
        if(pInfo->GetAtkType()==ATK_MAGICSKILL)
            nATK=StatPortV15::Reduce(nATK,m_pDefender->GetParam(DST_RESIST_MAGIC_RATE,0));
    }
    return nATK;
}


// 데미지를 구한다. (m_dwAtkFlags도 변경될 수 있다)
int CAttackArbiter::CalcDamage( ATTACK_INFO* pInfo )
{
	if( m_pAttacker->m_dwMode & ONEKILL_MODE )	// 원킬 모드
		return m_pDefender->GetHitPoint();	

	int nATK = CalcATK( pInfo );

	int nDamage = m_pDefender->PostCalcDamage( nATK, pInfo );					// 공격계산 후처리 
	nDamage += PostAsalraalaikum( pInfo->GetSkill() );
	// V15 donor's separate attacker/target/status/element factors, retaining V5 combat rules.
    const ATK_TYPE attackType=pInfo->GetAtkType();
    if(attackType!=ATK_FORCE && nDamage>0){
        const bool player=m_pAttacker->IsPlayer()!=FALSE;
        const bool target=m_pDefender->IsPlayer()!=FALSE;
        const bool magic=attackType==ATK_MAGICSKILL||attackType==ATK_MAGIC;
        long long percent=0;
        if(target){
            const int dst=player?(magic?DST_TAKE_PVP_DMG_MAGIC_RATE:DST_TAKE_PVP_DMG_PHYSICAL_RATE):
                (magic?DST_TAKE_PVE_DMG_MAGIC_RATE:DST_TAKE_PVE_DMG_PHYSICAL_RATE);
            percent+=m_pDefender->GetParam(dst,0);
        }
        if(player&&!target&&m_pDefender->GetProp()){
            switch(m_pDefender->GetProp()->eElementType){
            case SAI79::FIRE:percent+=m_pAttacker->GetParam(DST_GIVE_PVE_DMG_ELEMENT_FIRE_RATE,0);break;
            case SAI79::WATER:percent+=m_pAttacker->GetParam(DST_GIVE_PVE_DMG_ELEMENT_WATER_RATE,0);break;
            case SAI79::ELECTRICITY:percent+=m_pAttacker->GetParam(DST_GIVE_PVE_DMG_ELEMENT_ELECT_RATE,0);break;
            case SAI79::WIND:percent+=m_pAttacker->GetParam(DST_GIVE_PVE_DMG_ELEMENT_WIND_RATE,0);break;
            case SAI79::EARTH:percent+=m_pAttacker->GetParam(DST_GIVE_PVE_DMG_ELEMENT_EARTH_RATE,0);break;
            }
        }
        const DWORD states=m_pDefender->GetAdjParam(DST_CHRSTATE);
        static const struct {DWORD state;int dst;} bonuses[]={
            {CHS_STUN,DST_GIVE_DMG_RATE_ENEMY_STUN},{CHS_DARK,DST_GIVE_DMG_RATE_ENEMY_DARK},
            {CHS_POISON,DST_GIVE_DMG_RATE_ENEMY_POISON},{CHS_SLOW,DST_GIVE_DMG_RATE_ENEMY_SLOW},
            {CHS_BLEEDING,DST_GIVE_DMG_RATE_ENEMY_BLEEDING},{CHS_SILENT,DST_GIVE_DMG_RATE_ENEMY_SILENT},
            {CHS_LOOT,DST_GIVE_DMG_RATE_ENEMY_LOOT}};
        for(unsigned i=0;i<sizeof(bonuses)/sizeof(bonuses[0]);++i)
            if(states&bonuses[i].state)percent+=m_pAttacker->GetParam(bonuses[i].dst,0);
        nDamage=StatPortV15::Scale(nDamage,StatPortV15::ClampInt(percent));
        if(player&&target)nDamage=StatPortV15::Reduce(nDamage,m_pDefender->GetParam(DST_PVP_DMG_RATE,0));
        // The donor's boss-resistance branch was unreachable; apply it to a player receiving boss damage.
        if(!player&&target&&m_pAttacker->GetProp()&&m_pAttacker->GetProp()->dwClass==RANK_SUPER)
            nDamage=StatPortV15::Reduce(nDamage,m_pDefender->GetParam(DST_MONSTER_RESIST_BOSS,0));
    }
    if( nDamage < 0 )
		nDamage = 0;

	m_dwAtkFlags = pInfo->dwAtkFlags;
	return nDamage;
}

int CAttackArbiter::PostAsalraalaikum( int nSkill )
{
#ifdef __XSKILL1216
	if( (nSkill == SI_BIL_PST_ASALRAALAIKUM) )	// 앗살라 알라이쿰
	{
		LPSKILL pSkill = m_pAttacker->GetSkill( nSkill );
		ItemProp* pSkillProp = prj.GetSkillProp( nSkill );		// 스킬의 프로퍼티꺼냄
		AddSkillProp* pAddSkillProp = prj.GetAddSkillProp( pSkillProp->dwSubDefine, pSkill->dwLevel );
		
		int nAddDmg = 0;
		switch( pSkill->dwLevel )
		{
		case 1:		nAddDmg = 20;	break;
		case 2:		nAddDmg = 30;	break;
		case 3:		nAddDmg = 40;	break;
		case 4:		nAddDmg = 50;	break;
		case 5:		nAddDmg = 60;	break;
		case 6:		nAddDmg = 70;	break;
		case 7:		nAddDmg = 80;	break;
		case 8:		nAddDmg = 90;	break;
		case 9:		nAddDmg = 100;	break;
		case 10:	nAddDmg = 150;	break;
		}
#ifdef __XSKILL0302
		int nMP = m_pAttacker->GetManaPoint();		// 일단 받아놓고
		if( m_pAttacker->IsSMMode( SM_MAINTAIN_MP ) == FALSE )		// MP 유료아이템 먹었을때는 MP닳면 안된다.
			m_pAttacker->SetPointParam( DST_MP, 0 );	// 0으로 만듬.
		return (((m_pAttacker->GetStr()/10) * pSkill->dwLevel) * (5 + nMP / 10) + nAddDmg);
//		return (((m_pAttacker->GetStr()/10) * pSkill->dwLevel) * (5 + m_pAttacker->GetInt() / 10) + nAddDmg);
#else
		int nFP = m_pAttacker->GetFatiguePoint();		// 일단 받아놓고
		if( m_pAttacker->IsSMMode( SM_MAINTAIN_FP ) == FALSE )		// FP 유료아이템 먹었을때는 fp닳면 안된다.
			m_pAttacker->SetPointParam( DST_FP, 0 );	// 0으로 만듬.
		return (((m_pAttacker->GetStr()/10) * pSkill->dwLevel) * (5 + nFP / 10) + nAddDmg);
//		return (((m_pAttacker->GetStr()/10) * pSkill->dwLevel) * (5 + m_pAttacker->GetInt() / 10) + nAddDmg);
#endif // not xSkill0302
	}
#endif // __XSKILL1216
	return 0;
}

//
//
void CAttackArbiter::ChanceSkill( int nDestParam, CCtrl *pAttackCtrl, CCtrl *pDefendCtrl )
{
#ifdef _DEBUG
	if( nDestParam == DST_CHR_CHANCESTEALHP )
	{
		int a = 0;
	}
#endif
	if( m_pAttacker->GetType() != OT_MOVER )	return;
	if( m_pDefender->GetType() != OT_MOVER )	return;
	
	CMover *pAttacker = (CMover *)pAttackCtrl;
	CMover *pDefender = (CMover *)pDefendCtrl;

	int nRate = pAttacker->GetAdjParam( nDestParam );
	if( nRate > 0 )	// 공격자가 스킬발동상태
	{
		if( xRandom(100) <= nRate )
		{
			DWORD dwAddSkill = pAttacker->GetChgParam( nDestParam );		// 타격시 발동될 애드스킬
			
			ItemProp* pSkillProp;
			AddSkillProp *pAddSkillProp;
			pAddSkillProp = prj.GetAddSkillProp( dwAddSkill );
			if( pAddSkillProp )
				pAttacker->DoActiveSkill( pAddSkillProp->dwName, pAddSkillProp->dwSkillLvl, pDefender );		// dwActiveSkill Lv1이 발동됨.
			//				m_pDefender->SetPoison( TRUE, m_pAttacker->GetId(), m_pAttacker->GetChgParam( DST_CHR_CHANCEPOISON ), m_pAttacker->m_tmPoisonUnit, m_pAttacker->m_wPoisonDamage );
		}
		
	}
}


// 상태이상(반사, 스턴, 암흑, 독)처리
void CAttackArbiter::ProcessAbnormal( int nDamage, ATTACK_INFO* pInfo )
{
#ifdef __XSTUN0803
	int	nSkill = pInfo->GetSkill();

  #ifdef __11_MONTH_JOB_PRO
	//방어자가 반사상태이면?  공격자도 데미지를 입는다.
	int nReflectDmgRate = m_pDefender->GetAdjParam( DST_REFLECT_DAMAGE );
	if( nReflectDmgRate > 0 )
	{
		int nReflectRate = m_pDefender->GetChgParam( DST_REFLECT_DAMAGE );	

		BOOL bAble = TRUE;
		if( nReflectRate > 0 )			// 반사시킬 확률이 있을땐 확률검사 함
			if( xRandom(100) > nReflectRate )	// 확률 실패냐?
				bAble = FALSE;

		ATK_TYPE atkType = pInfo->GetAtkType();
		switch( atkType )
		{
		case ATK_MELEESKILL:
		case ATK_MAGICSKILL:
			if( m_pDefender->m_SkillState.HasSkill( BUFF_SKILL, SI_PSY_NLG_CRUCIOSPELL ) )		// 방어자가 크루시오 스펠일 경우
				bAble = FALSE;
		case ATK_FORCE:															// 미리계산된 데미지
			bAble = FALSE;
			break;
		}

		if( bAble )
		{
			m_pAttacker->m_pActMover->SendDamage( AF_FORCE, 
				                                  m_pDefender->GetId(), 
				                                  nDamage * (float)(nReflectDmgRate / 100.0f) );	
		}
	}
  #endif // __11_MONTH_JOB_PRO

#ifdef __XSKILL0425
	if( m_dwAtkFlags & (AF_GENERIC | AF_MELEESKILL) )		// 근접평타/근접스킬에 맞았다.
#else
	if( m_dwAtkFlags & AF_GENERIC )
#endif
	{
		if( m_pAttacker->IsPlayer() )
		{
			int nRate;
	#ifndef __XSKILL0425
			nRate = m_pAttacker->GetAdjParam( DST_CHR_CHANCESTUN );
			if( nRate > 0 )	// 공격자가 스턴공격상태.
			{
				if( m_pAttacker->IsNPC() )
					Message( "Abnormal : %s %s %d", m_pAttacker->GetName(), m_pDefender->GetName(), nRate );
				if( xRandom(100) <= nRate )
				{
					// DST_CHR_CHANCESTUN의 Chg는 스턴시간이다.
//					m_pDefender->SetDestParam( DST_CHRSTATE, CHS_STUN, m_pAttacker->GetChgParam( DST_CHR_CHANCESTUN ) );
					m_pDefender->SetStun( TRUE, m_pAttacker->GetChgParam( DST_CHR_CHANCESTUN ) );
				}

			}
	#endif 
	#ifdef __XITEM0914
//		#ifdef __ACROBAT_0504
//			nRate = m_pAttacker->GetAdjParam( DST_CHR_CHANCEBLEEDING );
//			if( nRate > 0 )	// 공격자가 출혈공격상태.
//			{
//				if( xRandom(100) <= nRate )
//				{
//					// DST_CHR_CHANCEPOISON의 Chg는 지속시간이다.
//					m_pDefender->SetBleeding( TRUE, m_pAttacker->GetId(), m_pAttacker->GetChgParam( DST_CHR_CHANCEBLEEDING ), m_pAttacker->m_tmBleedingUnit, m_pAttacker->m_wBleedingDamage );
//				}
//			}
//		#endif //__ACROBAT_0504
			
	#ifdef __XSKILL0425
			ChanceSkill( DST_CHR_CHANCESTUN,	m_pAttacker, m_pDefender );
			ChanceSkill( DST_CHR_CHANCEPOISON,	m_pAttacker, m_pDefender );
			ChanceSkill( DST_CHR_CHANCEDARK,	m_pAttacker, m_pDefender );
			ChanceSkill( DST_CHR_CHANCEBLEEDING, m_pAttacker, m_pDefender );
			ChanceSkill( DST_CHR_CHANCESTEALHP, m_pAttacker, m_pDefender );
			/*			nRate = m_pAttacker->GetAdjParam( DST_CHR_CHANCESKILL );
			if( nRate > 0 )	// 공격자가 스킬발동상태
			{
				if( xRandom(100) <= nRate )
				{
					DWORD dwAddSkill = m_pAttacker->GetChgParam( DST_CHR_CHANCESKILL );		// 타격시 발동될 애드스킬

					ItemProp* pSkillProp;
					AddSkillProp *pAddSkillProp;
					pAddSkillProp = prj.GetAddSkillProp( dwAddSkill );
					if( pAddSkillProp )
						m_pAttacker->DoActiveSkill( pAddSkillProp->dwName, pAddSkillProp->dwSkillLvl, m_pDefender );		// dwActiveSkill Lv1이 발동됨.
					
//					m_pDefender->SetPoison( TRUE, m_pAttacker->GetId(), m_pAttacker->GetChgParam( DST_CHR_CHANCEPOISON ), m_pAttacker->m_tmPoisonUnit, m_pAttacker->m_wPoisonDamage );
				}
			}*/
	#else // xSkill0425
			nRate = m_pAttacker->GetAdjParam( DST_CHR_CHANCEPOISON );
			if( nRate > 0 )	// 공격자가 독공격상태.
			{
				if( xRandom(100) <= nRate )
				{
					// DST_CHR_CHANCEPOISON의 Chg는 지속시간이다.
					m_pDefender->SetPoison( TRUE, m_pAttacker->GetId(), m_pAttacker->GetChgParam( DST_CHR_CHANCEPOISON ), m_pAttacker->m_tmPoisonUnit, m_pAttacker->m_wPoisonDamage );
				}
				
			}
			nRate = m_pAttacker->GetAdjParam( DST_CHR_CHANCEDARK );
			if( nRate > 0 )	// 공격자가 독공격상태.
			{
				if( xRandom(100) <= nRate )
				{
					int nMaxTime = m_pAttacker->GetChgParam( DST_CHR_CHANCEDARK );
					m_pDefender->SetDark( TRUE, nMaxTime, m_pAttacker->m_wDarkVal );		// 
				}
			}
	#endif // not xSKill0425
	#endif // xItem0914
		}
		
		// Active Skill(마법 발동)
	#ifdef __XITEM0914
		{
			ItemProp *pAttackerHandItemProp = m_pAttacker->GetActiveHandItemProp();
			if( pAttackerHandItemProp )
//			if( m_pAttacker->IsPlayer() )
			{
				DWORD dwActiveSkill		 = pAttackerHandItemProp->dwActiveSkill;
				DWORD dwActiveSkillLevel = 1;
//				dwActiveSkill = SI_MAG_WATER_ICEMISSILE;
				if(  dwActiveSkill != NULL_ID )	// 공격자의 무기에 발동마법이 있다.
				{
					if( pAttackerHandItemProp->dwActiveSkillRate == NULL_ID ||		// = 면 100%
						xRandom(100) < pAttackerHandItemProp->dwActiveSkillRate )	// 발동확률에 걸렸는가.
					{
						m_pAttacker->DoActiveSkill( dwActiveSkill, 1, m_pDefender );		// dwActiveSkill Lv1이 발동됨.
//						m_pAttacker->CreateSkillEffect( m_pDefender->GetId(), dwActiveSkill, dwActiveSkillLevel );	// 일단은 1레벨로
//						g_UserMng.AddCreateSkillEffect( m_pAttacker, m_pDefender->GetId(), dwActiveSkill, dwActiveSkillLevel );		// m_pAttacker중심으로 클라로 보내줌.
					}
				}
			}
		}
	#endif // xItem0914	

	} // AF_GENERIC
 #ifdef __XSKILL0425
	if( m_dwAtkFlags & (AF_MELEESKILL | AF_MAGICSKILL) )	// 스킬공격이 시도될때
	{
		ItemProp* pSkillProp;
		AddSkillProp *pAddSkillProp;
		m_pAttacker->GetSkillProp( &pSkillProp, &pAddSkillProp, nSkill, pInfo->GetSkillLevel(), "ProcessAbnormal" );
		DWORD dwActiveSkill = pAddSkillProp->dwActiveSkill;
		if( dwActiveSkill != NULL_ID )		// 추가 발동 스킬이 있다.
		{
			if( pAddSkillProp->dwActiveSkillRate == NULL_ID ||
				xRandom(100) < pAddSkillProp->dwActiveSkillRate )	// 발동확률에 걸렸는가.
			{
				m_pAttacker->DoActiveSkill( dwActiveSkill, pAddSkillProp->dwSkillLvl, m_pDefender );	// 발동
			}
		}
		
	}
 #endif // xSkill0425
	
 #ifndef __XSKILL1216	
	// 스킬로 맞은 것일때.
	if( IsSkillAttack( pInfo->dwAtkFlags ) )	// 스킬 공격
	{
		ItemProp* pSkillProp = prj.GetSkillProp( nSkill );		// 스킬의 프로퍼티꺼냄
		if( pSkillProp->dwExeTarget == EXT_MAGICATKSHOT 
  #ifdef __XSKILL0425
			|| pSkillProp->dwExeTarget == EXT_MAGICSHOT 
  #endif
			)		// 원거리 스킬에 맞은것일때.
		{
			LPSKILL pSkill = m_pAttacker->GetSkill( nSkill );
			AddSkillProp* pAddSkillProp = prj.GetAddSkillProp( pSkillProp->dwSubDefine, pSkill->dwLevel );
			if( pAddSkillProp )
			{
  #ifdef __XSKILL1206
				m_pAttacker->DoApplySkill( m_pDefender, pSkillProp, pAddSkillProp );
  #else
				m_pAttacker->ApplyMagicSkill( m_pDefender, pSkill->dwSkill, pSkill->dwLevel, pSkillProp, pAddSkillProp );
  #endif
			}
		}
	}
 #endif // not xSkill1216
#endif // xStun0803
}

// HP 감소 시킴 
int CAttackArbiter::MinusHP( int *pnDamage )
{
	int nHP = m_pDefender->GetHitPoint() - *pnDamage;	// HP를 깎는다.
	if( nHP <= 0 )
	{
		if( m_pDefender->m_dwMode & MATCHLESS2_MODE )	// HP가 0미만으로 떨어졌는데 반무적 상태냐
			nHP = 1;									// hp를 1로 복구해줌
		else
			nHP = 0;									// 반무적 아니면 걍 죽는게 맞다.
		*pnDamage = m_pDefender->GetHitPoint() - nHP;
	}
	else	
	{
		int nActionHPRate = m_pDefender->GetAdjParam( DST_AUTOHP );							// 발동 HP율
		if( nActionHPRate > 0 )
		{
			float fHPPercent = (float)nHP / m_pDefender->GetMaxHitPoint();					// 현재 HP의 퍼센트 율
			if( fHPPercent <= (nActionHPRate / 100.0f) )									// 현재 HP가 발동HP이하가 되면
			{
				float fAddHP = m_pDefender->GetChgParam( DST_AUTOHP ) / 100.0f;				// 회복시킬 HP율
				int nAddHP = m_pDefender->GetMaxHitPoint() * fAddHP;						// MaxHP의 일정비율을 취함.
				nHP += nAddHP;
				m_pDefender->SetPointParam( DST_HP, nHP );									// HP증가.
				g_UserMng.AddCreateSfxObj( m_pDefender, XI_GEN_CURE01 );					// 회복 효과 발생.
#ifdef __XITEMBUFF
				m_pDefender->m_SkillState.RemoveSkillInfluence( BUFF_SKILL, SI_ASS_HEAL_PREVENTION );	// 해제.				
#else
				m_pDefender->m_SkillState.RemoveSkillInfluence( SI_ASS_HEAL_PREVENTION );	// 해제.				
#endif
			}
		}
	}

	return nHP;
}

// 흡혈 
void CAttackArbiter::StealHP( int nDamage )
{
#ifdef __XSKILL0806
	ItemProp *pHandItem = m_pAttacker->GetActiveHandItemProp();
	if( pHandItem )
	{
		if( pHandItem->dwDestParam1 == DST_CHR_STEALHP )					// 들고 있던 무기에 흡혈 옵션이 있으면
		{
			int nStealHP = nDamage * (pHandItem->nAdjParamVal1 / 100.0f);	// 실제가격한 데미지의 %를 취함.
			m_pAttacker->SetDestParam( DST_HP, nStealHP, 0 );				// 공격자에게 흡혈HP를 줌.
		}
	}
#endif	//__XSKILL0806
}




// (PK가능 && 공격자 피격자 모두 플레이어 && 양쪽모두 슬로터가 아니면) 공격자를 범죄자로 설정 
void CAttackArbiter::SetCrime()
{
	if( !g_eLocal.GetState( EVE_18 ) )		// only 18세 서버
		return;

	if( !g_eLocal.GetState( EVE_PK ) )
		return;

	// __NPP_050308 이 들어가면 의미 없음
	if( m_pDefender->IsPlayer() && m_pAttacker->IsPlayer() )	// 양쪽다 플레이어 일때.
	{
		// 맞은 나도 착한넘이고 때린넘도 착한넘이었을때.
		if( m_pDefender->IsChaotic() == FALSE && m_pDefender->m_tmCrime == 0 && m_pAttacker->IsChaotic() == FALSE )	
		{
			m_pAttacker->m_tmCrime = timeGetTime();	//어태커를 범죄자로 설정
			g_UserMng.AddHdr( m_pAttacker, SNAPSHOTTYPE_CRIME );
		}
	}
}

// 공격당하고 데미지를 입을 경우 처리 
void CAttackArbiter::OnDamaged( int nDamage )
{
	m_pDefender->SetDamagedMotion( m_pAttacker, m_dwAtkFlags );

	g_UserMng.AddDamage( m_pDefender, GETID( m_pAttacker ), nDamage, m_dwAtkFlags );

	// (PK가능 && 공격자 피격자 모두 플레이어 && 양쪽모두 슬로터가 아니면) 공격자를 범죄자로 설정 
	SetCrime();	

#ifdef __POSTAIMSG1008
	m_pAttacker->PostAIMsg( AIMSG_DSTDAMAGE, m_pDefender->GetId() );
#else	// __POSTAIMSG1008
	m_pAttacker->SendAIMsg( AIMSG_DSTDAMAGE, m_pDefender->GetId() );
#endif	// __POSTAIMSG1008
}

// 공격당하고 죽는 경우 처리 
void CAttackArbiter::OnDied()
{
    const BOOL deathRecordPrepared=m_pDefender->PrepareDeathRecordV1();
	m_pDefender->SubPVP( m_pAttacker );					// m_pDefender가 죽고난 후 슬로터관련 처리.

	OnDiedSchoolEvent();

	if( m_pDefender->IsNPC() && m_pDefender->IsDie() )	 
	{
		m_pDefender->Delete();							// 일단 땜빵... 이런경우는 걍 없애자.
		return;
	}

#ifdef __XBOSS1
	if( m_pDefender->m_dwIndex == MI_CLOCKWORK1 )
		m_pDefender->SubAroundExp( m_pAttacker, 50.0f );		// 반경50미터 이내에는 다 경험치 나눠가짐.
	else
#endif // __XBOSS1
		m_pAttacker->SubExperience( m_pDefender );		// m_pDefender를 죽이고 난후의 m_pAttacker 경험치 처리.

#ifdef __NPP_050308
	m_pDefender->DropItemByDied( m_pAttacker );
#else __NPP_050308
	m_pDefender->DropItem( m_pAttacker );				// 몬스터였다면 아이템 드랍.
#endif // __NPP_050308

#ifdef __X0909
	m_pAttacker->m_nAtkCnt = 0;							// 타겟을 죽였으면 공격자의 어택카운트 클리어
#endif	// __X0909
    const BOOL collectionKill=m_pDefender->IsNPC() &&
        m_pDefender->m_collectionNaturalRegion && !m_pDefender->IsDie() &&
        IsValidObj(m_pAttacker) && m_pAttacker->IsPlayer() &&
        m_pAttacker->GetWorld()==m_pDefender->GetWorld();
    const int died=m_pDefender->DoDie( m_pAttacker, m_dwMsg, deathRecordPrepared );
    // Once per confirmed monster death, never for a player death or duplicate callback.
    if(died&&m_pDefender->IsNPC()&&IsValidObj(m_pAttacker)&&m_pAttacker->IsPlayer()&&m_pAttacker->IsLive()){
        CMover* p=m_pAttacker;
        int amount=StatPortV15::Recovery(p->GetParam(DST_KILL_HP,0),p->GetMaxOriginHitPoint(),p->GetParam(DST_KILL_HP_RATE,0));
        int credit=StatPortV15::Credit(p->GetHitPoint(),p->GetMaxHitPoint(),amount);
        if(credit>0)p->SetDestParam(DST_HP,credit,0);
        amount=StatPortV15::Recovery(p->GetParam(DST_KILL_MP,0),p->GetMaxOriginManaPoint(),p->GetParam(DST_KILL_MP_RATE,0));
        credit=StatPortV15::Credit(p->GetManaPoint(),p->GetMaxManaPoint(),amount);
        if(credit>0)p->SetDestParam(DST_MP,credit,0);
        amount=StatPortV15::Recovery(p->GetParam(DST_KILL_FP,0),p->GetMaxOriginFatiguePoint(),p->GetParam(DST_KILL_FP_RATE,0));
        credit=StatPortV15::Credit(p->GetFatiguePoint(),p->GetMaxFatiguePoint(),amount);
        if(credit>0)p->SetDestParam(DST_FP,credit,0);
    }
    if(died && collectionKill)
        ((CUser*)m_pAttacker)->RecordCollectionKill(m_pDefender);

	m_pAttacker->ClearDestObj();						// 목표를 죽였으면 이동목표도 클리어.
}

// 스쿨이벤트 처리 
void CAttackArbiter::OnDiedSchoolEvent()
{
#ifdef __SCHOOL0701
	#ifdef  __SCHOOL0719
	if( g_eLocal.GetState( EVE_SCHOOL_BATTLE ) == SBS_START2 )	// '/sbstart2'에서만 피격
	#else	  // __SCHOOL0719
	if( g_eLocal.GetState( EVE_SCHOOL_BATTLE ) >= SBS_START )
	#endif  // __SCHOOL0719
	{
		if( m_pDefender->m_dwAuthorization < AUTH_GAMEMASTER )
		{
	#ifdef  __SCHOOL0719
			if( !m_pDefender->IsMode( OBSERVE_MODE ) )
			{
				g_GuildMng.m_AddRemoveLock.Enter( theLineFile );
				CGuild* pGuild	= m_pDefender->GetGuild();
				if( pGuild )
					pGuild->m_nDead++;	
				g_GuildMng.m_AddRemoveLock.Leave( theLineFile );
			}
	#endif  // __SCHOOL0719
			m_pDefender->SetMode( OBSERVE_MODE );
			g_UserMng.AddModifyMode( (CUser*)m_pDefender );
		}

	#ifdef __SCHOOL0722
		static EVENTITEM eventitem[3] =
		{
			II_GEN_FOO_INS_HOTDOG,		12,
			II_GEN_REF_REF_TENTH,		7,
			II_GEN_POT_DRI_VITAL900,	7,
		};

		int i = 0;
for( i = 0; i < 3; i++ )
		{
			CItemElem* pItemElem		= new CItemElem;
			pItemElem->m_dwItemType		= ITYPE_ITEM;
			pItemElem->m_dwItemId		= eventitem[i].dwIndex;
			pItemElem->m_nItemNum		= eventitem[i].dwPrabability;	
			pItemElem->m_nHitPoint		= pItemElem->GetProp()->dwEndurance;
			pItemElem->m_dwSerialNumber	= xRand();

			CItem* pItem		= new CItem;
			pItem->m_pItemBase	= pItemElem;
			pItem->SetIndex( D3DDEVICE, pItemElem->m_dwItemId );
			pItem->SetPos( m_pDefender->GetPos() );
			pItem->SetAngle( xRandom( 360 ) );
			m_pDefender->GetWorld()->AddObj( pItem, TRUE );
		}
	#endif	// __SCHOOL0722
	}
#endif	// __SCHOOL0701
}

BYTE CAttackArbiter::GetHandFlag( void )
{
	BYTE cbHandFlag = 0x01;				// 디폴트는 오른손이다 .

#ifdef __ACROBAT_0504
	if( m_dwAtkFlags & AF_RANGE )		// 활의 경우 무조건 오른손 
		return cbHandFlag;
#endif

	if( m_dwAtkFlags & AF_GENERIC )		// 평타일땐
	{
		cbHandFlag = m_nParam & 0x03;	// 하위 2비트를 빼오면 오른손으로 친건지 왼손으로친건지 나온다.
		if( cbHandFlag == 0 )	
			cbHandFlag = 0x01;			// 값이 없으면 디폴트는 오른손
	}

	return cbHandFlag;
}

