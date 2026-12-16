#include "overlay/window/impl/window.state.h"

namespace window::detail {

bool create_target()
{
    ID3D11Texture2D* back = nullptr;
    if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&back))))
        return false;
    const HRESULT created = device->CreateRenderTargetView(back, nullptr, &target);
    back->Release();
    return SUCCEEDED(created);
}

bool create_device()
{
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount = 2;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow = hwnd;
    desc.SampleDesc.Count = 1;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0};
    D3D_FEATURE_LEVEL chosen{};
    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 1, D3D11_SDK_VERSION,
            &desc, &swap, &device, &chosen, &context)))
        return false;
    return create_target();
}

void destroy_device()
{
    if (target)
        target->Release();
    if (swap)
        swap->Release();
    if (context)
        context->Release();
    if (device)
        device->Release();
    target = nullptr;
    swap = nullptr;
    context = nullptr;
    device = nullptr;
}

} // namespace window::detail
