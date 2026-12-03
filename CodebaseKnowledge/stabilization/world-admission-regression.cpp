#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#define __WORLDSERVER
const int MAX_ADDOBJS=3,MAX_DYNAMICOBJ=4,OT_CTRL=1;
const char* theLineFile="";
struct Lock{int held=0;void Enter(const char*){++held;}void Leave(const char*){--held;}};
int errors=0;void WriteError(const char*){++errors;}
struct D3DXVECTOR3{float x=0,y=0,z=0;};
struct CWorld;
struct AI{int calls=0;int* fillQueue=nullptr;void InitAI(){++calls;if(fillQueue)*fillQueue=MAX_ADDOBJS;}};
struct CObj{
 CWorld* m_pWorld=nullptr;DWORD m_dwObjAryIdx=0xffffffff,m_dwType=0;AI* m_pAIInterface=nullptr;D3DXVECTOR3 pos;bool dynamic=true,valid=true;
 bool IsDynamicObj(){return dynamic;}D3DXVECTOR3 GetPos(){return pos;}void SetPos(D3DXVECTOR3 v){pos=v;}void UpdateLocalMatrix(){}
 CWorld* GetWorld(){return m_pWorld;}void SetWorld(CWorld* w){m_pWorld=w;}void Delete();
};
using CCtrl=CObj;
struct Stack{std::vector<DWORD> a;int GetCount(){return (int)a.size();}DWORD Pop(){DWORD v=a.back();a.pop_back();return v;}void Push(DWORD x){a.push_back(x);}};
struct CWorld{
 Lock m_AddRemoveLock;int m_cbAddObjs=0;CObj* m_apAddObjs[MAX_ADDOBJS]={};BOOL m_bAddItToGlobalId[MAX_ADDOBJS]={};
 unsigned long m_dwObjNum=0;CCtrl* m_apObject[MAX_DYNAMICOBJ]={};Stack m_ObjStack;int deletes=0;
 BOOL VecInWorld(D3DXVECTOR3 v){return v.x>=0&&v.x<100&&v.z>=0&&v.z<100;}FLOAT GetLandHeight(D3DXVECTOR3){return 5;}
 void AddObj(CObj*,BOOL);BOOL AddObjArray(CObj*);void RemoveObjArray(CObj*);void DeleteObj(CObj*){++deletes;}
};
struct CWorldMng{Lock m_AddRemoveLock;CWorld* w=nullptr;CWorld* GetWorld(DWORD id){return id==1?w:nullptr;}BOOL AddObj(CObj*,DWORD,BOOL);};

