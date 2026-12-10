// Standalone exact native registry loader, wide scanner, numeric reader,
// CFixedArray and model-name functions. File I/O, CScript macro lookup,
// CString and diagnostics are fixture adapters; no game/DB/network access.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <tchar.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cstdlib>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <vector>
#include <string>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <filesystem>
#define _MULTI_LANGUAGE_
#define __MODELRENDEROPTION
#define __XTEXTURE_EX
#define __XTEXTURE_EX2
#define __VSFX040712
#define MAX_TOKENSTR 1024
#define MAX_OBJARRAY 8
#define NULL_ID 0xffffffff
#define OT_SFX 3
#define MODELTYPE_MESH 1
#define MODELTYPE_ANIMATED_MESH 2
#define MODELTYPE_BILLBOARD 3
#define MODELTYPE_SFX 4
#define SAFE_DELETE(p) {if(p){delete[] (p);(p)=NULL;}}
#define TRACE(...) ((void)0)
#define ADDERRORMSG(s) throw std::runtime_error(s)
using LPDIRECT3DTEXTURE9=void*;
UINT g_codePage=949;
static unsigned passed=0;
void need(bool b,const char* m){if(!b)throw std::runtime_error(m);}
void check(bool b,const char* m){need(b,m);++passed;printf("PASS %s\n",m);fflush(stdout);}
const char* Error(const char*,...){return "Native registry error";}
void WriteLog(const char*,...){throw std::runtime_error("Native array variable-size duplicate");}
struct CString{
 std::string str;
 CString()=default;
 CString& operator=(const wchar_t* w){
  char b[4096]={};need(WideCharToMultiByte(g_codePage,0,w,-1,b,sizeof(b),nullptr,nullptr)>0,"CString locale conversion");str=b;return *this;
 }
 CString& operator=(const char* s){str=s;return *this;}
 operator const char*()const{return str.c_str();}
 bool IsEmpty()const{return str.empty();}
 char operator[](int n)const{return str.at(n);}
 void Empty(){str.clear();}
 void Format(const char* fmt,...){char b[1024];va_list ap;va_start(ap,fmt);vsnprintf(b,sizeof(b),fmt,ap);va_end(ap);str=b;}
};
void AfxMessageBox(const CString& s){throw std::runtime_error(s.str);}
#include "token-types.inc"
class CScanner{
public:
 BOOL m_bTokenFailed=FALSE,m_bComma=FALSE;
 DWORD m_dwDef=0;
 char* m_pProg=nullptr;
 wchar_t m_wszToken[MAX_TOKENSTR]{};
 char m_mszToken[MAX_TOKENSTR]{},*token=m_mszToken;
 int tok=NONE_,tokenType=TEMP,m_nDoubleOps=0;
 CString Token;
 #include "delimiters.inc"
 int RejectToken(){m_bTokenFailed=TRUE;throw std::runtime_error("Native lexer rejected token");}
 int GetToken_Wide(BOOL);
 virtual int GetToken(BOOL bComma=FALSE){return GetToken_Wide(bComma);}
 int GetNumber(BOOL bComma=FALSE);
 FLOAT GetFloat(BOOL bComma=FALSE);
};
#include "native-scanner.inc"
#include "native-numeric.inc"
class CScript:public CScanner{
 std::vector<wchar_t> buf;
 char* mark=nullptr;
 unsigned steps=0;
public:
 BOOL Load(const char* path,BOOL){
  std::ifstream f(path,std::ios::binary);
  if(!f)return FALSE;
  std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(f)),{});
  need(bytes.size()>2&&bytes.size()%2==0&&bytes[0]==255&&bytes[1]==254,"Expected UTF16LE registry");
  buf.resize(bytes.size()/2);
  memcpy(buf.data(),bytes.data()+2,bytes.size()-2);
  buf.back()=0;
  m_pProg=reinterpret_cast<char*>(buf.data());
  return TRUE;
 }
 int GetToken(BOOL comma=FALSE)override{
  need(++steps<100000,"Lexer progress bound");
  int t=GetToken_Wide(comma);
  // The native CScript global define map is replaced by these exact known
  // symbols from defineObj.h and Model.h. Fail closed on unknown numeric token.
  if(t==TEMP&&m_dwDef==1){
   const char* resolved=nullptr;
   if(!strcmp(token,"OI_DEFAULT"))resolved="10";
   else if(!strcmp(token,"MODELTYPE_MESH"))resolved="1";
   else if(!strcmp(token,"MODELTYPE_ANIMATED_MESH"))resolved="2";
   else if(!strcmp(token,"MODELTYPE_BILLBOARD"))resolved="3";
   else if(!strcmp(token,"MODELTYPE_SFX"))resolved="4";
   need(resolved!=nullptr,"Unknown registry numeric symbol");
   strcpy_s(m_mszToken,resolved);Token=resolved;tokenType=t=NUMBER;
  }
  if(t==STRING)need(strlen(token)<48,"Name would exceed native 48-byte field");
  return t;
 }
 void SetMark(){mark=m_pProg;}
 void GoMark(){need(mark!=nullptr,"Missing scanner mark");m_pProg=mark;}
 int GetLineNum(){return 0;}
};
#include "native-array.inc"
#include "native-model-element.inc"
struct CModelMng{
 CFixedArray<tagMODELELEM> m_aaModelElem[8];
 BOOL LoadScript(LPCTSTR);
 LPMODELELEM GetModelElem(DWORD,DWORD);
 void MakeModelName(TCHAR*,DWORD,DWORD);
};
#include "native-registry.inc"
struct Expected{
 unsigned id;const char* name;unsigned type;const char* part;
 int fly,distant,pick;float scale;int trans,shadow,tex,render;
};
const Expected old_rows[]={
#include "before-expected.inc"
};
const Expected new_rows[]={
#include "after-expected.inc"
};
template<size_t N> void verify(const char* file,const Expected(&rows)[N],bool candidate){
 CModelMng m;need(m.LoadScript(file),"Native LoadScript failed");
 unsigned count=0;
 auto& a=m.m_aaModelElem[0];
 for(int i=0;i<a.GetSize();++i)if(a.GetAt(i))++count;
 need(count==N&&a.GetSize()==(candidate?793:792),"Native array count or limit differs");
 check(true,(std::string(file)+" native table count "+std::to_string(count)+"; sparse ID array bound exact").c_str());
 for(const auto& row:rows){
  auto* v=m.GetModelElem(0,row.id);
  need(v&&v->m_dwType==0&&v->m_dwIndex==row.id,"Native registry ID mismatch");
  need(!strcmp(v->m_szName,row.name)&&v->m_dwModelType==row.type&&!strcmp(v->m_szPart,row.part),"Native name/type/part mismatch");
  need(v->m_bFly==row.fly&&v->m_dwDistant==row.distant&&v->m_bPick==row.pick&&fabs(v->m_fScale-row.scale)<.000001f&&v->m_bTrans==row.trans&&v->m_bShadow==row.shadow&&v->m_nTextureEx==row.tex,"Native registry flags/scale mismatch");
  need(v->m_apszMotion==nullptr&&v->m_nMax==0,"Unexpected motion allocation");
 }
 check(true,(std::string(file)+" all "+std::to_string(N)+" native model records match independently read row expectations").c_str());
 need(a.GetAt(10)&&!strcmp(a.GetAt(10)->m_szName,"default"),"Default ID changed");
 need(!a.GetAt(0),"Object ID zero unexpectedly present");
 check(true,"Default object and sparse missing ID preserved");
 if(candidate){
  auto* v=m.GetModelElem(0,792);
  need(v&&v->m_dwModelType==MODELTYPE_MESH&&!strcmp(v->m_szName,"studio_blend_fixture"),"Candidate 792 incorrect");
  char filename[128]{};m.MakeModelName(filename,0,792);
  check(!strcmp(filename,"obj_studio_blend_fixture.o3d"),"Native filename resolution matches exact isolated candidate");
  check(std::filesystem::is_regular_file("../registration-fixture/Client/Model/obj_studio_blend_fixture.o3d")&&std::filesystem::is_regular_file("../registration-fixture/Server/Resource/Model/obj_studio_blend_fixture.o3d"),"Paired isolated candidate model files present");
 }else check(a.GetAt(792)==nullptr,"Candidate ID absent from native baseline");
}
int main(){
 try{
  static_assert(sizeof(void*)==4);
  for(UINT cp:{949u,1252u}){
   g_codePage=cp;printf("CODEPAGE %u\n",cp);
   verify("before.inc",old_rows,false);verify("after.inc",new_rows,true);
  }
  printf("NATIVE REGISTRY SEAM PASS %u checks; exact wide scanner, native registry and array, fixture script macro resolver; not full Neuz startup\n",passed);
  return 0;
 }catch(const std::exception& e){printf("FAIL %s after %u checks\n",e.what(),passed);return 1;}
}
