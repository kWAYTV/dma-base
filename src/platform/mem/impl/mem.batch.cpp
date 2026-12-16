#include "platform/mem/mem.h"
#include "platform/mem/impl/mem.session.h"

namespace {

constexpr int k_page_cap = 16;

bool page_seen(const unsigned long long* pages, int count, unsigned long long page)
{
    for (int i = 0; i < count; ++i) {
        if (pages[i] == page)
            return true;
    }
    return false;
}

} // namespace

namespace mem {

batch::batch()
{
    if (detail::vmm && detail::pid)
        handle_ = VMMDLL_Scatter_Initialize(detail::vmm, detail::pid, detail::read_flags);
}

batch::~batch()
{
    submit();
    if (handle_)
        VMMDLL_Scatter_CloseHandle(static_cast<VMMDLL_SCATTER_HANDLE>(handle_));
}

void batch::submit()
{
    if (!handle_ || !pending_)
        return;
    auto* handle = static_cast<VMMDLL_SCATTER_HANDLE>(handle_);
    VMMDLL_Scatter_ExecuteRead(handle);
    VMMDLL_Scatter_Clear(handle, detail::pid, detail::read_flags);
    count_ = 0;
    pending_ = false;
}

void batch::add(unsigned long long address, void* destination, unsigned size)
{
    if (!handle_ || !destination || !size || address < detail::min_address)
        return;

    const unsigned long long first = address >> 12;
    const unsigned long long last = (address + static_cast<unsigned long long>(size) - 1) >> 12;
    const int span = static_cast<int>(last - first + 1);
    auto* handle = static_cast<VMMDLL_SCATTER_HANDLE>(handle_);

    if (span > k_page_cap) {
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
    if (count_ + extra > k_page_cap)
        submit();

    for (unsigned long long page = first; page <= last; ++page) {
        if (page_seen(pages_, count_, page) || count_ >= k_page_cap)
            continue;
        pages_[count_++] = page;
    }
    VMMDLL_Scatter_PrepareEx(handle, address, size, static_cast<PBYTE>(destination), nullptr);
    pending_ = true;
}

} // namespace mem
