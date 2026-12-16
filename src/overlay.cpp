#include "overlay.h"

#include "device.h"
#include "settings.h"
#include "user.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <dwmapi.h>
#include <d3d11.h>

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

#include <cstdio>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dwmapi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {

HWND g_hwnd = nullptr;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_context = nullptr;
IDXGISwapChain* g_swap = nullptr;
ID3D11RenderTargetView* g_target = nullptr;
bool g_menu = false;
bool g_quit = false;

void click_through(bool on)
{
    LONG ex = GetWindowLongW(g_hwnd, GWL_EXSTYLE);
    if (on)
        ex |= WS_EX_TRANSPARENT;
    else
        ex &= ~WS_EX_TRANSPARENT;
    SetWindowLongW(g_hwnd, GWL_EXSTYLE, ex);
}

bool create_target()
{
    ID3D11Texture2D* back = nullptr;
    if (FAILED(g_swap->GetBuffer(0, IID_PPV_ARGS(&back))))
        return false;
    const HRESULT hr = g_device->CreateRenderTargetView(back, nullptr, &g_target);
    back->Release();
    return SUCCEEDED(hr);
}

bool create_device()
{
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount = 2;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow = g_hwnd;
    desc.SampleDesc.Count = 1;
    desc.Windowed = TRUE;
    desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0};
    D3D_FEATURE_LEVEL chosen{};
    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 1,
            D3D11_SDK_VERSION, &desc, &g_swap, &g_device, &chosen, &g_context)))
        return false;
    return create_target();
}

void shutdown_device()
{
    if (g_target)
        g_target->Release();
    if (g_swap)
        g_swap->Release();
    if (g_context)
        g_context->Release();
    if (g_device)
        g_device->Release();
    g_target = nullptr;
    g_swap = nullptr;
    g_context = nullptr;
    g_device = nullptr;
}

bool key_pressed(int vk)
{
    return vk > 0 && (GetAsyncKeyState(vk) & 1) != 0;
}

void draw_menu()
{
    auto& cfg = settings::get();
    const unsigned pid = device::process_id();
    const unsigned long long base = device::module_base(cfg.module);

    ImGui::Begin("dma-base");
    ImGui::Text("device   %s", device::connected() ? "up" : "down");
    if (pid)
        ImGui::Text("process  %u", pid);
    else
        ImGui::TextUnformatted("process  not found");
    if (base)
        ImGui::Text("module   0x%llX", base);
    else
        ImGui::TextUnformatted("module   not found");

    ImGui::InputText("process", cfg.process, settings::kNameCap);
    ImGui::InputText("module", cfg.module, settings::kNameCap);
    if (ImGui::Button("apply")) {
        settings::save();
        if (!device::attach(cfg.process))
            std::printf("attach failed for %s\n", cfg.process);
    }
    ImGui::SameLine();
    if (ImGui::Button("quit"))
        g_quit = true;
    ImGui::End();
}

LRESULT CALLBACK proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp))
        return 1;
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

namespace overlay {

int run()
{
    WNDCLASSW cls{};
    cls.lpfnWndProc = proc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = L"DmaBase.Overlay";
    RegisterClassW(&cls);

    const int width = GetSystemMetrics(SM_CXSCREEN);
    const int height = GetSystemMetrics(SM_CYSCREEN);
    g_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW,
        cls.lpszClassName,
        L"dma-base",
        WS_POPUP,
        0,
        0,
        width,
        height,
        nullptr,
        nullptr,
        cls.hInstance,
        nullptr);
    if (!g_hwnd || !create_device())
        return 1;

    MARGINS margins{-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(g_hwnd, &margins);
    ShowWindow(g_hwnd, SW_SHOW);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_device, g_context);

    bool menu_was_down = (GetAsyncKeyState(settings::get().menu_key) & 0x8000) != 0;

    while (!g_quit) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT)
                g_quit = true;
        }
        if (g_quit)
            break;

        const auto& cfg = settings::get();
        const bool menu_down = cfg.menu_key > 0 && (GetAsyncKeyState(cfg.menu_key) & 0x8000) != 0;
        if (menu_down && !menu_was_down)
            g_menu = !g_menu;
        menu_was_down = menu_down;
        if (key_pressed(cfg.quit_key))
            g_quit = true;

        click_through(!g_menu);

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (g_menu)
            draw_menu();

        user::View view{};
        view.attached = device::process_id() != 0;
        view.pid = device::process_id();
        view.module_base = device::module_base(cfg.module);
        user::frame(ImGui::GetBackgroundDrawList(), view);

        ImGui::Render();
        const float clear[4] = {0.f, 0.f, 0.f, 0.f};
        g_context->OMSetRenderTargets(1, &g_target, nullptr);
        g_context->ClearRenderTargetView(g_target, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_swap->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    shutdown_device();
    DestroyWindow(g_hwnd);
    g_hwnd = nullptr;
    return 0;
}

} // namespace overlay