void CWorld::AddObj( CObj* pObj, BOOL bAddItToGlobalId )
{
	if( !pObj || !VecInWorld( pObj->GetPos() ) || pObj->GetWorld() )
		return;

	if( pObj->IsDynamicObj() )
	{
#ifndef __WORLDSERVER
		// 이 코드는 데드락을 유발하므로(내부적 prj lock), _add에서 실행한다.
		if( bAddItToGlobalId ) {
			( (CCtrl*)pObj )->AddItToGlobalId();
		}
#endif	// __WORLDSERVER
		D3DXVECTOR3 v	= pObj->GetPos();
		FLOAT fHeight	= GetLandHeight( v );

		v.y		= ( v.y < fHeight ? fHeight : v.y );
		
		// 예외 처리...Door컨트롤은 땅에 묻혀두 됨
		if( pObj->m_dwType == OT_CTRL )
		{
#ifdef __DUNGEON_1118
			CCommonCtrl* pCCtrl = (CCommonCtrl*)pObj;
			
			CtrlProp* pProp = pCCtrl->GetProp();

			if( pProp )
			{
				if( pProp->dwCtrlKind1 == CK1_DOOR )
					v.y = pObj->GetPos().y;
			}
#endif	// __DUNGEON_1118
		}

		pObj->SetPos( v );
	}
	pObj->UpdateLocalMatrix();
#ifdef __WORLDSERVER
	// Reject full admission before invoking AI; recheck when publishing.
	m_AddRemoveLock.Enter(theLineFile);
	const bool room=m_cbAddObjs>=0 && m_cbAddObjs<MAX_ADDOBJS && !pObj->GetWorld();
	m_AddRemoveLock.Leave(theLineFile);
	if(!room) return;
#endif
	pObj->SetWorld( this );
	if( pObj->m_pAIInterface ) 
		pObj->m_pAIInterface->InitAI();

#ifdef __WORLDSERVER
	m_AddRemoveLock.Enter( theLineFile );
	if(m_cbAddObjs<0 || m_cbAddObjs>=MAX_ADDOBJS)
	{
		pObj->SetWorld(NULL);
		m_AddRemoveLock.Leave(theLineFile);
		WriteError("MAX_ADDOBJS");
		return;
	}
	m_bAddItToGlobalId[m_cbAddObjs]	= bAddItToGlobalId;
	m_apAddObjs[m_cbAddObjs++]	= pObj;
	m_AddRemoveLock.Leave( theLineFile );
#else	// __WORLDSERVER
	InsertObjLink( pObj );
	AddObjArray( pObj );
#endif	// __WORLDSERVER

#ifdef __CLIENT
	if( CMover::GetActiveMover() && CMover::GetActiveMover()->m_pActMover && CMover::GetActiveMover()->m_pActMover->IsFly() )
		if( pObj->GetType() == OT_MOVER )
			if( ((CMover *)pObj)->GetId() == m_idObjFocusOld )
				SetObjFocus( pObj );
#endif
}
BOOL CWorld::AddObjArray( CObj* pObj )
{
	if(!pObj) return FALSE;
#ifdef __WORLDSERVER
	if(m_dwObjNum>MAX_DYNAMICOBJ||pObj->m_dwObjAryIdx!=0xffffffff) return FALSE;
	DWORD index=0xffffffff;
	while(m_ObjStack.GetCount()>0)
	{
		const DWORD candidate=m_ObjStack.Pop();
		if(candidate<m_dwObjNum && candidate<MAX_DYNAMICOBJ && !m_apObject[candidate]) { index=candidate; break; }
	}
	if(index==0xffffffff)
	{
		if(m_dwObjNum>=MAX_DYNAMICOBJ) return FALSE;
		index=m_dwObjNum;
		++m_dwObjNum;
	}
	m_apObject[index]=(CCtrl*)pObj;
	pObj->m_dwObjAryIdx=index;
#else	// __WORLDSERVER
	CLandscape* pLandscape	= GetLandscape( pObj );
	if( NULL != pLandscape ) 
	{
		pLandscape->AddObjArray( pObj );
	}
	else 
	{
#ifndef __BEAST
		char szMessage[260]	= { 0, };
		sprintf( szMessage, "AOA error with landscape unloaded - g_pPlayer = %f, %f\t//pObj = %f, %f",
			g_pPlayer->GetPos().x, g_pPlayer->GetPos().z, pObj->GetPos().x, pObj->GetPos().z );
		DEBUGOUT2( szMessage );
#endif
	}
#endif	// __WORLDSERVER
	return TRUE;
}
void CWorld::RemoveObjArray( CObj* pObj )
{
	if(!pObj) return;
#ifdef __WORLDSERVER
	if( pObj->m_dwObjAryIdx >= MAX_DYNAMICOBJ || pObj->m_dwObjAryIdx>=m_dwObjNum )
	{
		WriteError( "RemoveObjArray  pObj->m_dwObjAryIdx == 0xffffffff " );
		return;
	}

	if( m_apObject[pObj->m_dwObjAryIdx] == pObj )
	{
		m_ObjStack.Push( pObj->m_dwObjAryIdx );
		m_apObject[pObj->m_dwObjAryIdx]		= NULL;
		pObj->m_dwObjAryIdx=0xffffffff;
	}
	else
	{
		WriteError( "RemoveObjArray m_apObject[pObj->m_dwObjAryIdx] != pObj " );
	}
#else	// __WORLDSERVER
	CLandscape* pLandscape	= GetLandscape( pObj );

	if( NULL != pLandscape ) 
	{
		pLandscape->RemoveObjArray( pObj );
	}
	else 
	{
#ifndef __BEAST
		char szMessage[260]	= { 0, };
		sprintf( szMessage, "ROA error with landscape unloaded - g_pPlayer = %f, %f\t//pObj = %f, %f",
			g_pPlayer->GetPos().x, g_pPlayer->GetPos().z, pObj->GetPos().x, pObj->GetPos().z );
		DEBUGOUT2( szMessage );
#endif
	}
#endif	// __WORLDSERVER
}
BOOL CWorldMng::AddObj( CObj* pObj, DWORD dwWorldID, BOOL bAddItToGlobalId )
{
	if(!pObj||pObj->GetWorld()) return FALSE;
	CWorld* pWorld;
//	CMclAutoLock Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	if( ( pWorld = GetWorld( dwWorldID ) ) )
	{
		pWorld->AddObj( pObj, bAddItToGlobalId );
		const BOOL accepted=pObj->GetWorld()==pWorld;
		m_AddRemoveLock.Leave( theLineFile );	// unlock1
		return accepted;
	}

	m_AddRemoveLock.Leave( theLineFile );	// unlock1
	return FALSE;
}
void CObj::Delete()
{
	if(m_pWorld) m_pWorld->DeleteObj( this );
}

