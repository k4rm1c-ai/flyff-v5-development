// Standalone source-seam test: exact native GMOBJECT load, material-state,
// ray routine, and D3DX9 texture loading on an actual Direct3D9 device.
// The full game/resource manager/network are deliberately NOT started.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d9.h>
#include <d3dx9.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <array>
#include <string>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <algorithm>
#include <initializer_list>
#include <filesystem>
#include <cstdint>
#include "native-types.inc"
static_assert(sizeof(NORMALVERTEX)==32);
static_assert(sizeof(MATERIAL_BLOCK)==136);
static_assert(sizeof(D3DMATERIAL9)==68);
static_assert(sizeof(D3DXVECTOR3)==12);
static_assert(sizeof(void*)==4);
static unsigned passed=0;
void need(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void check(bool ok,const char* message){need(ok,message);++passed;printf("PASS %s\n",message);fflush(stdout);}
void hr(HRESULT r,const char* where){if(FAILED(r)){printf("HRESULT %s = 0x%08lx\n",where,(unsigned long)r);throw std::runtime_error(where);}}
std::vector<unsigned char> read(const char* path){
 std::ifstream f(path,std::ios::binary);need(bool(f),path);
 std::vector<unsigned char> b((std::istreambuf_iterator<char>(f)),{});
 need(!b.empty()&&b.size()<16*1024*1024,"Fixture file size");return b;
}
class CResFile{
 const std::vector<unsigned char>& b;size_t at;
public:
 CResFile(const std::vector<unsigned char>& bytes,size_t offset):b(bytes),at(offset){need(at<=b.size(),"Invalid reader offset");}
 size_t Read(void* p,size_t size,size_t n=1){
  need(size==0 || n<=(b.size()-at)/size,"Native reader out of bounds");
  const size_t bytes=size*n;if(bytes){need(p!=nullptr,"Null reader destination");memcpy(p,b.data()+at,bytes);at+=bytes;}return n;
 }
 void Seek(long off,int whence){need(whence==SEEK_CUR && off>=0 && size_t(off)<=b.size()-at,"Native seek out of bounds");at+=off;}
 size_t Tell()const{return at;}
};
constexpr int SUCCESS=1,FAIL=0;
BOOL IsEmpty(const char* s){return !s||!*s;}
#define strlwr _strlwr
using LoadTextureFn=decltype(&D3DXCreateTextureFromFileInMemoryEx);
LoadTextureFn load_texture=nullptr;
IDirect3DDevice9* device=nullptr;
IDirect3D9* d3d=nullptr;
HMODULE d3dx=nullptr;
HWND window_handle=nullptr;
std::string quality_root;
IDirect3DTexture9* texture(const std::string& path,D3DXIMAGE_INFO* info=nullptr){
 auto data=read(path.c_str());IDirect3DTexture9* t=nullptr;
 // Exact arguments used by Material.cpp for native quality variants.
 hr(load_texture(device,data.data(),UINT(data.size()),D3DX_DEFAULT,D3DX_DEFAULT,4,0,D3DFMT_UNKNOWN,D3DPOOL_MANAGED,
     D3DX_FILTER_TRIANGLE|D3DX_FILTER_MIRROR,D3DX_FILTER_TRIANGLE|D3DX_FILTER_MIRROR,0,info,nullptr,&t),path.c_str());
 need(t!=nullptr,"Null native texture");return t;
}
struct TextureAdapter{
 std::array<MATERIAL,64> materials{};size_t count=0;
 MATERIAL* AddMaterial(LPDIRECT3DDEVICE9 dev,D3DMATERIAL9* m,const char* name){
  need(dev==device&&count<materials.size(),"Material adapter scope");
  need(strchr(name,'/')==nullptr&&strchr(name,'\\')==nullptr&&strlen(name)<64,"Bad native texture name");
  auto& row=materials[count++];row.m_Material=*m;strcpy_s(row.strBitMapFileName,name);
  row.m_pTexture=texture(quality_root+"/"+name);return &row;
 }
 void reset(){for(size_t i=0;i<count;++i){materials[i].m_pTexture->Release();materials[i]={};}count=0;}
} g_TextureMng;
D3DXMATRIX g_mReflect;
LPDIRECT3DTEXTURE9 g_pReflectMap=nullptr;
struct CObject3D{
 LPDIRECT3DDEVICE9 m_pd3dDevice=device;
 int m_nMaxFace=0,m_nNoEffect=0;
 int LoadGMObject(CResFile*,GMOBJECT*);
 void SetState(MATERIAL_BLOCK*,int,DWORD);
};
#include "native-load.inc"
#include "native-state.inc"
#include "native-ray.inc"
#include "native-label.h"
struct ExpectedBlock{int start,triangles,texture,effect,amount;};
struct MeshCase{const char* mode;const char* path;size_t offset;int vertices,indices,opacity;bool collision;std::vector<ExpectedBlock> blocks;};
const MeshCase meshes[]={
#include "mesh-cases.inc"
};
struct TextureCase{const char* path;UINT w,h,levels;};
const TextureCase textures[]={
#include "texture-cases.inc"
};
uint32_t u32(const std::vector<unsigned char>& b,size_t n){need(n+4<=b.size(),"DDS offset");uint32_t v;memcpy(&v,b.data()+n,4);return v;}
void mesh_checks(){
 for(const auto& row:meshes){
  quality_root=std::string("textures/")+row.mode+"/Texture";
  auto data=read(row.path);
  CResFile stream(data,row.offset);
  CObject3D obj;GMOBJECT g{};g.m_Type=GMT_NORMAL;
  need(obj.LoadGMObject(&stream,&g)==SUCCESS,"Exact LoadGMObject failed");
  need(g.m_nMaxVB==row.vertices&&g.m_nMaxIB==row.indices&&g.m_bOpacity==row.opacity&&g.m_bBump==0&&g.m_bRigid==0,"Native record geometry/flags differ");
  need(g.m_nMaxFaceList*3==g.m_nMaxIB&&g.m_nMaxMtrlBlk==int(row.blocks.size()),"Native counts differ");
  for(int i=0;i<g.m_nMaxIB;++i)need(g.m_pIB[i]<g.m_nMaxVB,"Native index outside vertex buffer");
  for(int i=0;i<g.m_nMaxVB;++i)need(g.m_pIIB[i]<g.m_nMaxVertexList,"Native source index outside list");
  for(size_t i=0;i<row.blocks.size();++i){
   const auto& b=g.m_pMtrlBlk[i];const auto& e=row.blocks[i];
   need(b.m_nStartVertex==e.start&&b.m_nPrimitiveCount==e.triangles&&b.m_nTextureID==e.texture&&int(b.m_dwEffect)==e.effect&&b.m_nAmount==e.amount,"Native material block differs");
   need(g.m_pMtrlBlkTexture[i]!=nullptr,"Native material texture binding absent");
  }
  std::string msg=std::string(row.mode)+(row.collision?" collision":" render")+" exact native record offset "+std::to_string(row.offset)+" vertices "+std::to_string(g.m_nMaxVB)+" indices "+std::to_string(g.m_nMaxIB);
  check(true,msg.c_str());
  if(row.collision){
   auto* v=static_cast<NORMALVERTEX*>(g.m_pVB);unsigned tested=0;
   for(int i=0;i<g.m_nMaxIB;i+=3){
    auto a=v[g.m_pIB[i]].position,b=v[g.m_pIB[i+1]].position,c=v[g.m_pIB[i+2]].position;
    auto e=b-a,f=c-a;D3DXVECTOR3 n;
    D3DXVec3Cross(&n,&e,&f);float len=sqrtf(D3DXVec3Dot(&n,&n));
    if(len<0.0002f)continue;
    n/=len;auto center=(a+b+c)/3.0f;auto orig=center+n*2.0f;auto dir=-n;
    float distance=-1;
    need(IsTouchRayTri(&a,&b,&c,&orig,&dir,&distance)&&fabsf(distance-2)<.002f,"Native triangle ray failed");
    auto back=center-n*2.0f;auto reversed=n;
    need(!IsTouchRayTri(&a,&b,&c,&back,&reversed,&distance),"Native backface accepted");
    ++tested;
   }
   need(tested>0,"No nondegenerate collision ray cases");
   check(true,(std::string(row.mode)+" native front/back collision rays on "+std::to_string(tested)+" triangles").c_str());
  }
  delete[] g.m_pVertexList;delete[] static_cast<NORMALVERTEX*>(g.m_pVB);delete[] g.m_pIB;
  delete[] g.m_pPhysiqueVertex;delete[] g.m_pMtrlBlk;delete[] g.m_pMtrlBlkTexture;
  g_TextureMng.reset();
 }
}
void texture_checks(){
 for(const auto& row:textures){
  D3DXIMAGE_INFO info{};auto* t=texture(row.path,&info);
  need(info.Width==row.w&&info.Height==row.h&&info.MipLevels==row.levels,"D3DX source image info differs");
  need(t->GetLevelCount()==4,"Native requested four levels not realized");
  auto raw=read(row.path);need(u32(raw,88)==32&&u32(raw,104)==0xff000000u,"Unexpected DDS format");
  size_t offset=128;
  for(UINT l=0;l<std::min<UINT>(row.levels,UINT(t->GetLevelCount()));++l){
   D3DSURFACE_DESC d{};hr(t->GetLevelDesc(l,&d),"GetLevelDesc");
   UINT w=std::max(1u,row.w>>l),h=std::max(1u,row.h>>l);
   need(d.Width==w&&d.Height==h&&d.Format==D3DFMT_A8R8G8B8,"Native DDS mip shape/format differs");
   D3DLOCKED_RECT lock{};hr(t->LockRect(l,&lock,nullptr,D3DLOCK_READONLY),"LockRect DDS");
   need(offset+size_t(w)*h*4<=raw.size(),"DDS fixture truncated");
   for(UINT y=0;y<h;++y)need(memcmp(static_cast<unsigned char*>(lock.pBits)+y*lock.Pitch,raw.data()+offset+y*w*4,w*4)==0,"D3DX loaded texel bytes differ");
   hr(t->UnlockRect(l),"UnlockRect DDS");offset+=size_t(w)*h*4;
  }
  printf("DDS %s authored_levels=%u engine_requested_levels=%u\n",row.path,row.levels,t->GetLevelCount());
  t->Release();check(true,"D3DX dimensions, loaded mip count and supplied BGRA levels exact");
 }
}
struct Vertex{float x,y,z,rhw,u,v;};
IDirect3DSurface9 *target=nullptr,*depth=nullptr,*readback=nullptr;
constexpr UINT W=64,H=32;
void reset_states(){
 hr(device->SetRenderState(D3DRS_ZENABLE,TRUE),"Z enable");
 hr(device->SetRenderState(D3DRS_ZWRITEENABLE,TRUE),"Z write");
 hr(device->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL),"Z func");
 hr(device->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE),"Alpha blend off");
 hr(device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE),"Alpha test off");
 hr(device->SetRenderState(D3DRS_ALPHAFUNC,D3DCMP_GREATEREQUAL),"Native alpha func");
 hr(device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA),"Native source blend");
 hr(device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA),"Native destination blend");
 hr(device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE),"Cull");
 hr(device->SetRenderState(D3DRS_LIGHTING,FALSE),"Lighting");
 hr(device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1),"Color op");
 hr(device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE),"Color arg");
 hr(device->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1),"Alpha op");
 hr(device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE),"Alpha arg");
 hr(device->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE),"Other stage off");
 hr(device->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_POINT),"Point min");
 hr(device->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_POINT),"Point mag");
 hr(device->SetSamplerState(0,D3DSAMP_MIPFILTER,D3DTEXF_NONE),"No sample mips for reference swatch");
 hr(device->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1),"FVF");
}
IDirect3DTexture9* solid(DWORD color){
 IDirect3DTexture9* t=nullptr;
 hr(device->CreateTexture(1,1,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&t,nullptr),"Create solid");
 D3DLOCKED_RECT lock{};hr(t->LockRect(0,&lock,nullptr,0),"Solid lock");*static_cast<DWORD*>(lock.pBits)=color;hr(t->UnlockRect(0),"Solid unlock");return t;
}
void begin(){
 reset_states();hr(device->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xff0000ff,1,0),"Clear");
 hr(device->BeginScene(),"BeginScene");
}
void draw(IDirect3DTexture9* t,int effect,int amount,float z){
 reset_states();CObject3D obj;MATERIAL_BLOCK b{};b.m_dwEffect=effect;b.m_nAmount=amount;obj.SetState(&b,0,0xff000000);
 hr(device->SetTexture(0,t),"SetTexture");
 const Vertex v[]={{-.5f,-.5f,z,1,0,0},{W-.5f,-.5f,z,1,1,0},{-.5f,H-.5f,z,1,0,1},{W-.5f,H-.5f,z,1,1,1}};
 hr(device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,v,sizeof(Vertex)),"DrawPrimitiveUP");
}
DWORD capture(const std::string& name){
 hr(device->EndScene(),"EndScene");hr(device->GetRenderTargetData(target,readback),"GetRenderTargetData");
 D3DLOCKED_RECT lock{};hr(readback->LockRect(&lock,nullptr,D3DLOCK_READONLY),"Capture lock");
 std::ofstream f("render-"+name+".ppm",std::ios::binary);need(bool(f),"Capture output");f<<"P6\n"<<W<<" "<<H<<"\n255\n";
 DWORD mid=0;for(UINT y=0;y<H;++y)for(UINT x=0;x<W;++x){
  DWORD d=*reinterpret_cast<DWORD*>(static_cast<unsigned char*>(lock.pBits)+y*lock.Pitch+x*4);
  if(x==W/2&&y==H/2)mid=d;
  const char rgb[]={char(d>>16),char(d>>8),char(d)};f.write(rgb,3);
 }
 hr(readback->UnlockRect(),"Capture unlock");need(bool(f),"Capture write");return mid&0xffffffu;
}
void color(DWORD v,int r,int g,int b,const char* label){
 printf("PIXEL %s RGB=%u,%u,%u\n",label,(v>>16)&255,(v>>8)&255,v&255);
 need(abs(int((v>>16)&255)-r)<=2&&abs(int((v>>8)&255)-g)<=2&&abs(int(v&255)-b)<=2,label);check(true,label);
}
void render_checks(){
 hr(device->CreateRenderTarget(W,H,D3DFMT_A8R8G8B8,D3DMULTISAMPLE_NONE,0,FALSE,&target,nullptr),"Create render target");
 hr(device->CreateDepthStencilSurface(W,H,D3DFMT_D16,D3DMULTISAMPLE_NONE,0,TRUE,&depth,nullptr),"Create depth");
 hr(device->CreateOffscreenPlainSurface(W,H,D3DFMT_A8R8G8B8,D3DPOOL_SYSTEMMEM,&readback,nullptr),"Create readback");
 hr(device->SetRenderTarget(0,target),"Set target");hr(device->SetDepthStencilSurface(depth),"Set depth");
 D3DVIEWPORT9 viewport={0,0,W,H,0,1};hr(device->SetViewport(&viewport),"Set viewport");
 auto sample=[&](int alpha,int effect,int amount,const char* label,int r,int b){
  auto* t=solid(D3DCOLOR_ARGB(alpha,255,0,0));begin();draw(t,effect,amount,.25f);
  color(capture(label),r,0,b,label);t->Release();
 };
 sample(0,0,0,"opaque_ignores_alpha",255,0);
 sample(175,XE_OPACITY,255,"cutout_175_rejected",0,255);
 sample(176,XE_OPACITY,255,"cutout_176_accepted",255,0);
 sample(255,XE_OPACITY,255,"cutout_255_accepted",255,0);
 sample(0,XE_OPACITY,192,"blend_zero_color",0,255);
 sample(128,XE_OPACITY,192,"blend_128_times_192",96,159);
 sample(255,XE_OPACITY,192,"blend_255_times_192",192,63);
 sample(255,XE_OPACITY,1,"blend_amount_1",1,254);
 sample(255,XE_OPACITY,254,"blend_amount_254",254,1);
 auto* zero=solid(0x00ff0000);auto* green=solid(0xff00ff00);
 begin();draw(zero,XE_OPACITY,192,.2f);draw(green,0,0,.8f);
 color(capture("blend_zero_writes_depth"),0,0,255,"Legacy blend zero-alpha can occlude later opaque geometry");
 begin();draw(zero,XE_OPACITY,255,.2f);draw(green,0,0,.8f);
 color(capture("cutout_zero_preserves_depth"),0,255,0,"Cutout zero-alpha permits farther opaque geometry");
 auto* red=solid(0x80ff0000);auto* greenHalf=solid(0x8000ff00);
 begin();draw(red,XE_OPACITY,192,.8f);draw(greenHalf,XE_OPACITY,192,.2f);DWORD backFirst=capture("blend_far_first");
 begin();draw(greenHalf,XE_OPACITY,192,.2f);draw(red,XE_OPACITY,192,.8f);DWORD nearFirst=capture("blend_near_first");
 check(backFirst!=nearFirst,"Legacy layered blend is order/depth dependent; unsupported general transparency");
 for(auto* q:{zero,green,red,greenHalf})q->Release();
 // Render one actual authored partial-alpha texture using the same native state.
 auto* t=texture(textures[0].path);
 begin();draw(t,XE_OPACITY,192,.25f);capture("actual_authored_blend_texture");t->Release();
 check(true,"Actual authored DDS rendered to D3D9 capture");
}
void label_checks(){
 using namespace NativeUiLayoutV1;Rect a{10,10,50,25},b{80,10,100,25};
 check(NeighborLimit(a,b,200)==76&&FitRight(a,60,76)==70,"Native label fit within neighbor spacing");
 check(FitRight(a,80,76)==50&&FitRight(a,20,76)==50,"Native label avoids partial expansion");
 check(NeighborLimit(a,{30,10,60,25},200)==50,"Native intentional overlap preserves geometry");
}
int main(){
 try{
  d3dx=LoadLibraryExW(L"d3dx9_43.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
  need(d3dx!=nullptr,"System D3DX9 runtime unavailable");
  load_texture=reinterpret_cast<LoadTextureFn>(GetProcAddress(d3dx,"D3DXCreateTextureFromFileInMemoryEx"));
  need(load_texture!=nullptr,"D3DX texture API unavailable");
  window_handle=CreateWindowExW(0,L"STATIC",L"Isolated Original Studio native probe",WS_OVERLAPPED,0,0,W,H,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
  need(window_handle!=nullptr,"Native fixture window failed");
  d3d=Direct3DCreate9(D3D_SDK_VERSION);need(d3d!=nullptr,"Direct3D9 unavailable");
  D3DPRESENT_PARAMETERS pp{};pp.Windowed=TRUE;pp.SwapEffect=D3DSWAPEFFECT_DISCARD;pp.BackBufferFormat=D3DFMT_UNKNOWN;pp.hDeviceWindow=window_handle;pp.BackBufferWidth=W;pp.BackBufferHeight=H;pp.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;
  HRESULT r=d3d->CreateDevice(D3DADAPTER_DEFAULT,D3DDEVTYPE_HAL,window_handle,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&device);
  hr(r,"D3D9 HAL CreateDevice");need(device!=nullptr,"Null D3D device");
  D3DADAPTER_IDENTIFIER9 adapter{};hr(d3d->GetAdapterIdentifier(0,0,&adapter),"Adapter identifier");
  printf("D3D9 HAL adapter: %s\n",adapter.Description);
  check(true,"Actual D3D9 device created; standalone native fixture");
  label_checks();texture_checks();mesh_checks();render_checks();
  device->SetTexture(0,nullptr);device->SetDepthStencilSurface(nullptr);
  if(readback)readback->Release();if(depth)depth->Release();if(target)target->Release();
  device->Release();d3d->Release();DestroyWindow(window_handle);FreeLibrary(d3dx);
  printf("NATIVE SEAM PASS %u checks; not full game acceptance\n",passed);return 0;
 }catch(const std::exception& e){printf("NATIVE SEAM FAIL %s after %u checks\n",e.what(),passed);return 1;}
}
