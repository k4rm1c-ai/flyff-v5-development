#include <cassert>
#include <climits>
#include <cstring>
#include <cstdio>
#include <vector>
#include <cstdint>
typedef int BOOL;
typedef unsigned char BYTE;
typedef uint32_t DWORD;
typedef unsigned DPID;
typedef BYTE* LPBYTE;
typedef unsigned long u_long;
const BOOL TRUE=1,FALSE=0;
const int MAX_REPAIRINGITEM=25, MAX_PTMEMBER_SIZE=6, MAX_PARTYMODE=4;
const int IK2_WEAPON_HAND=1,IK2_ARMORETC=9,ITYPE_ITEM=1,UI_HP=2,UI_RN=3,TID_GAME_REPAIRITEM=4;
struct CMover {int gold=0; int GetGold(){return gold;} void SetGold(int x){gold=x;} BOOL AddGold(int nGold,BOOL bSend=TRUE);};
struct PartyMember {int id;};
struct CParty {int m_nSizeofMember=2;PartyMember m_aMember[MAX_PTMEMBER_SIZE]={{1},{2}}; int m_nModeTime[MAX_PARTYMODE]={};void SwapPartyMember(int,int);void SetPartyMode(int,DWORD);};
struct CAr {std::vector<BYTE> b;size_t pos=0;bool over=false;CAr(std::initializer_list<BYTE> a):b(a){} CAr& operator>>(BYTE& x){if(pos==b.size()){over=true;x=0;}else x=b[pos++];return *this;} bool IsOverrun(){return over;} unsigned GetRemaining(){return over?0:(unsigned)(b.size()-pos);}};
struct CObj {};
bool IsValidObj(CObj* p){return p!=nullptr;}
struct ItemProp {DWORD dwItemKind2=1,dwEndurance=100,dwCost=1000;};
struct CItemElem {int m_nHitPoint=50;DWORD m_dwObjId=1;BYTE m_nRepairNumber=0;ItemProp prop;ItemProp* GetProp(){return &prop;}};
struct Inventory {CItemElem items[256];bool present[256]={};CItemElem* GetAtId(BYTE id){return present[id]?&items[id]:nullptr;}};
struct CUser: CObj, CMover {Inventory m_Inventory;int updates=0,notices=0;bool denyDebit=false;BOOL AddGold(int v){return denyDebit?FALSE:CMover::AddGold(v,FALSE);}void UpdateItem(int,BYTE id,int kind,DWORD val){++updates;CItemElem* i=m_Inventory.GetAtId(id);assert(i);if(kind==UI_HP)i->m_nHitPoint=(int)val;else if(kind==UI_RN)i->m_nRepairNumber=(BYTE)(val>100?100:val);}void AddDefinedText(int){++notices;}};
struct UserMgr {CUser* user=nullptr; CUser* GetUser(DPID,DPID){return user;}} g_UserMng;
struct CDPSrvr {void OnRepairItem(CAr&,DPID,DPID,LPBYTE,u_long);};

BOOL CMover::AddGold( int nGold, BOOL bSend )
{
	if( nGold == 0 )
		return TRUE;

	const long long total = (long long)GetGold() + nGold;
	if( total < 0 )
		return FALSE;
	int nTotal = total > INT_MAX ? INT_MAX : (int)total;

	SetGold( nTotal );

	if( bSend )
	{
	#ifdef __WORLDSERVER
		extern CUserMng	g_UserMng;
		g_UserMng.AddSetPointParam( this, DST_GOLD, nTotal );
	#endif	// __WORLDSERVER
	}

	return TRUE;
}
void CParty::SwapPartyMember( int first, int Second )
{
	if( first < 0 || Second < 0 || first >= m_nSizeofMember || Second >= m_nSizeofMember || first >= MAX_PTMEMBER_SIZE || Second >= MAX_PTMEMBER_SIZE )
		return;
	PartyMember PartyMemberBuf;

	memcpy( &PartyMemberBuf, &m_aMember[first], sizeof(PartyMember) );
	memcpy( &m_aMember[first], &m_aMember[Second], sizeof(PartyMember) );
	memcpy( &m_aMember[Second], &PartyMemberBuf, sizeof(PartyMember) );
}
void CParty::SetPartyMode( int nMode, DWORD dwSkillTime )
{
	if( nMode < 0 || nMode >= MAX_PARTYMODE )
		return;
	m_nModeTime[nMode] = (int)dwSkillTime;	
}
void CDPSrvr::OnRepairItem( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		BYTE c, nId;
		ar >> c;

		if( ar.IsOverrun() || c == 0 || c > MAX_REPAIRINGITEM || ar.GetRemaining() != c )
			return;

		// Validate the complete list before touching inventory or currency.
		bool seen[256] = { false };
		CItemElem* apItemRepair[MAX_REPAIRINGITEM];
		int		anRepair[MAX_REPAIRINGITEM];
		memset( anRepair, 0, sizeof(int) * MAX_REPAIRINGITEM );

		CItemElem* pItemElem;
		long long nCost = 0;
		int i = 0;
		for( i = 0; i < c; i++ )
		{
			apItemRepair[i]		= NULL;
			ar >> nId;
			if( ar.IsOverrun() || seen[nId] )
				return;
			seen[nId] = true;
			pItemElem	= pUser->m_Inventory.GetAtId( nId );
			if( pItemElem )
			{
				ItemProp* pItemProp	= pItemElem->GetProp();
				if( pItemProp )
				{
					if( pItemProp->dwItemKind2 >= IK2_WEAPON_HAND && pItemProp->dwItemKind2 <= IK2_ARMORETC )
					{
						if( pItemProp->dwEndurance == 0 || pItemProp->dwEndurance > INT_MAX || pItemElem->m_nHitPoint < 0 || (DWORD)pItemElem->m_nHitPoint > pItemProp->dwEndurance )
							return;
						int nRepair = 100 - (int)(( (long long)pItemElem->m_nHitPoint * 100 ) / pItemProp->dwEndurance);
						if( nRepair == 0 )
							continue;
						nCost += (long long)nRepair * ( pItemProp->dwCost / 1000 + 1 );
						if( nCost > INT_MAX )
							return;
						apItemRepair[i]		= pItemElem;
						anRepair[i]		= nRepair;
					}
				}
			}
		}

		if( pUser->GetGold() < nCost || !pUser->AddGold( -(int)nCost ) )
			return;

		for( i = 0; i < c; i++ )
		{
			if( apItemRepair[i] )
			{
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)apItemRepair[i]->m_dwObjId, UI_HP, apItemRepair[i]->GetProp()->dwEndurance );
				pUser->UpdateItem( ITYPE_ITEM, (BYTE)apItemRepair[i]->m_dwObjId, UI_RN, apItemRepair[i]->m_nRepairNumber + anRepair[i] );
			}
		}
		pUser->AddDefinedText( TID_GAME_REPAIRITEM );
	}
}

