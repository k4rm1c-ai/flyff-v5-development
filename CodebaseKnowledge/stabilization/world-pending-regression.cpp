#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define __WORLDSERVER
#define __VIRTOB1221
#define MAX_ADDOBJS 4
#define OT_CTRL 2
#define theLineFile ""
struct D3DXVECTOR3{float x,y,z;};
struct Lock{CRITICAL_SECTION c;int depth=0;Lock(){InitializeCriticalSection(&c);}~Lock(){DeleteCriticalSection(&c);}void Enter(const char*){EnterCriticalSection(&c);++depth;}void Leave(const char*){--depth;LeaveCriticalSection(&c);}};
struct CWorld;
struct AI{int calls=0;void InitAI(){++calls;}};
struct CObj{CWorld* world=nullptr;bool deleted=false,virt=false,dynamic=true;DWORD m_dwType=1;D3DXVECTOR3 pos{1,2,3};AI* m_pAIInterface=nullptr;int updates=0,ids=0;bool linked=false,inArray=false;
 CWorld* GetWorld(){return world;}void SetWorld(CWorld* w){world=w;}
 bool IsDelete(){return deleted;}bool IsDynamicObj(){return dynamic;}bool IsVirtual(){return virt;}
 D3DXVECTOR3 GetPos(){return pos;}void SetPos(D3DXVECTOR3 p){pos=p;}void UpdateLocalMatrix(){++updates;}
};
struct CCtrl: CObj{void AddItToGlobalId(){++ids;}};
struct Project{Lock m_AddRemoveLock;}prj;
struct Core{void CheckIdStack(){}}g_DPCoreClient;
int errors=0;void WriteError(const char*){++errors;}
struct CWorld{
 Lock m_AddRemoveLock;int m_cbAddObjs=0;CObj* m_apAddObjs[MAX_ADDOBJS]={};BOOL m_bAddItToGlobalId[MAX_ADDOBJS]={};
 bool failLink=false,failArray=false;int adds=0,remLinks=0,remArrays=0,views=0;
 BOOL VecInWorld(D3DXVECTOR3 p){return p.x>=0&&p.x<100;}
 FLOAT GetLandHeight(D3DXVECTOR3){return 5;}
 BOOL InsertObjLink(CObj* p){if(failLink)return FALSE;p->linked=true;return TRUE;}
 BOOL AddObjArray(CObj* p){if(failArray)return FALSE;p->inArray=true;++adds;return TRUE;}
 void RemoveObjLink(CObj* p){++remLinks;p->linked=false;}
 void RemoveObjArray(CObj* p){++remArrays;p->inArray=false;}
 void AddItToView(CCtrl*){++views;}
 void AddObj(CObj*,BOOL=FALSE);void RemoveObj(CObj*);void _add();
};

