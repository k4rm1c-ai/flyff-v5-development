#include "stdafx.h"
#include "defineObj.h"
#include "project.h"
#include "company.h"
#include "lang.h"
#ifdef __NEWGUILD
#include "guild.h"
extern	CGuildMng	g_GuildMng;
#endif	// __NEWGUILD
extern	CCompanyMng		g_CompanyMng;

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

CProject::CProject()
{
	memset( m_apszWorld, 0, sizeof(TCHAR) * 64 * MAX_WORLD );
//	int i = 0;
//for( i = 0; i < MAX_WORLD; i++ )
//		m_apszWorld[i][0]	= '\0';
	m_mapII.SetSize( 128, 128, 128 );
	m_nLanguage = LANG_KOR;
	m_nMoverPropSize = 0;
//	m_pPropMover = new MoverProp[MAX_PROPMOVER];
	m_pPropMover = (MoverProp*)::VirtualAlloc( NULL, sizeof(MoverProp) * MAX_PROPMOVER, MEM_COMMIT, PAGE_READWRITE );

	m_fItemDropRate = 1.0f;
	m_fGoldDropRate = 1.0f;
	m_fMonsterExpRate = 1.0f;
	m_fMonsterHitRate = 1.0f;
	m_fShopCost	= 1.0f;
#ifdef __S1108_BACK_END_SYSTEM
	m_fMonsterRebirthRate = 1.0f;	
	m_fMonsterHitpointRate = 1.0f;	
	m_fMonsterAggressiveRate = 0.2f;
	m_fMonsterRespawnRate = 1.0f;
	m_bBaseGameSetting = FALSE;
	m_nMonsterRespawnSize = 0;
	m_nMonsterPropSize = 0;
	m_nAddMonsterRespawnSize = 0;
	m_nAddMonsterPropSize = 0;
	m_nRemoveMonsterPropSize = 0;
	m_bBackEndSystem = FALSE;
	ZeroMemory( m_chBackEndSystemTime, sizeof( m_chBackEndSystemTime ) );
	ZeroMemory( m_chBackEndSystemChatTime, sizeof( m_chBackEndSystemChatTime ) );
	ZeroMemory( m_chGMChat, sizeof( m_chGMChat ) );
#endif // __S1108_BACK_END_SYSTEM
}

CProject::~CProject()
{
	for( CMapStrToPtr::iterator i	= m_mapBeginPos.begin(); i != m_mapBeginPos.end(); ++i )
		delete (BEGINPOSARR*)i->second;
	if( m_pPropMover )
		::VirtualFree( m_pPropMover, sizeof(MoverProp) * MAX_PROPMOVER, MEM_DECOMMIT );
}

int SortJobSkill( const void *arg1, const void *arg2 )
{
	ItemProp* pItemProp1 = *(ItemProp**) arg1;
	ItemProp* pItemProp2 = *(ItemProp**) arg2;
	if( pItemProp1->dwReqDisLV < pItemProp2->dwReqDisLV )
		return -1;
	if( pItemProp1->dwReqDisLV >= pItemProp2->dwReqDisLV )
		return 1;
	return 0;
}

