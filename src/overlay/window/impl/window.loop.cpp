#include "overlay/window/window.h"
#include "overlay/window/impl/window.state.h"

#include "config/config.h"
#include "features/markers/markers.h"
#include "overlay/menu/menu.h"
#include "platform/mem/mem.h"

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

namespace window {

int run()
{
    if (!detail::create_window() || !detail::create_device())
        return 1;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplWin32_Init(detail::hwnd);
    ImGui_ImplDX11_Init(detail::device, detail::context);

    while (!detail::quit) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT)
                detail::quit = true;
        }
        if (detail::quit)
            break;

        mem::refresh_keys();
        const menu::chord keys = menu::poll();
        if (keys.toggle)
            detail::menu_open = !detail::menu_open;
        if (keys.quit)
            detail::quit = true;

        detail::click_through(!detail::menu_open);

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (detail::menu_open && menu::draw())
            detail::quit = true;

        const config::data& cfg = config::get();
        markers::view view;
        view.attached = mem::process_id() != 0;
        view.pid = mem::process_id();
        view.module_base = mem::module_base(cfg.module);
        markers::frame(ImGui::GetBackgroundDrawList(), view);

        ImGui::Render();
        const float clear[4] = {0.f, 0.f, 0.f, 0.f};
        detail::context->OMSetRenderTargets(1, &detail::target, nullptr);
        detail::context->ClearRenderTargetView(detail::target, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        detail::swap->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    detail::destroy_device();
    detail::destroy_window();
    return 0;
}

} // namespace window
