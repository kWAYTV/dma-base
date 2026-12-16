#include "device.h"
#include "overlay.h"
#include "settings.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstdio>

int main()
{
    SetConsoleTitleW(L"dma-base");
    settings::load();

    if (!device::open()) {
        std::puts("fpga device did not initialize");
        std::puts("press enter");
        std::getchar();
        return 1;
    }

    const auto& cfg = settings::get();
    if (device::attach(cfg.process)) {
        const unsigned long long base = device::module_base(cfg.module);
        std::printf("attached %s pid %u, %s at 0x%llX\n", cfg.process, device::process_id(), cfg.module, base);
    } else {
        std::printf("%s is not running. the menu can attach later.\n", cfg.process);
    }

    const int code = overlay::run();
    device::close();
    return code;
}
