#include "stdafx.h"
#include "lang.h"



//#ifndef __DBSERVER
#if !( defined(__DBSERVER) || defined(__AEONCRM)|| defined(__VPW) ) 
 #include "project.h"
#else	// __DBSERVER
 #ifdef __CHINA
  #include "..\DatabaseServerC\project.h"
 #else
  #include "..\DatabaseServer\project.h"
#endif
#endif	// __DBSERVER





/*
job JOB_MERCENARY
{
	sex SEX_FEMALE
	{
		II_AMR_F_MER_HELMET1  
		II_AMR_F_MER_SUIT1    
		II_AMR_F_MER_GAUNTLET1
		II_AMR_F_MER_BOOTS1  
		II_WPN_SWD_BOKKEN
	}
	sex SEX_MALE
	{
		II_AMR_M_MER_HELMET1  
		II_AMR_M_MER_SUIT1    
		II_AMR_M_MER_GAUNTLET1
		II_AMR_M_MER_BOOTS1   
		II_WPN_SWD_BOKKEN
	}
	// item    type item                   num // 10개가 맥스 
	item ITYPE_CARD II_CARD_BLANK          1
	item ITYPE_CARD II_CARD_TEMPLATE       1
	item ITYPE_CUBE II_CUBE_NORMAL         1
	item ITYPE_CUBE II_CUBE_NORMAL         1
	item ITYPE_ITEM II_WPN_AXE_PRACTICE    1
	item ITYPE_ITEM II_WPN_SWD_BOKKEN      1
	item ITYPE_ITEM II_RIDE_BESOM          1
	item ITYPE_ITEM II_FOOD_LOLLIPOP       1
	item ITYPE_ITEM II_POT_REFRESHER_FRIST 1
}
typedef struct tagJOBITEM
{
	DWORD adwMale[ MAX_BEGINEQUIP ][ 2 ];
	BEGINITEM beginItem[ MAX_BEGINITEM ];

} JOBITEM,* LPJOBITEM;
*/

BOOL CProject::LoadJobItem( LPCTSTR lpszFileName )
{
	CScript script;
	if( script.Load( lpszFileName ) == FALSE )
		return FALSE;
	script.GetToken();
	int nJob, nSex, i, j, nItem;
	memset( m_jobItem, 0xff, sizeof( m_jobItem ) );
	while( script.tok != FINISHED )
	{
		if( script.Token == _T( "job" ) )
		{
			nJob = script.GetNumber();
			script.GetToken(); // {
			script.GetToken(); // sex
			j = 0;
			while( script.Token != _T( "}" ) )
			{
				if( script.Token == _T( "sex" ) )
				{
					nSex = script.GetNumber();
					script.GetToken(); // {
					i = 0; nItem = script.GetNumber();
					while( script.Token != _T( "}" ) )
					{
						m_jobItem[ nJob ].adwMale[ i ][ nSex ] = nItem;
						nItem = script.GetNumber();
						i++;
					} 
				}
				if( script.Token == _T( "item" ) )
				{
					m_jobItem[ nJob ].beginItem[ j ].dwItemType = script.GetNumber();
					m_jobItem[ nJob ].beginItem[ j ].dwItemId   = script.GetNumber();
					m_jobItem[ nJob ].beginItem[ j ].dwNum      = script.GetNumber();
					j++;
				}
				script.GetToken();
			}
		}
		script.GetToken();
	}
	return TRUE;
}

