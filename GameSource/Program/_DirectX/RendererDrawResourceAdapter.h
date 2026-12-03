#ifndef FLYFF_RENDERER_DRAW_RESOURCE_ADAPTER_H
#define FLYFF_RENDERER_DRAW_RESOURCE_ADAPTER_H

#include <d3d9.h>

// D3D9 forwarding seam for the shared 2D renderer. The exact D3D9 call
// sequence and HRESULTs remain the caller's responsibility.
namespace RendererDrawResourceAdapter
{
    template <typename Device, typename Buffer>
    inline HRESULT CreateVertexBuffer(Device* device, UINT length, DWORD usage,
                                      DWORD fvf, D3DPOOL pool, Buffer** output,
                                      HANDLE* sharedHandle)
    {
        return device->CreateVertexBuffer(length, usage, fvf, pool, output, sharedHandle);
    }

    template <typename Device, typename Texture>
    inline HRESULT CreateTexture(Device* device, UINT width, UINT height, UINT levels,
                                 DWORD usage, D3DFORMAT format, D3DPOOL pool,
                                 Texture** output, HANDLE* sharedHandle)
    {
        return device->CreateTexture(width, height, levels, usage, format, pool,
                                     output, sharedHandle);
    }

    template <typename Device, typename Texture>
    inline HRESULT SetTexture(Device* device, DWORD stage, Texture* texture)
    {
        return device->SetTexture(stage, texture);
    }

    template <typename Device>
    inline HRESULT DrawPrimitive(Device* device, D3DPRIMITIVETYPE type,
                                 UINT startVertex, UINT primitiveCount)
    {
        return device->DrawPrimitive(type, startVertex, primitiveCount);
    }
}

#endif
