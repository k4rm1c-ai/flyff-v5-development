#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef unsigned long u_long;
typedef unsigned DPID;
#define __ITEMNUM1025
#define __S050504_QUESTITEM
#define __S0910_NEWITEM_LOG
const int MAX_BANK=42,MAX_INVENTORY=42,IK3_QUEST=1,IK3_EVENTMAIN=2,IK3_CLOAK=3,ITYPE_ITEM=0,UI_NUM=1,TID_GAME_EQUIPTRADE=1,SM_BANK15=15,SM_BANK30=30;
const char* theLineFile="";
namespace FlyffRequestValidation{bool Finite(float v){return std::isfinite(v);}}
struct CAr{
 std::vector<BYTE> bytes;size_t pos=0;bool over=false;
 CAr(const std::vector<BYTE>& x):bytes(x){}
 bool IsOverrun()const{return over;}size_t GetRemaining()const{return over?0:bytes.size()-pos;}
 template<class T>CAr& operator>>(T& x){if(GetRemaining()<sizeof(T)){x=T{};over=true;pos=bytes.size();}else{memcpy(&x,bytes.data()+pos,sizeof(T));pos+=sizeof(T);}return *this;}
};
struct CObj{};
bool IsValidObj(CObj* p){return p!=nullptr;}
struct World{DWORD GetID(){return 1;}} world;
struct ItemProp{DWORD dwItemKind3=0,dwID=1,dwEndurance=100;char szName[16]="item";};
struct CItemElem{
 short m_nItemNum=0;DWORD m_idGuild=0,m_dwItemId=1,m_dwSerialNumber=1;int m_nHitPoint=100;BYTE m_bItemResist=0;int m_nResistAbilityOption=0;ItemProp prop;
 ItemProp* GetProp(){return &prop;}int GetAbilityOption(){return 0;}
};
struct Inventory{
 CItemElem item;bool fail=false,equipped=false;int calls=0;
 CItemElem* GetAtId(BYTE id){return id==1&&item.m_nItemNum>0?&item:nullptr;}
 int GetCount(){return item.m_nItemNum>0?1:0;}
 bool IsEquip(BYTE){return equipped;}
 BOOL Add(CItemElem* x){++calls;if(fail)return FALSE;item.m_nItemNum+=x->m_nItemNum;return TRUE;}
};
struct CUser: CObj{
 bool m_bBank=true,m_fVending=false,m_bGuildBank=false,denyGold=false,premium=false;
 void* m_pTrader=nullptr,*m_pVendor=nullptr;
 BYTE m_nSlot=0;DWORD m_idPlayerBank[3]={1,2,0},m_dwGoldBank[3]={0,0,0};
 Inventory m_Inventory,m_Bank[3];int gold=500,locks=0,put=0,get=0,full=0,moneySnapshots=0;
 void Lock(const char*){++locks;}void Unlock(const char*){--locks;}
 World* GetWorld(){return &world;}char* GetName(){return (char*)"player";}
 bool IsSMMode(int){return premium;}void AddDefinedText(int,const char*){}
 void AddBankIsFull(){++full;}void AddPutItemBank(BYTE,CItemElem*){++put;}void AddGetItemBank(CItemElem*){++get;}
 void RemoveItem(int,BYTE,int count){m_Inventory.item.m_nItemNum-=count;}
 void UpdateItemBank(BYTE slot,BYTE,int,int n){m_Bank[slot].item.m_nItemNum=(short)n;}
 int GetGold(){return gold;}BOOL AddGold(int v,BOOL=TRUE){if(denyGold)return FALSE;long long sum=(long long)gold+v;if(sum<0)return FALSE;gold=(int)(sum>INT_MAX?INT_MAX:sum);return TRUE;}
 void AddPutGoldBank(BYTE,DWORD,DWORD){++moneySnapshots;}
};
struct UserMgr{CUser* user=nullptr;CUser* GetUser(DPID,DPID){return user;}} g_UserMng;
struct LogItemInfo{const char* Action,*SendName,*RecvName,*ItemName;DWORD WorldId,Gold,Gold2,ItemNo,Gold_1;int Negudo,itemNumber,nAbilityOption,nSlot,nSlot1,nItemResist,nResistAbilityOption;};
struct CDPSrvr{int logs=0;void OnLogItem(LogItemInfo&){++logs;}
 void OnPutItemBank(CAr&,DPID,DPID,LPBYTE,u_long);
 void OnGetItemBank(CAr&,DPID,DPID,LPBYTE,u_long);
 void OnPutGoldBank(CAr&,DPID,DPID,LPBYTE,u_long);
 void OnGetGoldBank(CAr&,DPID,DPID,LPBYTE,u_long);
};

