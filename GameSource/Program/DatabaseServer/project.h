#ifndef __PROJECT_H__
#define __PROJECT_H__

#include "ProjectCmn.h"

//#ifdef __NEWGUILD
//#include "guild.h"
//#endif

#include <vector>
#include <map>
#include "Mymap.h"
using namespace std;

typedef map< string, void* > CMapStrToPtr;
#define	MAX_WORLD	256
const int MAX_PROPMOVER = 1000;		// MoverProp배열의 최대갯수 

#ifdef __S1108_BACK_END_SYSTEM
#define MAX_RESPAWN 1024
#define MAX_MONSTER_PROP 1024
typedef struct	_MONSTER_RESPAWN
{
	char	szMonsterName[32];
	int		nRespawnIndex;
	D3DXVECTOR3	vPos;
	int		nQuantity;
	int		nAggressive;
	int		nRange;
	int		nTime;
	_MONSTER_RESPAWN()
	{	
		szMonsterName[0] = '\0';
		vPos = D3DXVECTOR3( 0.0f, 0.0f, 0.0f );
		nQuantity = 0;
		nAggressive = 0;
		nRange = 0;
		nTime = 0;
		nRespawnIndex = 0;
	}
}
MONSTER_RESPAWN, *PMONSTER_RESPAWN;

typedef struct _MONSTER_PROP
{
	char	szMonsterName[32];
	int		nHitPoint;
	int		nAttackPower;
	int		nDefence;
	int		nExp;
	int		nItemDrop;
	int		nPenya;
	_MONSTER_PROP()
	{
		szMonsterName[0] = '\0';
		nHitPoint = 0;
		nAttackPower = 0;
		nDefence = 0;
		nExp = 0;
		nItemDrop = 0;
		nPenya = 0;
	}
}
MONSTER_PROP, *PMONSTER_PROP;
#endif // __S1108_BACK_END_SYSTEM

class CScript;

class CProject
{
private:
	CMyMap2<DWORD>	m_mapII;

public:
	ItemProp*	GetItemProp( LPCTSTR lpszItem );
public:
	CFixedArray<ItemProp>	m_aPropSkill;
	CFixedArray<ItemProp>	m_aPropItem  ;
//	CFixedArray<MoverProp>	m_aPropMover;
	int						m_nMoverPropSize;
	MoverProp*				m_pPropMover;	// m_aPropMover배열에 메모리 침범이 있어서 수정함.04.10.14
#if defined(__AEONCRM)
	std::set<int>			m_idPropMover;
#endif	//__AEONCRM

#ifdef __AEONCRM
	CFixedArray< QuestProp >	m_aPropQuest ;
#endif // __AEONCRM
#ifdef __CONV_SKILL_11_MONTH_JOB1
	CFixedArray< AddSkillProp > m_aPropAddSkill;
	DWORD        m_aExpSkill    [ MAX_EXPSKILL     ];
#endif // __CONV_SKILL_11_MONTH_JOB1
	ItemProp*	m_aJobSkill[MAX_JOB][40];
	DWORD	m_aJobSkillNum[MAX_JOB];
	EXPPARTY	m_aExpParty[MAX_PARTYLEVEL];
	EXPCHARACTER m_aExpCharacter[MAX_EXPCHARACTER];

	FLOAT m_fItemDropRate;			// 몬스터 아이템 드롭률
	FLOAT m_fGoldDropRate;			// 몬스터 페냐 드롭률
	FLOAT m_fMonsterExpRate;		// 몬스터 경험치룰
	FLOAT m_fMonsterHitRate;		// 몬스터 공격률
	FLOAT m_fShopCost;				// 상점가격
#ifdef __CONSTANT0401
	FLOAT	m_fSkillExpRate;
#endif	// __CONSTANT0401
#ifdef __S1108_BACK_END_SYSTEM
	FLOAT m_fMonsterRebirthRate;	// 몬스터 리스폰률
	FLOAT m_fMonsterHitpointRate;	// 몬스터 생명력률
	FLOAT m_fMonsterAggressiveRate; // 선공몬스터률
	FLOAT m_fMonsterRespawnRate;	// 몬스터 리스폰률
	BOOL  m_bBaseGameSetting;		// 게임셑팅 완료
	BOOL  m_bBackEndSystem;
	MONSTER_RESPAWN	m_aMonsterRespawn[MAX_RESPAWN];		// Respawn
	MONSTER_RESPAWN n_aAddRespawn[MAX_RESPAWN];
	int				m_nAddMonsterRespawnSize;
	UINT			m_nMonsterRespawnSize;			// Respawn Size
	MONSTER_PROP	m_aMonsterProp[MAX_MONSTER_PROP];	// Monster Prop
	MONSTER_PROP	m_aAddProp[MAX_MONSTER_PROP];	// Monster Prop
	char			m_aRemoveProp[MAX_MONSTER_PROP][32];	// Monster Prop
	int				m_nAddMonsterPropSize;
	int				m_nRemoveMonsterPropSize;
	UINT			m_nMonsterPropSize;		// Monster Prop Size
	char			m_chBackEndSystemTime[15];
	char			m_chBackEndSystemChatTime[15];
	char			m_chGMChat[10][256];
#endif // __S1108_BACK_END_SYSTEM

public:
	int m_nLanguage;
	TCHAR	m_szPrjFile[32];
	TCHAR	m_szPrjPath[MAX_PATH];
	TCHAR	m_apszWorld[MAX_WORLD][64];
#ifdef __NPP_050308
	TCHAR	m_apszWorldName[MAX_WORLD][64];
#endif // __NPP_050308
	vector<BEGINITEM>	m_aryBeginItem;
	CMapStrToPtr	m_mapBeginPos;
	JOBITEM		m_jobItem[MAX_JOBITEM];
#ifdef __Y0423
	DWORD	m_aExpJobLevel[MAX_EXPJOBLEVEL + 1];
#endif	// __Y0423
public:
//	Constructions
	CProject();
	virtual	~CProject();
	BOOL	OpenProject( LPCTSTR lpszFileName );
//	Operations
//	BOOL	LoadBeginItem( LPCTSTR lpszFileName );
	int		GetBeginItemSize( void );
	LPBEGINITEM	GetBeginItem( int nIndex );