static int passed=0;
void check(bool ok,const char* name){if(!ok){printf("FAIL %s\n",name);fflush(stdout);std::exit(1);}++passed;printf("PASS %s\n",name);}
void setup(CUser& u,int gold=500){u.gold=gold;u.m_Inventory.present[1]=true;u.m_Inventory.items[1].m_dwObjId=1;g_UserMng.user=&u;}
void repair(CUser& u,std::initializer_list<BYTE> list){CAr ar(list);CDPSrvr s;s.OnRepairItem(ar,0,0,nullptr,0);}
int main(){
 CMover mover;mover.gold=10;check(mover.AddGold(5,FALSE)&&mover.gold==15,"gold positive");check(mover.AddGold(-15,FALSE)&&mover.gold==0,"gold exact debit");check(!mover.AddGold(-1,FALSE)&&mover.gold==0,"gold insufficient");
 CParty p;p.SwapPartyMember(0,1);check(p.m_aMember[0].id==2&&p.m_aMember[1].id==1,"party valid swap");p.SetPartyMode(3,42);check(p.m_nModeTime[3]==42,"party valid mode");
 {CUser u;setup(u);repair(u,{1,1});check(u.gold==400&&u.updates==2&&u.m_Inventory.items[1].m_nHitPoint==100&&u.notices==1,"repair valid");}
 {CUser u;setup(u,99);repair(u,{1,1});check(u.gold==99&&u.updates==0,"repair insufficient gold");}
 {CUser u;setup(u);repair(u,{0});check(u.gold==500&&u.updates==0,"repair empty");}
#ifndef BASELINE
 mover.gold=INT_MAX-2;check(mover.AddGold(100,FALSE)&&mover.gold==INT_MAX,"gold saturates");
 p.SwapPartyMember(0,-1);p.SwapPartyMember(0,6);check(p.m_aMember[0].id==2&&p.m_aMember[1].id==1,"party invalid indices no mutation");p.SetPartyMode(-1,99);p.SetPartyMode(4,99);check(p.m_nModeTime[3]==42,"party invalid mode no mutation");
 {CUser u;setup(u);repair(u,{2,1});check(u.gold==500&&u.updates==0,"repair truncated");}
 {CUser u;setup(u);repair(u,{1,1,1});check(u.gold==500&&u.updates==0,"repair trailing bytes");}
 {CUser u;setup(u);repair(u,{2,1,1});check(u.gold==500&&u.updates==0,"repair duplicate");}
 {CUser u;setup(u);CAr ar({26});ar.b.resize(27,1);CDPSrvr s;s.OnRepairItem(ar,0,0,nullptr,0);check(u.gold==500&&u.updates==0,"repair over capacity");}
 {CUser u;setup(u);u.m_Inventory.items[1].prop.dwEndurance=0;repair(u,{1,1});check(u.gold==500&&u.updates==0,"repair zero endurance");}
 {CUser u;setup(u);u.m_Inventory.items[1].m_nHitPoint=-1;repair(u,{1,1});check(u.gold==500&&u.updates==0,"repair negative HP");}
 {CUser u;setup(u);u.m_Inventory.items[1].m_nHitPoint=101;repair(u,{1,1});check(u.gold==500&&u.updates==0,"repair excessive HP");}
 {CUser u;setup(u);u.denyDebit=true;repair(u,{1,1});check(u.gold==500&&u.updates==0,"repair debit failure");}
 {CUser u;setup(u,INT_MAX);u.m_Inventory.items[1].m_nHitPoint=1000000000;u.m_Inventory.items[1].prop.dwEndurance=2000000000;repair(u,{1,1});check(u.gold==INT_MAX-100&&u.m_Inventory.items[1].m_nHitPoint==2000000000,"repair wide arithmetic");}
#endif
 printf("TOTAL %d\n",passed);return 0;
}
