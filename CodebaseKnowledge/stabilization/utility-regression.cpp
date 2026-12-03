#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tchar.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
#define __ERRORTXT
#define __Y0423
#define __J0608
#define DEBUGOUT2(x) ((void)0)
typedef long long EXPINTEGER;
const int MAX_SKILL_JOB=10, FINISHED=100;
struct SKILL{DWORD dwSkill;};
typedef SKILL* LPSKILL;
struct CMover{SKILL m_aJobSkill[MAX_SKILL_JOB];LPSKILL GetSkill(int,int);};
DWORD dwNext;
static std::vector<std::string> tokens;
struct CScript{
 size_t pos=0;int tok=0;char token[128]={};std::string Token;
 BOOL Load(LPCTSTR){return TRUE;}
 void GetToken(){if(pos>=tokens.size()){tok=FINISHED;token[0]=0;Token="";return;}tok=0;Token=tokens[pos++];strcpy_s(token,Token.c_str());}
 int GetNumber(){GetToken();return atoi(token);}
 EXPINTEGER GetExpInteger(){GetToken();return _atoi64(token);}
};
struct CProject{
 struct {EXPINTEGER nExp1,nExp2;DWORD dwLPPoint;EXPINTEGER nLimitExp;} m_aExpCharacter[2];
 struct {DWORD dwFxp,dwFxp2;} m_aFxpCharacter[2];
 DWORD m_aExpLPPoint[2],m_aExpJobLevel[17],m_aExpSkill[2];
 struct {DWORD dwStr,dwStrAdd,dwSta,dwStaAdd,dwDex,dwDexAdd,dwInt,dwIntAdd;} m_aJobAbillity[2];
 struct {DWORD dwParam1,dwParam2;} m_aAttackStyle[2];
 struct {DWORD Exp,Point;} m_aExpParty[2];
 struct {DWORD Exp,Level;} m_aAddExpParty[2];
 DWORD m_adwExpDropLuck[2][3];
 struct {int nHitRate,nBlock,nMaxHitPointRate,nAddMagic,nAdded;} m_aSetItemAvail[2];
 int m_aExpUpItem[6][2];
 BOOL LoadExpTable(LPCTSTR);
};

