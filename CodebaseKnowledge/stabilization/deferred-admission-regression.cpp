#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <map>
using std::map;
#define __WORLDSERVER
#define SAFE_DELETE(p) {delete (p); (p)=NULL;}
const DWORD NULL_ID=0xffffffff,OT_MOVER=1;
typedef DWORD OBJID;typedef unsigned long u_long;
const int MAX_ADDOBJS=8,MAX_DYNAMICOBJ=8;
const char* theLineFile="";
struct Lock{int held=0;void Enter(const char*){++held;}void Leave(const char*){--held;}};
void WriteError(const char*){}
struct D3DXVECTOR3{float x,y,z;D3DXVECTOR3(float a=0,float b=0,float c=0):x(a),y(b),z(c){}};
struct CWorld;
int destroyed=0;
struct CObj{
 CWorld* w=nullptr;bool deleted=false,linkOK=true,arrayOK=true,linked=false,dynamic=true,player=false;
 DWORD m_dwObjAryIdx=0xffffffff,m_objid=NULL_ID,m_idPlayer=0xffffffff; D3DXVECTOR3 m_vRemoval;
 int globalAdds=0,viewAdds=0; virtual ~CObj(){++destroyed;}
 bool IsDelete(){return deleted;}bool IsDynamicObj(){return dynamic;}void SetWorld(CWorld* p){w=p;}CWorld* GetWorld(){return w;}
 OBJID GetId(){return m_objid;}DWORD GetType(){return OT_MOVER;}BOOL IsPlayer(){return player;}
 void AddItToGlobalId(){++globalAdds;} void RemoveItFromGlobalId();
};
using CCtrl=CObj;using CMover=CObj;
struct ObjMap{map<DWORD,CCtrl*> m;BOOL Lookup(DWORD id,CCtrl*& p){auto i=m.find(id);if(i==m.end())return FALSE;p=i->second;return TRUE;}void RemoveKey(DWORD id){m.erase(id);}};
struct Project{Lock m_AddRemoveLock;ObjMap m_objmap;map<u_long,CMover*> m_idPlayerToUserPtr;}prj;
struct Core{void CheckIdStack(){}}g_DPCoreClient;
struct CWorld{
 Lock m_AddRemoveLock,m_csReplaceObj,m_csModifyLink;
 CObj* m_apAddObjs[MAX_ADDOBJS]={},*m_apObject[MAX_DYNAMICOBJ]={},*m_apDeleteObjs[MAX_ADDOBJS]={},*m_apModifyLink[MAX_ADDOBJS]={};
 BOOL m_bAddItToGlobalId[MAX_ADDOBJS]={};
 struct Replacement{CObj* pObj=nullptr;}m_aReplaceObj[MAX_ADDOBJS];
 int m_cbAddObjs=0,m_nDeleteObjs=0,m_cbReplaceObj=0,m_cbModifyLink=0;DWORD m_dwObjNum=0;
 int removeLinkCalls=0,removeArrayCalls=0;
 BOOL InsertObjLink(CObj* p){if(!p->linkOK)return FALSE;p->linked=true;return TRUE;}
 BOOL AddObjArray(CObj* p){if(!p->arrayOK||m_dwObjNum>=MAX_DYNAMICOBJ)return FALSE;p->m_dwObjAryIdx=m_dwObjNum;m_apObject[m_dwObjNum++]=p;return TRUE;}
 BOOL RemoveObjLink(CObj* p){++removeLinkCalls;p->linked=false;return TRUE;}
 void RemoveObjArray(CObj* p){++removeArrayCalls;m_apObject[p->m_dwObjAryIdx]=NULL;p->m_dwObjAryIdx=0xffffffff;}
 void AddItToView(CCtrl* p){++p->viewAdds;}
 void queue(CObj* p,BOOL flag){p->w=this;m_apAddObjs[m_cbAddObjs]=p;m_bAddItToGlobalId[m_cbAddObjs++]=flag;}
 void mark(CObj* p){p->deleted=true;m_apDeleteObjs[m_nDeleteObjs++]=p;}
 BOOL DoNotAdd(CObj*);BOOL PreremoveObj(OBJID);void _add();void _delete();
};
BOOL CWorld::DoNotAdd( CObj* pObj )
{
	if(!pObj) return FALSE;
//	CMclAutoLock	Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	int i = 0;
for( i = 0; i < m_cbAddObjs; i++ )
	{
		if( m_apAddObjs[i] == pObj )
		{
			if(pObj->IsDelete()) { m_AddRemoveLock.Leave(theLineFile); return FALSE; }
			pObj->SetWorld( NULL );
			m_apAddObjs[i]	= NULL;
			m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return TRUE;
		}
	}
	m_AddRemoveLock.Leave( theLineFile );	// unlock1
	return FALSE;
}
BOOL CWorld::PreremoveObj( OBJID objid )
{
	CObj* pObj;
//	CMclAutoLock	Lock( m_AddRemoveLock );
	m_AddRemoveLock.Enter( theLineFile );	// lock1

	int i = 0;
for( i = 0; i < m_cbAddObjs; i++ )
	{
		pObj	= m_apAddObjs[i];
		if( pObj && pObj->IsDynamicObj() && ( (CCtrl*)pObj )->GetId() == objid )
		{
			if(!pObj->IsDelete()) SAFE_DELETE( m_apAddObjs[i] );
			m_AddRemoveLock.Leave( theLineFile );	// unlock1
			return TRUE;
		}
	}
	m_AddRemoveLock.Leave( theLineFile );	// unlock1
	return FALSE;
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
		if(!pObj || pObj->IsDelete()) continue;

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
void CWorld::_delete( void )
{
	CObj* pObj;

//	CMclAutoLock	Lock( prj.m_AddRemoveLock );
//	CMclAutoLock	Lock1( m_AddRemoveLock );
//	CMclAutoLock	Lock2( m_csReplaceObj );
//	CMclAutoLock	Lock3( m_csModifyLink );
	prj.m_AddRemoveLock.Enter( theLineFile );	// lock1
	m_AddRemoveLock.Enter( theLineFile );	// lock2
	m_csReplaceObj.Enter( theLineFile );	// lock3
	m_csModifyLink.Enter( theLineFile );	// lock4
	int i = 0;
	for( i = 0; i < m_nDeleteObjs; i++ )
	{
		pObj	= m_apDeleteObjs[i];
		if(!pObj) continue;
		for(int k=0;k<m_cbAddObjs;++k) if(m_apAddObjs[k]==pObj) m_apAddObjs[k]=NULL;
		int j = 0;
		for( j = 0; j < m_cbReplaceObj; j++ )
		{
			if( m_aReplaceObj[j].pObj == pObj )
				m_aReplaceObj[j].pObj	= NULL;
		}
		
		for( j = 0; j < m_cbModifyLink; j++ )
		{
			if( m_apModifyLink[j] == pObj )
			{
				m_apModifyLink[j]	= NULL;
				pObj->m_vRemoval	= D3DXVECTOR3( 0.0f, 0.0f, 0.0f );
			}
		}

#if 0
		if( pObj->GetType() == OT_MOVER && ( (CMover*)pObj )->IsPlayer() )
			m_cbUser--;
#endif
		
		if(pObj->m_dwObjAryIdx<MAX_DYNAMICOBJ && pObj->m_dwObjAryIdx<m_dwObjNum && m_apObject[pObj->m_dwObjAryIdx]==pObj)
		{
#ifdef __VIRTOB1221
		if( !pObj->IsVirtual() )
#endif	// __VIRTOB1221
			RemoveObjLink( pObj );
		RemoveObjArray( pObj );
		}
		SAFE_DELETE( pObj );
	}
	m_nDeleteObjs	= 0;

	m_csModifyLink.Leave( theLineFile );	// unlock4
	m_csReplaceObj.Leave( theLineFile );	// unlock3
	m_AddRemoveLock.Leave( theLineFile );	// unlock2
	prj.m_AddRemoveLock.Leave( theLineFile );	// unlock1
}
void CObj::RemoveItFromGlobalId( void )
{
	if(m_objid==NULL_ID) return;
	CCtrl* owner=NULL;
	if(prj.m_objmap.Lookup(m_objid,owner) && owner==this) prj.m_objmap.RemoveKey(m_objid);
	if(OT_MOVER==GetType() && ((CMover*)this)->IsPlayer() && ((CMover*)this)->m_idPlayer!=(u_long)0xffffffff)
	{
		map<u_long,CMover*>::iterator it=prj.m_idPlayerToUserPtr.find(((CMover*)this)->m_idPlayer);
		if(it!=prj.m_idPlayerToUserPtr.end() && it->second==(CMover*)this) prj.m_idPlayerToUserPtr.erase(it);
	}
}

int passed=0;void check(bool ok,const char* name){if(!ok){printf("FAIL %s\n",name);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",name);}
int main(){
 {CWorld w;CObj a,b,c;a.linkOK=false;b.arrayOK=false;w.queue(&a,FALSE);w.queue(&b,TRUE);w.queue(&c,TRUE);w._add();check(w.m_cbAddObjs==2&&w.m_apAddObjs[0]==&a&&w.m_apAddObjs[1]==&b&&w.m_apAddObjs[2]==NULL,"failed insertions stay queued in order");check(!a.linked&&!b.linked&&c.linked&&c.globalAdds==1&&c.viewAdds==1&&w.removeLinkCalls==1,"failed array admission rolls back link");check(!w.m_bAddItToGlobalId[0]&&w.m_bAddItToGlobalId[1],"retry retains global registration flags");a.linkOK=true;b.arrayOK=true;w._add();check(w.m_cbAddObjs==0&&a.linked&&b.linked&&a.globalAdds==0&&b.globalAdds==1&&c.globalAdds==1,"retry succeeds without republishing admitted object");check(w.m_AddRemoveLock.held==0&&prj.m_AddRemoveLock.held==0,"add locks released");}
 {CWorld w;CObj a;w.queue(&a,TRUE);check(w.DoNotAdd(&a)&&!a.w&&!w.m_apAddObjs[0],"unmarked pending object can be cancelled");check(!w.DoNotAdd(&a),"cancellation is idempotent");}
 {CWorld w;CObj* p=new CObj;p->m_objid=17;w.queue(p,TRUE);w.mark(p);int before=destroyed;check(!w.DoNotAdd(p)&&w.m_apAddObjs[0]==p,"marked pending object stays deletion-owned");check(w.PreremoveObj(17)&&destroyed==before,"preremove does not free deletion-owned object");w._add();check(w.m_cbAddObjs==0&&p->viewAdds==0,"marked pending object never published");w._delete();check(destroyed==before+1&&w.m_nDeleteObjs==0&&!w.removeArrayCalls&&!w.removeLinkCalls,"pending delete frees once without unlinking nonexistent slot");}
 {CWorld w;CObj* p=new CObj;w.queue(p,TRUE);p->arrayOK=false;w._add();w.mark(p);w.m_cbReplaceObj=1;w.m_aReplaceObj[0].pObj=p;w.m_cbModifyLink=1;w.m_apModifyLink[0]=p;int before=destroyed;w._delete();check(destroyed==before+1&&!w.m_apAddObjs[0]&&!w.m_aReplaceObj[0].pObj&&!w.m_apModifyLink[0],"delete clears all queued references to failed admission");}
 {CWorld w;CObj* p=new CObj;w.queue(p,TRUE);w._add();w.mark(p);int before=destroyed;w._delete();check(destroyed==before+1&&w.removeArrayCalls==1&&w.removeLinkCalls==1&&!w.m_apObject[0],"indexed deletion removes owned slot and link");}
 {CWorld w;CObj* p=new CObj;p->m_objid=42;w.queue(p,FALSE);int before=destroyed;check(w.PreremoveObj(42)&&destroyed==before+1&&!w.m_apAddObjs[0],"unmarked prere move frees pending object once");}
 {CObj owner,other;owner.m_objid=5;other.m_objid=5;owner.player=other.player=true;owner.m_idPlayer=other.m_idPlayer=10;prj.m_objmap.m[5]=&owner;prj.m_idPlayerToUserPtr[10]=&owner;other.RemoveItFromGlobalId();check(prj.m_objmap.m[5]==&owner&&prj.m_idPlayerToUserPtr[10]==&owner,"stale object cannot erase another owner");owner.RemoveItFromGlobalId();check(prj.m_objmap.m.empty()&&prj.m_idPlayerToUserPtr.empty(),"owner removes its own registrations");owner.RemoveItFromGlobalId();check(prj.m_objmap.m.empty()&&prj.m_idPlayerToUserPtr.empty(),"repeat unregister safe");}
 printf("TOTAL %d\n",passed);
}
