#include "stdafx.h"
#include "Ship.h"

#ifdef __WORLDSERVER
#include "User.h"
extern	CUserMng	g_UserMng;
#endif


#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define		FRIC_AIR	0.011f		// 비행중 마찰계수

CShip::CShip()
{
	m_dwType	= OT_SHIP;
	m_Act.SetShip( this );
	Init();
}

CShip::~CShip()
{
	Destroy();
}

void CShip::Init( void )
{
	m_pMover = NULL;
	m_vDelta.x = m_vDelta.y = m_vDelta.z = 0;
	m_vAcc.x = m_vAcc.y = m_vAcc.z = 0;
	m_fAccAng = 0;
	m_nCount = 0;
	
}

void CShip::Destroy( void )
{
	Init();
}

void CShip::Control( void )
{
#ifdef __CLIENT
	static BOOL	s_bAcced = 0;
	static BOOL	s_bLefted = 0;
	static BOOL	s_bRighted = 0;
	static BOOL s_bBoarded = 0;
	
	BOOL bAcc = g_bKeyTable[ VK_SPACE ];
	BOOL bLeft = g_bKeyTable[ 'A' ];
	BOOL bRight = g_bKeyTable[ 'D' ];
	BOOL bUp = g_bKeyTable[ 'S' ];
	BOOL bDown = g_bKeyTable[ 'W' ];
	BOOL bBoard = g_bKeyTable[ 'B' ];
	
	if( bAcc && !s_bAcced )		// 가속/정지 토글.
	{
		if( m_Act.GetMoveState() == OBJSTA_FMOVE )		// 전진중이라면
			SendActMsg( OBJMSG_STOP );		// 멈추고
		else
			SendActMsg( OBJMSG_FORWARD );	// 아니라면 전진시작.
	}
	s_bAcced = bAcc;

	if( bLeft )
	{
		SendActMsg( OBJMSG_LTURN );		// 왼쪽으로 턴
	} else
	if( bRight )
	{
		SendActMsg( OBJMSG_RTURN );		// 오른쪽으로 턴.
	} else
	{
		SendActMsg( OBJMSG_STOP_TURN );	// 좌/우키가 안눌려져있다면 회전 정지.
	}

	if( bUp )
	{
		SendActMsg( OBJMSG_LOOKUP );
	} else
	if( bDown )
	{
		SendActMsg( OBJMSG_LOOKDOWN );
	} else
	{
		SendActMsg( OBJMSG_STOP_LOOK );	// 위/아래 키가 안눌려져있다면 상승/하강 정지.
	}

	if( bBoard && !s_bBoarded )			// 배 조종을 해제하기.
	{
		g_pShip = NULL;
		SetMover( NULL );
	}
	s_bBoarded = bBoard;

	
#endif // CLIENT
}

void CShip::Process( FLOAT fElapsedTime )
{
	D3DXMatrixInverse( GetInvTM(), NULL, &m_matWorld );		// 좌표변환이 이뤄지기전 매트릭스로 역행렬을 구해놔야 한다.
	
	D3DXVECTOR3	vPos = GetPos();
	D3DXVECTOR3 vDeltaAccu;

	vDeltaAccu = D3DXVECTOR3(0, 0, 0);		// 누적 벡터는 항상 초기화 해줘야 한다.

#ifdef __X15
	int		i;
	for( i = 0; i < 4; i ++ )
#endif	
	{
		m_Act.Process();			// 오브젝트의 현재움직임 상태를 수행.
		
		m_vDelta += m_vAcc;			// 현재 속도에 새로운 힘을 더함.
		m_vDelta *= (1.0f - FRIC_AIR);
		vDeltaAccu += m_vDelta;		// 서버 15프레임에서만 사용되는 것으로 4번을 누적함.
	}
#ifdef __CLIENT
	FLOAT fLenSq = D3DXVec3Length( &m_vDelta );		// 1/60 sec 속도
	extern int g_nFlySpeed;
	if( m_pMover->IsActiveMover() )
	{
		g_nFlySpeed = (fLenSq * 60.0f) * 60.0f * 60.0f;
		g_nFlySpeed /= 200.0f;
	}
	
#endif	

	vPos += vDeltaAccu;
	SetPos( vPos );
	
	// IA오브젝트는 다른 오브젝트를 태우고 다녀야 하므로
	// 실시간으로 매트릭스가 갱신되어야 한다.
	UpdateLocalMatrix();		


	
}

//////////////////////////////////////////////////////////////////////////
CShipLoop::CShipLoop()
{
	Init();
}

CShipLoop::~CShipLoop()
{
	Destroy();
}

void CShipLoop::Init( void )
{
}

void CShipLoop::Destroy( void )
{
	Init();
}

//
//
//
void CShipLoop::Process( FLOAT fElapsedTime )
{
	D3DXMatrixInverse( GetInvTM(), NULL, &m_matWorld );		// 좌표변환이 이뤄지기전 매트릭스로 역행렬을 구해놔야 한다.
	
	D3DXVECTOR3	vPos = GetPos();
	D3DXVECTOR3 vDeltaAccu;
	FLOAT fAng = GetAngle();
	
	vDeltaAccu = D3DXVECTOR3(0, 0, 0);		// 누적 벡터는 항상 초기화 해줘야 한다.
	
#ifdef __X15
	int		i;
	for( i = 0; i < 4; i ++ )
#endif	
	{
		fAng += 0.1f;		// 왼쪽으로 계속 회전
		AngleToVectorXZ( &m_vAcc, fAng, 0.05f );		// fAng방향으로 추진력발생.
		vDeltaAccu += m_vAcc;		// 서버 15프레임에서만 사용되는 것으로 4번을 누적함.
	}
	
	vPos += vDeltaAccu;
	SetPos( vPos );
	SetAngle( fAng );
	
#ifdef __WORLDSERVER
	if( (m_nCount & 127) == 0 )
		g_UserMng.AddSetPosAngle( this, GetPos(), GetAngle() );
#endif
	
	// IA오브젝트는 다른 오브젝트를 태우고 다녀야 하므로
	// 실시간으로 매트릭스가 갱신되어야 한다.
	UpdateLocalMatrix();		

	m_nCount ++;
}
