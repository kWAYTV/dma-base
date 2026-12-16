#include "overlay/menu/impl/menu.parts.h"

#include "config/config.h"
#include "platform/mem/mem.h"

#include "imgui.h"

#include <cstdio>

namespace menu::detail {

void draw_target()
{
    config::data& cfg = config::get();
    ImGui::InputText("process", cfg.process, config::k_name_cap);
    ImGui::InputText("module", cfg.module, config::k_name_cap);
    if (ImGui::Button("apply")) {
        config::save();
        if (!mem::attach(cfg.process))
            std::printf("attach failed for %s\n", cfg.process);
    }
}

} // namespace menu::detail
