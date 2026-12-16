#include "overlay/menu/menu.h"
#include "overlay/menu/impl/menu.parts.h"

#include "imgui.h"

namespace menu {

bool draw()
{
    bool quit = false;
    ImGui::Begin("dma-base");
    detail::draw_status();
    ImGui::Separator();
    detail::draw_target();
    ImGui::SameLine();
    if (ImGui::Button("quit"))
        quit = true;
    ImGui::End();
    return quit;
}

} // namespace menu
