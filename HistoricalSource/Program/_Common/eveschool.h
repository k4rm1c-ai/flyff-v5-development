#ifndef __EVE_SCHOOL_H__
#define	__EVE_SCHOOL_H__

#include "guild.h"

#ifdef __SCHOOL0722
#define	MAX_SCHOOL	10
#else	// __SCHOOL0722
#define	MAX_SCHOOL	5
#endif	// __SCHOOL0722

enum
{
	SBS_END, SBS_READY, SBS_START, SBS_START2,
};

typedef	struct	_SCHOOL_ENTRY
{
	u_long	id;
	char	lpName[MAX_G_NAME];
	int		nSurvivor;
	int		nSize;
	int		nLevel;
#ifdef __SCHOOL0719
	int		nDead;
#endif	// __SCHOOL0719
	_SCHOOL_ENTRY()
		{	
			id	= 0;
			*lpName	= '\0';
			nSurvivor	= 0;
			nSize	= 0;
			nLevel = 0;
#ifdef __SCHOOL0719
			nDead	= 0;
#endif	// __SCHOOL0719
		};
}
SCHOOL_ENTRY, *PSCHOOL_ENTRY;

class CGuildMng;

class	CEveSchool
{
public:
	CGuildMng*	m_pSchoolMng;
	D3DXVECTOR3	m_avPos[MAX_SCHOOL];
	D3DXVECTOR3	m_vDefault;
#ifdef __SCHOOL0719
	DWORD	m_dwsbstart2;
#endif	// __SCHOOL0719
public:
	CEveSchool();
	~CEveSchool()	{}

	BOOL	Ready( void );
	BOOL	Start( void );
	BOOL	Start2( void );
	BOOL	End( void );
	BOOL	Report( void );

	BOOL	LoadPos( LPCSTR lpszFileName );
	D3DXVECTOR3		GetPos( u_long id );
	D3DXVECTOR3		GetPos( void )	{	return m_vDefault;	}

	static	CEveSchool* GetInstance();
};
#endif	// __EVE_SCHOOL_H__