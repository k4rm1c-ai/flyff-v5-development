// Exact base/upper modal layout methods and duration confirmation class.
// All control creation, focus, time, player and transport objects are
// fixture adapters. No game process, SQL, live network or actual UI launch.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <stdexcept>
#include <array>
#include <vector>
#include <algorithm>
#include <cstdarg>
static unsigned passed=0;
void need(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
void check(bool b,const char* msg){need(b,msg);++passed;printf("PASS %s\n",msg);fflush(stdout);}
struct CSize{int cx,cy;CSize(int x,int y):cx(x),cy(y){}};
struct CPoint{int x,y;CPoint(int a=0,int b=0):x(a),y(b){}};
struct CRect{
 int left,top,right,bottom;
 CRect(int a=0,int b=0,int c=0,int d=0):left(a),top(b),right(c),bottom(d){}
 int Width()const{return right-left;}int Height()const{return bottom-top;}
 void DeflateRect(int l,int t,int r,int b){left+=l;top+=t;right-=r;bottom-=b;}
 bool operator==(const CRect& q)const{return left==q.left&&top==q.top&&right==q.right&&bottom==q.bottom;}
 bool PtInRect(CPoint p)const{return p.x>=left&&p.x<right&&p.y>=top&&p.y<bottom;}
};
bool overlap(CRect a,CRect b){return std::max(a.left,b.left)<std::min(a.right,b.right)&&std::max(a.top,b.top)<std::min(a.bottom,b.bottom);}
#define MB_CANCEL 0x00000006L
constexpr int WBS_VSCROLL=1,WBS_NODRAWFRAME=2,DIR_THEME=0,WNM_CLICKED=0x4321;
const char* MakePath(int,const char* s){return s;}
struct CString{
 std::string text;
 void Format(const char* fmt,...){char buf[1024];va_list args;va_start(args,fmt);vsnprintf(buf,sizeof(buf),fmt,args);va_end(args);text=buf;}
 operator const char*()const{return text.c_str();}
};
struct CWndBase{
 CRect rect;CPoint moved;DWORD id=0;bool created=false,is_default=false,focused=false;
 bool fitted=false;std::string title,texture;int styles=0;bool destroyed=false;
 virtual ~CWndBase()=default;
 virtual BOOL Initialize(CWndBase* =nullptr,DWORD=0){return TRUE;}
 virtual BOOL OnChildNotify(UINT,UINT,LRESULT*){return FALSE;}
 virtual void OnInitialUpdate(){}
 void SetTitle(const char* s){title=s;}
 void SetDefault(BOOL b){is_default=!!b;}
 void SetFocus(){focused=true;}
 void Destroy(){destroyed=true;}
 void AddWndStyle(int n){styles|=n;}
 void MoveParentCenter(){moved={0,0};}
 void Move(CPoint p){moved=p;}
 CRect GetWindowRect(){return rect;}
 CRect GetLayoutRect(){return CRect(0,0,1024,768);}
 BOOL Create(const char* s,int,CRect r,CWndBase*,DWORD n){title=s;rect=r;id=n;created=true;return TRUE;}
 BOOL Create(int,CRect r,CWndBase*,DWORD n){rect=r;id=n;created=true;return TRUE;}
 void SetTexture(void*,const char* n){texture=n;}
 void FitTextureSize(){fitted=true;} // records request; does not simulate native texture-fit pixels
};
struct App{void* m_pd3dDevice=nullptr;};
App app;
CWndBase root;
struct CWndNeuz:CWndBase{
 CRect m_rectClient{0,0,244,112};App* m_pApp=&app;CWndBase* m_pWndRoot=&root;
 CRect GetClientRect(){return m_rectClient;}
 void OnInitialUpdate()override{rect=m_rectClient;}
};
struct CWndMessageBox:CWndNeuz{
 UINT m_nType=MB_OK;
 CWndBase m_wndText,m_wndButton1,m_wndButton2,m_wndButton3;
 using CWndBase::Initialize;
 void OnInitialUpdate()override;
 BOOL Initialize(LPCTSTR message,CWndBase*,DWORD type){
  m_nType=type;SetTitle(message);OnInitialUpdate();m_wndText.SetTitle(message);return TRUE;
 }
 CWndBase* GetDlgItem(UINT n){
  for(auto* b:{&m_wndButton1,&m_wndButton2,&m_wndButton3})if(b->created&&b->id==n)return b;return nullptr;
 }
};
struct CWndMessageBoxUpper:CWndMessageBox{void OnInitialUpdate()override;};
#include "native-modal.inc"
struct PlayerFixture{
 DWORD m_idPlayer=100;DWORD object=200;DWORD m_dwSMTime[8]{};
 DWORD GetId(){return object;}
};
PlayerFixture player;
PlayerFixture* g_pPlayer=&player;
bool IsValidObj(PlayerFixture* p){return p!=nullptr;}
struct DPFixture{bool m_fConn=true;unsigned messages=0;std::string last;void SendChat(const char* s){++messages;last=s;}}g_DPlay;
struct SMFixture{DWORD dwSMItemID[8]{};}g_AddSMMode;
struct WndMngFixture{unsigned notices=0;void PutString(const char*){++notices;}}g_WndMng;
namespace DurationCancelV1{bool Cancellable(int slot){return slot==3;}}
DWORD test_tick=1000;
DWORD FixtureTick(){return test_tick;}
#define GetTickCount FixtureTick
#include "native-duration.inc"
#undef GetTickCount
template<class Box> void modes(const char* cls,int w,int h){
 const std::array<UINT,7> types={MB_OK,MB_CANCEL,MB_OKCANCEL,MB_RETRYCANCEL,MB_YESNO,MB_YESNOCANCEL,MB_ABORTRETRYIGNORE};
 for(UINT type:types){
  Box b;b.m_rectClient=CRect(0,0,w,h);b.m_nType=type;b.OnInitialUpdate();
  const bool upper=std::string(cls)=="upper";need(b.m_wndText.rect==(upper?CRect(10,10,w-10,h-35):CRect(12,12,w-12,h-38)),"Exact reviewed text rect; upper unchanged");
  need(b.m_wndText.styles&WBS_VSCROLL,"Text scroll flag");
  std::vector<CWndBase*> buttons;
  for(auto* v:{&b.m_wndButton1,&b.m_wndButton2,&b.m_wndButton3})if(v->created)buttons.push_back(v);
  size_t n=type==MB_OK||type==MB_CANCEL?1:type==MB_YESNOCANCEL||type==MB_ABORTRETRYIGNORE?3:2;
  need(buttons.size()==n&&buttons[0]->is_default,"Exact native default/count");
  for(auto* v:buttons){
   need(v->rect.top==h-30&&v->rect.bottom==h-5&&v->rect.Width()==60,"Native button geometry");
   need(!overlap(b.m_wndText.rect,v->rect),"Text overlaps native button row");
  }
  if(type==MB_ABORTRETRYIGNORE){
   need(buttons[0]->rect==buttons[1]->rect&&buttons[1]->rect==buttons[2]->rect,"Expected existing overlap changed");
   need(buttons[0]->id==IDABORT&&buttons[1]->id==IDRETRY&&buttons[2]->id==IDIGNORE,"Native mode IDs");
   printf("LIMITATION %s client %dx%d abort/retry/ignore share same hit rectangle (%d,%d,%d,%d)\n",cls,w,h,buttons[0]->rect.left,buttons[0]->rect.top,buttons[0]->rect.right,buttons[0]->rect.bottom);
  }else{
   for(size_t i=0;i<n;++i)for(size_t j=i+1;j<n;++j)need(!overlap(buttons[i]->rect,buttons[j]->rect),"Unexpected pre-fit overlap");
  }
  if(type==MB_OK||type==MB_CANCEL||type==MB_OKCANCEL)for(auto* v:buttons)need(v->fitted,"Native fit request missing");
  check(true,(std::string(cls)+" client "+std::to_string(w)+"x"+std::to_string(h)+" mode "+std::to_string(type)+" exact source geometry/default").c_str());
 }
}
struct CTexture{};
struct TextureMngFixture{CTexture fixture;CTexture* AddTexture(void*,const char*,DWORD){return &fixture;}};
struct ElementBase:CWndNeuz{inline static TextureMngFixture m_textureMng;};
struct ElementText:CWndBase{void SetAutoFree(BOOL){};void SetString(const char* t,DWORD){title=t;}void ResetString(){};};
struct ElementButton:ElementText{bool enabled=true;void EnableWindow(BOOL e){enabled=!!e;}};
struct NeuzFixture{void* m_pd3dDevice=nullptr;}g_Neuz;
class ElementChangeFixture:public ElementBase{
 public:
 enum{Text=0x7f31,Confirm=0x7f52}; CTexture* m_slotTexture=nullptr;ElementText m_text;ElementButton m_ok;
 // Only fixture window adapters differ; the reviewed method body is exact.
 using CWndNeuz::OnInitialUpdate;
 #define CWndBase ElementBase
 #include "native-element.inc"
 #undef CWndBase
};
void element(){
 ElementChangeFixture f;f.m_rectClient=CRect(0,0,304,288);f.OnInitialUpdate();
 check(f.title=="Element Change"&&f.m_text.rect==CRect(10,76,292,174)&&f.m_ok.rect==CRect(114,228,186,248)&&f.m_text.id==0x7f31&&f.m_ok.id==0x7f52&&!f.m_ok.enabled&&f.m_slotTexture!=nullptr,"Exact Element Change candidate creates moved text and unchanged disabled OK");
 check(!overlap(f.m_text.rect,CRect(132,24,164,56)),"Element Change candidate avoids gear slot");
 for(int i=0;i<5;++i)need(!overlap(f.m_text.rect,CRect(28+54*i,188,52+54*i,212))&&!overlap(f.m_ok.rect,CRect(28+54*i,188,52+54*i,212)),"Element icon overlap");
 check(true,"Element Change candidate avoids all five icon hit rectangles");
}
void duration_reset(){
 player.m_idPlayer=100;player.object=200;player.m_dwSMTime[3]=600;g_pPlayer=&player;g_DPlay.m_fConn=true;g_DPlay.messages=0;g_DPlay.last.clear();g_AddSMMode.dwSMItemID[3]=777;g_WndMng.notices=0;test_tick=1000;
}
void duration(){
 duration_reset();CWndDurationCancelConfirmV1 no(3,777,"Fixture duration");need(no.Initialize(),"Duration init");
 check(no.title=="Remove effect duration"&&no.m_wndText.title=="Remove Fixture duration now? The remaining duration will be lost."&&no.GetDlgItem(IDNO)->is_default&&no.GetDlgItem(IDNO)->focused&&!no.GetDlgItem(IDYES)->is_default,"Duration exact warning and default No");
 no.OnChildNotify(WNM_CLICKED,IDNO,nullptr);
 check(no.destroyed&&g_DPlay.messages==0,"Duration No closes without sending");
 duration_reset();CWndDurationCancelConfirmV1 yes(3,777,"Fixture");need(yes.Initialize(),"Yes init");
 yes.OnChildNotify(0,IDYES,nullptr);need(g_DPlay.messages==0&&!yes.destroyed,"Non-click ignored");
 yes.OnChildNotify(WNM_CLICKED,IDYES,nullptr);
 check(g_DPlay.messages==1&&yes.destroyed&&g_DPlay.last=="/cancelduration 3 777 600","Valid duration Yes invokes one MOCK transport call");
 for(int mode=0;mode<6;++mode){
  duration_reset();CWndDurationCancelConfirmV1 b(3,777,"Fixture");need(b.Initialize(),"Stale init");
  switch(mode){case 0:test_tick+=30001;break;case 1:player.m_idPlayer++;break;case 2:player.object++;break;case 3:player.m_dwSMTime[3]-=50;break;case 4:g_DPlay.m_fConn=false;break;case 5:g_AddSMMode.dwSMItemID[3]++;break;}
  b.OnChildNotify(WNM_CLICKED,IDYES,nullptr);
  check(b.destroyed&&g_DPlay.messages==0&&g_WndMng.notices==1,("Duration stale guard "+std::to_string(mode)).c_str());
 }
}
int main(){
 try{
  static_assert(sizeof(void*)==4);
  for(auto wh: {std::array<int,2>{244,112},std::array<int,2>{292,128}}){
   modes<CWndMessageBox>("base",wh[0],wh[1]);modes<CWndMessageBoxUpper>("upper",wh[0],wh[1]);
  }
  duration();element();
  printf("NATIVE UI SOURCE-SEAM PASS %u checks; four known shared-button overlaps observed; not actual client UI rendering\n",passed);return 0;
 }catch(const std::exception& e){printf("NATIVE UI SEAM FAIL %s after %u checks\n",e.what(),passed);return 1;}
}
