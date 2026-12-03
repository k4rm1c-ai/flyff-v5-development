#include "../_DirectX/RendererDrawResourceAdapter.h"
#include <cstdio>

struct MockBuffer {};
struct MockTexture {};
struct MockDevice
{
    int call = 0;
    UINT a = 0, b = 0, c = 0;
    DWORD d = 0;
    D3DPOOL pool = D3DPOOL_DEFAULT;
    D3DFORMAT format = D3DFMT_UNKNOWN;
    D3DPRIMITIVETYPE primitive = D3DPT_POINTLIST;
    void* output = nullptr;
    HANDLE* shared = nullptr;
    MockTexture* texture = nullptr;

    HRESULT CreateVertexBuffer(UINT length, DWORD usage, DWORD fvf, D3DPOOL p,
                               MockBuffer** out, HANDLE* handle)
    {
        call = 1; a = length; b = usage; c = fvf; pool = p; output = out; shared = handle;
        return E_FAIL;
    }
    HRESULT CreateTexture(UINT width, UINT height, UINT levels, DWORD usage,
                          D3DFORMAT f, D3DPOOL p, MockTexture** out, HANDLE* handle)
    {
        call = 2; a = width; b = height; c = levels; d = usage; format = f;
        pool = p; output = out; shared = handle;
        return E_ABORT;
    }
    HRESULT SetTexture(DWORD stage, MockTexture* value)
    {
        call = 3; a = stage; texture = value; return E_PENDING;
    }
    HRESULT DrawPrimitive(D3DPRIMITIVETYPE type, UINT start, UINT count)
    {
        call = 4; primitive = type; a = start; b = count; return D3DERR_DEVICELOST;
    }
};

int main()
{
    MockDevice device;
    MockBuffer* buffer = nullptr;
    MockTexture* texture = nullptr;
    HANDLE shared = nullptr;
    if (RendererDrawResourceAdapter::CreateVertexBuffer(&device, 32, 5, 7,
            D3DPOOL_SYSTEMMEM, &buffer, &shared) != E_FAIL || device.call != 1 ||
        device.a != 32 || device.b != 5 || device.c != 7 ||
        device.pool != D3DPOOL_SYSTEMMEM || device.output != &buffer ||
        device.shared != &shared)
        return 1;
    if (RendererDrawResourceAdapter::CreateTexture(&device, 64, 128, 1, 9,
            D3DFMT_A4R4G4B4, D3DPOOL_MANAGED, &texture, &shared) != E_ABORT ||
        device.call != 2 || device.a != 64 || device.b != 128 || device.c != 1 ||
        device.d != 9 || device.format != D3DFMT_A4R4G4B4 ||
        device.pool != D3DPOOL_MANAGED || device.output != &texture)
        return 2;
    if (RendererDrawResourceAdapter::SetTexture(&device, 3, texture) != E_PENDING ||
        device.call != 3 || device.a != 3 || device.texture != texture)
        return 3;
    if (RendererDrawResourceAdapter::DrawPrimitive(&device, D3DPT_TRIANGLESTRIP,
            4, 2) != D3DERR_DEVICELOST || device.call != 4 ||
        device.primitive != D3DPT_TRIANGLESTRIP || device.a != 4 || device.b != 2)
        return 4;
    std::puts("renderer draw/resource forwarding passed");
    return 0;
}
