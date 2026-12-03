// Generated from the repaired production methods by Tests/generate_resource_regression.py.
// Tests exercise production control flow; the minimal scanner supplies fixture tokens.
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <iostream>
using namespace std;
typedef uint32_t DWORD;
typedef int BOOL;
typedef const char* LPCTSTR;
#define TRUE 1
#define FALSE 0
#define CONST const
#define NULL_ID 0xffffffffu
#define _T(x) x
enum { FINISHED=9, NUMBER=3, HEX=4, IDENTIFIER=2, BLOCK=8 };
static map<string,string> fixture;
static void Error(const char*,...) {}
class CScript {
    vector<string> tokens; size_t at=0,mark=0;
public:
    string Token; int tok=0,tokenType=0; bool tokenError=false; BOOL HasTokenError() const {return tokenError;}
    BOOL Load(const char* name) {
        auto f=fixture.find(name); if(f==fixture.end()) return FALSE;
        const string& x=f->second; size_t i=0;
        while(i<x.size()) {
            if(isspace(static_cast<unsigned char>(x[i]))) { ++i;continue; }
            if(x[i]=='{'||x[i]=='}'){tokens.push_back(x.substr(i++,1));continue;}
            size_t a=i;while(i<x.size()&&!isspace(static_cast<unsigned char>(x[i]))&&x[i]!='{'&&x[i]!='}')++i;
            tokens.push_back(x.substr(a,i-a));
        }return TRUE;
    }
    int GetToken() {
        if(at==tokens.size()){Token.clear();tok=FINISHED;return tokenType=0;}
        Token=tokens[at++];tok=0;
        if(Token=="!SCAN_ERROR!"){tokenError=true;Token.clear();tok=FINISHED;return tokenType=0;}
        tokenType=(Token=="{"||Token=="}")?BLOCK:
            ((isdigit(static_cast<unsigned char>(Token[0]))||Token[0]=='-')?NUMBER:IDENTIFIER);
        if(Token.size()>2&&Token[0]=='0'&&(Token[1]=='x'||Token[1]=='X'))tokenType=HEX;
        return tokenType;
    }
    int GetNumber(){GetToken();return strtol(Token.c_str(),nullptr,tokenType==HEX?16:10);}
    void SetMark(){mark=at;}void GoMark(){at=mark;}
};
struct ItemProp {};
struct SETITEMAVAIL { int value; };
typedef SETITEMAVAIL* PSETITEMAVAIL;
struct DROPITEM { DWORD dtType,dwIndex,dwProbability,dwLevel,dwNumber,dwNumber2; };

#define MAX_DROPITEM 128
class CDropItemGenerator
{
private:
	DWORD	m_dwSize;
	DROPITEM	m_lpDropItem[MAX_DROPITEM];
public:
	DWORD	m_dwMax;
public:
//	Contructions
	CDropItemGenerator()
		{	m_dwSize	= m_dwMax	= 0;	}
	~CDropItemGenerator()	{}
//	Operations
	BOOL	AddTail( CONST DROPITEM & rDropItem );
	DWORD	GetSize( void )	{	return m_dwSize;	}
	DROPITEM*	GetAt( int nIndex, BOOL bUniqueMode, BOOL fProbability = FALSE );
};


#define	MAX_ITEM_PER_PACK	16
#define	MAX_PACKITEM	128
typedef	struct	_PACKITEMELEM
{
	DWORD dwPackItem;
    int nDurationMinutes; // Zero is permanent; positive values require timed-item support.
	int		nSize;
	DWORD	adwItem[MAX_ITEM_PER_PACK];
	int		anAbilityOption[MAX_ITEM_PER_PACK];
	int		anNum[MAX_ITEM_PER_PACK];
}	PACKITEMELEM,	*PPACKITEMELEM;

class CPackItem
{
private:
	int		m_nSize;
	PACKITEMELEM	m_packitem[MAX_PACKITEM];
	map<DWORD, int>	m_mapIdx;

public:
	CPackItem();
	virtual	~CPackItem()	{}