BOOL CProject::OpenProject( LPCTSTR lpszFileName )
{
	CScanner s;
	if( s.Load( lpszFileName )	== FALSE )
		return FALSE;

	_tcscpy( m_szPrjFile, lpszFileName );
	::GetCurrentDirectory( MAX_PATH, m_szPrjPath );
	_tcscat( m_szPrjPath, "\\" );

	do {
		s.GetToken();

		if( s.Token == _T( "define" ) || s.Token == _T( "localDef" ) )
		{
			s.GetToken();
			CScript script;
			if( script.Load( s.Token ) == TRUE && !script.PreScan(FALSE) ) return FALSE;
		}
/*
		else if( s.Token == _T( "beginItem" ) )
		{
			s.GetToken();
			LoadBeginItem( s.token );
		}
*/
		else if( s.Token == _T( "propItem" ) )
		{
			s.GetToken();
			LoadPropItem( s.token, &m_aPropItem );
/*
			int i = 0;
for( i = 0; i < m_aPropItem.GetSize(); i++ )
			{
				ItemProp* pItemProp	= (ItemProp*)m_aPropItem.GetAt( i );
				if( pItemProp && pItemProp->dwItemKind3 != NULL_ID )
//					if( pItemProp->m_nRootId != -1 )
					m_itmeKindAry[pItemProp->dwItemKind3].Add( pItemProp );
			}
*/
		}
		else if( s.Token == _T( "propMover" ) )
		{
			s.GetToken();
			LoadPropMover( s.token );
		}
		else if( s.Token == _T( "propSkill" ) )
		{
			s.GetToken();
			LoadPropItem( s.token, &m_aPropSkill );
			memset( m_aJobSkillNum, 0, sizeof(m_aJobSkillNum ) );
			int i = 0;
for( i = 1; i < m_aPropSkill.GetSize(); i++ )
			{
				ItemProp* pItemProp	= (ItemProp*)m_aPropSkill.GetAt( i );
				if( pItemProp )
				{
					if( pItemProp->dwItemKind2 == -1 )
					{
						Error( "ItmeProp(%s) dwItemKind2 = -1", pItemProp->szName );
					}
#ifndef __11_MONTH_JOB_PRO
					if( pItemProp->dwReqDisLV < 41 )
#endif // __11_MONTH_JOB_PRO
					{
						ItemProp** apJobSkill	= m_aJobSkill[pItemProp->dwItemKind2];
						apJobSkill[m_aJobSkillNum[pItemProp->dwItemKind2]]	= pItemProp;
						m_aJobSkillNum[pItemProp->dwItemKind2]++;
					}
				}
				else
				{
					TRACE( "PropSkill Prop NULL SkillIndex = %d\n", i );
				}
			}
//			sort
			for( i = 0; i < MAX_JOB; i++ )
			{
				ItemProp** apJobSkill	= m_aJobSkill[i];
				qsort( (void*)apJobSkill, (size_t)m_aJobSkillNum[i], sizeof(ItemProp*), SortJobSkill );
			}
		}
		else if( s.Token == _T( "world" ) )
		{
			#ifndef __AEONCRM
			s.GetToken();
			LoadDefOfWorld( s.token );
			#endif // __AEONCRM
		}
		else if( s.Token == _T( "expTable" ) )
		{
			s.GetToken();
			LoadExpTable( s.token );
		}
	}	while( s.tok != FINISHED );

#ifndef __AEONCRM
	LoadBeginPos();
	LoadJobItem( _T( "jobItem.inc" ) );
#else // __AEONCRM
	LoadPropQuest( _T( "propQuest.inc" ) );
#endif // __AEONCRM

#ifdef __CONV_SKILL_11_MONTH_JOB1
	LoadPropAddSkill( _T( "propSkillAdd.csv" ) );
#endif // __CONV_SKILL_11_MONTH_JOB1
	CScript::m_globalDef.Free();
	return TRUE;
}