BOOL CanAdd( DWORD dwGold, int nPlus )
{
	return nPlus>0 && dwGold<=(DWORD)INT_MAX && (DWORD)nPlus<=(DWORD)INT_MAX-dwGold;
}
static bool ScaleShopPrice(int& price,float rate)
{
	const float adjusted=price*rate;
	if(!FlyffRequestValidation::Finite(adjusted)||(double)adjusted>INT_MAX||(double)adjusted<INT_MIN) return false;
	price=(int)adjusted; return true;
}
void CDPSrvr::OnPutItemBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nSlot, nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025

	ar >> nSlot >> nId >> nItemNum;
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSlot >= 3 || nItemNum<=0 )	// .masq//: SEC-06
		return;

	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	if( IsValidObj( (CObj*)pUser ) )
	{
		pUser->Lock( theLineFile ); // lock1
		if(!pUser->m_bBank||pUser->m_pTrader||pUser->m_pVendor||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }

#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
#endif // __S1105_BANKOPEN
		{
			CItemElem* pItemElem	= pUser->m_Inventory.GetAtId( nId );

			if( pItemElem == NULL|| !pItemElem->GetProp() || pItemElem->m_nItemNum<=0 )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

#ifdef __S050504_QUESTITEM
			if( nSlot != pUser->m_nSlot && pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
#else // __S050504_QUESTITEM
			if( nSlot != pUser->m_nSlot && pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
#endif // __S050504_QUESTITEM
			{
#ifdef __JAPAN__
				if( pItemElem->GetProp()->dwID != II_SYS_SYS_QUE_REDSOCKS )
				{
					pUser->Unlock( theLineFile );	// unlock1
					return;
				}
#else //__JAPAN__
				pUser->Unlock( theLineFile );	// unlock1
				return;
#endif //__JAPAN__
			}

				
			if( pItemElem->GetProp()->dwItemKind3 == IK3_EVENTMAIN || ( pItemElem->GetProp()->dwItemKind3 == IK3_CLOAK && pItemElem->m_idGuild != 0 ) )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

#ifdef __EVE_FLY0621
			if( pItemElem->m_dwItemId == II_RID_RID_BOR_EVEINSHOVER || pItemElem->m_dwItemId == II_RID_RID_BOR_LADOLF )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
#endif // __EVE_FLY0621

			if( pUser->m_Inventory.IsEquip( nId ) )
			{
				pUser->AddDefinedText( TID_GAME_EQUIPTRADE, "" );
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
			
#ifdef __ITEMNUM1025
			if( nItemNum > pItemElem->m_nItemNum )
				nItemNum	= pItemElem->m_nItemNum;
#else	// __ITEMNUM1025
			if( nItemNum > pItemElem->m_nItemNum )
				nItemNum	= (BYTE)pItemElem->m_nItemNum;
#endif	// __ITEMNUM1025
			if( nItemNum < 1 )
				nItemNum	= 1;

			if( MAX_BANK > pUser->m_Bank[nSlot].GetCount() )
			{
				CItemElem itemElem	= *pItemElem;
				itemElem.m_nItemNum		= nItemNum;
				if(!pUser->m_Bank[nSlot].Add(&itemElem)) { pUser->AddBankIsFull(); pUser->Unlock(theLineFile); return; }
				pUser->AddPutItemBank(nSlot,&itemElem);

				LogItemInfo aLogItem;
				aLogItem.Action = "P";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "BANK";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold();
				aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
				aLogItem.Negudo = 0;
				aLogItem.ItemName = pItemElem->GetProp()->szName;
				aLogItem.itemNumber = nItemNum;
				aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
				aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
#ifdef __S0910_NEWITEM_LOG
				aLogItem.nSlot1 = nSlot;
				aLogItem.nItemResist = pItemElem->m_bItemResist;
				aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
				aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );

#ifdef __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, nId, nItemNum );
#else	// __ITEMNUM1025
				pUser->RemoveItem( ITYPE_ITEM, nId, nItemNum, TRUE );
#endif	// __ITEMNUM1025
			}
			else
			{
				// 꽉차서 넣을수 가 없음. 메세지 처리
				pUser->AddBankIsFull();
			}
		}
		pUser->Unlock( theLineFile );	// unlock1
		
	}
}
void CDPSrvr::OnGetItemBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpBuf, u_long uBufSize )
{
	BYTE nSlot, nId;
#ifdef __ITEMNUM1025
	short nItemNum;
#else	// __ITEMNUM1025
	BYTE nItemNum;
#endif	// __ITEMNUM1025
	
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	
	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		if(!pUser->m_bBank||pUser->m_pTrader||pUser->m_pVendor||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }

		ar >> nSlot >> nId >> nItemNum;
		if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSlot >= 3 || nItemNum<=0 )	// .masq//: SEC-06
		{
			pUser->Unlock( theLineFile );
			return;
		}
