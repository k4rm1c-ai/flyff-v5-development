#include "../_DirectX/RendererDeviceLifecycle.h"
#include <cstdio>

struct MockDevice
{
    D3DPRESENT_PARAMETERS* seen = nullptr;
    HRESULT Reset(D3DPRESENT_PARAMETERS* parameters)
    {
        seen = parameters;
        return D3DERR_DEVICELOST;
    }
};

struct MockApi
{
    UINT adapter = ~0u;
    D3DDEVTYPE type = D3DDEVTYPE_HAL;
    HWND window = nullptr;
    DWORD behavior = 0;
    D3DPRESENT_PARAMETERS* parameters = nullptr;
    MockDevice** output = nullptr;
    HRESULT CreateDevice(UINT a, D3DDEVTYPE t, HWND w, DWORD b,
                         D3DPRESENT_PARAMETERS* p, MockDevice** d)
    {
        adapter = a; type = t; window = w; behavior = b; parameters = p; output = d;
        return E_FAIL;
    }
};

static UINT seenSdk = 0;
static IDirect3D9* FakeFactory(UINT version)
{
    seenSdk = version;
    return nullptr;
}

int main()
{
    D3DPRESENT_PARAMETERS parameters = {};
    MockApi api;
    MockDevice device;
    MockDevice* output = nullptr;
    HWND window = reinterpret_cast<HWND>(static_cast<ULONG_PTR>(7));
    if (RendererDeviceLifecycle::CreateApi(FakeFactory) != nullptr || seenSdk != D3D_SDK_VERSION)
        return 1;
    if (RendererDeviceLifecycle::CreateDevice(&api, 3, D3DDEVTYPE_REF, window,
            D3DCREATE_SOFTWARE_VERTEXPROCESSING, &parameters, &output) != E_FAIL)
        return 2;
    if (api.adapter != 3 || api.type != D3DDEVTYPE_REF || api.window != window ||
        api.behavior != D3DCREATE_SOFTWARE_VERTEXPROCESSING ||
        api.parameters != &parameters || api.output != &output)
        return 3;
    if (RendererDeviceLifecycle::ResetDevice(&device, &parameters) != D3DERR_DEVICELOST ||
        device.seen != &parameters)
        return 4;
    std::puts("renderer device lifecycle forwarding passed");
    return 0;
}