#ifdef __AEONCRM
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
		string = "Empty";
	return string;
}
BOOL CProject::LoadPropQuest_All( LPCTSTR lpszFileName )
{
	LoadPropQuest( lpszFileName, FALSE );
	struct _finddata_t c_file;
	TCHAR drive[_MAX_DRIVE], dir[_MAX_DIR], name[ _MAX_FNAME ], ext[_MAX_EXT];
	_splitpath( lpszFileName, drive, dir, name, ext );
	CString string;
	string.Format( "%s%s-*%s", dir, name, ext );
	/* Find first .c file in current directory */
	CFileFinder ff;
	if( ff.FindFirst( string, &c_file ) )
	{
		if( !(c_file.attrib & _A_SUBDIR ) )
		{
			string.Format( "%s%s", dir, c_file.name );
			LoadPropQuest( string, FALSE );
		}
		/* Find the rest of the .c files */
		while( ff.FindNext( &c_file ) )
		{
			//strcpy( name, dir );
			//strcat( name, c_file.name );
			if( !(c_file.attrib & _A_SUBDIR ) )
			{
				string.Format( "%s%s", dir, c_file.name );
				LoadPropQuest( string, FALSE );
			}
		}
		ff.FindClose();
	}	
	m_aPropQuest.Optimize();
	return TRUE;
}
BOOL CProject::LoadPropQuest( LPCTSTR lpszFileName, BOOL bOptimize )
{
#ifndef __AEONCRM
	CScript script;
	if( script.Load( lpszFileName ) == FALSE )
	{
#ifdef __CLIENT		
		MessageBox( g_Neuz.GetSafeHwnd(), "Failed to load Quest properties", "FLYFF", MB_OK );
		ADDERRORMSG( "Failed to load Quest properties" );
#endif //__CLIENT
		return FALSE;
	}

	QuestProp propQuest;
	int nQuest = script.GetNumber();  // id
	while( script.tok != FINISHED )
	{
		ZeroMemory( &propQuest, sizeof( propQuest ) );

		propQuest.m_nBeginCondPreviousQuest = -1;
		propQuest.m_nBeginCondLevelMin = -1;
		propQuest.m_nBeginCondLevelMax = -1;
		propQuest.m_nBeginCondGroup = 0;
		propQuest.m_nBeginCondGroupNum = 0;
		ZeroMemory( propQuest.m_apQuestDialog, sizeof( propQuest.m_apQuestDialog ) );

		//i = script.GetNumber(); 
		script.GetToken();
		int nBlock = 1;
		while( nBlock && script.tok != FINISHED )
		{
			script.GetToken();
			if( script.Token == "{" )			
				nBlock++;
			else
			if( script.Token == "}" )			
				nBlock--;
			else
			if( script.Token == "SetTitle" )
			{
				script.GetToken(); // (
				strcpy(	propQuest.m_szTitle, GetLangScript( script ) );
			}
			else
			if( script.Token == "m_szTitle" )
			{
				script.GetToken(); // (
				script.GetToken();
				strcpy(	propQuest.m_szTitle, script.Token );
			}
			else
			if( script.Token == "SetNPCName" )
			{
				script.GetToken(); // (
//				GetLangScript( script );
				strcpy(	propQuest.m_szNpcName, GetLangScript( script ) );
			}
			else
			if( script.Token == "m_szNPC" )
			{
				script.GetToken();
				script.GetToken();
				//strcpy(	propQuest.m_szNpcName, script.Token );
			}
			else
			// 시작 - 조건 
			if( script.Token == "SetBeginCondLevel" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginCondLevelMin = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nBeginCondLevelMax = script.GetNumber();
			}
			else 
			if( script.Token == "SetBeginCondGroup" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginCondGroup = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nBeginCondGroupNum = script.GetNumber();
			}
			else
			if( script.Token == "SetBeginCondJob" )
			{
				script.GetToken(); // (
				do
				{
					propQuest.m_nBeginCondJob[ propQuest.m_nBeginCondJobNum++ ] = script.GetNumber();
					script.GetToken(); // , or )
				} while( *script.token != ')' && propQuest.m_nBeginCondJobNum < MAX_JOB );

			}
			else
			if( script.Token == "SetBeginCondPreviousQuest" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginCondPreviousQuest = script.GetNumber();
			}
			else
			if( script.Token == "SetBeginCondItem1" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginCondItem1 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nBeginCondItemNum1 = script.GetNumber();
			}
			else 
			if( script.Token == "SetBeginCondItem2" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginCondItem2 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nBeginCondItemNum2 = script.GetNumber();
			}
			else 
			if( script.Token == "SetBeginCondItem3" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginCondItem3 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nBeginCondItemNum3 = script.GetNumber();
			}
			////////////////////////// 시작 - 추가 
			if( script.Token == "SetBeginAddItem1" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginAddItem1 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nBeginAddItemNum1 = script.GetNumber();
			}
			else 
			if( script.Token == "SetBeginAddItem2" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginAddItem2 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nBeginAddItemNum2 = script.GetNumber();
			}
			else 
			if( script.Token == "SetBeginAddItem3" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginAddItem3 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nBeginAddItemNum3 = script.GetNumber();
			}
			else 
			if( script.Token == "SetBeginAddGold" )
			{
				script.GetToken(); // (
				propQuest.m_nBeginAddGold = script.GetNumber();
			}
			else 
			////////////////////////// 종료 - 조건 
			if( script.Token == "SetEndCondItem1" )
			{
				script.GetToken(); // (
				propQuest.m_nEndCondItem1 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nEndCondItemNum1 = script.GetNumber();
			}
			else 
			if( script.Token == "SetEndCondItem2" )
			{
				script.GetToken(); // (
				propQuest.m_nEndCondItem2 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nEndCondItemNum2 = script.GetNumber();
			}
			else 
			if( script.Token == "SetEndCondItem3" )
			{
				script.GetToken(); // (
				propQuest.m_nEndCondItem3 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nEndCondItemNum3 = script.GetNumber();
			}
			else 
			////////////////////////// 종료 - 제거 
			if( script.Token == "SetEndRemoveItem1" )
			{
				script.GetToken(); // (
				propQuest.m_nEndRemoveItem1 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nEndRemoveItemNum1 = script.GetNumber();
			}
			else 
			if( script.Token == "SetEndRemoveItem2" )
			{
				script.GetToken(); // (
				propQuest.m_nEndRemoveItem2 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nEndRemoveItemNum2 = script.GetNumber();
			}
			else 
			if( script.Token == "SetEndRemoveItem3" )
			{
				script.GetToken(); // (
				propQuest.m_nEndRemoveItem3 = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nEndRemoveItemNum3 = script.GetNumber();
			}
			else 
			if( script.Token == "SetEndRemoveGold" )
			{
				script.GetToken(); // (
				propQuest.m_nEndRemoveGold = script.GetNumber();
			}
			else 
			////////////////////////// 종료 - 보상 
			if( script.Token == "SetRewardItem" )
			{
				script.GetToken(); // (
				propQuest.m_nRewardItemIdx = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nRewardItemMin = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nRewardItemMax = script.GetNumber();
			}
			else
			if( script.Token == "SetRewardGold" )
			{
				script.GetToken(); // (
				propQuest.m_nRewardGoldMin = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nRewardGoldMax = script.GetNumber();
			}
			else
			if( script.Token == "SetRewardExp" )
			{
				script.GetToken(); // (
				propQuest.m_nRewardExpMin = script.GetNumber();
				script.GetToken(); // ,
				propQuest.m_nRewardExpMax = script.GetNumber();
			}
			else
			//////////////////////////
			if( script.Token == "SetParam1" )
			{
				script.GetToken(); // (
				propQuest.m_nParam1 = script.GetNumber();
			}
			else
			if( script.Token == "SetParam2" )
			{
				script.GetToken(); // (
				propQuest.m_nParam2 = script.GetNumber();
			}
			else
			if( script.Token == "SetParam3" )
			{
				script.GetToken(); // (
				propQuest.m_nParam3 = script.GetNumber();
			}
			else
			if( script.Token == "SetParam4" )
			{
				script.GetToken(); // (
				propQuest.m_nParam4 = script.GetNumber();
			}
			else
			if( script.Token == "SetDialog" )
			{
				script.GetToken(); // (
				int nNum = script.GetNumber();
				script.GetToken(); // ,
				CString string = GetLangScript( script );
				if( nNum < 32 )
				{
					propQuest.m_apQuestDialog[ nNum ] = new CHAR[ string.GetLength() + 1 ];
					strcpy(	propQuest.m_apQuestDialog[ nNum ], string );
				}
			}
			else
			if( script.Token == "SetLinkCharacter" )
			{
				script.GetToken(); // (
				script.GetToken(); // key
				strcpy( propQuest.m_szLinkChar, script.token );
			}
			else
			if( script.Token == "SetHeadQuest" )
			{
				script.GetToken(); // (
				propQuest.m_nHeadQuest = script.GetNumber();
			}
			else
			if( script.Token == "SetQuestType" )
			{
				script.GetToken(); // (
				propQuest.m_nQuestType = script.GetNumber();
			}
			else
			if( script.Token == "SetRemove" )
			{
				script.GetToken(); // (
				propQuest.m_bNoRemove = !script.GetNumber();
			}

			else
			if( script.Token == "state" )
			{
				int nState = script.GetNumber();
				//int i = script.GetNumber();  // id
				QuestState* pQuestState = &propQuest.m_questState[ nState ];
				script.GetToken(); // key or anything

				int temp=0;


				while( script.Token[0] != '}' )
				{
					temp++;
					
					if( script.Token == "QuestItem" )
					{
						QUESTITEM qi;
						script.GetToken();	// (
						DWORD dwMoverIdx = script.GetNumber();
						qi.dwQuest	= nQuest;//script.GetNumber();
						qi.dwState	= nState;//script.GetNumber();
						script.GetToken();	// ,
						qi.dwIndex	= script.GetNumber();
						script.GetToken();	// ,
						qi.dwProbability	= script.GetNumber();	//
						script.GetToken();	// ,
						qi.dwNumber	= script.GetNumber();	//
						script.GetToken();	// )
						MoverProp* pMoverProp = GetMoverProp( dwMoverIdx );
						pMoverProp->m_QuestItemGenerator.AddTail( qi );	// copy
					}
					else
					if( script.Token == "SetDesc" )
					{
						script.GetToken(); // (
						CString string = GetLangScript( script );
						if( string.GetLength() < 512 ) // null 때문에 255
							strcpy(	pQuestState->m_szDesc, string );
						else
							Error( "LoadPropQuest의 SetDesc 길이 초과");

					}
					else
					if( script.Token == "SetCond" )
					{
						script.GetToken(); // (
						CString string = GetLangScript( script );
						if( string.GetLength() < 255 ) // null 때문에 255
							strcpy(	pQuestState->m_szCond, string );
						else
							Error( "LoadPropQuest의 SetCond 길이 초과");
					}
					else
					if( script.Token == "SetStatus" )
					{
						script.GetToken(); // (
						CString string = GetLangScript( script );
						if( string.GetLength() < 255 ) // null 때문에 255
							strcpy(	pQuestState->m_szStatus, string );
						else
							Error( "LoadPropQuest의 SetStatus 길이 초과");
					}
					script.GetToken(); // key or anything
				}
			}
		}
		m_aPropQuest.SetAtGrow( nQuest, &propQuest );
		nQuest = script.GetNumber();  // id
	}
	if( bOptimize )
		m_aPropQuest.Optimize();
#endif // __AEONCRM
	return TRUE;
}
#endif // __AEONCRM
/*
BOOL CProject::LoadBeginItem( LPCTSTR lpszFileName )
{
	CScript script;
	if( script.Load( lpszFileName ) == FALSE )
		return FALSE;
	int i	= 0;
	BEGINITEM beginItem;
	i	= script.GetNumber();
	while( script.tok != FINISHED )
	{
		beginItem.dwItemType	= i;
		beginItem.dwItemId	= script.GetNumber();
		beginItem.dwNum		= script.GetNumber();
		i	= script.GetNumber();
		m_aryBeginItem.push_back( beginItem );
	}
	return TRUE;
}
*/
#if !defined(__DBSERVER) && !defined(__AEONCRM)
JobProp* CProject::GetJobProp( int nIndex )
{
#ifdef __XDEBUG
	if( nIndex < 0 || nIndex >= MAX_JOB )
	{
		LPCTSTR szErr = Error( "CProject::GetJobProp 범위침범. %d", nIndex );
		ADDERRORMSG( szErr );
		return NULL;
	}
#endif
	return &m_aPropJob[nIndex];
}