	void	LoadBeginPos( void );
	void	AddBeginPos( const char* lpszWorld, const D3DXVECTOR3 & vPos );
	BOOL	GetRandomBeginPos( DWORD dwWorldID, LPD3DXVECTOR3 pvOut );

	BOOL	LoadPropMover( LPCTSTR lpszFileName );
	BOOL	LoadPropItem( LPCTSTR lpszFileName, CFixedArray<ItemProp>* apObjProp );
	BOOL	LoadDefOfWorld( LPCTSTR lpszFileName );
	BOOL	LoadJobItem( LPCTSTR lpszFileName );
#ifdef __AEONCRM
	BOOL    LoadPropQuest_All( LPCTSTR szFileName );
	BOOL    LoadPropQuest( LPCTSTR szFileName, BOOL bOptimize = TRUE );
#endif // __AEONCRM
	CString GetLangScript( CScript& script );
//#ifdef __DBSERVER
#if defined(__DBSERVER) || defined(__AEONCRM) || defined(__VPW)
	BOOL	LoadExpTable( LPCTSTR lpszFileName );
#endif	// __DBSERVER
	ItemProp*	GetItemProp( int nIndex )	{	return m_aPropItem.GetAt( nIndex );	}
//	MoverProp*	GetMoverProp( int nIndex )	{	return( m_aPropMover.GetAt( nIndex ) );	}
	MoverProp*  GetMoverProp  ( int nIndex ) 
	{ 
#ifdef __XDEBUG
		if( nIndex < 0 || nIndex >= m_nMoverPropSize )	{
			LPCTSTR szErr = Error( "CProject::GetMoverProp 범위침범. %d %d", nIndex, m_nMoverPropSize );
			TRACE( szErr );
			return NULL;
		}
#endif
		if(!m_pPropMover || nIndex<0 || nIndex>=m_nMoverPropSize) return NULL;
		return m_pPropMover + nIndex;
	}

	ItemProp*	GetSkillProp( int nIndex )
		{
			if( nIndex < 0 || nIndex >= m_aPropSkill.GetSize() )
				return NULL;
			return m_aPropSkill.GetAt( nIndex ); 
		}
#ifdef __CONV_SKILL_11_MONTH_JOB1
	BOOL LoadPropAddSkill( LPCTSTR lpszFileName );
	AddSkillProp* GetAddSkillProp( DWORD dwSubDefine, DWORD dwLevel )
		{
			int nskillIndex = dwSubDefine + dwLevel - 1;
			if( nskillIndex < 5)
				nskillIndex += 5;
			
	#ifdef __XDEBUG
			if( nskillIndex < 0 || nskillIndex >= m_aPropAddSkill.GetSize() )	{
				Error( "CProject::GetAddSkillProp 범위침범. %d", nskillIndex );
				return 0;
			}
	#endif		
			
			return m_aPropAddSkill.GetAt( nskillIndex );
		}
#endif // __CONV_SKILL_11_MONTH_JOB1
};

inline LPBEGINITEM CProject::GetBeginItem( int nIndex )
	{	return (LPBEGINITEM)&m_aryBeginItem.at( nIndex );	}
inline int CProject::GetBeginItemSize( void )
	{	return m_aryBeginItem.size();	}

inline ItemProp* CProject::GetItemProp( LPCTSTR lpszItem )
{
	DWORD dwID;
	if( m_mapII.Lookup( lpszItem, dwID ) )
		return GetItemProp( dwID );
	return NULL;
}

#endif	// __PROJECT_H__