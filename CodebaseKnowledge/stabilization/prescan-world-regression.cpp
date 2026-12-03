#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <cerrno>
#include <cctype>
#include <string>
#include <map>
#define __WORLDSERVER
#define TRACE(...) ((void)0)
const int NUM_FUNC=10,NUM_GLOBAL_VARS=10,MAX_TOKENSTR=1024,MAX_DELETEOBJS=3,FINISHED=1,IDENTIFIER=2,KEYWORD=3,VAR=4,DEFINE=5,ENUM=6,INCLUDE=7,COMPILER=8,INTERPRITER=9;
typedef std::string CString;
struct FuncType{char name[32];char* loc;};
struct VarType{char varName[32];int varType,value;};
struct DefMap{std::map<std::string,char*> entries;~DefMap(){for(auto& e:entries)delete[] e.second;}void SetAt(const CString& n,char* p){entries[n]=p;}};
static std::map<std::string,std::string> includes;
struct CScanner{
 char* m_pProg=nullptr,*m_pBuf=nullptr,*m_lpMark=nullptr;int m_nProgSize=0;BYTE m_bMemFlag=0;BOOL m_bWideChar=0;char m_szFileName[256]={};
 void Free(){if(m_pBuf&&!m_bMemFlag)delete[] m_pBuf;m_pProg=m_pBuf=nullptr;}
 BOOL Load(const char* name){auto i=includes.find(name);if(i==includes.end())return FALSE;Free();m_bMemFlag=0;m_bWideChar=0;m_nProgSize=(int)i->second.size();m_pBuf=new char[m_nProgSize+2]{};memcpy(m_pBuf,i->second.data(),m_nProgSize);m_pProg=m_pBuf;strcpy_s(m_szFileName,name);return TRUE;}
 ~CScanner(){Free();}
};
struct CScript:CScanner{
 int process=INTERPRITER,funcIndex=0,gVarIndex=0,tok=0,tokenType=0;
 char storage[MAX_TOKENSTR]={};char* token=storage;CString Token;char* previous=nullptr;
 FuncType funcTable[NUM_FUNC]={};VarType globalVars[NUM_GLOBAL_VARS]={};DefMap m_localDef,m_globalDef;
 BOOL LookupDefine(const CString& n,void*& p){auto i=m_localDef.entries.find(n);if(i!=m_localDef.entries.end()){p=i->second;return TRUE;}i=m_globalDef.entries.find(n);if(i!=m_globalDef.entries.end()){p=i->second;return TRUE;}return FALSE;}
 void GetTkn(){previous=m_pProg;tok=tokenType=0;while(*m_pProg&&isspace((unsigned char)*m_pProg))++m_pProg;char* start=m_pProg;
 if(!*start){tok=FINISHED;token[0]=0;Token="";return;}
 if(*start=='"'){start=++m_pProg;while(*m_pProg&&*m_pProg!='"')++m_pProg;Token.assign(start,m_pProg-start);if(*m_pProg)++m_pProg;}
 else if(isalnum((unsigned char)*start)||*start=='_'||(*start=='-'&&isdigit((unsigned char)start[1]))){++m_pProg;while(isalnum((unsigned char)*m_pProg)||*m_pProg=='_'||*m_pProg=='.')++m_pProg;Token.assign(start,m_pProg-start);}
 else {++m_pProg;Token.assign(start,1);}
 if(Token.size()>=MAX_TOKENSTR)exit(9);strcpy_s(storage,Token.c_str());
 if(Token=="enum")tok=ENUM;else if(Token=="include")tok=INCLUDE;else if(Token=="define")tok=DEFINE;else if(Token=="int")tok=VAR;
 if(tok)tokenType=KEYWORD;else if(isalpha((unsigned char)token[0])||token[0]=='_')tokenType=IDENTIFIER;
 }
 void GetToken(){GetTkn();}void PutBack(){m_pProg=previous;}
 BOOL PreScan(BOOL=FALSE,unsigned=0);void DeclGlobal();void ExecDefine(BOOL);
 void fixture(const std::string& s){Free();m_bMemFlag=0;m_nProgSize=(int)s.size();m_pBuf=new char[s.size()+2]{};memcpy(m_pBuf,s.data(),s.size());m_pProg=m_pBuf;gVarIndex=0;strcpy_s(m_szFileName,"parent");}
};
struct CWorld;
struct CObj{CWorld* world=nullptr;bool deleted=false;CWorld* GetWorld(){return world;}bool IsDelete(){return deleted;}void SetDelete(BOOL v){deleted=v!=0;}};
const char* theLineFile="";
static int logged=0;void Error(const char*){++logged;}
struct Lock{int held=0;void Enter(const char*){++held;}void Leave(const char*){--held;}};
struct CWorld{Lock m_AddRemoveLock;int m_nDeleteObjs=0;CObj* m_apDeleteObjs[MAX_DELETEOBJS]={};void DeleteObj(CObj*);};
struct ScriptBoundaryFailure {};
static void RequireScriptBoundary(bool condition)
{
	if(!condition) throw ScriptBoundaryFailure();
}
BOOL CScript::PreScan( BOOL bLocalDef, unsigned depth )
{
	if(!m_pBuf || !m_pProg || depth>=32) return FALSE;
	try {
	char* p, temp[32], fileName[32];
	int eNum, brace = 0; // when 0, this var tells us that currnt source
                                  // position is outside of any function 
	funcIndex = 0;

	//m_globalDef.AddDefineMap(lpDefineFileName,nDefGlobal);
	p = m_pProg;

	GetTkn();
	if(!strcmp(token,"#"))
	{
		process = COMPILER;
		// 땜빵 코드다. 만약 실행할 스크립트가 하나라도 컴파일 모드라면 
		// define을 사용하지 않는 것으로 가정한다. 따라서 글로벌 define 정의도 모두 파괴한다.
		// 이것은 사실, 프로그램 초기화때 결정해야하나, 서버와 클라이언트간 상태 동기가 
		// 실행시에는 알 수 없으므로, 서버가 인터프리터 모드인데 클라이언트에서 글로벌 정의를
		// 파괴하면 실행시 문제가 발생할 수 있고, 반대로 서버가 컴파일 모드인데,
		// 클라이언트에서 정의를 파괴하지 않으면 메모리 낭비가 있을 수 있기 때문에
		// 런타임에서 파괴하는 것이다.
#ifdef __CLIENT		
		// 게임 마스터는 define을 파괴하면 안된다. 그렇게 하면 영자 명령 쓰는데 애로점이 생김.
		if( !g_pPlayer->IsAuthHigher( AUTH_GAMEMASTER ) )
			m_globalDef.Free();
#endif
	}
	else 
	{
		process = INTERPRITER;
		m_pProg = p;
	}
	do 
	{
		while(brace) 
		{ /* bypass code inside functions */
			return TRUE; // preserve legacy first-function-body stop
			if(*m_pProg=='{')	brace++; else
			if(*m_pProg=='}')	brace--;
			m_pProg++;
		}
		GetTkn();

		if(tok==DEFINE) 
			ExecDefine( bLocalDef );
		else
		if(tok==ENUM) 
		{
		eNum = 0; GetTkn(); RequireScriptBoundary(*token=='{');
		GetTkn();
		while(*token!='}')
		{
			RequireScriptBoundary(tok!=FINISHED && tokenType==IDENTIFIER);
			CString name=Token;
			GetTkn();
			if(*token=='=')
			{
				GetTkn(); RequireScriptBoundary(tok!=FINISHED);
				char* end=NULL; errno=0; long value=strtol(token,&end,10);
				RequireScriptBoundary(end!=token && errno!=ERANGE && value>=INT_MIN && value<=INT_MAX);
				eNum=(int)value; GetTkn();
			}
			RequireScriptBoundary(*token==',' || *token=='}');
			void* existing=NULL;
			if(!LookupDefine(name,(void*&)existing))
			{
				char* value=new char[16]; _itoa_s(eNum,value,16,10);
				if(bLocalDef) m_localDef.SetAt(name,value); else m_globalDef.SetAt(name,value);
			}
			if(*token=='}') break;
			GetTkn();
			if(*token!='}') { RequireScriptBoundary(eNum<INT_MAX); ++eNum; }
		}
			GetTkn(); // ;
		}
		else
		if(tok==INCLUDE) 
		{
			GetTkn(); //
		RequireScriptBoundary(tok!=FINISHED && *token && strlen(token)<sizeof(fileName));
		strcpy(fileName,token);
		CHAR* pOldProg=m_pProg; CHAR* pOldBuf=m_pBuf; CHAR* oldMark=m_lpMark;
		int nOldSize=m_nProgSize, oldMode=process, oldFuncIndex=funcIndex;
		BYTE oldMem=m_bMemFlag; BOOL oldWide=m_bWideChar;
		char oldFile[sizeof(m_szFileName)]; memcpy(oldFile,m_szFileName,sizeof(oldFile));
		FuncType oldFuncs[NUM_FUNC]; memcpy(oldFuncs,funcTable,sizeof(oldFuncs));
		m_pProg=m_pBuf=NULL; m_lpMark=NULL;
		BOOL loaded=FALSE;
		try { loaded=CScanner::Load(fileName) && PreScan(TRUE,depth+1); }
		catch(...) { loaded=FALSE; }
		CScanner::Free();
		m_nProgSize=nOldSize; m_pProg=pOldProg; m_pBuf=pOldBuf; m_lpMark=oldMark;
		m_bMemFlag=oldMem; m_bWideChar=oldWide; process=oldMode;
		memcpy(m_szFileName,oldFile,sizeof(oldFile)); funcIndex=oldFuncIndex; memcpy(funcTable,oldFuncs,sizeof(oldFuncs));
		RequireScriptBoundary(loaded!=FALSE);
			tok = 0;
		}
		else 
		if(tok==VAR) 
		{ /* is global var */
			PutBack(); DeclGlobal();
		}
		else
		if(tokenType==IDENTIFIER) 
		{
			RequireScriptBoundary(strlen(token)<sizeof(temp));
			strcpy(temp,token);	GetTkn();
			if(*token=='(') 
			{ /* must be assume a function */
				RequireScriptBoundary(funcIndex>=0 && funcIndex<NUM_FUNC && strlen(temp)<sizeof(funcTable[0].name));
				funcTable[funcIndex].loc = m_pProg;
				strcpy(funcTable[funcIndex++].name,temp);
				while(*m_pProg && *m_pProg!=')') 
					m_pProg++;	
				RequireScriptBoundary(*m_pProg==')');
				m_pProg++;
				/* m_pProg points to opening cyrly brace of function */
			}
			else PutBack();
		}
		else if(*token=='{') brace++;
	} while(tok!=FINISHED);
	m_pProg = p; return TRUE;
	} catch(const ScriptBoundaryFailure&) { funcIndex=0; return FALSE; }
}
void CScript::DeclGlobal()
{
	GetToken(); const int type=tok;
	do {
		RequireScriptBoundary(gVarIndex>=0 && gVarIndex<NUM_GLOBAL_VARS);
		GetToken(); RequireScriptBoundary(tokenType==IDENTIFIER && strlen(token)<sizeof(globalVars[0].varName));
		globalVars[gVarIndex].varType=type; globalVars[gVarIndex].value=0;
		strcpy(globalVars[gVarIndex].varName,token); ++gVarIndex;
		GetToken();
	} while(*token==',');
	RequireScriptBoundary(*token==';');
}
void CScript::ExecDefine( BOOL bLocalDef )
{
	GetTkn();
	char* pData2;
	if(LookupDefine(Token,(void*&)pData2) == TRUE)
	{
		TRACE("Define 중복 에러 발생 : %s\n",Token);
		return;
	}
	char* tmp = token; 
	int c = 0;
	CHAR* pProg = (CHAR*) m_pProg;
	while( *pProg !='\r' && *pProg != '\0' ) 
	{
		RequireScriptBoundary(c<MAX_TOKENSTR-1);
		*tmp++ = *pProg++;
		c++;
	}
	*tmp = '\0';
	char* pData = new char[ c + 1 ];
	strcpy( pData, token );
	if( bLocalDef )
		m_localDef.SetAt( Token, pData );
	else
		m_globalDef.SetAt( Token, pData );
}
void CWorld::DeleteObj( CObj* pObj )
{
	if(!pObj) return;
#ifdef __WORLDSERVER
	m_AddRemoveLock.Enter(theLineFile);
#endif
	if(pObj->GetWorld()==this && !pObj->IsDelete())
	{
		if(m_nDeleteObjs>=0 && m_nDeleteObjs<MAX_DELETEOBJS)
		{
			m_apDeleteObjs[m_nDeleteObjs++]=pObj;
			pObj->SetDelete(TRUE);
		}
		else Error("MAX_DELETEOBJS"); // do not mark an object whose deletion was not queued
	}
#ifdef __WORLDSERVER
	m_AddRemoveLock.Leave(theLineFile);
#endif
}