	static	CPackItem*	GetInstance( void );

	BOOL	AddItem( DWORD dwPackItem, DWORD dwItem, int nAbilityOption, int nNum );
    BOOL SetDuration( DWORD dwPackItem, int nDurationMinutes );
	PPACKITEMELEM	Open( DWORD dwPackItem );
};

class CProject {
    ItemProp prop;
public:
    SETITEMAVAIL m_aSetItemAvail[10];
    set<DWORD> valid;
    ItemProp* GetItemProp(DWORD id){return valid.count(id)?&prop:nullptr;}
    BOOL LoadPackItem(LPCTSTR);
    PSETITEMAVAIL GetSetItemAvail(int);
};

BOOL CDropItemGenerator::AddTail( CONST DROPITEM & rDropItem )
{
    // A Release build must reject overflow too; callers propagate this failure.
    if( m_dwSize >= MAX_DROPITEM )
        return FALSE;
    memcpy( &m_lpDropItem[m_dwSize], &rDropItem, sizeof(DROPITEM) );
    ++m_dwSize;
    return TRUE;
}

CPackItem::CPackItem()
{
	m_nSize	= 0;
	memset( &m_packitem, 0, sizeof(m_packitem) );
}

CPackItem* CPackItem::GetInstance( void )
{
	static CPackItem sPackItem;
	return &sPackItem;
}

BOOL CPackItem::AddItem( DWORD dwPackItem, DWORD dwItem, int nAbilityOption, int nNum )
{
    if( dwPackItem == 0 || dwPackItem == NULL_ID || dwItem == 0 || dwItem == NULL_ID
        || nAbilityOption < 0 || nAbilityOption > 10 || nNum < 1 || nNum > 32767 )
        return FALSE;

    map<DWORD, int>::iterator i = m_mapIdx.find( dwPackItem );
    int nIdx1;
    if( i != m_mapIdx.end() )
        nIdx1 = i->second;
    else
    {
        // Check before changing size/map, and allow the final valid slot.
        if( m_nSize >= MAX_PACKITEM )
            return FALSE;
        nIdx1 = m_nSize;
        m_mapIdx.insert( map<DWORD, int>::value_type( dwPackItem, nIdx1 ) );
        ++m_nSize;
    }
    if( nIdx1 < 0 || nIdx1 >= MAX_PACKITEM
        || m_packitem[nIdx1].nSize >= MAX_ITEM_PER_PACK )
        return FALSE;
    PACKITEMELEM& pack = m_packitem[nIdx1];
    pack.dwPackItem = dwPackItem;
    const int nIdx2 = pack.nSize++;
    pack.adwItem[nIdx2] = dwItem;
    pack.anAbilityOption[nIdx2] = nAbilityOption;
    pack.anNum[nIdx2] = nNum;
    return TRUE;
}

BOOL CPackItem::SetDuration( DWORD dwPackItem, int nDurationMinutes )
{
    // This bound also permits a safe future conversion to signed seconds.
    if( nDurationMinutes < 0 || nDurationMinutes > 2147483647 / 60 )
        return FALSE;
    map<DWORD, int>::iterator i = m_mapIdx.find( dwPackItem );
    if( i == m_mapIdx.end() || i->second < 0 || i->second >= m_nSize )
        return FALSE;
    m_packitem[i->second].nDurationMinutes = nDurationMinutes;
    return TRUE;
}

PPACKITEMELEM CPackItem::Open( DWORD dwPackItem )
{
	map<DWORD, int>::iterator i		= m_mapIdx.find( dwPackItem );
	if( i != m_mapIdx.end() )
		return &m_packitem[i->second];	
	return NULL;
}

static BOOL ReadPackNumber( CScript& s, int& value )
{
    value = s.GetNumber();
    return s.tok != FINISHED && ( s.tokenType == NUMBER || s.tokenType == HEX );
}

