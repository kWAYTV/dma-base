#include "platform/mem/mem.h"
#include "platform/mem/impl/mem.session.h"

namespace mem {

bool open()
{
    if (detail::vmm)
        return true;
    const char* args[] = {"", "-device", "fpga", "-waitinitialize"};
    detail::vmm = VMMDLL_Initialize(4, args);
    return detail::vmm != nullptr;
}

void close()
{
    if (detail::vmm)
        VMMDLL_Close(detail::vmm);
    detail::vmm = nullptr;
    detail::pid = 0;
}

bool connected()
{
    return detail::vmm != nullptr;
}

bool attach(const char* process_name)
{
    detail::pid = 0;
    if (!detail::vmm || !process_name || !process_name[0])
        return false;
    DWORD pid = 0;
    if (!VMMDLL_PidGetFromName(detail::vmm, process_name, &pid) || pid == 0)
        return false;
    detail::pid = pid;
    return true;
}

unsigned process_id()
{
    return detail::pid;
}

unsigned long long module_base(const char* module_name)
{
    if (!detail::vmm || !detail::pid || !module_name || !module_name[0])
        return 0;
    return VMMDLL_ProcessGetModuleBaseU(detail::vmm, detail::pid, const_cast<LPSTR>(module_name));
}

bool read(unsigned long long address, void* destination, unsigned size)
{
    if (!detail::vmm || !detail::pid || !destination || !size || address < detail::min_address)
        return false;
    return VMMDLL_MemReadEx(
               detail::vmm, detail::pid, address, static_cast<PBYTE>(destination), size, nullptr, detail::read_flags)
        != 0;
}

} // namespace mem