int passed=0;void check(bool ok,const char* s){if(!ok){printf("FAIL %s\n",s);fflush(stdout);exit(1);}++passed;printf("PASS %s\n",s);}
bool scan(CScript& s,const std::string& input){s.fixture(input);return s.PreScan(TRUE)!=FALSE;}
bool value(CScript& s,const char* name,const char* val){void* p=nullptr;return s.LookupDefine(name,p)&&strcmp((char*)p,val)==0;}
int main(){
 {CScript s;check(!s.PreScan(),"null script buffer rejected");}
 {CScript s;check(scan(s,"enum { First, Second = 12, Third };")&&value(s,"First","0")&&value(s,"Second","12")&&value(s,"Third","13"),"enum ordinary numbering");}
 {CScript s;check(scan(s,"enum { Big = 2147483647 };")&&value(s,"Big","2147483647"),"largest signed enum fits allocation");}
 {CScript s;check(scan(s,"enum { Small = -2147483648 };")&&value(s,"Small","-2147483648"),"smallest signed enum fits allocation");}
 {CScript s;check(!scan(s,"enum { Big = 2147483647, Next };"),"enum increment overflow rejected");}
 {CScript s;check(!scan(s,"enum { A = 2147483648 };"),"enum numeric overflow rejected");}
 {CScript s;check(!scan(s,"enum { A, B"),"unterminated enum rejected");}
 {CScript s;check(!scan(s,"enum { A = };"),"missing enum value rejected");}
 {CScript s;check(scan(s,"enum { };"),"empty enum accepted");}
 {CScript s;check(scan(s,"enum { A = 1 }; enum { A = 1000 };")&&value(s,"A","1"),"duplicate enum retains original allocation");}
 {CScript s;check(scan(s,"int a,b,c;")&&s.gVarIndex==3&&s.globalVars[1].varType==VAR&&s.globalVars[2].value==0,"global declarations initialize every entry");}
 {CScript s;check(!scan(s,"int a,b,c,d,e,f,g,h,i,j,k;")&&s.gVarIndex==10,"global capacity rejected before overflow");}
 {CScript s;check(!scan(s,"int "+std::string(32,'x')+";"),"global name length bounded");}
 {CScript s;check(!scan(s,"int a"),"global missing terminator rejected");}
 {CScript s;check(!scan(s,std::string(32,'x')+"() {}"),"function name length bounded");}
 {CScript s;check(!scan(s,"main("),"unterminated function arguments rejected");}
 {CScript s;check(scan(s,"main() {}")&&s.funcIndex==1&&strcmp(s.funcTable[0].name,"main")==0,"legacy main discovery");}
 {CScript s;check(!scan(s,"include \""+std::string(32,'x')+"\""),"include filename length bounded");}
 includes["defs.h"]="enum { Value = 7 };";
 {CScript s;check(scan(s,"include \"defs.h\" main() {}")&&value(s,"Value","7")&&s.funcIndex==1&&strcmp(s.m_szFileName,"parent")==0,"include definition and parent function retained");}
 {CScript s;s.fixture("include \"missing.h\" main() {}");char* before=s.m_pBuf;check(!s.PreScan()&&s.m_pBuf==before&&strcmp(s.m_szFileName,"parent")==0,"missing include restores parent buffer");}
 includes["cycle.h"]="include \"cycle.h\"";
 {CScript s;s.fixture("include \"cycle.h\"");char* before=s.m_pBuf;check(!s.PreScan()&&s.m_pBuf==before,"include recursion limit restores parent");}
 {CScript s;check(!scan(s,"define A "+std::string(1024,'x')),"oversized define body rejected");}
 {CWorld w;CObj a{&w},b{&w},c{&w},d{&w};w.DeleteObj(&a);w.DeleteObj(&a);check(w.m_nDeleteObjs==1&&a.deleted&&w.m_AddRemoveLock.held==0,"duplicate world delete enqueues once");w.DeleteObj(&b);w.DeleteObj(&c);check(w.m_nDeleteObjs==3&&b.deleted&&c.deleted,"delete queue exact capacity");int logs=logged;w.DeleteObj(&d);check(w.m_nDeleteObjs==3&&!d.deleted&&logged==logs+1&&w.m_AddRemoveLock.held==0,"full delete queue does not mark unqueued object");w.m_nDeleteObjs=0;w.DeleteObj(&d);check(d.deleted&&w.m_nDeleteObjs==1,"unqueued object can retry");}
 {CWorld w,other;CObj a{&other},b{};w.DeleteObj(nullptr);w.DeleteObj(&a);w.DeleteObj(&b);check(w.m_nDeleteObjs==0&&!a.deleted&&!b.deleted&&w.m_AddRemoveLock.held==0,"invalid world deletion rejected");}
 printf("TOTAL %d\n",passed);
}