int passed=0;void check(bool b,const char* name){if(!b){printf("FAIL %s\n",name);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",name);}
int main(){
 {CWorld w;CObj a;AI ai;a.m_pAIInterface=&ai;w.AddObj(&a,TRUE);check(a.GetWorld()==&w&&a.pos.y==5&&ai.calls==1&&w.m_cbAddObjs==1&&w.m_apAddObjs[0]==&a&&w.m_bAddItToGlobalId[0]&&w.m_AddRemoveLock.held==0,"valid add queues and initializes");w.AddObj(&a,TRUE);check(w.m_cbAddObjs==1&&ai.calls==1,"duplicate add not queued");}
 {CWorld w,other;CObj a,b;a.pos.x=-1;b.SetWorld(&other);w.AddObj(nullptr,TRUE);w.AddObj(&a,TRUE);w.AddObj(&b,TRUE);check(w.m_cbAddObjs==0&&!a.GetWorld()&&b.GetWorld()==&other,"null invalid position and foreign association rejected");}
 {CWorld w;CObj a;AI ai;a.m_pAIInterface=&ai;w.m_cbAddObjs=MAX_ADDOBJS;w.AddObj(&a,TRUE);check(w.m_cbAddObjs==MAX_ADDOBJS&&!a.GetWorld()&&ai.calls==0&&w.m_AddRemoveLock.held==0,"full queue rejects before AI and association");}
 {CWorld w;CObj a;AI ai;ai.fillQueue=&w.m_cbAddObjs;a.m_pAIInterface=&ai;w.AddObj(&a,TRUE);check(!a.GetWorld()&&w.m_cbAddObjs==MAX_ADDOBJS&&ai.calls==1&&w.m_AddRemoveLock.held==0,"saturation between precheck and publish restores association");}
 {CWorld w;CWorldMng m;m.w=&w;CObj a,b;b.pos.z=-1;check(!m.AddObj(nullptr,1,TRUE)&&!m.AddObj(&a,2,TRUE)&&!m.AddObj(&b,1,TRUE)&&m.m_AddRemoveLock.held==0,"manager reports invalid admission false");check(m.AddObj(&a,1,TRUE)&&!m.AddObj(&a,1,TRUE),"manager reports queued success once");w.m_cbAddObjs=MAX_ADDOBJS;CObj c;check(!m.AddObj(&c,1,FALSE)&&!c.GetWorld(),"manager propagates capacity failure");}
 {CWorld w;CObj a[5];for(int i=0;i<4;i++)if(!w.AddObjArray(&a[i]))return 2;check(w.m_dwObjNum==4&&w.m_apObject[3]==&a[3]&&a[3].m_dwObjAryIdx==3,"object array exact capacity");check(!w.AddObjArray(&a[4])&&w.m_dwObjNum==4&&a[4].m_dwObjAryIdx==0xffffffff,"full object array rejects without high-water growth");check(!w.AddObjArray(&a[0])&&w.m_dwObjNum==4,"already indexed object rejected");w.RemoveObjArray(&a[1]);check(!w.m_apObject[1]&&a[1].m_dwObjAryIdx==0xffffffff&&w.m_ObjStack.GetCount()==1,"remove clears array and object index");w.RemoveObjArray(&a[1]);check(w.m_ObjStack.GetCount()==1,"duplicate remove does not duplicate free index");check(w.AddObjArray(&a[4])&&a[4].m_dwObjAryIdx==1&&w.m_dwObjNum==4,"reuse freed slot at capacity");}
 {CWorld w;CObj a,b;w.AddObjArray(&a);w.m_ObjStack.Push(0);w.m_ObjStack.Push(100);w.m_ObjStack.Push(0xffffffff);check(w.AddObjArray(&b)&&b.m_dwObjAryIdx==1&&w.m_apObject[0]==&a&&w.m_ObjStack.GetCount()==0,"invalid recycled indices discarded");}
 {CWorld w;CObj a;w.m_dwObjNum=MAX_DYNAMICOBJ+1;check(!w.AddObjArray(&a)&&w.m_dwObjNum==MAX_DYNAMICOBJ+1,"corrupt high-water rejected");}
 {CWorld w;CObj a,b;w.AddObjArray(&a);b.m_dwObjAryIdx=0;w.RemoveObjArray(&b);check(w.m_apObject[0]==&a&&w.m_ObjStack.GetCount()==0,"wrong object removal preserves owner");b.m_dwObjAryIdx=999;w.RemoveObjArray(&b);w.RemoveObjArray(nullptr);check(w.m_apObject[0]==&a,"invalid removal index and null safe");}
 {CWorld w;CObj a;a.Delete();check(w.deletes==0,"unattached object delete safe");a.SetWorld(&w);a.Delete();check(w.deletes==1,"attached object deletion delegated");}
 printf("TOTAL %d\n",passed);
}