DWORD	xRand( void )
{
//	static int nRandomSeed[ 10 ] = { 1,5,3,7,8,3,4,5,7,3 };
//	static int i = 0;
	dwNext = dwNext * 1103515245 + 12345;// + nRandomSeed[ i++ ];
//	next = next * 1103 + 12345;// + nRandomSeed[ i++ ];
	//	if( i >= 10 ) i = 0;
//	return  (WORD)next;
//	return  (DWORD)((next >> 16) & 0x7FFF);	
	return dwNext;	// 억단위 확률이 필요해서바꿈.
}
DWORD xRandom( DWORD num )
{
	return num ? xRand() % num : 0;
}
DWORD xRandom( DWORD min, DWORD max )
{
	if( max > min )
		return min + xRandom( max - min );
	else
		return min;
}
void	xSRand( DWORD seed )
{
	dwNext = seed;
}
LPCTSTR Error( LPCTSTR str, ... )
{
#ifndef __COLA
//	s_mcs.Enter();
#endif

    static char            szBuff[8192];
    va_list         vl;

    va_start(vl, str);
    _vsnprintf_s(szBuff, sizeof(szBuff), _TRUNCATE, str ? str : "", vl);
#if defined(__MASTER) || defined(__ERRORTXT)		// 마스터 버전이거나 ERRORTXT가 붙은건 에러를 파일로 쓰자.
    static char            szStr[8192];
	SYSTEMTIME		time;
	GetLocalTime( &time );
	_snprintf_s( szStr, sizeof(szStr), _TRUNCATE, "%d/%2d/%2d   %02d:%02d:%02d   %s\n", 
		time.wYear, time.wMonth, time.wDay,
		time.wHour, time.wMinute, time.wSecond, 
		szBuff );		// 날짜까지 붙여서....
	
	DEBUGOUT2( szStr );	// 마스터 모드일땐 창으로 뜨면 안되고 파일로 써야 한다.	
#else
	HWND hWnd = NULL;
#ifdef __CLIENT
#ifndef _DEBUG
	hWnd = g_Neuz.GetSafeHwnd();
#endif // not debug
#endif
    MessageBox( hWnd, szBuff, "오류", MB_OK);
#endif
    va_end(vl);
	
#ifndef __COLA
//	s_mcs.Leave();
#endif

#if defined(__MASTER) || defined(__ERRORTXT)		// 마스터 버전이거나 ERRORTXT가 붙은건 에러를 파일로 쓰자.
	return szStr;
#else
	return szBuff;
#endif
}
LPSKILL CMover::GetSkill( int nType, int nIdx )
{
	// nType == 0이면 직업 스킬
	// nType == 1이면 라이선스 스킬 
	if( nIdx < 0 || nIdx >= MAX_SKILL_JOB )
	{
#ifdef __XDEBUG
		Error( "CMover::GetSkill : %s nId = %d 범위를 벗어남", m_szName, nIdx );
#endif
		nIdx = 0;
	}
	return &m_aJobSkill[ nIdx ];
}
BOOL CProject::LoadExpTable( LPCTSTR lpszFileName )
{	
	CScript script;
	if( script.Load(lpszFileName) == FALSE )
		return FALSE;

	DWORD dwVal, dwJob;
	int i = 0;

	script.GetToken(); // subject or FINISHED
	while( script.tok != FINISHED )
	{
		i = 0;
		if( script.Token == _T( "expCharacter" ) )
		{
			EXPINTEGER nVal;
			ZeroMemory( m_aExpCharacter, sizeof( m_aExpCharacter ) );
			script.GetToken(); // { 
			nVal	= script.GetExpInteger();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)i >= sizeof(m_aExpCharacter) / sizeof(m_aExpCharacter[0]) ) return FALSE;
				m_aExpCharacter[i].nExp1	= nVal;
				m_aExpCharacter[i].nExp2	= script.GetExpInteger();
				m_aExpCharacter[i].dwLPPoint	= script.GetNumber();
				m_aExpCharacter[i++].nLimitExp		= script.GetExpInteger();
				nVal	= script.GetExpInteger();
			}
		}
		else
		if( script.Token == _T( "expFlight" ) )
		{
			ZeroMemory( m_aFxpCharacter, sizeof( m_aFxpCharacter ) );
			script.GetToken(); // { 
			dwVal = script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)i >= sizeof(m_aFxpCharacter) / sizeof(m_aFxpCharacter[0]) ) return FALSE;
				m_aFxpCharacter[ i ].dwFxp = dwVal;
				m_aFxpCharacter[ i++ ].dwFxp2 = script.GetNumber();
				dwVal = script.GetNumber();
			}
		}
		else
		if( script.Token == _T( "expLPPoint" ) )
		{
			ZeroMemory( m_aExpLPPoint, sizeof( m_aExpLPPoint ) );
			script.GetToken(); // { 
			dwVal = script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)i >= sizeof(m_aExpLPPoint) / sizeof(m_aExpLPPoint[0]) ) return FALSE;
				m_aExpLPPoint[ i++ ] = dwVal;
				dwVal = script.GetNumber();
			}
		}
		else
#ifdef __Y0423
		if( script.Token == _T( "expJobLevel" ) )
		{
			i = 15;

			ZeroMemory( m_aExpJobLevel, sizeof( m_aExpJobLevel ) );
			script.GetToken(); // { 
			dwVal = script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)i >= sizeof(m_aExpJobLevel) / sizeof(m_aExpJobLevel[0]) ) return FALSE;
				m_aExpJobLevel[ i++ ] = dwVal;
				script.GetNumber();
				dwVal = script.GetNumber();
			}
		}
		else