BOOL CProject::LoadPackItem( LPCTSTR lpszFileName )
{
    CScript s;
    if( !s.Load( lpszFileName ) )
        return FALSE;
    CPackItem staged;
    int packCount = 0;
    try
    {
        s.GetToken();
        while( s.tok != FINISHED )
        {
            if( s.Token != _T("PackItem") )
                return FALSE;
            int packId;
            if( !ReadPackNumber( s, packId ) || packId <= 0
                || !GetItemProp( (DWORD)packId ) || staged.Open( (DWORD)packId ) )
                return FALSE;

            // The resource documents the optional header as duration in minutes.
            // Preserve it; treating timed rewards as permanent changes game rules.
            int durationMinutes = 0;
            s.SetMark();
            s.GetToken();
            if( s.Token != _T("{") )
            {
                s.GoMark();
                if( !ReadPackNumber( s, durationMinutes ) || durationMinutes < 0
                    || durationMinutes > 2147483647 / 60 )
                    return FALSE;
                s.GetToken();
            }
            if( s.Token != _T("{") )
                return FALSE;

            int count = 0;
            for( ;; )
            {
                s.SetMark();
                s.GetToken();
                if( s.tok == FINISHED )
                    return FALSE;
                if( s.Token == _T("}") )
                    break;
                s.GoMark();
                int itemId, ability, quantity;
                if( ++count > MAX_ITEM_PER_PACK
                    || !ReadPackNumber( s, itemId ) || itemId <= 0
                    || !GetItemProp( (DWORD)itemId )
                    || !ReadPackNumber( s, ability )
                    || !ReadPackNumber( s, quantity )
                    || !staged.AddItem( (DWORD)packId, (DWORD)itemId, ability, quantity ) )
                    return FALSE;
            }
            if( count == 0 || !staged.SetDuration( (DWORD)packId, durationMinutes ) )
                return FALSE;
            ++packCount;
            s.GetToken();
        }
    }
    catch( ... )
    {
        Error( "Invalid pack item resource: %s", lpszFileName );
        return FALSE;
    }
    if( packCount == 0 || s.HasTokenError() )
        return FALSE;
    // Do not replace the previously valid packs with a partially parsed file.
    *CPackItem::GetInstance() = staged;
    return TRUE;
}

PSETITEMAVAIL CProject::GetSetItemAvail( int nAbilityOption )
{
	if( nAbilityOption < 1 || nAbilityOption > 10 )
		return NULL;
	return &m_aSetItemAvail[nAbilityOption-1];
}

