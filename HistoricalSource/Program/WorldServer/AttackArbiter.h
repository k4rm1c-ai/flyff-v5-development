// AttackArbiter.h: interface for the CAttackArbiter class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_ATTACKARBITER_H__AC3D1A9E_3828_4E22_94B4_DACA62D3AE0E__INCLUDED_)
#define AFX_ATTACKARBITER_H__AC3D1A9E_3828_4E22_94B4_DACA62D3AE0E__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CActionMover;



class CAttackArbiter  
{
public:
	CAttackArbiter( DWORD dwMsg, CMover* pAttacker, CMover* pDefender, DWORD dwAtkFlags, int nParam, BOOL bTarget );
	virtual ~CAttackArbiter();

private:
	DWORD			m_dwMsg;
	CMover*			m_pAttacker;		// 공격자 
	CMover*			m_pDefender;		// 피격자 
	DWORD			m_dwAtkFlags; 
	int				m_nParam;
	BOOL			m_bTarget;			// 타켓팅되었는가? - 광역일 경우 m_bTarget가 FALSE이면 주변에 있는 넘

public:
	int				OnDamageMsgW();

private:
	BOOL			CheckValidDamageMsg();
	int				CalcDamage( ATTACK_INFO* pInfo );
	void			ChanceSkill( int nDestParam, CCtrl *m_pAttacker, CCtrl *m_pDefender );
	void			ProcessAbnormal( int nDamage, ATTACK_INFO* pInfo );
	int				MinusHP( int *pnDamage );
	void			StealHP( int nDamage );
	void			ChangeExpRatio();
	void			SetCrime();
	void			OnDamaged( int nDamage );
	void			OnDied();
	void			OnDiedSchoolEvent();
	int				PostAsalraalaikum( int nSkill );
	BYTE			GetHandFlag( void );
	int				CalcATK( ATTACK_INFO* pInfo );
};


#endif // !defined(AFX_ATTACKARBITER_H__AC3D1A9E_3828_4E22_94B4_DACA62D3AE0E__INCLUDED_)