#endif
		if( script.Token == _T( "jobAbillity" ) )
		{
			ZeroMemory( m_aJobAbillity, sizeof( m_aJobAbillity ) );
			script.GetToken(); // { 
			dwJob = script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED ) return FALSE;
				script.GetToken(); // { 
				dwVal = script.GetNumber();
				while( *script.token != '}' )
				{
					if( script.tok == FINISHED || (size_t)i >= sizeof(m_aJobAbillity) / sizeof(m_aJobAbillity[0]) ) return FALSE;
					m_aJobAbillity[ i ].dwStr = dwVal;
					m_aJobAbillity[ i ].dwStrAdd = script.GetNumber();
					m_aJobAbillity[ i ].dwSta = script.GetNumber();
					m_aJobAbillity[ i ].dwStaAdd = script.GetNumber();
					m_aJobAbillity[ i ].dwDex = script.GetNumber();
					m_aJobAbillity[ i ].dwDexAdd = script.GetNumber();
					m_aJobAbillity[ i ].dwInt = script.GetNumber();
					m_aJobAbillity[ i++ ].dwIntAdd = script.GetNumber();

					dwVal = script.GetNumber();
				}
				dwJob = script.GetNumber();
			}
		}
		else
		if( script.Token == _T( "expSkill" ) )
		{
			ZeroMemory( m_aExpSkill, sizeof( m_aExpSkill ) );
			script.GetToken(); // { 
			dwVal = script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)i >= sizeof(m_aExpSkill) / sizeof(m_aExpSkill[0]) ) return FALSE;
				m_aExpSkill[ i++ ] = dwVal;
				dwVal = script.GetNumber();
			}
		}
		else
		if( script.Token == _T( "attackStyle" ) )
		{
			ZeroMemory( m_aAttackStyle, sizeof( m_aAttackStyle ) );
			script.GetToken(); // { 
			dwVal = script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)dwVal >= sizeof(m_aAttackStyle) / sizeof(m_aAttackStyle[0]) ) return FALSE;
				m_aAttackStyle[ dwVal ].dwParam1 = script.GetNumber();
				m_aAttackStyle[ dwVal ].dwParam2 = script.GetNumber();
				dwVal = script.GetNumber();
			}
		}
		else
		if( script.Token == _T( "expParty" ) )
		{
			ZeroMemory( m_aExpParty, sizeof( m_aExpParty ) );
			script.GetToken(); // { 
			dwVal = script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)i >= sizeof(m_aExpParty) / sizeof(m_aExpParty[0]) ) return FALSE;
				m_aExpParty[ i ].Exp = dwVal;
				m_aExpParty[ i++ ].Point = script.GetNumber();
				dwVal = script.GetNumber();
			}
		}
		else
		if( script.Token == _T( "expPartySkill" ) )
		{
			ZeroMemory( m_aAddExpParty, sizeof( m_aAddExpParty ) );
			script.GetToken(); // { 
			dwVal = script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)i >= sizeof(m_aAddExpParty) / sizeof(m_aAddExpParty[0]) ) return FALSE;
				m_aAddExpParty[ i ].Exp = dwVal;
				m_aAddExpParty[ i++ ].Level = script.GetNumber();
				dwVal = script.GetNumber();
			}
		}
		else
		if( script.Token == _T( "expCompany" ) )
		{
#ifdef __NEWGUILD
			CGuildTable::GetInstance().ReadBlock( script );
#endif
		}
		else if( script.Token == _T( "expDropLuck" ) )
		{
			memset( m_adwExpDropLuck, 0, sizeof(m_adwExpDropLuck) );
			script.GetToken();	// {
			size_t dropIndex = 0;
			const size_t dropRows = sizeof(m_adwExpDropLuck) / sizeof(m_adwExpDropLuck[0]);
			const size_t dropCols = sizeof(m_adwExpDropLuck[0]) / sizeof(m_adwExpDropLuck[0][0]);
			DWORD dwValue = (DWORD)script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || dropIndex >= dropRows * dropCols ) return FALSE;
				m_adwExpDropLuck[dropIndex / dropCols][dropIndex % dropCols] = dwValue;
				++dropIndex;
				dwValue = script.GetNumber();
			}
		}
#ifdef __J0608
		else if( script.Token == _T( "Setitem" ) )
		{
			script.GetToken();	// {
			int	 nAbilityOption		= 0;
			int nVal	= script.GetNumber();
			while( *script.token != '}' )
			{
				if( script.tok == FINISHED || (size_t)nAbilityOption >= sizeof(m_aSetItemAvail) / sizeof(m_aSetItemAvail[0]) ) return FALSE;
				m_aSetItemAvail[nAbilityOption].nHitRate	= nVal;
				m_aSetItemAvail[nAbilityOption].nBlock	= script.GetNumber();
				m_aSetItemAvail[nAbilityOption].nMaxHitPointRate	= script.GetNumber();
				m_aSetItemAvail[nAbilityOption].nAddMagic	= script.GetNumber();
				m_aSetItemAvail[nAbilityOption].nAdded	= script.GetNumber();
				nVal	= script.GetNumber();
				nAbilityOption++;
			}
		}
