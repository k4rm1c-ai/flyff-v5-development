#include "D3D12OffscreenRenderer.h"
#include <cstdio>
#include <cwchar>
#include <chrono>
#include <cassert>
using namespace OriginalDX12;
static void CheckPixels(OffscreenRenderer& r,Ticket t,UINT w,UINT h) {
    assert((r.Pixel(t,w/4,h/4)==std::array<unsigned char,4>{255,0,0,255}));
    assert((r.Pixel(t,3*w/4,h/4)==std::array<unsigned char,4>{0,255,0,255}));
    assert((r.Pixel(t,w/4,3*h/4)==std::array<unsigned char,4>{0,0,255,255}));
    assert((r.Pixel(t,3*w/4,3*h/4)==std::array<unsigned char,4>{255,255,255,255}));
}
int wmain(int argc,wchar_t** argv) {
    const bool warp=argc==2 && std::wcscmp(argv[1],L"--warp")==0;
    try {
        OffscreenRenderer r;r.Initialize(warp);
        std::printf("Adapter: %ls (%ls)\n",r.AdapterName(),warp?L"WARP":L"hardware");
        assert(r.Resize(64,64));auto a=r.Draw();auto b=r.Draw();
        CheckPixels(r,a,64,64);CheckPixels(r,b,64,64);
        auto c=r.Draw();CheckPixels(r,c,64,64);
        try{r.Pixel(a,0,0);return 2;}catch(const Failure& f){if(f.result!=E_INVALIDARG)return 3;}
        assert(!r.Resize(0,0));CheckPixels(r,c,64,64);
        try{r.Resize(4097,2);return 4;}catch(const Failure& f){if(f.result!=E_INVALIDARG)return 5;}
        for(const auto& size:std::array<std::array<UINT,2>,6>{{{800,600},{1024,768},{1280,720},{1136,825},{64,64},{1920,1080}}}) {
            assert(r.Resize(size[0],size[1]));a=r.Draw();b=r.Draw();CheckPixels(r,a,size[0],size[1]);CheckPixels(r,b,size[0],size[1]);
        }
        try{r.Pixel(c,0,0);return 6;}catch(const Failure& f){if(f.result!=E_INVALIDARG)return 7;}
        r.Drain();if(FAILED(r.DeviceReason()))return 8;
        std::puts("PASS: native D3D12 texture upload, shader sampling, two buffered frames, 64 pixel comparisons, resize and stale tickets.");
        return 0;
    }catch(const Failure& f){std::printf("FAIL %s HRESULT=0x%08lx\n",f.operation,static_cast<unsigned long>(f.result));return 1;}
}