void CProject::LoadBeginPos( void )
{
	WIN32_FIND_DATA ffdFoundData; 
	HANDLE hFound;
	CHAR lpFileName[MAX_PATH];

	BOOL bDoneWithHandle	= FALSE;
	hFound	= FindFirstFile( MakePath( DIR_WORLD, "*.*" ), (LPWIN32_FIND_DATA)&ffdFoundData );
	
	if( (HANDLE)( -1 ) == hFound )
		bDoneWithHandle	= TRUE;

	D3DXVECTOR3 vPos;
	DWORD dwIndex;

	while( !bDoneWithHandle )
	{
		if( ( FILE_ATTRIBUTE_DIRECTORY & ffdFoundData.dwFileAttributes ) && ( 0 != strcmp( ".", ffdFoundData.cFileName ) ) && ( 0 != strcmp( "..", ffdFoundData.cFileName ) ) )
		{
			sprintf( lpFileName, "%s%s\\%s.rgn", DIR_WORLD, ffdFoundData.cFileName, ffdFoundData.cFileName );
			CScanner s;
			if( s.Load( lpFileName ) == TRUE )
			{
				s.GetToken();
				while( s.tok != FINISHED )
				{
					if( s.Token == _T( "region" ) ||  s.Token == _T( "region2" ) || s.Token == _T( "region3" ) )
					{
						BOOL bNewFormat = FALSE;
						BOOL bNewFormat3 = FALSE;
						if( s.Token == _T( "region2" ) )
							bNewFormat = TRUE;
						if( s.Token == _T( "region3" ) )
						{
							bNewFormat3 = TRUE;
							bNewFormat = TRUE;
						}

						s.GetNumber();	// type
						dwIndex		= s.GetNumber();
						vPos.x	= s.GetFloat();
						vPos.y	= s.GetFloat();
						vPos.z	= s.GetFloat();
						s.GetNumber();	s.GetNumber(); s.GetToken();	s.GetToken();	s.GetToken();	// attribute, id, script, music, sound
						s.GetToken();	s.GetFloat();	s.GetFloat();	s.GetFloat();	// teleport
						s.GetNumber();	s.GetNumber();	s.GetNumber();	s.GetNumber();	// rect
						s.GetToken();	s.GetNumber();	// key, target
#ifdef __N_TRIGGER_AREASET_050203
						if( bNewFormat3 )
						{
							s.GetNumber(); s.GetNumber(); s.GetNumber(); s.GetNumber(); s.GetNumber();
							s.GetNumber(); s.GetNumber(); s.GetNumber(); s.GetNumber(); s.GetNumber();
							s.GetNumber();
						}
#endif // __N_TRIGGER_AREASET_050203
						if( bNewFormat == FALSE )
						{
							char cbDesc	= s.GetNumber();	// size
							int i = 0;
for( i = 0; i < cbDesc; i++ )
								s.GetToken();	// desc
						}
						else
						{
							s.GetToken(); // get "title"
							BOOL bDesc = s.GetNumber();
							if( bDesc )
							{
								CString string;
								s.GetToken(); // {
								do
									s.GetToken(); 
								while( *s.token != '}' );
							}
							s.GetToken(); // get "desc"
							bDesc = s.GetNumber();
							if( bDesc )
							{
								CString string;
								s.GetToken(); // {
								do
									s.GetToken(); 
								while( *s.token != '}' );
							}
						}
						if( RI_BEGIN == dwIndex ) 
						{
							strlwr( ffdFoundData.cFileName );
							AddBeginPos( ffdFoundData.cFileName, vPos );
						}
					}
					else if( s.Token == _T( "respawn" ) )
					{
						// type, index, x, y, z, cb, time, left, top, right, bottom
						s.GetNumber();	s.GetNumber();	s.GetFloat();	s.GetFloat();	s.GetFloat();	s.GetNumber();	s.GetNumber();
//#ifdef __VACTIVEATTACK
						s.GetNumber();	// m_nActiveAttackNum
//#endif	// __VACTIVEATTACK
						s.GetNumber();	s.GetNumber();	s.GetNumber();	s.GetNumber();
					}
					s.GetToken();
				}
			}
		}
		bDoneWithHandle
			= !FindNextFile( hFound, (LPWIN32_FIND_DATA)&ffdFoundData );
	}
	FindClose( hFound );
}

