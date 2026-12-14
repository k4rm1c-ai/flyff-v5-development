#pragma once
// Isolated native D3D12 foundation. No D3D9 or game state dependencies.
// Single calling thread; a submission ticket is valid until its frame is reused.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <stdexcept>

namespace OriginalDX12 {
using Microsoft::WRL::ComPtr;
struct Failure { const char* operation; HRESULT result; };
inline void Check(HRESULT hr,const char* operation) {
    if(FAILED(hr))throw Failure{operation,hr};
}
inline D3D12_HEAP_PROPERTIES Heap(D3D12_HEAP_TYPE type) {
    D3D12_HEAP_PROPERTIES p{};
    p.Type=type;p.CreationNodeMask=1;p.VisibleNodeMask=1;return p;
}
inline D3D12_RESOURCE_DESC Buffer(UINT64 size) {
    D3D12_RESOURCE_DESC d{};
    d.Dimension=D3D12_RESOURCE_DIMENSION_BUFFER;d.Width=size;d.Height=1;
    d.DepthOrArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;
    d.Layout=D3D12_TEXTURE_LAYOUT_ROW_MAJOR;return d;
}
inline D3D12_RESOURCE_DESC Texture(UINT w,UINT h,D3D12_RESOURCE_FLAGS flags) {
    D3D12_RESOURCE_DESC d{};
    d.Dimension=D3D12_RESOURCE_DIMENSION_TEXTURE2D;d.Width=w;d.Height=h;
    d.DepthOrArraySize=1;d.MipLevels=1;d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count=1;d.Flags=flags;return d;
}
struct Ticket { UINT slot; UINT64 fence; UINT64 generation; };
class OffscreenRenderer final {
    static constexpr UINT Count=2;
    struct Frame {
        ComPtr<ID3D12CommandAllocator> allocator;
        ComPtr<ID3D12Resource> target,readback;
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
        UINT64 fence=0;
    };
    ComPtr<ID3D12Device> device_;
    ComPtr<ID3D12CommandQueue> queue_;
    ComPtr<ID3D12GraphicsCommandList> list_;
    ComPtr<ID3D12Fence> fence_;
    ComPtr<ID3D12DescriptorHeap> rtv_,srv_;
    ComPtr<ID3D12RootSignature> root_;
    ComPtr<ID3D12PipelineState> pipeline_;
    ComPtr<ID3D12Resource> texture_;
    std::array<Frame,Count> frames_{};
    DXGI_ADAPTER_DESC adapter_{};
    HANDLE event_=nullptr;
    UINT width_=0,height_=0,next_=0,rtvStride_=0;
    UINT64 lastFence_=0,generation_=0;
    bool ready_=false,poisoned_=false;
    void RequireReady() const {
        if(!ready_||poisoned_)throw Failure{"renderer unavailable",E_UNEXPECTED};
    }
    void Wait(UINT64 value) {
        if(!value)return;
        const UINT64 done=fence_->GetCompletedValue();
        if(done==UINT64_MAX){poisoned_=true;throw Failure{"device removed",device_->GetDeviceRemovedReason()};}
        if(done>=value)return;
        HRESULT hr=fence_->SetEventOnCompletion(value,event_);
        if(FAILED(hr)){poisoned_=true;Check(hr,"fence event");}
        const DWORD wait=WaitForSingleObject(event_,15000);
        if(wait!=WAIT_OBJECT_0){poisoned_=true;throw Failure{"GPU fence wait",wait==WAIT_TIMEOUT?HRESULT_FROM_WIN32(ERROR_TIMEOUT):HRESULT_FROM_WIN32(GetLastError())};}
        const UINT64 after=fence_->GetCompletedValue();
        if(after==UINT64_MAX || after<value){poisoned_=true;throw Failure{"GPU fence incomplete",DXGI_ERROR_DEVICE_REMOVED};}
    }
    UINT64 Execute() {
        if(lastFence_>=UINT64_MAX-1)throw Failure{"fence exhausted",E_UNEXPECTED};
        Check(list_->Close(),"close command list");
        ID3D12CommandList* lists[]={list_.Get()};
        queue_->ExecuteCommandLists(1,lists);
        const UINT64 value=lastFence_+1;
        HRESULT hr=queue_->Signal(fence_.Get(),value);
        if(FAILED(hr)){poisoned_=true;Check(hr,"signal queue");}
        lastFence_=value;return value;
    }
    void Reset(ID3D12CommandAllocator* allocator,ID3D12PipelineState* pso) {
        Check(allocator->Reset(),"reset allocator");
        Check(list_->Reset(allocator,pso),"reset list");
    }
    void Transition(ID3D12Resource* resource,D3D12_RESOURCE_STATES before,D3D12_RESOURCE_STATES after) {
        D3D12_RESOURCE_BARRIER barrier{};
        barrier.Type=D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource=resource;
        barrier.Transition.Subresource=D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        barrier.Transition.StateBefore=before;barrier.Transition.StateAfter=after;
        list_->ResourceBarrier(1,&barrier);
    }
    ComPtr<ID3D12Resource> Resource(const D3D12_RESOURCE_DESC& desc,D3D12_HEAP_TYPE heap,
                                   D3D12_RESOURCE_STATES state,const D3D12_CLEAR_VALUE* clear=nullptr) {
        ComPtr<ID3D12Resource> out;const auto props=Heap(heap);
        Check(device_->CreateCommittedResource(&props,D3D12_HEAP_FLAG_NONE,&desc,state,clear,
              IID_PPV_ARGS(&out)),"create resource");return out;
    }
    D3D12_CPU_DESCRIPTOR_HANDLE Rtv(UINT slot) const {
        auto h=rtv_->GetCPUDescriptorHandleForHeapStart();
        h.ptr+=static_cast<SIZE_T>(slot)*rtvStride_;return h;
    }
    void CreatePipeline() {
        // One SRV and point-clamp sampler, sufficient to exercise the texture
        // upload/draw boundary required by the existing 2D renderer.
        D3D12_DESCRIPTOR_RANGE range{};range.RangeType=D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        range.NumDescriptors=1;
        D3D12_ROOT_PARAMETER parameter{};parameter.ParameterType=D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        parameter.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        parameter.DescriptorTable={1,&range};
        D3D12_STATIC_SAMPLER_DESC sampler{};sampler.Filter=D3D12_FILTER_MIN_MAG_MIP_POINT;
        sampler.AddressU=sampler.AddressV=sampler.AddressW=D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
        sampler.MaxAnisotropy=1;sampler.ComparisonFunc=D3D12_COMPARISON_FUNC_ALWAYS;
        sampler.MaxLOD=D3D12_FLOAT32_MAX;sampler.ShaderVisibility=D3D12_SHADER_VISIBILITY_PIXEL;
        D3D12_ROOT_SIGNATURE_DESC desc{};desc.NumParameters=1;desc.pParameters=&parameter;
        desc.NumStaticSamplers=1;desc.pStaticSamplers=&sampler;
        desc.Flags=D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
        ComPtr<ID3DBlob> signature,errors;
        Check(D3D12SerializeRootSignature(&desc,D3D_ROOT_SIGNATURE_VERSION_1,&signature,&errors),"serialize root signature");
        Check(device_->CreateRootSignature(0,signature->GetBufferPointer(),signature->GetBufferSize(),IID_PPV_ARGS(&root_)),"root signature");
        const char shader[]=R"HLSL(
Texture2D<float4> atlas:register(t0);
SamplerState nearestSampler:register(s0);
struct V { float4 pos:SV_Position; float2 uv:TEXCOORD0; };
V vs(uint i:SV_VertexID) {
    V v; float2 uv=float2((i<<1)&2,i&2);
    v.pos=float4(uv*float2(2,-2)+float2(-1,1),0,1);v.uv=uv;return v;
}
float4 ps(V v):SV_Target { return atlas.Sample(nearestSampler,v.uv); }
)HLSL";
        ComPtr<ID3DBlob> vs,ps;
        Check(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"vs","vs_5_0",D3DCOMPILE_ENABLE_STRICTNESS,0,&vs,&errors),"vertex shader");
        errors.Reset();
        Check(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"ps","ps_5_0",D3DCOMPILE_ENABLE_STRICTNESS,0,&ps,&errors),"pixel shader");
        D3D12_GRAPHICS_PIPELINE_STATE_DESC p{};
        p.pRootSignature=root_.Get();p.VS={vs->GetBufferPointer(),vs->GetBufferSize()};
        p.PS={ps->GetBufferPointer(),ps->GetBufferSize()};
        p.RasterizerState.FillMode=D3D12_FILL_MODE_SOLID;
        p.RasterizerState.CullMode=D3D12_CULL_MODE_NONE;p.RasterizerState.DepthClipEnable=TRUE;
        auto& b=p.BlendState.RenderTarget[0];b.SrcBlend=D3D12_BLEND_ONE;b.DestBlend=D3D12_BLEND_ZERO;
        b.BlendOp=D3D12_BLEND_OP_ADD;b.SrcBlendAlpha=D3D12_BLEND_ONE;b.DestBlendAlpha=D3D12_BLEND_ZERO;
        b.BlendOpAlpha=D3D12_BLEND_OP_ADD;b.LogicOp=D3D12_LOGIC_OP_NOOP;
        b.RenderTargetWriteMask=D3D12_COLOR_WRITE_ENABLE_ALL;
        p.SampleMask=UINT_MAX;p.PrimitiveTopologyType=D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        p.NumRenderTargets=1;p.RTVFormats[0]=DXGI_FORMAT_R8G8B8A8_UNORM;p.SampleDesc.Count=1;
        p.DepthStencilState.DepthEnable=FALSE;p.DepthStencilState.DepthWriteMask=D3D12_DEPTH_WRITE_MASK_ZERO;
        p.DepthStencilState.DepthFunc=D3D12_COMPARISON_FUNC_ALWAYS;
        p.DepthStencilState.FrontFace={D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_STENCIL_OP_KEEP,D3D12_COMPARISON_FUNC_ALWAYS};
        p.DepthStencilState.BackFace=p.DepthStencilState.FrontFace;
        Check(device_->CreateGraphicsPipelineState(&p,IID_PPV_ARGS(&pipeline_)),"graphics PSO");
    }
    void UploadTexture() {
        const auto desc=Texture(2,2,D3D12_RESOURCE_FLAG_NONE);
        texture_=Resource(desc,D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_COPY_DEST);
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};UINT64 size=0;
        device_->GetCopyableFootprints(&desc,0,1,0,&footprint,nullptr,nullptr,&size);
        auto upload=Resource(Buffer(size),D3D12_HEAP_TYPE_UPLOAD,D3D12_RESOURCE_STATE_GENERIC_READ);
        const D3D12_RANGE noRead{0,0};void* memory=nullptr;
        Check(upload->Map(0,&noRead,&memory),"map texture upload");
        auto* bytes=static_cast<unsigned char*>(memory);
        std::memset(bytes,0,static_cast<size_t>(size));
        const unsigned char pixels[16]={255,0,0,255, 0,255,0,255, 0,0,255,255, 255,255,255,255};
        for(UINT y=0;y<2;++y)std::memcpy(bytes+footprint.Offset+y*footprint.Footprint.RowPitch,pixels+y*8,8);
        upload->Unmap(0,nullptr);
        Reset(frames_[0].allocator.Get(),nullptr);
        D3D12_TEXTURE_COPY_LOCATION from{};from.pResource=upload.Get();
        from.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;from.PlacedFootprint=footprint;
        D3D12_TEXTURE_COPY_LOCATION to{};to.pResource=texture_.Get();to.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        list_->CopyTextureRegion(&to,0,0,0,&from,nullptr);
        Transition(texture_.Get(),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        Wait(Execute()); // initialization staging lifetime ends only after the fence.
        D3D12_SHADER_RESOURCE_VIEW_DESC view{};view.Format=desc.Format;
        view.ViewDimension=D3D12_SRV_DIMENSION_TEXTURE2D;view.Shader4ComponentMapping=D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        view.Texture2D.MipLevels=1;
        device_->CreateShaderResourceView(texture_.Get(),&view,srv_->GetCPUDescriptorHandleForHeapStart());
    }
