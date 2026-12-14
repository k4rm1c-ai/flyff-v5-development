#pragma once
// Internal: backend constructors used by CreateDevice(). Not part of the public interface.
#include <memory>
#include "RenderBackend.h"

namespace FlyffRender {
std::unique_ptr<IRenderDevice> CreateD3D12Device(const CreateOptions& options, const char** error);
std::unique_ptr<IRenderDevice> CreateD3D9Device(const CreateOptions& options, const char** error);
}