void CProject::AddBeginPos( const CHAR* lpszWorld, const D3DXVECTOR3 & vPos )
{
	// 맵이름으로 배열 찾기, 맵이름 없으면, 생성해서 넣은뒤, 첫번째 포스 배열에 좌표 넣기,

	CMapStrToPtr::iterator i	= m_mapBeginPos.find( lpszWorld );
	if( i == m_mapBeginPos.end() )
	{
		LPBEGINPOSARR lpBeginPosArr	= new BEGINPOSARR;
		lpBeginPosArr->uSize	= 0;
		lpBeginPosArr->avPos[lpBeginPosArr->uSize++]	= vPos;
		m_mapBeginPos[lpszWorld]	= (void*)lpBeginPosArr;
	}
	else
	{
		LPBEGINPOSARR lpBeginPosArr		= (LPBEGINPOSARR)i->second;
		lpBeginPosArr->avPos[lpBeginPosArr->uSize++]	= vPos;
	}
}

BOOL CProject::GetRandomBeginPos( DWORD dwWorldID, D3DXVECTOR3* pvOut )
{
	char* lpszWorld
		= m_apszWorld[dwWorldID];

	CMapStrToPtr::iterator i	= m_mapBeginPos.find( lpszWorld );
	if( i != m_mapBeginPos.end() )
	{
		LPBEGINPOSARR lpBeginPosArr		= (LPBEGINPOSARR)i->second;
		*pvOut	= lpBeginPosArr->avPos[xRandom( lpBeginPosArr->uSize )];
		return TRUE;
	}
	return FALSE;
}

BOOL CProject::LoadDefOfWorld( LPCTSTR lpszFileName )
{
	CScript s;
	if( s.Load( lpszFileName ) == FALSE )
		return( FALSE );

	int nBrace	= 1;
	s.SetMark();
	int i	= s.GetNumber();	// folder or id

	while( nBrace )
	{
		if( MAX_WORLD <= i )
			Message( "Error LoadDefOfWorld i = %d Max값보다 많음", i );

		if( *s.token == '}' || s.tok == FINISHED )
		{
			nBrace--;
			if( nBrace > 0 )
			{
				s.SetMark();
				i	= s.GetNumber();	// folder or id
				continue;
			}
			if( nBrace == 0 )
				continue;
		}
		s.GetToken();		// { or filename
#ifdef __NPP_050308
		if( s.Token == "SetTitle" )
		{
			s.GetToken(); // (
			strcpy(	m_apszWorldName[i], GetLangScript( s ) );
		}
		else
		{
			s.GoMark();
			i	= s.GetNumber(); // id
			
			s.GetToken();		// filename
			_tcscpy( m_apszWorld[i], s.token );
			_tcslwr( m_apszWorld[i] );
		}
#else // __NPP_050308
		if( *s.token == '{' )
		{
			nBrace++;
			s.SetMark();
			i	= s.GetNumber(); // id
			continue;
		}
		else
		{
			s.GoMark();
			i	= s.GetNumber(); // id
		}
		
		s.GetToken();		// filename
		_tcscpy( m_apszWorld[i], s.token );
		_tcslwr( m_apszWorld[i] );
#endif // __NPP_050308
		s.SetMark();
		i	= s.GetNumber();	// texture fileName
	}

	return( TRUE );
}