// propJob.inc를 읽어들인다.
BOOL CProject::LoadPropJob( LPCTSTR lpszFileName )
{
#ifndef __NEWATTACK0922
	return TRUE;
#endif
	CScript scanner;
	if( scanner.Load( lpszFileName, FALSE ) == FALSE )
	{
#ifdef __CLIENT
		MessageBox( g_Neuz.GetSafeHwnd(), "Failed to load Job properties", "FLYFF", MB_OK );
		ADDERRORMSG( "Failed to load Job properties" );
#endif //__CLIENT
		return FALSE;
	}
	
	while( 1 )
	{
		int nJob = scanner.GetNumber();	
		if( scanner.tok == FINISHED )
			break;

		JobProp* pProperty = &m_aPropJob[nJob];
		pProperty->fAttackSpeed      = scanner.GetFloat();		
		pProperty->fFactorMaxHP      = scanner.GetFloat();		
		pProperty->fFactorMaxMP      = scanner.GetFloat();		
		pProperty->fFactorMaxFP      = scanner.GetFloat();		
		pProperty->fFactorDef        = scanner.GetFloat();		
		pProperty->fFactorHPRecovery = scanner.GetFloat();	
		pProperty->fFactorMPRecovery = scanner.GetFloat();	
		pProperty->fFactorFPRecovery = scanner.GetFloat();	
		pProperty->fMeleeSWD		 = scanner.GetFloat();	
		pProperty->fMeleeAXE		 = scanner.GetFloat();	
		pProperty->fMeleeSTAFF		 = scanner.GetFloat();	
		pProperty->fMeleeSTICK		 = scanner.GetFloat();	
		pProperty->fMeleeKNUCKLE	 = scanner.GetFloat();	
		pProperty->fMagicWAND		 = scanner.GetFloat();	
		pProperty->fBlocking		 = scanner.GetFloat();	
#ifdef __ACROBAT_0504
		pProperty->fMeleeYOYO        = scanner.GetFloat();	
		pProperty->fCritical         = scanner.GetFloat();	
#endif // __ACROBAT_0504
	}
	return TRUE;
}
#endif //!__DBSERVER