#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
#endif // __S1105_BANKOPEN
		{
			CItemElem* pItemElem	= pUser->m_Bank[nSlot].GetAtId( nId );
			
			if( NULL == pItemElem|| !pItemElem->GetProp() || pItemElem->m_nItemNum<=0 )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}

#ifdef __S050504_QUESTITEM
			if( pUser->m_nSlot != nSlot && pItemElem->GetProp()->dwItemKind3 == IK3_QUEST )
			{
				pUser->Unlock( theLineFile );	// unlock1
				return;
			}
#endif // __S050504_QUESTITEM
			
			if( nItemNum > pItemElem->m_nItemNum )
				nItemNum = pItemElem->m_nItemNum;
			if( nItemNum < 1 )
				nItemNum	= 1;
			
			if( MAX_INVENTORY > pUser->m_Inventory.GetCount() )
			{
				CItemElem itemElem	= *pItemElem;
				itemElem.m_nItemNum		= nItemNum;
				if(!pUser->m_Inventory.Add(&itemElem)) { pUser->AddBankIsFull(); pUser->Unlock(theLineFile); return; }
				pUser->AddGetItemBank(&itemElem);

				LogItemInfo aLogItem;
				aLogItem.Action = "G";
				aLogItem.SendName = "BANK";
				aLogItem.RecvName = pUser->GetName();
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold();
				aLogItem.ItemNo = pItemElem->m_dwSerialNumber;
				aLogItem.Negudo = 0;
				aLogItem.ItemName = pItemElem->GetProp()->szName;
				aLogItem.itemNumber = nItemNum;
				aLogItem.nAbilityOption = pItemElem->GetAbilityOption();
				aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
#ifdef __S0910_NEWITEM_LOG
				aLogItem.nSlot = nSlot;
				aLogItem.nItemResist = pItemElem->m_bItemResist;
				aLogItem.nResistAbilityOption = pItemElem->m_nResistAbilityOption;
				aLogItem.Negudo = int((float)pItemElem->m_nHitPoint * 100 / (float)pItemElem->GetProp()->dwEndurance );
#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
				pUser->UpdateItemBank( nSlot, nId, UI_NUM, pItemElem->m_nItemNum - nItemNum );		// 은행에 빼기및 전송
			}
			else
			{
				// 꽉차서 넣을수 가 없음. 메세지 처리
				pUser->AddBankIsFull();
			}
		}		
		pUser->Unlock( theLineFile );	// unlock1
	}
}
void CDPSrvr::OnPutGoldBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpbuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );
	DWORD dwGold;
	BYTE nSlot;
	ar >> nSlot >> dwGold;
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSlot >= 3 || dwGold>(DWORD)INT_MAX )	// .masq//: SEC-06
		return;
	
	int nGold = dwGold;
	if( nGold <= 0 )
		return;

	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		if(!pUser->m_bBank||pUser->m_pTrader||pUser->m_pVendor||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }
		
	#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
	#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
	#endif // __S1105_BANKOPEN
		{
			if( nGold > pUser->GetGold() )
				nGold = pUser->GetGold();
			
			// 은행돈이 overflow되지 않게 한다.
			if( CanAdd(pUser->m_dwGoldBank[nSlot], nGold) )
			{
				LogItemInfo aLogItem;
				aLogItem.Action = "P";
				aLogItem.SendName = pUser->GetName();
				aLogItem.RecvName = "BANK";
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold() - nGold;
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = nGold;
				aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
			#ifdef __S0910_NEWITEM_LOG
				aLogItem.nSlot1 = nSlot;
			#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
				
				//pUser->m_dwGoldBank[nSlot]	+= nGold;
				//pUser->m_dwGold -= nGold;
				
				if(!pUser->AddGold(-nGold,FALSE)) { pUser->Unlock(theLineFile); return; }
				pUser->m_dwGoldBank[nSlot] += nGold;
				
				pUser->AddPutGoldBank( nSlot, pUser->GetGold(), pUser->m_dwGoldBank[nSlot] );
			}
		}		
		pUser->Unlock( theLineFile );	// unlock1
	}
}
void CDPSrvr::OnGetGoldBank( CAr & ar, DPID dpidCache, DPID dpidUser, LPBYTE lpbuf, u_long uBufSize )
{
	CUser* pUser	= g_UserMng.GetUser( dpidCache, dpidUser );

	DWORD dwGold;
	BYTE nSlot;
	ar >> nSlot >> dwGold;
	if( ar.IsOverrun() || ar.GetRemaining()!=0 || nSlot >= 3 || dwGold>(DWORD)INT_MAX )	// .masq//: SEC-06
		return;

	int nGold = dwGold;		
	if( nGold <= 0 )
		return;

	if( IsValidObj( (CObj*)pUser ) )
	{
		//		CMclAutoLock	Lock( pUser->m_AccessLock );
		pUser->Lock( theLineFile );	// lock1
		if(!pUser->m_bBank||pUser->m_pTrader||pUser->m_pVendor||pUser->m_fVending||pUser->m_bGuildBank) { pUser->Unlock(theLineFile); return; }
		
	#ifdef __S1105_BANKOPEN
		if( pUser->m_idPlayerBank[nSlot] != 0 )
	#else // __S1105_BANKOPEN
		if( pUser->m_nSlot == nSlot || ( pUser->m_idPlayerBank[nSlot] != 0 && ( pUser->IsSMMode( SM_BANK15 ) || pUser->IsSMMode( SM_BANK30 ) ) ) )
	#endif // __S1105_BANKOPEN
		{
			if( nGold > pUser->m_dwGoldBank[nSlot] )
				nGold = pUser->m_dwGoldBank[nSlot];

			if( CanAdd(pUser->GetGold(), nGold) )
			{
				LogItemInfo aLogItem;
				aLogItem.Action = "G";
				aLogItem.SendName = "BANK";
				aLogItem.RecvName = pUser->GetName();
				aLogItem.WorldId = pUser->GetWorld()->GetID();
				aLogItem.Gold = pUser->GetGold();
				aLogItem.Gold2 = pUser->GetGold() + nGold;
				aLogItem.ItemName = "SEED";
				aLogItem.itemNumber = nGold;
				aLogItem.Gold_1 = pUser->m_dwGoldBank[pUser->m_nSlot];
			#ifdef __S0910_NEWITEM_LOG
				aLogItem.nSlot = nSlot;
			#endif // __S0910_NEWITEM_LOG
				OnLogItem( aLogItem );
				
//				pUser->m_dwGold += nGold;
//				pUser->m_dwGoldBank[nSlot]	-= nGold;
				if(!pUser->AddGold(nGold,FALSE)) { pUser->Unlock(theLineFile); return; }
				pUser->m_dwGoldBank[nSlot] -= nGold;
				
				pUser->AddPutGoldBank( nSlot, pUser->GetGold(), pUser->m_dwGoldBank[nSlot] );		
			}
		}		
		pUser->Unlock( theLineFile );	// unlock1
	}
}
static int BoundedVitalSum(int current,int delta)
{
	const long long sum=(long long)current+delta;
	return sum>INT_MAX?INT_MAX:sum<INT_MIN?INT_MIN:(int)sum;
}

