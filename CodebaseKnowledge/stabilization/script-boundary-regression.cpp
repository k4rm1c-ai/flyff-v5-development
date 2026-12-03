#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <climits>
#include <string>
#include <vector>
#define __V050322_CACHEQUEST
#define TRACE(x) ((void)0)
const int NUM_PARAMS=31,NUM_LOCAL_VARS=10,NUM_FUNC=10,ARG=1,VAR=2,IDENTIFIER=3,STRING=4,KEYWORD=5,FINISHED=6,DEFINE=7,INCLUDE=8,ENUM=9,ELSE=10,DO=11,RETURN=12,GOTO=13,CASE=14;
struct VarType {char varName[64];int varType,value;};
struct FuncInfo{int var,label,answer,block;};
struct Token{std::string text;int type=0,cmd=0;};
struct CScanner{char* m_pBuf=nullptr,*m_pProg=nullptr;int m_nProgSize=0,m_bMemFlag=0;void Free(){if(!m_bMemFlag)delete[] m_pBuf;m_pBuf=m_pProg=nullptr;}~CScanner(){Free();}};
struct CScript:CScanner{
 int lvartos=0,functos=0,funcIndex=0,gVarIndex=0,labeltos=0,retValue=0,blocktos=0,answerCnt=0,labelIndex=-1,retSign=0,m_dwDef=0,tok=0,tokenType=0,cmd=0,mode=0,m_anInternalVal[10]={};
 char token[1024]={};char* m_pOldProg=nullptr;
 VarType localVarStack[NUM_LOCAL_VARS]={};FuncInfo callStack[NUM_FUNC]={};
 struct LocalDef{int resets=0;void RemoveAll(){++resets;}} m_localDef;
 std::vector<Token> tokens;size_t pos=0;bool hasMain=true,failCall=false;
 void set(std::initializer_list<Token> a){tokens=a;pos=0;}
 void GetToken(){if(pos>=tokens.size()){token[0]=0;tok=FINISHED;tokenType=0;cmd=0;return;}auto t=tokens[pos++];strcpy_s(token,t.text.c_str());tok=cmd=t.cmd;tokenType=t.type;}
 void GetTkn(){GetToken();}void PutBack(){if(pos)--pos;}
 void Compute(int* value){GetToken();*value=atoi(token);}
 void SetCompilerMode(){mode=1;}void SetInterpriterMode(){mode=0;}
 int IsFunc(char* s){return !strcmp(s,"known")?4:-1;}
 void PreScan(BOOL){} char* FindFunc(const char*){return hasMain?m_pBuf+1:nullptr;}
 void Call();
 void GetArgs();void GetParams();void LocalPush(VarType);void FuncPush(FuncInfo);FuncInfo FuncPop();BOOL Run();void Compile();
 void buf(){Free();m_pBuf=new char[3]{'x',0,0};m_pProg=m_pBuf;m_nProgSize=1;}
};
struct ScriptBoundaryFailure {};
static void RequireScriptBoundary(bool condition)
{
	if(!condition) throw ScriptBoundaryFailure();
}
void CScript::GetArgs()
{
	int temp[NUM_PARAMS]; size_t count=0;
	GetToken(); RequireScriptBoundary(*token=='(');
	GetToken(); if(*token==')') return;
	PutBack();
	do {
		RequireScriptBoundary(count<NUM_PARAMS && lvartos>=0 && lvartos<=NUM_LOCAL_VARS && count<(size_t)(NUM_LOCAL_VARS-lvartos));
		int value=0; Compute(&value); temp[count++]=value;
		GetToken();
	} while(*token==',');
	RequireScriptBoundary(*token==')');
	while(count) { VarType i={}; i.value=temp[--count]; i.varType=ARG; LocalPush(i); }
}
void CScript::GetParams()
{
	RequireScriptBoundary(functos>0 && functos<=NUM_FUNC);
	const int base=callStack[functos-1].var;
	RequireScriptBoundary(base>=0 && base<=lvartos && lvartos<=NUM_LOCAL_VARS);
	int i=lvartos-1;
	GetToken();
	while(*token!=')')
	{
		RequireScriptBoundary(i>=base && tok==VAR);
		VarType& p=localVarStack[i--]; p.varType=tokenType;
		GetToken(); RequireScriptBoundary(tokenType==IDENTIFIER && strlen(token)<sizeof(p.varName));
		strcpy(p.varName,token); GetToken();
		if(*token!=',') break;
		GetToken(); RequireScriptBoundary(*token!=')');
	}
	RequireScriptBoundary(*token==')' && i==base-1);
}
void CScript::LocalPush(VarType i)
{
	RequireScriptBoundary(lvartos>=0 && lvartos<NUM_LOCAL_VARS);
	localVarStack[lvartos] = i;
	lvartos++;
}
void CScript::FuncPush(FuncInfo fi)
{
	RequireScriptBoundary(functos>=0 && functos<NUM_FUNC);
	callStack[functos] = fi;
	functos++;
}
FuncInfo CScript::FuncPop()
{
	RequireScriptBoundary(functos>0 && functos<=NUM_FUNC);
	functos--;
	return callStack[functos];
}
BOOL CScript::Run()
{
#ifndef __V050322_CACHEQUEST
  m_nRunScript++;
	m_bQuitDialog = FALSE;
	m_bPressDialog = FALSE;	
#endif
	m_dwDef = 2;
	m_pProg        = m_pBuf;
	m_pOldProg     = 0;
	functos     = 0; 
	funcIndex   = 0; 
	gVarIndex   = 0; 
	lvartos     = 0; 
	labeltos    = 0; 
	retValue    = 0; 
	blocktos    = 0; 
	answerCnt   = 0;
	labelIndex  =-1;
	retSign	    = 0;
	try {
		RequireScriptBoundary(m_pBuf!=NULL);
		PreScan( TRUE );
		m_pProg = FindFunc("main");
		RequireScriptBoundary(m_pProg && m_pProg>m_pBuf);
//		if(m_pProg == NULL)
//;//			AfxThrowUserException();
		m_pProg--;
		strcpy(token,"main");
		Call();	
		
#ifdef __V050322_CACHEQUEST
		m_anInternalVal[0] = retValue; 
#else		
		m_globalArray[0] = retValue; 
		m_nRunScript--;
		m_bQuitDialog = FALSE;
		m_bPressDialog = FALSE;	
#endif
		return TRUE;
	} catch(const ScriptBoundaryFailure&) {
		TRACE("Script execution rejected at boundary\n");
	}
	functos=lvartos=labeltos=blocktos=answerCnt=retValue=retSign=0; labelIndex=-1;
#ifdef __V050322_CACHEQUEST
	m_anInternalVal[0]=0;
#else
	m_globalArray[0]=0;
#endif
#ifndef __V050322_CACHEQUEST
	m_nRunScript--;
	m_bQuitDialog = FALSE;
	m_bPressDialog = FALSE;	
#endif
	m_localDef.RemoveAll();
	return FALSE;
}
void CScript::Compile()
{
	int r = 0; 
	char str[256]; 
	std::string cplProg("# ");
	SetInterpriterMode();
	do {
		GetToken();
		switch(tokenType) 
		{
			case STRING:
				cplProg.append("\"");
				cplProg.append(token);
				cplProg.append("\"");
				break;
			case IDENTIFIER:
				// 인터널 펑션만 컴파일한다.
				if((r=IsFunc(token))!=-1) 
				{
					str[0] = '$';	itoa(r,&str[1],10);
					cplProg.append(str);
				}
				else cplProg.append(token);
				break;
			case KEYWORD:
				switch(cmd) {
					case DEFINE: // define
					case INCLUDE: // include
						while(*m_pProg!='\r'&&*m_pProg!='\0') m_pProg++;
						break;
					case ENUM: // enum
						GetTkn(); // {
						do 
						{
							GetTkn();
							RequireScriptBoundary(tok!=FINISHED);
					} while(*token!='}');
						GetTkn(); // ;
						break;
					default:
						str[0] = '@';	itoa(cmd,&str[1],10);
						cplProg.append(str);
						break;
				}
				switch(cmd) 
				{
				case ELSE: case DO: case VAR: case RETURN: case GOTO: case CASE: 
					cplProg.append(" "); break;
				}
				break;
			default:
				cplProg.append(token);
				break;
		}
	} while(tok!=FINISHED);
	RequireScriptBoundary(cplProg.size()<(size_t)INT_MAX-2);
	CHAR* compiled=new CHAR[cplProg.size()+2];
	memcpy(compiled,cplProg.c_str(),cplProg.size()+1); compiled[cplProg.size()+1]=0;
	CScanner::Free();
	m_nProgSize=(int)cplProg.size(); m_bMemFlag=0; m_pBuf=m_pProg=compiled;
	SetCompilerMode();
}