int main() {
    CProject project;project.valid={1,2,3};
    auto load=[&](const string& data){fixture["case"]=data;return project.LoadPackItem("case");};
    assert(load("PackItem 1 0 { 2 0 5 3 10 99 }"));
    auto p=CPackItem::GetInstance()->Open(1);assert(p&&p->nSize==2&&p->adwItem[0]==2&&p->anNum[0]==5&&p->anAbilityOption[1]==10);
    assert(load("PackItem 1 1 { 2 0 5 }"));assert(CPackItem::GetInstance()->Open(1)->nDurationMinutes==1);
    assert(load("PackItem 1 43200 { 2 0 5 }"));assert(CPackItem::GetInstance()->Open(1)->nDurationMinutes==43200);
    assert(load("PackItem 1 { 2 0 7 }")); // compatibility with old header-free schema
    p=CPackItem::GetInstance()->Open(1);assert(p&&p->anNum[0]==7);
    assert(!load("PackItem 1 0 { 2 0 99 } !SCAN_ERROR!"));
    p=CPackItem::GetInstance()->Open(1);assert(p&&p->anNum[0]==7); // failed scanner cannot publish partial file
    vector<string> bad={
        "", "Garbage", "PackItem 1 -1 { 2 0 1 }", "PackItem 1 35791395 { 2 0 1 }", "PackItem 1 0 2 0 1 }",
        "PackItem 1 0 { 2 0 1", "PackItem 1 0 { 2 }", "PackItem 1 0 { }",
        "PackItem 999 0 { 2 0 1 }", "PackItem 1 0 { 999 0 1 }",
        "PackItem 1 0 { 2 -1 1 }", "PackItem 1 0 { 2 11 1 }",
        "PackItem 1 0 { 2 0 0 }", "PackItem 1 0 { 2 0 -1 }", "PackItem 1 0 { 2 0 32768 }",
        "PackItem 1 0 { 2 0 1 } PackItem 1 0 { 3 0 1 }"
    };
    for(auto& x:bad){assert(!load(x));p=CPackItem::GetInstance()->Open(1);assert(p&&p->nSize==1&&p->anNum[0]==7);}
    string full="PackItem 1 0 { ";for(int i=0;i<MAX_ITEM_PER_PACK;++i) full+="2 0 1 ";
    assert(load(full+"}"));assert(!load(full+"2 0 1 }"));
    CPackItem pack;
    for(unsigned i=1;i<=MAX_PACKITEM;++i) assert(pack.AddItem(i,2,0,1));
    assert(!pack.AddItem(MAX_PACKITEM+1,2,0,1));assert(pack.Open(MAX_PACKITEM));
    assert(pack.AddItem(1,3,0,1)); // overflow rejection did not poison existing last/full table
    for(int i=2;i<MAX_ITEM_PER_PACK;++i)assert(pack.AddItem(1,3,0,1));
    assert(!pack.AddItem(1,3,0,1));
    CDropItemGenerator drops;DROPITEM d={};d.dwIndex=77;
    for(int i=0;i<MAX_DROPITEM;++i)assert(drops.AddTail(d));
    assert(drops.GetSize()==MAX_DROPITEM);assert(!drops.AddTail(d));assert(drops.GetSize()==MAX_DROPITEM);
    assert(project.GetSetItemAvail(-1)==nullptr);assert(project.GetSetItemAvail(0)==nullptr);
    assert(project.GetSetItemAvail(1)==&project.m_aSetItemAvail[0]);
    assert(project.GetSetItemAvail(10)==&project.m_aSetItemAvail[9]);assert(project.GetSetItemAvail(11)==nullptr);
    project.valid={2897,2898,2899,10207,10208,10210,10215,10218,10220,10270,10424,10426,10428,10429,10430,10431,10432,10441,10442,10443,10444,10458,10459,10460,10461,10462,10478,10479,10486,15009,15010,15011,15012,15013,15014,15015,15016,15017,15018,15019,15020,15021,15022,15023,15024,15025,15026,15027,15028,15029,15030,15031,15032,15033,15034,15035,15036,15037,15038,15039,15040,15041,15042,15043,15044,15045,15046,15047,15048,15049,15050,15051,15052,15053,15054,15055,15056,15057,15058,15059,15060,15061,15062,15063,15064,15065,15066,15067,15068,15069,15070,15071,15072,15073,15078,15079,15080,15081,15082,15100,15101,15102,15103,15104,15105,15106,15107,15108,15109,15110,15111,15112,15123,15124,15125,15126,15127,15128,15129,15130,15131,15216,15217,15218,15219};
    fixture["actual"]=R"PACKDATA(PackItem 10429 0 {
10424 0 1
10220 0 1
}
PackItem 10441 0 {
10208 0 5
10218 0 3
}
PackItem 10442 0 {
10207 0 5
10218 0 3
}
PackItem 10443 0 {
2897 0 99
2898 0 99
}
PackItem 10444 0 {
2897 0 99
2899 0 99
}
PackItem 10458 0 {
10210 0 10
10208 0 10
10270 0 10
}
PackItem 10459 0 {
10215 0 1
10428 0 3
}
PackItem 10460 0 {
10431 0 10
10430 0 10
10432 0 10
10426 0 10
}
PackItem 10478 0 {
10461 0 5
2898 0 10
}
PackItem 10479 0 {
10462 0 5
2899 0 10
}
PackItem 10486 1 {
15058 0 1
15059 0 1
15060 0 1
15061 0 1
}
PackItem 15100 0 {
15009 0 1
15010 0 1
15011 0 1
}
PackItem 15101 0 {
15015 0 1
15016 0 1
15017 0 1
}
PackItem 15102 0 {
15018 0 1
15019 0 1
15020 0 1
}
PackItem 15103 0 {
15012 0 1
15013 0 1
15014 0 1
}
PackItem 15104 0 {
15025 0 1
15026 0 1
}
PackItem 15105 0 {
15027 0 1
15028 0 1
}
PackItem 15106 0 {
15023 0 1
15024 0 1
}
PackItem 15107 0 {
15021 0 1
15022 0 1
}
PackItem 15108 0 {
15029 0 1
15030 0 1
15031 0 1
15032 0 1
}
PackItem 15109 0 {
15033 0 1
15034 0 1
15035 0 1
15036 0 1
}
PackItem 15110 0 {
15037 0 1
15038 0 1
15039 0 1
15040 0 1
}
PackItem 15111 0 {
15053 0 1
15054 0 1
}
PackItem 15112 0 {
15055 0 1
15056 0 1
15057 0 1
}
PackItem 15123 0 {
15078 0 1
15079 0 1
}
PackItem 15124 0 {
15080 0 1
15081 0 1
15082 0 1
}
PackItem 15125 0 {
15049 0 1
15050 0 1
15051 0 1
15052 0 1
}
PackItem 15126 0 {
15041 0 1
15042 0 1
15043 0 1
15044 0 1
}
PackItem 15127 0 {
15045 0 1
15046 0 1
15047 0 1
15048 0 1
}
PackItem 15128 0 {
15058 0 1
15059 0 1
15060 0 1
15061 0 1
}
PackItem 15129 0 {
15062 0 1
15063 0 1
15064 0 1
15065 0 1
}
PackItem 15130 0 {
15066 0 1
15067 0 1
15068 0 1
15069 0 1
}
PackItem 15131 0 {
15070 0 1
15071 0 1
15072 0 1
15073 0 1
}
PackItem 15219 0 {
15216 0 1
15217 0 1
15218 0 1
})PACKDATA";
    assert(project.LoadPackItem("actual"));
    p=CPackItem::GetInstance()->Open(10429);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==10424&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==10220&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    p=CPackItem::GetInstance()->Open(10441);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==10208&&p->anAbilityOption[0]==0&&p->anNum[0]==5);
    assert(p->adwItem[1]==10218&&p->anAbilityOption[1]==0&&p->anNum[1]==3);
    p=CPackItem::GetInstance()->Open(10442);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==10207&&p->anAbilityOption[0]==0&&p->anNum[0]==5);
    assert(p->adwItem[1]==10218&&p->anAbilityOption[1]==0&&p->anNum[1]==3);
    p=CPackItem::GetInstance()->Open(10443);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==2897&&p->anAbilityOption[0]==0&&p->anNum[0]==99);
    assert(p->adwItem[1]==2898&&p->anAbilityOption[1]==0&&p->anNum[1]==99);
    p=CPackItem::GetInstance()->Open(10444);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==2897&&p->anAbilityOption[0]==0&&p->anNum[0]==99);
    assert(p->adwItem[1]==2899&&p->anAbilityOption[1]==0&&p->anNum[1]==99);
    p=CPackItem::GetInstance()->Open(10458);assert(p&&p->nSize==3&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==10210&&p->anAbilityOption[0]==0&&p->anNum[0]==10);
    assert(p->adwItem[1]==10208&&p->anAbilityOption[1]==0&&p->anNum[1]==10);
    assert(p->adwItem[2]==10270&&p->anAbilityOption[2]==0&&p->anNum[2]==10);
    p=CPackItem::GetInstance()->Open(10459);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==10215&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==10428&&p->anAbilityOption[1]==0&&p->anNum[1]==3);
    p=CPackItem::GetInstance()->Open(10460);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==10431&&p->anAbilityOption[0]==0&&p->anNum[0]==10);
    assert(p->adwItem[1]==10430&&p->anAbilityOption[1]==0&&p->anNum[1]==10);
    assert(p->adwItem[2]==10432&&p->anAbilityOption[2]==0&&p->anNum[2]==10);
    assert(p->adwItem[3]==10426&&p->anAbilityOption[3]==0&&p->anNum[3]==10);
    p=CPackItem::GetInstance()->Open(10478);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==10461&&p->anAbilityOption[0]==0&&p->anNum[0]==5);
    assert(p->adwItem[1]==2898&&p->anAbilityOption[1]==0&&p->anNum[1]==10);
    p=CPackItem::GetInstance()->Open(10479);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==10462&&p->anAbilityOption[0]==0&&p->anNum[0]==5);
    assert(p->adwItem[1]==2899&&p->anAbilityOption[1]==0&&p->anNum[1]==10);
    p=CPackItem::GetInstance()->Open(10486);assert(p&&p->nSize==4&&p->nDurationMinutes==1);
    assert(p->adwItem[0]==15058&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15059&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15060&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15061&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15100);assert(p&&p->nSize==3&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15009&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15010&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15011&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    p=CPackItem::GetInstance()->Open(15101);assert(p&&p->nSize==3&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15015&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15016&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15017&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    p=CPackItem::GetInstance()->Open(15102);assert(p&&p->nSize==3&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15018&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15019&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15020&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    p=CPackItem::GetInstance()->Open(15103);assert(p&&p->nSize==3&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15012&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15013&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15014&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    p=CPackItem::GetInstance()->Open(15104);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15025&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15026&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    p=CPackItem::GetInstance()->Open(15105);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15027&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15028&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    p=CPackItem::GetInstance()->Open(15106);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15023&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15024&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    p=CPackItem::GetInstance()->Open(15107);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15021&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15022&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    p=CPackItem::GetInstance()->Open(15108);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15029&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15030&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15031&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15032&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15109);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15033&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15034&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15035&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15036&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15110);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15037&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15038&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15039&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15040&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15111);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15053&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15054&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    p=CPackItem::GetInstance()->Open(15112);assert(p&&p->nSize==3&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15055&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15056&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15057&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    p=CPackItem::GetInstance()->Open(15123);assert(p&&p->nSize==2&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15078&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15079&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    p=CPackItem::GetInstance()->Open(15124);assert(p&&p->nSize==3&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15080&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15081&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15082&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    p=CPackItem::GetInstance()->Open(15125);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15049&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15050&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15051&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15052&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15126);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15041&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15042&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15043&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15044&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15127);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15045&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15046&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15047&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15048&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15128);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15058&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15059&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15060&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15061&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15129);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15062&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15063&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15064&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15065&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15130);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15066&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15067&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15068&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15069&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15131);assert(p&&p->nSize==4&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15070&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15071&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15072&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    assert(p->adwItem[3]==15073&&p->anAbilityOption[3]==0&&p->anNum[3]==1);
    p=CPackItem::GetInstance()->Open(15219);assert(p&&p->nSize==3&&p->nDurationMinutes==0);
    assert(p->adwItem[0]==15216&&p->anAbilityOption[0]==0&&p->anNum[0]==1);
    assert(p->adwItem[1]==15217&&p->anAbilityOption[1]==0&&p->anNum[1]==1);
    assert(p->adwItem[2]==15218&&p->anAbilityOption[2]==0&&p->anNum[2]==1);
    cout<<"Resource production-method regression cases passed, including all 34 shipped packs and 100 content rows.\n";
}
