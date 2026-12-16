#include "app/app.h"

#include "config/config.h"
#include "game/identity.h"
#include "overlay/window/window.h"
#include "platform/mem/mem.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstdio>

namespace app {

int run()
{
    SetConsoleTitleA(game::console_title);
    config::load();

    if (!mem::open()) {
        std::puts("fpga device did not initialize");
        std::puts("press enter");
        std::getchar();
        return 1;
    }

    const config::data& cfg = config::get();
    if (mem::attach(cfg.process)) {
        const unsigned long long base = mem::module_base(cfg.module);
        std::printf("attached %s pid %u, %s at 0x%llX\n", cfg.process, mem::process_id(), cfg.module, base);
    } else {
        std::printf("%s is not running. the menu can attach later.\n", cfg.process);
    }

    const int code = window::run();
    mem::close();
    return code;
}

} // namespace app