static int passed=0;void check(bool ok,const char* name){if(!ok){printf("FAIL %s\n",name);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",name);}
template<class T>void push(std::vector<BYTE>& b,T x){auto p=(BYTE*)&x;b.insert(b.end(),p,p+sizeof(x));}
std::vector<BYTE> item(BYTE slot,short count){std::vector<BYTE> b;push(b,slot);push(b,(BYTE)1);push(b,count);return b;}
std::vector<BYTE> money(BYTE slot,DWORD amount){std::vector<BYTE> b;push(b,slot);push(b,amount);return b;}
void call(CUser& u,std::vector<BYTE> b,void(CDPSrvr::*f)(CAr&,DPID,DPID,LPBYTE,u_long)){g_UserMng.user=&u;CDPSrvr s;CAr a(b);(s.*f)(a,0,0,nullptr,0);if(u.locks)exit(2);}
int main(){
 check(CanAdd(0,1)&&CanAdd(INT_MAX-1,1),"currency valid boundaries");
 check(!CanAdd(INT_MAX,1)&&!CanAdd(0xffffffffUL,1)&&!CanAdd(1,-1)&&!CanAdd(1,0),"currency invalid additions");
 int p=101;check(ScaleShopPrice(p,0.5f)&&p==50,"shop valid float truncation");
 p=INT_MAX;check(!ScaleShopPrice(p,2.0f)&&p==INT_MAX,"shop price overflow preserves price");
 p=100;check(!ScaleShopPrice(p,INFINITY)&&p==100,"shop nonfinite rate rejected");
 check(BoundedVitalSum(INT_MAX,1)==INT_MAX&&BoundedVitalSum(INT_MIN,-1)==INT_MIN,"vital addition saturates signed bounds");
 check(BoundedVitalSum(10,-20)==-10&&BoundedVitalSum(0,999999999)==999999999,"vital valid sum and sentinel preserved");
 auto dep=&CDPSrvr::OnPutItemBank,wd=&CDPSrvr::OnGetItemBank,gd=&CDPSrvr::OnPutGoldBank,gw=&CDPSrvr::OnGetGoldBank;
 {CUser u;u.m_Inventory.item.m_nItemNum=5;call(u,item(0,2),dep);check(u.m_Inventory.item.m_nItemNum==3&&u.m_Bank[0].item.m_nItemNum==2&&u.put==1,"valid bank item deposit");}
 {CUser u;u.m_Inventory.item.m_nItemNum=5;u.m_bBank=false;call(u,item(0,2),dep);check(u.m_Inventory.item.m_nItemNum==5&&u.put==0&&u.m_Bank[0].calls==0,"unconfirmed bank deposit rejected");}
 {CUser u;u.m_Inventory.item.m_nItemNum=5;u.m_Bank[0].fail=true;call(u,item(0,2),dep);check(u.m_Inventory.item.m_nItemNum==5&&u.put==0&&u.full==1,"failed destination insert preserves inventory");}
 {CUser u;u.m_Inventory.item.m_nItemNum=5;auto b=item(0,2);b.pop_back();call(u,b,dep);check(u.m_Inventory.item.m_nItemNum==5&&u.put==0,"truncated deposit rejected");}
 {CUser u;u.m_Inventory.item.m_nItemNum=5;auto b=item(0,2);b.push_back(0);call(u,b,dep);check(u.m_Inventory.item.m_nItemNum==5&&u.put==0,"trailing deposit rejected");}
 {CUser u;u.m_Inventory.item.m_nItemNum=5;call(u,item(0,-1),dep);check(u.m_Inventory.item.m_nItemNum==5&&u.put==0,"negative deposit rejected");}
 {CUser u;u.m_Inventory.item.m_nItemNum=5;call(u,item(1,2),dep);check(u.m_Inventory.item.m_nItemNum==5&&u.put==0,"cross-slot deposit requires mode");u.premium=true;call(u,item(1,2),dep);check(u.m_Inventory.item.m_nItemNum==3&&u.m_Bank[1].item.m_nItemNum==2,"allowed premium bank slot");}
 {CUser u;u.m_Inventory.item.m_nItemNum=5;u.m_pTrader=(void*)1;call(u,item(0,2),dep);check(u.put==0,"trade excludes bank deposit");}
 {CUser u;u.m_Bank[0].item.m_nItemNum=5;call(u,item(0,2),wd);check(u.m_Bank[0].item.m_nItemNum==3&&u.m_Inventory.item.m_nItemNum==2&&u.get==1,"valid item withdrawal");}
 {CUser u;u.m_Bank[0].item.m_nItemNum=5;u.m_Inventory.fail=true;call(u,item(0,2),wd);check(u.m_Bank[0].item.m_nItemNum==5&&u.get==0&&u.full==1,"failed withdrawal insert preserves bank");}
 {CUser u;u.m_Bank[0].item.m_nItemNum=5;u.m_bBank=false;call(u,item(0,2),wd);check(u.m_Bank[0].item.m_nItemNum==5&&u.get==0,"unconfirmed withdrawal rejected");}
 {CUser u;call(u,money(0,100),gd);check(u.gold==400&&u.m_dwGoldBank[0]==100&&u.moneySnapshots==1,"valid gold deposit");}
 {CUser u;u.m_bBank=false;call(u,money(0,100),gd);check(u.gold==500&&u.m_dwGoldBank[0]==0,"unconfirmed gold deposit");}
 {CUser u;u.m_dwGoldBank[0]=INT_MAX-10;call(u,money(0,20),gd);check(u.gold==500&&u.m_dwGoldBank[0]==INT_MAX-10,"bank balance overflow rejected");}
 {CUser u;u.denyGold=true;call(u,money(0,100),gd);check(u.gold==500&&u.m_dwGoldBank[0]==0&&u.moneySnapshots==0,"gold debit failure preserves bank");}
 {CUser u;u.m_dwGoldBank[0]=100;call(u,money(0,50),gw);check(u.gold==550&&u.m_dwGoldBank[0]==50&&u.moneySnapshots==1,"valid gold withdrawal");}
 {CUser u;u.m_dwGoldBank[0]=100;u.gold=INT_MAX;call(u,money(0,50),gw);check(u.gold==INT_MAX&&u.m_dwGoldBank[0]==100,"wallet overflow rejects withdrawal");}
 {CUser u;u.m_dwGoldBank[0]=100;u.denyGold=true;call(u,money(0,50),gw);check(u.gold==500&&u.m_dwGoldBank[0]==100&&u.moneySnapshots==0,"gold credit failure preserves bank");}
 {CUser u;call(u,money(0,0xffffffffUL),gd);check(u.gold==500&&u.m_dwGoldBank[0]==0,"invalid gold request range");}
 printf("TOTAL %d\n",passed);
}