#endif	// __J0608
		else
		if( script.Token == _T( "expUpitem" ) )
		{
			ZeroMemory( m_aExpUpItem, sizeof( m_aExpUpItem ) );
			script.GetToken();		// {
			int i = 0, j = 0, nVal;
			while( 1 )
			{
				nVal = script.GetNumber();
				if( *script.token == '}' )	break;
				if( script.tok == FINISHED || (size_t)i >= sizeof(m_aExpUpItem[0]) / sizeof(m_aExpUpItem[0][0]) ) return FALSE;
				j = 0;
				m_aExpUpItem[ j++ ][ i ] = nVal;
				m_aExpUpItem[ j++ ][ i ] = script.GetNumber();
				m_aExpUpItem[ j++ ][ i ] = script.GetNumber();
				m_aExpUpItem[ j++ ][ i ] = script.GetNumber();
				m_aExpUpItem[ j++ ][ i ] = script.GetNumber();
				m_aExpUpItem[ j++ ][ i ] = script.GetNumber();
				
				i++;
			}
#ifdef __XDEBUG
			if( j != 6 )
				Message( "CProject::LoadExpTable : expUpitem 블럭의 데이타 열개수가 맞지 않다. %d", j );
			if( i != 11 )
				Message( "CProject::LoadExpTable : expUpitem 블럭의 데이타 행개수가 맞지 않다. %d", j );
			
#endif
		} // expUpitem

		script.GetToken(); // type name or }
	}
	return TRUE;
}

int passed=0;void check(bool ok,const char* n){if(!ok){printf("FAIL %s\n",n);exit(1);}++passed;printf("PASS %s\n",n);}
bool parse(CProject& p,const char* s){tokens.clear();std::string str=s;size_t pos=0;while(pos<str.size()){size_t end=str.find(' ',pos);tokens.push_back(str.substr(pos,end==std::string::npos?end:end-pos));if(end==std::string::npos)break;pos=end+1;}return p.LoadExpTable("mock");}
int main(){
 xSRand(123);check(xRandom(0)==0&&dwNext==123,"zero random bound returns zero without consuming state");
 xSRand(123);DWORD expected=xRand()%100;xSRand(123);check(xRandom(100)==expected,"valid random sequence unchanged");
 check(xRandom(10,10)==10&&xRandom(20,10)==20,"degenerate random range unchanged");
 check(xRandom(7,8)==7,"single value range");
 std::string large(20000,'x');LPCTSTR msg=Error("%s",large.c_str());check(strlen(msg)==8191,"long diagnostic bounded and terminated");
 msg=Error("sample %d",42);check(strstr(msg,"sample 42")!=nullptr,"normal diagnostic preserved");
 msg=Error(NULL);check(strlen(msg)<100,"null diagnostic safe");
 CMover m={};check(m.GetSkill(0,-1)==&m.m_aJobSkill[0],"negative skill index fallback");
 check(m.GetSkill(0,MAX_SKILL_JOB)==&m.m_aJobSkill[0],"upper skill index fallback");
 check(m.GetSkill(0,MAX_SKILL_JOB-1)==&m.m_aJobSkill[MAX_SKILL_JOB-1],"valid last skill index");
 CProject p={};
 check(parse(p,"expCharacter { 1 2 3 4 5 6 7 8 }")&&p.m_aExpCharacter[1].nLimitExp==8,"valid character experience rows");
 check(!parse(p,"expCharacter { 1 2 3 4 5 6 7 8 9 10 11 12 }"),"experience excess rows rejected");
 check(!parse(p,"expFlight { 1 2"),"flight table EOF rejected");
 check(!parse(p,"expLPPoint { 1 2 3 }"),"LP capacity");
 check(!parse(p,"expJobLevel { 1 2 3 4 5 6 }"),"job level capacity with offset");
 check(!parse(p,"jobAbillity { 0 { 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 } }"),"job ability capacity");
 check(!parse(p,"expSkill { 1 2 3 }"),"skill exp capacity");
 check(!parse(p,"attackStyle { -1 2 3 }"),"negative attack index rejected");
 check(!parse(p,"attackStyle { 2 2 3 }"),"attack index upper bound");
 check(!parse(p,"expParty { 1 2 3 4 5 6 }"),"party capacity");
 check(!parse(p,"expPartySkill { 1 2 3 4 5 6 }"),"party skill capacity");
 check(parse(p,"expDropLuck { 1 2 3 4 5 6 }")&&p.m_adwExpDropLuck[1][2]==6,"drop table exact capacity");
 check(!parse(p,"expDropLuck { 1 2 3 4 5 6 7 }"),"drop capacity");
 check(!parse(p,"Setitem { 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 }"),"set item capacity");
 check(!parse(p,"expUpitem { 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 }"),"upgrade table capacity");
 printf("TOTAL %d\n",passed);
}