void CWorld::AddObj( CObj* pObj, BOOL bAddItToGlobalId )
{
	if( !pObj || pObj->IsDelete() || !VecInWorld( pObj->GetPos() ) || pObj->GetWorld() )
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
void CWorld::RemoveObj( CObj* pObj )
{
	if(!pObj) return;
#ifdef __WORLDSERVER
	m_AddRemoveLock.Enter(theLineFile);
	if(pObj->GetWorld()!=this || pObj->IsDelete())
	{ m_AddRemoveLock.Leave(theLineFile); return; }
	// A queued object does not yet own an array or link-map slot.
	for(int i=0;i<m_cbAddObjs;++i)
	{
		if(m_apAddObjs[i]==pObj)
		{
			m_apAddObjs[i]=NULL;
			pObj->SetWorld(NULL);
			m_AddRemoveLock.Leave(theLineFile);
			return;
		}
	}
#else
	if(pObj->GetWorld()!=this) return;
#endif
	pObj->SetWorld(NULL);
#if defined(__WORLDSERVER) && defined(__VIRTOB1221)
	if(!pObj->IsVirtual())
#endif
	RemoveObjLink(pObj);
	RemoveObjArray(pObj);
#ifdef __WORLDSERVER
	m_AddRemoveLock.Leave(theLineFile);
#endif
}
void CWorld::_add( void )
{
	CObj* pObj;
	BOOL bAddItToGlobalId;

//	CMclAutoLock	Lock2( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock( m_AddRemoveLock );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	m_AddRemoveLock.Enter( theLineFile );	// lock2

	g_DPCoreClient.CheckIdStack();

	int i = 0, pending = 0;
for( i = 0; i < m_cbAddObjs; i++ )
	{
		pObj	= m_apAddObjs[i];
		if(!pObj || pObj->IsDelete() || pObj->GetWorld()!=this) continue;

#ifdef __VIRTOB1221
		if( !pObj->IsVirtual() )
#endif	// __VIRTOB1221
		{
			if(!InsertObjLink(pObj))
			{
				m_apAddObjs[pending]=pObj; m_bAddItToGlobalId[pending++]=m_bAddItToGlobalId[i];
				continue;
			}
		}

		if( !AddObjArray( pObj ))			// m_apObject 에 넣는다.
		{
			WriteError( "if( !AddObjArray( pObj ))" );
			RemoveObjLink( pObj );
			m_apAddObjs[pending]=pObj; m_bAddItToGlobalId[pending++]=m_bAddItToGlobalId[i];
			continue;
		}

#ifdef __VIRTOB1221
		if( !pObj->IsVirtual() )
#endif	// __VIRTOB1221
		{
			if( pObj->IsDynamicObj() ) 
			{
				if( m_bAddItToGlobalId[i] )
					( (CCtrl*)pObj )->AddItToGlobalId();	// prj.m_objmap 와 prj.m_idPlayerToUserPtr에 넣는다.
				AddItToView( (CCtrl*)pObj );
			}
		}
	}
	for(int k=pending;k<m_cbAddObjs;++k) m_apAddObjs[k]=NULL;
	m_cbAddObjs=pending;

	m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}

int passed=0;void check(bool b,const char* n){if(!b){printf("FAIL %s\n",n);exit(1);}++passed;printf("PASS %s\n",n);}
int main(){
 {CWorld w;CCtrl p;AI a;p.m_pAIInterface=&a;w.AddObj(&p,TRUE);check(p.world==&w&&w.m_cbAddObjs==1&&a.calls==1&&p.pos.y==5,"accepted admission queues and initializes");w.RemoveObj(&p);check(!p.world&&!w.m_apAddObjs[0]&&!w.remLinks&&!w.remArrays&&w.m_AddRemoveLock.depth==0,"pending removal cancels without removing absent slots");w._add();check(!w.m_cbAddObjs&&!p.inArray&&!p.linked&&!p.ids&&!w.views,"cancelled entry cannot be published");}
 {CWorld w,other;CCtrl p;p.world=&other;w.RemoveObj(&p);check(p.world==&other&&!w.remLinks&&!w.remArrays&&w.m_AddRemoveLock.depth==0,"foreign owner unaffected");}
 {CWorld w;CCtrl p;w.AddObj(&p,TRUE);p.deleted=true;w.RemoveObj(&p);check(p.world==&w&&w.m_apAddObjs[0]==&p&&!w.remLinks&&!w.remArrays,"queued deletion retains ownership");w._add();check(!w.m_cbAddObjs&&!p.inArray&&!p.ids,"deleted entry not published");}
 {CWorld w;CCtrl p;p.deleted=true;w.AddObj(&p,TRUE);check(!p.world&&!w.m_cbAddObjs&&!p.updates,"deleted object not readmitted");}
 {CWorld w;CCtrl p;w.AddObj(&p,TRUE);w._add();check(p.inArray&&p.linked&&p.ids==1&&w.views==1&&!w.m_cbAddObjs,"ordinary insertion unchanged");w.RemoveObj(&p);check(!p.world&&!p.linked&&!p.inArray&&w.remLinks==1&&w.remArrays==1,"inserted object removes both slots");}
 {CWorld w;CCtrl p;p.virt=true;w.AddObj(&p,TRUE);w._add();check(p.inArray&&!p.linked&&!p.ids,"virtual object inserted without link or global id");w.RemoveObj(&p);check(!p.world&&!p.inArray&&!w.remLinks&&w.remArrays==1,"virtual removal skips absent link");}
 {CWorld w,other;CCtrl p;w.AddObj(&p,TRUE);p.world=&other;w._add();check(!w.m_cbAddObjs&&p.world==&other&&!p.inArray&&!p.ids&&!w.views,"stale queue owner cannot publish");}
 {CWorld w;CCtrl p;w.AddObj(&p,TRUE);w.failLink=true;w._add();check(w.m_cbAddObjs==1&&!p.inArray&&p.world==&w,"deferred link failure retains pending owner");w.RemoveObj(&p);w._add();check(!p.world&&!w.m_cbAddObjs&&!w.remLinks&&!w.remArrays,"deferred link failure can be cancelled");}
 {CWorld w;CCtrl p;w.AddObj(&p,TRUE);w.failArray=true;w._add();check(w.m_cbAddObjs==1&&!p.inArray&&!p.linked&&w.remLinks==1,"array failure rolls back link");w.RemoveObj(&p);check(!p.world&&w.remLinks==1&&!w.remArrays,"pending removal does not remove rolled-back link twice");}
 {CWorld w;CCtrl p;p.pos.x=-1;w.AddObj(&p,TRUE);check(!p.world&&!w.m_cbAddObjs,"invalid position remains unowned");}
 {CWorld w;CCtrl p[MAX_ADDOBJS+1];for(int i=0;i<MAX_ADDOBJS;++i)w.AddObj(&p[i],TRUE);w.AddObj(&p[MAX_ADDOBJS],TRUE);check(w.m_cbAddObjs==MAX_ADDOBJS&&!p[MAX_ADDOBJS].world,"full queue rejects new ownership");}
 printf("TOTAL %d\n",passed);
}
