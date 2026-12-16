#include "overlay/menu/impl/menu.parts.h"

#include "config/config.h"
#include "platform/mem/mem.h"

#include "imgui.h"

namespace menu::detail {

void draw_status()
{
    const config::data& cfg = config::get();
    const unsigned pid = mem::process_id();
    const unsigned long long base = mem::module_base(cfg.module);

    ImGui::Text("device   %s", mem::connected() ? "up" : "down");
    if (pid)
        ImGui::Text("process  %u", pid);
    else
        ImGui::TextUnformatted("process  not found");
    if (base)
        ImGui::Text("module   0x%llX", base);
    else
        ImGui::TextUnformatted("module   not found");
    ImGui::Text("keys     %s", mem::keys_ready() ? "game pc" : "local");
}

} // namespace menu::detail
