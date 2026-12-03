#ifndef FLYFF_RENDERER_DEVICE_LIFECYCLE_H
#define FLYFF_RENDERER_DEVICE_LIFECYCLE_H

#include <d3d9.h>

// First renderer seam: keep the D3D9 calls and HRESULTs unchanged while
// collecting device creation/reset in one place. A future backend must not
// expose D3D9 types across this header's successor interface.
namespace RendererDeviceLifecycle
{
    template <typename Factory>
    inline IDirect3D9* CreateApi(Factory factory)
    {
        return factory(D3D_SDK_VERSION);
    }

    template <typename Api, typename Device>
    inline HRESULT CreateDevice(Api* api, UINT adapter, D3DDEVTYPE type,
                                HWND window, DWORD behavior,
                                D3DPRESENT_PARAMETERS* parameters, Device** device)
    {
        return api->CreateDevice(adapter, type, window, behavior, parameters, device);
    }

    template <typename Device>
    inline HRESULT ResetDevice(Device* device, D3DPRESENT_PARAMETERS* parameters)
    {
        return device->Reset(parameters);
    }
}

#endif
