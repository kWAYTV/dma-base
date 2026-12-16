#include "device.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

// MemProcFS 5.19 uses NTSTATUS. The lean Windows.h include does not provide it.
#ifndef NTSTATUS
typedef LONG NTSTATUS;
#endif

#pragma warning(push)
#pragma warning(disable : 4200)
#include "vmmdll.h"
#pragma warning(pop)

namespace {

constexpr DWORD kReadFlags = VMMDLL_FLAG_NOCACHE;
constexpr int kPageCap = 16;

VMM_HANDLE g_vmm = nullptr;
DWORD g_pid = 0;

bool page_seen(const unsigned long long* pages, int count, unsigned long long page)
{
    for (int i = 0; i < count; ++i) {
        if (pages[i] == page)
            return true;
    }
    return false;
}

} // namespace

namespace device {

bool open()
{
    if (g_vmm)
        return true;
    const char* args[] = {"", "-device", "fpga", "-waitinitialize"};
    g_vmm = VMMDLL_Initialize(4, args);
    return g_vmm != nullptr;
}

void close()
{
    if (g_vmm)
        VMMDLL_Close(g_vmm);
    g_vmm = nullptr;
    g_pid = 0;
}

bool connected()
{
    return g_vmm != nullptr;
}

bool attach(const char* process_name)
{
    g_pid = 0;
    if (!g_vmm || !process_name || !process_name[0])
        return false;
    DWORD pid = 0;
    if (!VMMDLL_PidGetFromName(g_vmm, const_cast<LPSTR>(process_name), &pid) || pid == 0)
        return false;
    g_pid = pid;
    return true;
}

unsigned process_id()
{
    return g_pid;
}

unsigned long long module_base(const char* module_name)
{
    if (!g_vmm || !g_pid || !module_name || !module_name[0])
        return 0;
    return VMMDLL_ProcessGetModuleBaseU(g_vmm, g_pid, const_cast<LPSTR>(module_name));
}

bool read(unsigned long long address, void* destination, unsigned size)
{
    if (!g_vmm || !g_pid || !destination || !size || address < 0x10000)
        return false;
    return VMMDLL_MemReadEx(g_vmm, g_pid, address, static_cast<PBYTE>(destination), size, nullptr, kReadFlags) != 0;
}

Batch::Batch()
{
    if (g_vmm && g_pid)
        handle_ = VMMDLL_Scatter_Initialize(g_vmm, g_pid, kReadFlags);
}

Batch::~Batch()
{
    submit();
    if (handle_)
        VMMDLL_Scatter_CloseHandle(static_cast<VMMDLL_SCATTER_HANDLE>(handle_));
}

void Batch::submit()
{
    if (!handle_ || !pending_)
        return;
    auto* handle = static_cast<VMMDLL_SCATTER_HANDLE>(handle_);
    VMMDLL_Scatter_ExecuteRead(handle);
    VMMDLL_Scatter_Clear(handle, g_pid, kReadFlags);
    count_ = 0;
    pending_ = false;
}

void Batch::add(unsigned long long address, void* destination, unsigned size)
{
    if (!handle_ || !destination || !size || address < 0x10000)
        return;

    const unsigned long long first = address >> 12;
    const unsigned long long last = (address + static_cast<unsigned long long>(size) - 1) >> 12;
    const int span = static_cast<int>(last - first + 1);
    auto* handle = static_cast<VMMDLL_SCATTER_HANDLE>(handle_);

    if (span > kPageCap) {
        submit();
        VMMDLL_Scatter_PrepareEx(handle, address, size, static_cast<PBYTE>(destination), nullptr);
        pending_ = true;
        submit();
        return;
    }

    int extra = 0;
    for (unsigned long long page = first; page <= last; ++page) {
        if (!page_seen(pages_, count_, page))
            ++extra;
    }
    if (count_ + extra > kPageCap)
        submit();

    for (unsigned long long page = first; page <= last; ++page) {
        if (page_seen(pages_, count_, page) || count_ >= kPageCap)
            continue;
        pages_[count_++] = page;
    }
    VMMDLL_Scatter_PrepareEx(handle, address, size, static_cast<PBYTE>(destination), nullptr);
    pending_ = true;
}

} // namespace device