BOOL CProject::LoadExpTable( LPCTSTR lpszFileName )
{
#ifdef __DBSERVER
	CScript s;
	if( s.Load( lpszFileName ) == FALSE )
		return FALSE;
	int i	= 0;
	
	s.GetToken();	// subject or FINISHED
	while( s.tok != FINISHED )
	{
		i	= 0;
		if( s.Token == _T( "expCompany" ) )
		{
#ifdef __NEWGUILD
			CGuildTable::GetInstance().ReadBlock( s );
#else 
			s.GetToken();	// {
			int nExp, nPenya, cbMax;
			nExp	= s.GetNumber();
			while( *s.token != '}' )
			{
				nPenya	= s.GetNumber();
				cbMax	= s.GetNumber();
#ifdef __J0103
				g_CompanyMng.AddExpTable( nExp, nPenya, cbMax );
#endif	// __J0103
				nExp	= s.GetNumber();
			}
#endif // __NEWGUILD
		}
#ifdef __Y0423
		else if( s.Token == _T( "expJobLevel" ) )
		{
			i	= 15;
			ZeroMemory( m_aExpJobLevel, sizeof(m_aExpJobLevel) );
			s.GetToken();	// {
			DWORD dwVal		= s.GetNumber();
			while( *s.token != '}' )
			{
				m_aExpJobLevel[i++]		= dwVal;
				s.GetNumber();
				dwVal	= s.GetNumber();
			}
		}
#endif	// __Y0423
#ifdef __CONV_SKILL_11_MONTH_JOB1
		else
		if( s.Token == _T( "expSkill" ) )
		{
			DWORD dwVal;
			int i = 0;
			ZeroMemory( m_aExpSkill, sizeof( m_aExpSkill ) );
			s.GetToken(); // { 
			dwVal = s.GetNumber();
			while( *s.token != '}' )
			{
				m_aExpSkill[ i++ ] = dwVal;
				dwVal = s.GetNumber();
			}
		}
#endif // __CONV_SKILL_11_MONTH_JOB1
		else if( s.Token == _T( "expParty" ) )
		{
			ZeroMemory( m_aExpParty, sizeof( m_aExpParty ) );
			s.GetToken();	// {
			DWORD dwVal	= s.GetNumber();
			while( *s.token != '}' )
			{
				m_aExpParty[i].Exp	= dwVal;
				m_aExpParty[i++].Point	= s.GetNumber();
				dwVal	= s.GetNumber();
			}
		}
#ifdef __RECOVER0816
		else if( s.Token == _T( "expCharacter" ) )
		{
			ZeroMemory( m_aExpCharacter, sizeof( m_aExpCharacter ) );
			s.GetToken(); // { 
			DWORD dwVal = s.GetNumber();
			while( *s.token != '}' )
			{
				m_aExpCharacter[i].dwExp1 = dwVal;
				m_aExpCharacter[i].dwExp2 = s.GetNumber();
				m_aExpCharacter[i].dwLPPoint = s.GetNumber();
				m_aExpCharacter[i++].dwLimitExp = s.GetNumber();
				dwVal	= s.GetNumber();
			}
		}
#endif	// __RECOVER0816

		s.GetToken();	// type name or }
	}
#endif	// __DBSERVER
	return TRUE;
}