public:
    OffscreenRenderer()=default;
    OffscreenRenderer(const OffscreenRenderer&)=delete;
    OffscreenRenderer& operator=(const OffscreenRenderer&)=delete;
    ~OffscreenRenderer() {
        // A failed device is never reused. Normal destruction drains the GPU.
        if(fence_ && event_ && lastFence_ && !poisoned_)try{Wait(lastFence_);}catch(...){}
        if(event_)CloseHandle(event_);
    }
    void Initialize(bool warp) {
        if(device_ || poisoned_)throw Failure{"already initialized",E_UNEXPECTED};
        ComPtr<IDXGIFactory4> factory;Check(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"DXGI factory");
        ComPtr<IDXGIAdapter> adapter;
        if(warp)Check(factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)),"WARP adapter");
        else {
            for(UINT i=0;;++i) {
                ComPtr<IDXGIAdapter1> candidate;HRESULT hr=factory->EnumAdapters1(i,&candidate);
                if(hr==DXGI_ERROR_NOT_FOUND)break;
                Check(hr,"enumerate adapter");DXGI_ADAPTER_DESC1 d{};
                Check(candidate->GetDesc1(&d),"adapter desc");
                if(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)continue;
                if(SUCCEEDED(D3D12CreateDevice(candidate.Get(),D3D_FEATURE_LEVEL_11_0,__uuidof(ID3D12Device),nullptr))) {
                    Check(candidate.As(&adapter),"adapter interface");break;
                }
            }
            if(!adapter)throw Failure{"no hardware D3D12 adapter",DXGI_ERROR_UNSUPPORTED};
        }
        Check(adapter->GetDesc(&adapter_),"adapter name");
        Check(D3D12CreateDevice(adapter.Get(),D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&device_)),"D3D12 device");
        D3D12_COMMAND_QUEUE_DESC q{};q.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;
        Check(device_->CreateCommandQueue(&q,IID_PPV_ARGS(&queue_)),"command queue");
        Check(device_->CreateFence(0,D3D12_FENCE_FLAG_NONE,IID_PPV_ARGS(&fence_)),"fence");
        event_=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!event_)throw Failure{"create event",HRESULT_FROM_WIN32(GetLastError())};
        D3D12_DESCRIPTOR_HEAP_DESC h{};h.Type=D3D12_DESCRIPTOR_HEAP_TYPE_RTV;h.NumDescriptors=Count;
        Check(device_->CreateDescriptorHeap(&h,IID_PPV_ARGS(&rtv_)),"RTV heap");
        rtvStride_=device_->GetDescriptorHandleIncrementSize(h.Type);
        h.Type=D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;h.NumDescriptors=1;h.Flags=D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        Check(device_->CreateDescriptorHeap(&h,IID_PPV_ARGS(&srv_)),"SRV heap");
        for(auto& f:frames_)Check(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&f.allocator)),"allocator");
        Check(device_->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,frames_[0].allocator.Get(),nullptr,IID_PPV_ARGS(&list_)),"command list");
        Check(list_->Close(),"initial list close");
        CreatePipeline();UploadTexture();ready_=true;
    }
    const wchar_t* AdapterName() const {return adapter_.Description;}
    HRESULT DeviceReason() const {return device_?device_->GetDeviceRemovedReason():E_UNEXPECTED;}
    bool Resize(UINT w,UINT h) {
        RequireReady();if(!w||!h)return false; // minimized: keep old allocation.
        if(w>4096||h>4096)throw Failure{"target dimensions",E_INVALIDARG};
        if(w==width_&&h==height_)return true;
        Wait(lastFence_);
        const auto desc=Texture(w,h,D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};UINT64 bytes=0;
        device_->GetCopyableFootprints(&desc,0,1,0,&footprint,nullptr,nullptr,&bytes);
        std::array<ComPtr<ID3D12Resource>,Count> targets,readbacks;
        for(UINT i=0;i<Count;++i) {
            targets[i]=Resource(desc,D3D12_HEAP_TYPE_DEFAULT,D3D12_RESOURCE_STATE_COMMON);
            readbacks[i]=Resource(Buffer(bytes),D3D12_HEAP_TYPE_READBACK,D3D12_RESOURCE_STATE_COPY_DEST);
        }
        for(UINT i=0;i<Count;++i) {
            auto& f=frames_[i];f.target=targets[i];f.readback=readbacks[i];
            f.footprint=footprint;f.fence=0;
            device_->CreateRenderTargetView(f.target.Get(),nullptr,Rtv(i));
        }
        width_=w;height_=h;next_=0;++generation_;return true;
    }
    Ticket Draw() {
        RequireReady();if(!width_||!height_)throw Failure{"no render target",E_UNEXPECTED};
        const UINT slot=next_;auto& f=frames_[slot];Wait(f.fence);
        Reset(f.allocator.Get(),pipeline_.Get());
        Transition(f.target.Get(),D3D12_RESOURCE_STATE_COMMON,D3D12_RESOURCE_STATE_RENDER_TARGET);
        const auto rtv=Rtv(slot);
        list_->OMSetRenderTargets(1,&rtv,FALSE,nullptr);
        const float clear[4]={0,0,0,1};list_->ClearRenderTargetView(rtv,clear,0,nullptr);
        D3D12_VIEWPORT vp{0,0,static_cast<float>(width_),static_cast<float>(height_),0,1};
        D3D12_RECT sc{0,0,static_cast<LONG>(width_),static_cast<LONG>(height_)};
        list_->RSSetViewports(1,&vp);list_->RSSetScissorRects(1,&sc);
        ID3D12DescriptorHeap* heaps[]={srv_.Get()};list_->SetDescriptorHeaps(1,heaps);
        list_->SetGraphicsRootSignature(root_.Get());
        list_->SetGraphicsRootDescriptorTable(0,srv_->GetGPUDescriptorHandleForHeapStart());
        list_->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        list_->DrawInstanced(3,1,0,0);
        Transition(f.target.Get(),D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_COPY_SOURCE);
        D3D12_TEXTURE_COPY_LOCATION from{};from.pResource=f.target.Get();from.Type=D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        D3D12_TEXTURE_COPY_LOCATION to{};to.pResource=f.readback.Get();
        to.Type=D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;to.PlacedFootprint=f.footprint;
        list_->CopyTextureRegion(&to,0,0,0,&from,nullptr);
        Transition(f.target.Get(),D3D12_RESOURCE_STATE_COPY_SOURCE,D3D12_RESOURCE_STATE_COMMON);
        f.fence=Execute();next_=(slot+1)%Count;return {slot,f.fence,generation_};
    }
    std::array<unsigned char,4> Pixel(Ticket ticket,UINT x,UINT y) {
        RequireReady();
        if(ticket.slot>=Count||ticket.generation!=generation_||x>=width_||y>=height_||
           !ticket.fence||frames_[ticket.slot].fence!=ticket.fence)
            throw Failure{"stale frame ticket or pixel",E_INVALIDARG};
        auto& f=frames_[ticket.slot];Wait(ticket.fence);
        const SIZE_T offset=static_cast<SIZE_T>(f.footprint.Offset)+static_cast<SIZE_T>(y)*f.footprint.Footprint.RowPitch+static_cast<SIZE_T>(x)*4;
        const D3D12_RANGE range{offset,offset+4};void* data=nullptr;
        Check(f.readback->Map(0,&range,&data),"map readback");
        std::array<unsigned char,4> pixel{};std::memcpy(pixel.data(),static_cast<const unsigned char*>(data)+offset,4);
        const D3D12_RANGE noWrite{0,0};f.readback->Unmap(0,&noWrite);return pixel;
    }
    void Drain(){RequireReady();Wait(lastFence_);}
};
}