void CScript::Call(){if(failCall){lvartos=10;functos=10;RequireScriptBoundary(false);}retValue=42;}
int passed=0;void check(bool v,const char* n){if(!v){printf("FAIL %s\n",n);exit(1);}++passed;printf("PASS %s\n",n);}
template<class F>bool rejects(F f){try{f();return false;}catch(const ScriptBoundaryFailure&){return true;}}
int main(){
 CScript s;VarType v={};v.value=9;
 for(int i=0;i<10;i++)s.LocalPush(v);check(s.lvartos==10&&s.localVarStack[9].value==9,"local stack exact capacity");
 check(rejects([&]{s.LocalPush(v);})&&s.lvartos==10,"local stack overflow rejected");
 s.lvartos=-1;check(rejects([&]{s.LocalPush(v);}),"negative local stack rejected");s.lvartos=0;
 for(int i=0;i<10;i++)s.FuncPush(FuncInfo{i,0,0,0});check(s.functos==10,"call stack exact capacity");
 check(rejects([&]{s.FuncPush(FuncInfo{});})&&s.functos==10,"call stack overflow rejected");
 for(int i=9;i>=0;i--)if(s.FuncPop().var!=i)return 2;check(s.functos==0,"call stack LIFO");
 check(rejects([&]{s.FuncPop();})&&s.functos==0,"call stack underflow rejected without mutation");
 s.set({{"("},{ "12"},{","},{"34"},{")"}});s.GetArgs();
 check(s.lvartos==2&&s.localVarStack[1].value==12&&s.localVarStack[0].value==34,"arguments reverse push order");
 s.FuncPush(FuncInfo{0,0,0,0});s.set({{"int",KEYWORD,VAR},{"first",IDENTIFIER},{","},{"int",KEYWORD,VAR},{"second",IDENTIFIER},{")"}});s.GetParams();
 check(!strcmp(s.localVarStack[1].varName,"first")&&!strcmp(s.localVarStack[0].varName,"second"),"parameters bind in source order");
 s.set({{"int",KEYWORD,VAR},{"first",IDENTIFIER},{")"}});check(rejects([&]{s.GetParams();}),"too few parameters rejected");
 s.set({{"int",KEYWORD,VAR},{"first",IDENTIFIER},{","},{"int",KEYWORD,VAR},{"second",IDENTIFIER},{","},{"int",KEYWORD,VAR},{"third",IDENTIFIER},{")"}});check(rejects([&]{s.GetParams();}),"too many parameters rejected");
 s.set({{"int",KEYWORD,VAR},{std::string(64,'x'),IDENTIFIER},{")"}});check(rejects([&]{s.GetParams();}),"oversize parameter name rejected");
 s.lvartos=1;s.callStack[0].var=1;s.set({{")"}});s.GetParams();check(s.lvartos==1,"zero arguments respect caller frame");
 s.set({{"int",KEYWORD,VAR},{"bad",IDENTIFIER},{")"}});check(rejects([&]{s.GetParams();}),"parameter cannot consume caller frame");
 s.lvartos=9;s.set({{"("},{"1"},{","},{"2"},{")"}});check(rejects([&]{s.GetArgs();})&&s.lvartos==9,"argument capacity checked before push");
 s.lvartos=0;s.set({{"("},{"1"},{";"}});check(rejects([&]{s.GetArgs();})&&s.lvartos==0,"missing close parenthesis rejected");
 s.set({{"("},{")"}});s.GetArgs();check(s.lvartos==0,"empty argument list");
 s.buf();s.set({{"known",IDENTIFIER},{"abc",STRING},{"return",KEYWORD,RETURN},{"7"}});s.Compile();std::string expected="# $4\"abc\"@"+std::to_string(RETURN)+" 7";
 check(s.mode==1&&std::string(s.m_pBuf)==expected&&s.m_nProgSize==expected.size()&&s.m_pBuf[s.m_nProgSize+1]==0,"compiler preserves encoded grammar and expands output");
 s.set({{"enum",KEYWORD,ENUM},{"{"},{"a"}});check(rejects([&]{s.Compile();})&&std::string(s.m_pBuf)==expected,"unterminated enum rejects without replacing buffer");
 s.hasMain=true;check(s.Run()&&s.m_anInternalVal[0]==42,"successful run returns value");
 s.hasMain=false;check(!s.Run()&&s.m_anInternalVal[0]==0&&s.m_localDef.resets==1,"missing main returns false");
 s.hasMain=true;s.failCall=true;check(!s.Run()&&s.lvartos==0&&s.functos==0&&s.m_anInternalVal[0]==0,"boundary failure resets interpreter");
 s.Free();check(!s.Run()&&s.m_anInternalVal[0]==0,"missing script buffer rejected");
 printf("TOTAL %d\n",passed);
}