BOOL CProject::LoadPropMover( LPCTSTR lpszFileName )
{
	CScript scanner;
	if( scanner.Load( lpszFileName, FALSE ) == FALSE )
	{
#ifdef __CLIENT
		MessageBox( g_Neuz.GetSafeHwnd(), "Failed to load Mover properties", "FLYFF", MB_OK );
		ADDERRORMSG( "Failed to load Mover properties" );
#endif //__CLIENT
		return FALSE;
	}

#if !defined(__AEONCRM)
	std::set<int> checker;
#else	
	std::set<int>& checker = m_idPropMover;
#endif

	TCHAR szLastName[256];
	int i = 0;
	memset( szLastName, 0, sizeof(szLastName) );
	int old;
	while( 1 )
	{
		old = i;
		i = scanner.GetNumber();		// id
		if( scanner.tok == FINISHED )
			break;

		if( i == 0 )
			continue;

		if( i<0 || i>=MAX_PROPMOVER )		// 범위체크 
		{
			Error( "too many mover property or invalid id:%d FILE:%s\n", i, lpszFileName );
			return FALSE;
		}

		if( !checker.insert( i ).second )	// id중복체크 
		{
			Error( "Last read:%s, ID:%d is duplicated. 컬럼이 밀려도 이런에러가 난다. FILE:%s\n", szLastName, i, lpszFileName );
			return FALSE;
		}

		MoverProp* pProperty = &m_pPropMover[i];
		pProperty->dwID	= i;
		
		scanner.GetToken();
		scanner.GetToken();	// korean Name 
		TRACE( "PropMover = %d, %s\n", i, scanner.token );
		_tcscpy( szLastName, scanner.token );
		if( m_nLanguage == LANG_KOR ) _tcscpy( pProperty->szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken();	// english Name 
		if( m_nLanguage == LANG_ENG ) _tcscpy( pProperty->szName, scanner.token );
#ifdef __S0604
		_tcscpy( pProperty->szNameEn, scanner.token );
#endif // __S0604
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Japan Name
		if( m_nLanguage == LANG_JAP ) _tcscpy( pProperty->szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Chinese Name
		if( m_nLanguage == LANG_CHI ) _tcscpy( pProperty->szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Thailand  Name
		if( m_nLanguage == LANG_THA ) _tcscpy( pProperty->szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Taiwan  Name
		if( m_nLanguage == LANG_TWN ) _tcscpy( pProperty->szName, scanner.token );
		scanner.GetToken();

//#ifndef __DBSERVER
#if !( defined(__DBSERVER) || defined(__AEONCRM) || defined(__VPW) )
		m_mapMVI.SetAt( pProperty->szName, pProperty->dwID );
#ifdef __S0604
		m_mapMVI.SetAt( pProperty->szNameEn, pProperty->dwID );
#endif // __S0604		
#endif	// __DBSERVER

		pProperty->dwAI					= scanner.GetNumber();
		pProperty->dwStr				= scanner.GetNumber();
		pProperty->dwSta				= scanner.GetNumber();
		pProperty->dwDex				= scanner.GetNumber();
		pProperty->dwInt				= scanner.GetNumber();
#ifdef __NEWATTACK0922
		pProperty->dwHR					= scanner.GetNumber();
		pProperty->dwER					= scanner.GetNumber();
#endif //__NEWATTACK0922
		pProperty->dwRace				= scanner.GetNumber();
		pProperty->dwBelligerence		= scanner.GetNumber();
		pProperty->dwGender				= scanner.GetNumber();
		pProperty->dwLevel				= scanner.GetNumber();
		pProperty->dwFlightLevel		= scanner.GetNumber();
		pProperty->dwSize				= scanner.GetNumber();
		pProperty->dwClass				= scanner.GetNumber();
		pProperty->bIfParts				= scanner.GetNumber();


// 비스트에서는 불필요한 부분을 읽지 않게 한다. 따라서 프로퍼티가 바뀌더라도 자주 컴팔할 필요가 없음 
#ifndef __V050515_PROPLASTFULL

#ifdef __XDEBUG
		if( pProperty->bIfParts == NULL_ID )
			Message( "LoadPropMover : bIfParts엔 -1을 넣으면 안된다. %s \r\n컬럼이 밀렸거나 워킹폴더를 잘못지정했을수도있음 ", pProperty->szName );
#endif
		pProperty->nChaotic				= scanner.GetNumber();
#ifdef __S1108_BACK_END_SYSTEM
		pProperty->dwUseable			= scanner.GetNumber();
#else // __S1108_BACK_END_SYSTEM
		pProperty->dwDefExtent			= scanner.GetNumber();
#endif // __S1108_BACK_END_SYSTEM
		pProperty->dwActionRadius		= scanner.GetNumber();
		pProperty->dwAtkMin				= scanner.GetNumber();
		pProperty->dwAtkMax				= scanner.GetNumber();
		pProperty->dwAtk1				= scanner.GetNumber();
		pProperty->dwAtk2				= scanner.GetNumber();
		pProperty->dwAtk3				= scanner.GetNumber();
		pProperty->dwAtk4				= scanner.GetNumber();
		pProperty->dwVerticalRate		= scanner.GetNumber();
		pProperty->dwDiagonalRate		= scanner.GetNumber();
		pProperty->dwThrustRate			= scanner.GetNumber();

		pProperty->dwChestRate			= scanner.GetNumber();
		pProperty->dwHeadRate			= scanner.GetNumber();
		pProperty->dwArmRate			= scanner.GetNumber();
		pProperty->dwLegRate			= scanner.GetNumber();

		pProperty->dwAttackSpeed		= scanner.GetNumber();
		pProperty->dwReAttackDelay		= scanner.GetNumber();
		pProperty->dwAddHp				= scanner.GetNumber();
#ifdef __X1014_PROP
		pProperty->dwAddMp				= scanner.GetNumber();
#endif
		pProperty->dwNaturalArmor		= scanner.GetNumber();
		pProperty->nAbrasion			= scanner.GetNumber();
		pProperty->nHardness			= scanner.GetNumber();
		pProperty->dwAdjAtkDelay		= scanner.GetNumber();
		
#ifdef  __X0617_PROP
		pProperty->eElementType			= static_cast<SAI79::ePropType>(scanner.GetNumber());	// 정수타입과 enum	타입이 틀려서 타입 변환을 허용함.
		pProperty->wElementAtk			= static_cast<short>(scanner.GetNumber());				// 정수타입과 short	타입이 틀려서 타입 변환을 허용함.
		
#endif//__X0617_PROP

		pProperty->dwHideLevel			= scanner.GetNumber();
		pProperty->fSpeed				= scanner.GetFloat();
		pProperty->dwShelter			= scanner.GetNumber();
		pProperty->dwFlying				= scanner.GetNumber();
		pProperty->dwJumpIng			= scanner.GetNumber();
		pProperty->dwAirJump			= scanner.GetNumber();
		pProperty->bTaming				= scanner.GetNumber();
		pProperty->dwResisMgic			= scanner.GetNumber();

#ifndef __X0617_PROP
		pProperty->nResistElecricity	= scanner.GetNumber();
										  scanner.GetNumber();
		pProperty->nResistFire			= scanner.GetNumber();
		pProperty->nResistWind			= scanner.GetNumber();
		pProperty->nResistWater			= scanner.GetNumber();
		pProperty->nResistEarth			= scanner.GetNumber();
#else
		pProperty->nResistElecricity	= (int)(scanner.GetFloat() * 100.0f);
		pProperty->nResistFire			= (int)(scanner.GetFloat() * 100.0f);
		pProperty->nResistWind			= (int)(scanner.GetFloat() * 100.0f);
		pProperty->nResistWater			= (int)(scanner.GetFloat() * 100.0f);
		pProperty->nResistEarth			= (int)(scanner.GetFloat() * 100.0f);
#endif
		

		pProperty->dwCash				= scanner.GetNumber();
		pProperty->dwSourceMaterial		= scanner.GetNumber();
		pProperty->dwMaterialAmount		= scanner.GetNumber();
		pProperty->dwCohesion			= scanner.GetNumber();
		pProperty->dwHoldingTime		= scanner.GetNumber();
		pProperty->dwCorrectionValue	= scanner.GetNumber();

		pProperty->nExpValue	= scanner.GetExpInteger();

#ifdef __XFXP0521
		pProperty->nFxpValue			= scanner.GetNumber();
#else		
		pProperty->nFxpValue			= 0;
#endif
		pProperty->nBodyState			= scanner.GetNumber();
		pProperty->dwAddAbility			= scanner.GetNumber();
		pProperty->bKillable			= scanner.GetNumber();
		
		pProperty->dwVirtItem[0]		= scanner.GetNumber();
		pProperty->dwVirtItem[1]		= scanner.GetNumber();
		pProperty->dwVirtItem[2]		= scanner.GetNumber();
		pProperty->bVirtType[0]			= scanner.GetNumber();
		pProperty->bVirtType[1]			= scanner.GetNumber();
		pProperty->bVirtType[2]			= scanner.GetNumber();

		pProperty->dwSndAtk1				= scanner.GetNumber();
		pProperty->dwSndAtk2 			= scanner.GetNumber();

		pProperty->dwSndDie1 			= scanner.GetNumber();
		pProperty->dwSndDie2 			= scanner.GetNumber();

		pProperty->dwSndDmg1 			= scanner.GetNumber();
		pProperty->dwSndDmg2 			= scanner.GetNumber();
		pProperty->dwSndDmg3 			= scanner.GetNumber();

		pProperty->dwSndIdle1 			= scanner.GetNumber();
		pProperty->dwSndIdle2 			= scanner.GetNumber();

		scanner.GetToken();
		scanner.GetToken(); // 설명 
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // English 
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Japan 
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Chinese Name
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Thailand  
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Taiwan  Name
		scanner.GetToken();

#else // __V050515_PROPLASTFULL
		if( scanner.GetDefine().IsEmpty() == FALSE )
			scanner.GetLastFull();
		scanner.GetLastFull();
#endif // __V050515_PROPLASTFULL

		
#ifdef __S1108_BACK_END_SYSTEM
		pProperty->m_fHitPoint_Rate = 1.0f;		
		pProperty->m_fAttackPower_Rate = 1.0f;
		pProperty->m_fDefence_Rate = 1.0f;		
		pProperty->m_fExp_Rate = 1.0f;			
		pProperty->m_fItemDrop_Rate = 1.0f;
		pProperty->m_fPenya_Rate = 1.0f;			
		pProperty->m_bRate = FALSE;
#endif // __S1108_BACK_END_SYSTEM

	}
	if( checker.size() > 0 )
		m_nMoverPropSize = *(checker.rbegin()) + 1;
	
	return TRUE;
}

#ifdef __DUNGEON_1118
BOOL CProject::LoadPropCtrl( LPCTSTR lpszFileName, CFixedArray<CtrlProp>*	apObjProp)
{
	CScript scanner;
	// load unicode
	if( scanner.Load( lpszFileName, FALSE ) == FALSE )
	{
#ifdef __CLIENT
		MessageBox( g_Neuz.GetSafeHwnd(), "Failed to load Controller properties", "FLYFF", MB_OK );
		ADDERRORMSG( "Failed to load Controller properties" );
#endif //__CLIENT
		return FALSE;
	}
	
	CtrlProp ctrlProp;

#ifdef __XDEBUG
	char szTemp[ 128 ];
#endif

	int i	= scanner.GetNumber();	// id

	while( scanner.tok != FINISHED )
	{
		ctrlProp.dwID = i;    
#ifdef __XDEBUG
		if( i == 10200 )
		{
			int a = 0;
		}
		if( i <= 0 )
			Message( "%s 읽다가 ID가 %d이나왔다. 마지막으로 읽은것 %s", lpszFileName, i, szTemp );
#endif 
		scanner.GetToken();
		scanner.GetToken();	// Name 

		TRACE( "PropCtrl = %d, %s\n", i, scanner.token );

		if( m_nLanguage == LANG_KOR ) _tcscpy( ctrlProp.szName, scanner.token );
#ifdef __XDEBUG
		strcpy( szTemp, ctrlProp.szName );
#endif
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken();	// Name 
		if( m_nLanguage == LANG_ENG ) _tcscpy( ctrlProp.szName, scanner.token );
#ifdef __S0604
		_tcscpy( ctrlProp.szNameEn, scanner.token );
#endif // __S0604
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Japan Name
		if( m_nLanguage == LANG_JAP ) _tcscpy( ctrlProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Chinese Name
		if( m_nLanguage == LANG_CHI ) _tcscpy( ctrlProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Thailand  Name
		if( m_nLanguage == LANG_THA ) _tcscpy( ctrlProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Taiwan  Name
		if( m_nLanguage == LANG_TWN ) _tcscpy( ctrlProp.szName, scanner.token );
		scanner.GetToken();
		m_mapCtrl.SetAt( ctrlProp.szName, ctrlProp.dwID );

		ctrlProp.dwCtrlKind1 = scanner.GetNumber();
		ctrlProp.dwCtrlKind2 = scanner.GetNumber();
#ifdef __YDUNGEON_TRIGGER		
		ctrlProp.dwCtrlKind3 = scanner.GetNumber();
#else //__YDUNGEON_TRIGGER
		scanner.GetNumber();
#endif //__YDUNGEON_TRIGGER
		ctrlProp.dwSfxCtrl = scanner.GetNumber();
		ctrlProp.dwSndDamage = scanner.GetNumber();

		scanner.GetToken();
		scanner.GetToken();	// korean Name 
		if( m_nLanguage == LANG_KOR ) _tcscpy( ctrlProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken();	// english Name 
		if( m_nLanguage == LANG_ENG ) _tcscpy( ctrlProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Japan Name
		if( m_nLanguage == LANG_JAP ) _tcscpy( ctrlProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Chinese Name
		if( m_nLanguage == LANG_CHI ) _tcscpy( ctrlProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Thailand  Name
		if( m_nLanguage == LANG_THA ) _tcscpy( ctrlProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Taiwan  Name
		if( m_nLanguage == LANG_TWN ) _tcscpy( ctrlProp.szCommand, scanner.token );
		scanner.GetToken();
			
		apObjProp->SetAtGrow( i, &ctrlProp);
		i = scanner.GetNumber(); 
	}
	apObjProp->Optimize();
	return TRUE;
}
#endif	// __DUNGEON_1118

#if defined(__NPP_050308 ) && !(defined(__DBSERVER) || defined(__AEONCRM))
BOOL CProject::LoadPropKarma( LPCTSTR lpszFileName )
{
	ZeroMemory( m_aKarmaProp, sizeof( m_aKarmaProp ) );
				
	CScript scanner;
	// load unicode
	if( scanner.Load( lpszFileName, FALSE ) == FALSE )
	{
#ifdef __CLIENT
		MessageBox( g_Neuz.GetSafeHwnd(), "Failed to load Karma properties", "FLYFF", MB_OK );
		ADDERRORMSG( "Failed to load Karma properties" );
#endif //__CLIENT
		return FALSE;
	}
	
	KarmaProp karmaProp;

#ifdef __XDEBUG
	char szTemp[ 128 ];
#endif

	DWORD dwCount = 0;
	DWORD i	= scanner.GetNumber();	// id

	while( scanner.tok != FINISHED )
	{
		if( dwCount >= MAX_KARMAPROP )
			Message( "최대읽을수 있는 배열 범위 벗어남(PropKarma) : Max %d", MAX_KARMAPROP );

		karmaProp.nGrade = i;

		scanner.GetToken();
		scanner.GetToken();	// Name 

		TRACE( "PropKarma = %d, %s\n", i, scanner.token );

		if( m_nLanguage == LANG_KOR ) _tcscpy( karmaProp.szName, scanner.token );
#ifdef __XDEBUG
		strcpy( szTemp, karmaProp.szName );
#endif
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken();	// Name 
		if( m_nLanguage == LANG_ENG ) _tcscpy( karmaProp.szName, scanner.token );
#ifdef __S0604
		_tcscpy( karmaProp.szNameEn, scanner.token );
#endif // __S0604
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Japan Name
		if( m_nLanguage == LANG_JAP ) _tcscpy( karmaProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Chinese Name
		if( m_nLanguage == LANG_CHI ) _tcscpy( karmaProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Thailand  Name
		if( m_nLanguage == LANG_THA ) _tcscpy( karmaProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Taiwan  Name
		if( m_nLanguage == LANG_TWN ) _tcscpy( karmaProp.szName, scanner.token );
		scanner.GetToken();

		karmaProp.nKarmaPoint		= scanner.GetNumber();
		karmaProp.dwKarmaGrade      = scanner.GetNumber();
		karmaProp.dwColor			= scanner.GetNumber();
		karmaProp.dwKarmaRecoverPoint = scanner.GetNumber();
		karmaProp.fDiscountRate		= scanner.GetFloat();
		karmaProp.fSellPenaltyRate	= scanner.GetFloat();
		karmaProp.bGuardReaction	= scanner.GetNumber();
		karmaProp.nSubtractExpRate	= scanner.GetNumber();
		karmaProp.nDropGoldPercent	= scanner.GetNumber();
		karmaProp.nDropItem			= scanner.GetNumber();
		karmaProp.nDropPercent		= scanner.GetNumber();
		karmaProp.nKarmaRecoverNum	= scanner.GetNumber();
		karmaProp.dwStatLimitTime	= scanner.GetNumber();
		karmaProp.nStatLimitNum		= scanner.GetNumber();
		karmaProp.nStatLimitRate	= scanner.GetNumber();

		scanner.GetToken();
		scanner.GetToken();	// korean Name 
		if( m_nLanguage == LANG_KOR ) _tcscpy( karmaProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken();	// english Name 
		if( m_nLanguage == LANG_ENG ) _tcscpy( karmaProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Japan Name
		if( m_nLanguage == LANG_JAP ) _tcscpy( karmaProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Chinese Name
		if( m_nLanguage == LANG_CHI ) _tcscpy( karmaProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Thailand  Name
		if( m_nLanguage == LANG_THA ) _tcscpy( karmaProp.szCommand, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Taiwan  Name
		if( m_nLanguage == LANG_TWN ) _tcscpy( karmaProp.szCommand, scanner.token );
		scanner.GetToken();
		i = scanner.GetNumber(); 

		m_aKarmaProp[dwCount++] = karmaProp;
	}
	return TRUE;
}
#endif	// __NPP_050308


// Keep legacy property layouts and source text intact. Only the fixed display
// field is shortened when its encoded byte capacity is exceeded.
template <size_t Capacity>
static BOOL CopyItemCommandText(char (&destination)[Capacity], const char* source,
    LPCTSTR fileName, int itemId, int language)
{
    const size_t length = strlen(source);
    if (length < Capacity)
    {
        memcpy(destination, source, length + 1);
        return TRUE;
    }
#ifdef _MULTI_LANGUAGE_
    const UINT codePage = g_codePage;
#else
    const UINT codePage = CP_ACP;
#endif
    // Validate the retained byte prefix, rather than cutting a DBCS/UTF-8 character.
    size_t retained = Capacity - 1;
    while (retained > 0 &&
        MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, source,
            static_cast<int>(retained), NULL, 0) == 0)
        --retained;
    if (retained == 0)
    {
        destination[0] = '\0';
        WriteError("Resource command conversion failed: file=%s id=%d language=%d",
            fileName, itemId, language);
        return FALSE;
    }
    memcpy(destination, source, retained);
    destination[retained] = '\0';
    WriteError("Resource command display shortened: file=%s id=%d language=%d bytes=%u retained=%u",
        fileName, itemId, language, static_cast<unsigned int>(length),
        static_cast<unsigned int>(retained));
    return TRUE;
}

BOOL CProject::LoadPropItem( LPCTSTR lpszFileName, CFixedArray< ItemProp >* apObjProp )
{
	CScript scanner;
	// load unicode
	if( scanner.Load( lpszFileName, FALSE ) == FALSE )
	{
#ifdef __CLIENT
		MessageBox( g_Neuz.GetSafeHwnd(), "Failed to load Item properties", "FLYFF", MB_OK );
		ADDERRORMSG( "Failed to load Item properties" );
#endif //__CLIENT
		return FALSE;
	}

//	scanner.SkipToken( 9 );
	ItemProp itemProp;
 #ifdef __XDEBUG
	char szTemp[ 128 ];
 #endif
//	m_nSize		= 0;
	int oldi	= 0;
	int i	= scanner.GetNumber();	// id

	while( scanner.tok != FINISHED )
	{
		itemProp.dwID = i;
 #ifdef __XDEBUG
		if( i <= 0 )
			Message( "%s 읽다가 ID가 %d이나왔다. 마지막으로 읽은것 %s", lpszFileName, i, szTemp );
 #endif 
		scanner.GetToken();
		scanner.GetToken();	// Name 
		TRACE( "PropItem = %d, %s\n", i, scanner.token );
		if( m_nLanguage == LANG_KOR ) _tcscpy( itemProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken();	// Name 
		if( m_nLanguage == LANG_ENG ) _tcscpy( itemProp.szName, scanner.token );
 #ifdef __XDEBUG
		strcpy( szTemp, scanner.token );
 #endif
 #ifdef __S0604
		_tcscpy( itemProp.szNameEn, scanner.token );
 #endif // __S0604
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Japan Name
		if( m_nLanguage == LANG_JAP ) _tcscpy( itemProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Chinese Name
		if( m_nLanguage == LANG_CHI ) _tcscpy( itemProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Thailand  Name
		if( m_nLanguage == LANG_THA ) _tcscpy( itemProp.szName, scanner.token );
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Taiwan  Name
		if( m_nLanguage == LANG_TWN ) _tcscpy( itemProp.szName, scanner.token );
		scanner.GetToken();
		m_mapII.SetAt( itemProp.szName, itemProp.dwID );
 #ifdef __S0604
		m_mapII.SetAt( itemProp.szNameEn , itemProp.dwID );
 #endif // __S0604

		itemProp.dwNum	= scanner.GetNumber(  );            
		itemProp.dwPackMax	= scanner.GetNumber(  );      
		itemProp.dwItemKind1	= scanner.GetNumber(  );      
		itemProp.dwItemKind2	= scanner.GetNumber(  );      
		itemProp.dwItemKind3	= scanner.GetNumber(  );      
		itemProp.dwItemJob	= scanner.GetNumber(  );      

// 비스트에서는 불필요한 부분을 읽지 않게 한다. 따라서 프로퍼티가 바뀌더라도 자주 컴팔할 필요가 없음 
#ifndef __V050515_PROPLASTFULL

		itemProp.bPermanence	= scanner.GetNumber(  );      
		itemProp.dwUseable	= scanner.GetNumber(  );      
		itemProp.dwItemSex	= scanner.GetNumber(  );      
		itemProp.dwWeight	= scanner.GetNumber(  );      
		itemProp.dwCost		= scanner.GetNumber(  );      
		itemProp.dwCash		= scanner.GetNumber(  );      
		itemProp.dwEndurance	= scanner.GetNumber(  ); 
		itemProp.dwRepairNumber	= scanner.GetNumber(  );			
		itemProp.bRepairUnable	= scanner.GetNumber(  );      
		itemProp.bJammed	= scanner.GetNumber(  ); 
		itemProp.nAbrasion	= scanner.GetNumber(  );
		itemProp.nHardness	= scanner.GetNumber(  );
		itemProp.dwHanded	= scanner.GetNumber(  );      
		itemProp.dwHeelH	= scanner.GetNumber(  );      
		itemProp.dwParts	= scanner.GetNumber(  );      
		itemProp.dwPartsub	= scanner.GetNumber(  );      
		itemProp.bPartsFile		= scanner.GetNumber(  );      
		itemProp.dwExclusive	= scanner.GetNumber(  );      
		itemProp.dwBasePartsIgnore	= scanner.GetNumber(  );      
		itemProp.dwItemLV	= scanner.GetNumber(  );      
		itemProp.dwAddLV	= scanner.GetNumber(  );      
		itemProp.dwItemRare		=  scanner.GetNumber(  );   
		itemProp.dwShopAble = scanner.GetNumber(  );
		itemProp.nLog	= scanner.GetNumber(  );
		itemProp.bCharged	= scanner.GetNumber(  );
#ifdef __DEV
		itemProp.nLog = -1;		// 개발섭에선 이거 무시.
#endif
		itemProp.dwSpeedPenalty		= scanner.GetNumber(  );      
		itemProp.dwLinkKindBullet		= scanner.GetNumber(  );      
		itemProp.dwLinkKind		= scanner.GetNumber(  );      
		itemProp.dwAbilityMin	= scanner.GetNumber(  );      
		itemProp.dwAbilityMax	= scanner.GetNumber(  );      
#ifdef __XITEM0914
		itemProp.dwSetItem	= scanner.GetNumber(  );      
#endif

 #ifdef __X0617_PROP
		itemProp.eItemType		= static_cast<SAI79::ePropType>(scanner.GetNumber(  ));
		itemProp.wItemEatk		= static_cast<short>(scanner.GetNumber(  ));
 #endif//
		
 #ifdef __NEWATTACK0922
		itemProp.dwParry		= scanner.GetNumber(  );
		itemProp.dwAtkRating	= scanner.GetNumber(  );
		itemProp.dwblockRating	= scanner.GetNumber(  );
 #endif //__NEWATTACK0922
		
		itemProp.nAddSkillMin	= scanner.GetNumber(  );
		itemProp.nAddSkillMax	= scanner.GetNumber(  );
		itemProp.dwAtkStyle		= scanner.GetNumber(  );      
		itemProp.dwAtkType	= scanner.GetNumber(  );      
		itemProp.dwWeaponType	= scanner.GetNumber(  );      

		itemProp.dwItemAtkOrder1	= scanner.GetNumber(  );      	
		itemProp.dwItemAtkOrder2	= scanner.GetNumber(  );      	
		itemProp.dwItemAtkOrder3	= scanner.GetNumber(  );      	
		itemProp.dwItemAtkOrder4	= scanner.GetNumber(  );      	
		itemProp.dwItemMotion1	= scanner.GetNumber(  );      	
		itemProp.dwItemMotion2	= scanner.GetNumber(  );      	
		itemProp.dwItemMotion3	= scanner.GetNumber(  );      	
		itemProp.dwItemMotion4	= scanner.GetNumber(  );      

		itemProp.tmContinuousPain	= scanner.GetNumber(  );      
		itemProp.nShellQuantity	= scanner.GetNumber(  );      
		itemProp.dwRecoil	= scanner.GetNumber(  );      
		itemProp.dwCaliber	= scanner.GetNumber(  );      
		itemProp.dwBarrageRate	= scanner.GetNumber(  );      
		itemProp.dwLoadingTime	= scanner.GetNumber(  );      
		itemProp.nAdjHitRate	= scanner.GetNumber(  );      
		itemProp.nAdjSpellRate	= scanner.GetNumber(  );      
 #ifdef __XITEM0914
		itemProp.fAttackSpeed	= scanner.GetFloat(  );      
 #else
		itemProp.dwAttackSpeed	= scanner.GetNumber(  );      
 #endif
		itemProp.dwDmgShift		= scanner.GetNumber(  );      
//		itemProp.dwGroggy	= scanner.GetNumber(  );      
//		itemProp.dwTaunt	= scanner.GetNumber(  );      
		itemProp.dwAttackRange	= scanner.GetNumber(  );      
 #ifndef __XSKILL0806
		itemProp.dwConnaturalSkill	 = scanner.GetNumber(  );      
 #endif // not xSkill0806
#ifdef __XSKILL1206
		itemProp.nProbability	= scanner.GetNumber(  );      
#else
		itemProp.dwAdjRoll	= scanner.GetNumber(  );      
#endif
		itemProp.dwDestParam[0]	= scanner.GetNumber(  );      // 50
		itemProp.dwDestParam[1]	= scanner.GetNumber(  );      
		itemProp.nAdjParamVal[0] = scanner.GetNumber(  );      
		itemProp.nAdjParamVal[1] = scanner.GetNumber(  );      
		itemProp.dwChgParamVal[0]	= scanner.GetNumber(  );      
		itemProp.dwChgParamVal[1]	= scanner.GetNumber(  );      
#ifdef __XITEM0914
		itemProp.nDestData1[0]		= scanner.GetNumber( );      
		itemProp.nDestData1[1]		= scanner.GetNumber( );   
		itemProp.nDestData1[2]		= scanner.GetNumber( );      
		itemProp.dwActiveSkill		= scanner.GetNumber( );      
		itemProp.dwActiveSkillLv	= scanner.GetNumber( );
		itemProp.dwActiveSkillRate	= scanner.GetNumber( );      
#endif
		
		itemProp.dwReqJob	= scanner.GetNumber(  );      
		itemProp.dwReqStr	= scanner.GetNumber(  );      
		itemProp.dwReqSta	= scanner.GetNumber(  );      
		itemProp.dwReqDex	= scanner.GetNumber(  );      
		itemProp.dwReqInt	= scanner.GetNumber(  );      
		itemProp.dwReqMp	= scanner.GetNumber(  );      
		itemProp.dwReqFp	= scanner.GetNumber(  );      
        itemProp.dwReqJobLV		= scanner.GetNumber(  );      
        itemProp.dwReqDisLV		= scanner.GetNumber(  );      

#ifdef __11_MONTH_JOB_PRO
		itemProp.dwReSkill1			= scanner.GetNumber(  );
		itemProp.dwReSkillLevel1	= scanner.GetNumber(  );
		itemProp.dwReSkill2			= scanner.GetNumber(  );
		itemProp.dwReSkillLevel2	= scanner.GetNumber(  );
		itemProp.dwBaseSkill		= scanner.GetNumber(  );
#endif //__11_MONTH_JOB_PRO
		
        itemProp.dwSkillReadyType	= scanner.GetNumber(  );      

		itemProp.dwSkillReady	= scanner.GetNumber();      
		itemProp._dwSkillRange	= scanner.GetNumber();      
		itemProp.dwSfxElemental = scanner.GetNumber();      
		itemProp.dwSfxObj		= scanner.GetNumber();      
		itemProp.dwSfxObj2		= scanner.GetNumber();      
 #ifdef __XSKILL0806
		itemProp.dwSfxObj3		= scanner.GetNumber();      
 #endif   
 #ifdef __11_MONTH_JOB_PRO
		itemProp.dwSfxObj4		= scanner.GetNumber();      
 #endif
#ifdef __XSKILL1206
		itemProp.dwSfxObj5		= scanner.GetNumber();      
#endif
		itemProp.dwUseMotion	= scanner.GetNumber();      
		itemProp.dwCircleTime	= scanner.GetNumber();      
		itemProp.dwSkillTime	= scanner.GetNumber();      
		itemProp.dwExeChance	= scanner.GetNumber();      
//		itemProp.dwExeDetail	= scanner.GetNumber();      
		itemProp.dwExeTarget	= scanner.GetNumber();      
//		itemProp.dwSkillTarget	= scanner.GetNumber();      

		itemProp.dwUseChance	= scanner.GetNumber();      
		itemProp.dwSpellRegion	= scanner.GetNumber();   

		itemProp.dwSpellType	= scanner.GetNumber();

		itemProp.dwReferStat1	= scanner.GetNumber();      
		itemProp.dwReferStat2	= scanner.GetNumber();      
		itemProp.dwReferTarget1	= scanner.GetNumber();      
		itemProp.dwReferTarget2	= scanner.GetNumber();      
		itemProp.dwReferValue1	= scanner.GetNumber();      
		itemProp.dwReferValue2	= scanner.GetNumber();      

		itemProp.dwSkillType	= scanner.GetNumber(  );      
		itemProp.dwItemResistMagic	= scanner.GetNumber(  );      

		
 #ifdef __X0617_PROP
		itemProp.nItemResistElecricity	= (int)(scanner.GetFloat(  ) * 100.0f);
		itemProp.nItemResistFire	= (int)(scanner.GetFloat(  ) * 100.0f);      
		itemProp.nItemResistWind	= (int)(scanner.GetFloat(  ) * 100.0f);      
		itemProp.nItemResistWater	= (int)(scanner.GetFloat(  ) * 100.0f);      
		itemProp.nItemResistEarth	= (int)(scanner.GetFloat(  ) * 100.0f);      
 #else
		itemProp.nItemResistElecricity		= scanner.GetNumber(  );
		itemProp.nItemResistDark			= scanner.GetNumber(  );      // dark
		itemProp.nItemResistFire	= scanner.GetNumber(  );      
		itemProp.nItemResistWind	= scanner.GetNumber(  );      
		itemProp.nItemResistWater	= scanner.GetNumber(  );      
		itemProp.nItemResistEarth	= scanner.GetNumber(  );      
		
 #endif
		

		itemProp.bAmplification	= scanner.GetNumber(  );      
		itemProp.bFusion	= scanner.GetNumber(  );      
		itemProp.nEvildoing		= scanner.GetNumber(  );      
		itemProp.bGrow	= scanner.GetNumber(  );      
		itemProp.bCraft		= scanner.GetNumber(  );      
		itemProp.dwExpertLV		= scanner.GetNumber(  );      
		itemProp.dwExpertMax	= scanner.GetNumber(  );   
		
		itemProp.dwSubDefine	= scanner.GetNumber(  );
		itemProp.dwExp	= scanner.GetNumber(  );      
		itemProp.LVRatio	= scanner.GetNumber(  );   
		itemProp.dwComboStyle	= scanner.GetNumber(  );      
		itemProp.dwComboSkillTime = scanner.GetNumber(  );      
		itemProp.dwCardType		= scanner.GetNumber(  );      
		itemProp.fFlightSpeed	= scanner.GetFloat(  );      
		itemProp.fFlightLRAngle	= scanner.GetFloat(  );      
		itemProp.fFlightTBAngle	= scanner.GetFloat(  );      
		itemProp.dwFlightLimit	= scanner.GetNumber(  );      
		itemProp.dwFFuelReMax	= scanner.GetNumber(  );      
		itemProp.dwFFuelSp		= scanner.GetNumber(  );      
		itemProp.dwAFuelReMax	= scanner.GetNumber(  );      
		itemProp.dwFuelRe		= scanner.GetNumber(  );      
		itemProp.dwLimitJob1	= scanner.GetNumber(  );      
		itemProp.dwLimitLevel1	= scanner.GetNumber(  );      
		itemProp.dwLimitJob2	= scanner.GetNumber(  );    
		itemProp.dwLimitLevel2	= scanner.GetNumber(  );      
		itemProp.nReflect		= scanner.GetNumber(  );      

		itemProp.dwSndAttack1	= scanner.GetNumber();     
		itemProp.dwSndAttack2	= scanner.GetNumber();     
		itemProp.dwSndAttack3	= scanner.GetNumber();     
		itemProp.dwSndAttack4	= scanner.GetNumber();     
		itemProp.dwSndDefense	= scanner.GetNumber();     
		itemProp.dwSndHit   	= scanner.GetNumber();     
		itemProp.dwSndDamage	= scanner.GetNumber();     
 #ifdef _DEBUG
		if( i == 113)
		{
			int a = 0;
		}
 #endif

		itemProp.dwSndClang	    = scanner.GetNumber();     


		scanner.GetToken();
		scanner.GetToken();	// SndIconName
		_tcscpy( itemProp.szIcon, scanner.token );
		scanner.GetToken();

#ifdef __V050322_CACHEQUEST
		itemProp.dwQuestId	= scanner.GetNumber(  );
		scanner.GetToken();
		scanner.GetToken(); // text filename
		_tcscpy( itemProp.szTextFileName, scanner.token );
		scanner.GetToken();
#endif


		scanner.GetToken();
		scanner.GetToken();	// korean Name 
		if( m_nLanguage == LANG_KOR && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) )
			return FALSE;
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken();	// english Name 
		if( m_nLanguage == LANG_ENG && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) )
			return FALSE;
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Japan Name
		if( m_nLanguage == LANG_JAP && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) )
			return FALSE;
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Chinese Name
		if( m_nLanguage == LANG_CHI && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) )
			return FALSE;
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Thailand  Name
		if( m_nLanguage == LANG_THA && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) )
			return FALSE;
		scanner.GetToken();
		scanner.GetToken();
		scanner.GetToken(); // Taiwan  Name
		if( m_nLanguage == LANG_TWN && !CopyItemCommandText( itemProp.szCommand, scanner.token, lpszFileName, i, m_nLanguage ) )
			return FALSE;
		scanner.GetToken();

 #ifdef __WORLDSERVER
 #ifdef __SCHOOL0722
		if( g_eLocal.GetState( EVE_SCHOOL ) )
		{
			itemProp.dwShopAble	= 1;
			if( itemProp.dwItemRare == (DWORD)-1 )
				itemProp.dwItemRare		= itemProp.dwItemLV;
		}
 #endif	// __SCHOOL0722
 #endif	// __WORLDSERVER

#else // __V050515_PROPLASTFULL
		if( scanner.GetDefine().IsEmpty() == FALSE )
			scanner.GetLastFull();
		scanner.GetLastFull();
#endif // __V050515_PROPLASTFULL


		apObjProp->SetAtGrow( i, &itemProp);
		oldi = i;
		//scanner.GetToken();
		i = scanner.GetNumber(); 
	}
	
	apObjProp->Optimize();
	return TRUE;
}

#ifdef __AEONCRM
// CQuestItemGenerator
QUESTITEM* CQuestItemGenerator::GetAt( int nIndex )
{
	ASSERT( nIndex < m_uSize );
	return &m_pQuestItem[nIndex];
}

void CQuestItemGenerator::AddTail( const QUESTITEM & rQuestItem )
{
	ASSERT( m_uSize < MAX_QUESTITEM );
	memcpy( &m_pQuestItem[m_uSize++], &rQuestItem, sizeof(QUESTITEM) );
}
#endif // __AEONCRM