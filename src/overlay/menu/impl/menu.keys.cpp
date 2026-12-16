#include "overlay/menu/menu.h"

#include "config/config.h"
#include "platform/mem/mem.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace {

bool down(int vk)
{
    if (vk <= 0)
        return false;
    return mem::key_down(vk) || (GetAsyncKeyState(vk) & 0x8000) != 0;
}

bool pressed(int vk, bool& was_down)
{
    const bool is_down = down(vk);
    const bool edge = is_down && !was_down;
    was_down = is_down;
    return edge;
}

} // namespace

namespace menu {

chord poll()
{
    const config::data& cfg = config::get();
    static bool menu_was = false;
    static bool quit_was = false;
    static bool armed = false;
    if (!armed) {
        menu_was = down(cfg.menu_key);
        quit_was = down(cfg.quit_key);
        armed = !menu_was && !quit_was;
        return {};
    }
    chord keys;
    keys.toggle = pressed(cfg.menu_key, menu_was);
    keys.quit = pressed(cfg.quit_key, quit_was);
    return keys;
}

} // namespace menu