#ifdef __CONV_SKILL_11_MONTH_JOB1
BOOL CProject::LoadPropAddSkill( LPCTSTR lpszFileName )
{
	CScript script;
	if( script.Load( lpszFileName ) == FALSE )
		return FALSE;
	AddSkillProp propAddSkill;
	int i = script.GetNumber( TRUE ); // id
	while ( script.tok != FINISHED )
	{
		propAddSkill.dwID = i;
		propAddSkill.dwName = script.GetNumber( TRUE );
#ifdef __XUZHU
		if( atoi( script.m_strDefine ) != 0 )		// SI_어쩌구로 되어 있었으면 변환하면 0이된다 0이 정상.
			Error( "SkillPropAdd Read Error\nID:%d\nSkillID:%d\ndwAbilityMin:%d\ndwAbilityMax:%d", propAddSkill.dwID, propAddSkill.dwName, propAddSkill.dwAbilityMin, propAddSkill.dwAbilityMax );
		
#endif
		propAddSkill.dwSkillLvl = script.GetNumber( TRUE );
		propAddSkill.dwAbilityMin = script.GetNumber( TRUE );
		propAddSkill.dwAbilityMax = script.GetNumber( TRUE );
		/*
		if( (int)propAddSkill.dwAbilityMin <= -1 || (int)propAddSkill.dwAbilityMax <= -1 )
		{
		Error( "SkillPropAdd Read Error\nID:%d\nSkillID:%d\ndwAbilityMin:%d\ndwAbilityMax:%d", propAddSkill.dwID, propAddSkill.dwName, propAddSkill.dwAbilityMin, propAddSkill.dwAbilityMax );
		return FALSE;
		}
		*/
		propAddSkill.dwAttackSpeed = script.GetNumber( TRUE );
		propAddSkill.dwDmgShift = script.GetNumber( TRUE );
#ifdef __XSKILL1206
		propAddSkill.nProbability = script.GetNumber( TRUE );
#else // __XSKILL1206
		propAddSkill.dwGroggy = script.GetNumber( TRUE );
#endif // __XSKILL1206
		propAddSkill.dwTaunt = script.GetNumber( TRUE );
		propAddSkill.dwDestParam1 = script.GetNumber( TRUE );
		propAddSkill.dwDestParam2 = script.GetNumber( TRUE );
		propAddSkill.nAdjParamVal1 = script.GetNumber( TRUE );
		propAddSkill.nAdjParamVal2 = script.GetNumber( TRUE );
		propAddSkill.dwChgParamVal1 = script.GetNumber( TRUE );
		propAddSkill.dwChgParamVal2 = script.GetNumber( TRUE );
#ifdef __XITEM0914
		propAddSkill.nDestData1[0] = script.GetNumber( TRUE );
		propAddSkill.nDestData1[1] = script.GetNumber( TRUE );
		propAddSkill.nDestData1[2] = script.GetNumber( TRUE );
#endif
		propAddSkill.nReqMp = script.GetNumber( TRUE );
		propAddSkill.nReqFp = script.GetNumber( TRUE );
		propAddSkill.dwSkillReady = script.GetNumber( TRUE );
		//		propAddSkill.dwUseMotion = script.GetNumber( TRUE );
		propAddSkill.dwSkillRange = script.GetNumber( TRUE );
		propAddSkill.dwCircleTime = script.GetNumber( TRUE );
		propAddSkill.dwPainTime  = script.GetNumber( TRUE );
		propAddSkill.dwSkillTime = script.GetNumber( TRUE );
		
#ifdef __Y0603_SKILL_LVUP    
		propAddSkill.dwSkillExp = script.GetNumber( TRUE );
#endif	
		
		propAddSkill.dwExp = script.GetNumber( TRUE );
		propAddSkill.dwComboSkillTime = script.GetNumber( TRUE );
		
		m_aPropAddSkill.SetAtGrow( i, &propAddSkill );
		
		TRACE( "PropAddSkill : %d %d %d\r\n", i, propAddSkill.dwName, propAddSkill.dwSkillLvl );
		i = script.GetNumber( TRUE ); 
#ifdef __XUZHU
		if( atoi( script.m_strDefine ) != 0 )		// SI_어쩌구로 되어 있었으면 변환하면 0이된다 0이 정상.
			Error( "2SkillPropAdd Read Error\nID:%d\nSkillID:%d\ndwAbilityMin:%d\ndwAbilityMax:%d", propAddSkill.dwID, propAddSkill.dwName, propAddSkill.dwAbilityMin, propAddSkill.dwAbilityMax );
		
#endif
	}
	m_aPropAddSkill.Optimize();
	return TRUE;
}
#endif // __CONV_SKILL_11_MONTH_JOB1

#ifndef __AEONCRM
CString CProject::GetLangScript( CScript& script )
{
	CString string;
	int nLang = 0;
	do
	{
		nLang = script.GetNumber(); // lang
		script.GetToken(); // ,
		if( *script.token != ',' )
			script.SntxErr( NULL, 0 );
		script.GetToken(); // string
		if( m_nLanguage == nLang )
			string = script.Token;
		script.GetToken(); // ,
		if( *script.token != ',' && *script.token != ')' )
			script.SntxErr( NULL, 0 );
	} while( *script.token != ')' );
	script.GetToken(); // ;
	if( string.IsEmpty() )
		string = " ";
	return string;
}
#endif // __AEONCRM

CProject	prj;