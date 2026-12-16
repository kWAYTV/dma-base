#include "platform/mem/mem.h"
#include "platform/mem/impl/mem.session.h"

#include <cstring>
#include <vector>

namespace {

unsigned long long g_keys = 0;
DWORD g_reader = 0;
unsigned char g_bits[64]{};
unsigned long long g_read_at = 0;

struct token {
    unsigned char value;
    bool wild;
};

std::vector<token> parse_pattern(const char* text)
{
    std::vector<token> tokens;
    for (const char* at = text; *at;) {
        while (*at == ' ')
            ++at;
        if (!*at)
            break;
        if (*at == '?') {
            tokens.push_back({0, true});
            ++at;
            if (*at == '?')
                ++at;
            continue;
        }
        char hex[3] = {at[0], at[1], 0};
        tokens.push_back({static_cast<unsigned char>(std::strtoul(hex, nullptr, 16)), false});
        at += 2;
    }
    return tokens;
}

unsigned long long read_u64(DWORD pid, unsigned long long address)
{
    unsigned long long value = 0;
    const DWORD kernel = pid | VMMDLL_PID_PROCESS_WITH_KERNELMEMORY;
    VMMDLL_MemReadEx(mem::detail::vmm, kernel, address, reinterpret_cast<PBYTE>(&value), 8, nullptr,
        mem::detail::read_flags);
    return value;
}

unsigned long long scan(DWORD pid, unsigned long long base, DWORD size, const char* text)
{
    const std::vector<token> tokens = parse_pattern(text);
    if (tokens.empty() || !base || !size)
        return 0;
    std::vector<unsigned char> image(size);
    DWORD got = 0;
    if (!VMMDLL_MemReadEx(mem::detail::vmm, pid, base, image.data(), size, &got, mem::detail::read_flags))
        return 0;
    for (std::size_t i = 0; i + tokens.size() <= got; ++i) {
        bool match = true;
        for (std::size_t j = 0; j < tokens.size(); ++j) {
            if (!tokens[j].wild && image[i + j] != tokens[j].value) {
                match = false;
                break;
            }
        }
        if (match)
            return base + i;
    }
    return 0;
}

bool module_range(DWORD pid, const wchar_t* name, unsigned long long& base, DWORD& size)
{
    PVMMDLL_MAP_MODULEENTRY entry = nullptr;
    if (!VMMDLL_Map_GetModuleFromNameW(mem::detail::vmm, pid, const_cast<LPWSTR>(name), &entry, 0) || !entry)
        return false;
    base = entry->vaBase;
    size = entry->cbImageSize;
    VMMDLL_MemFree(entry);
    return base != 0 && size != 0;
}

int relative_disp(DWORD pid, unsigned long long at)
{
    int disp = 0;
    VMMDLL_MemReadEx(mem::detail::vmm, pid, at, reinterpret_cast<PBYTE>(&disp), 4, nullptr, mem::detail::read_flags);
    return disp;
}

unsigned long long session_table(DWORD pid)
{
    const wchar_t* modules[] = {L"win32ksgd.sys", L"win32k.sys"};
    const char* patterns[] = {"48 8B 05 ? ? ? ? 48 8B 04 C8", "48 8B 05 ? ? ? ? FF C9"};
    for (const wchar_t* name : modules) {
        unsigned long long base = 0;
        DWORD size = 0;
        if (!module_range(pid, name, base, size))
            continue;
        for (const char* pattern : patterns) {
            const unsigned long long hit = scan(pid, base, size, pattern);
            if (!hit)
                continue;
            return hit + 7 + relative_disp(pid, hit + 3);
        }
    }
    return 0;
}

unsigned key_offset(DWORD pid)
{
    unsigned long long base = 0;
    DWORD size = 0;
    if (!module_range(pid, L"win32kbase.sys", base, size))
        return 0;
    const unsigned long long hit = scan(pid, base, size, "48 8D 90 ? ? ? ? E8 ? ? ? ? 0F 57 C0");
    if (!hit)
        return 0;
    const int disp = relative_disp(pid, hit + 3);
    if (disp <= 0)
        return 0;
    return static_cast<unsigned>(disp);
}

void resolve()
{
    if (!mem::detail::vmm || g_keys)
        return;
    PVMMDLL_PROCESS_INFORMATION info = nullptr;
    DWORD count = 0;
    if (!VMMDLL_ProcessGetInformationAll(mem::detail::vmm, &info, &count))
        return;
    for (DWORD i = 0; i < count && !g_keys; ++i) {
        if (!std::strstr(info[i].szNameLong, "csrss.exe"))
            continue;
        const DWORD pid = info[i].dwPID;
        const unsigned long long table = session_table(pid);
        const unsigned offset = table ? key_offset(pid) : 0;
        if (!offset)
            continue;
        for (int slot = 0; slot < 8 && !g_keys; ++slot) {
            const unsigned long long root = read_u64(pid, table);
            const unsigned long long entry = root ? read_u64(pid, root + static_cast<unsigned long long>(slot) * 8) : 0;
            const unsigned long long session = entry ? read_u64(pid, entry) : 0;
            if (session <= 0x7FFFFFFFFFFFull)
                continue;
            g_keys = session + offset;
            g_reader = pid;
        }
    }
    VMMDLL_MemFree(info);
}

int key_byte(int vk)
{
    return (vk * 2) / 8;
}

int key_mask(int vk)
{
    return 1 << ((vk % 4) * 2);
}

} // namespace

namespace mem {

void refresh_keys()
{
    if (!detail::vmm)
        return;
    if (!g_keys)
        resolve();
    if (!g_keys || GetTickCount64() - g_read_at < 15)
        return;
    g_read_at = GetTickCount64();
    unsigned char fresh[64]{};
    const DWORD kernel = g_reader | VMMDLL_PID_PROCESS_WITH_KERNELMEMORY;
    if (!VMMDLL_MemReadEx(detail::vmm, kernel, g_keys, fresh, 64, nullptr, detail::read_flags))
        return;
    int down = 0;
    for (int vk = 1; vk < 256; ++vk) {
        if (fresh[key_byte(vk)] & key_mask(vk))
            ++down;
    }
    if (down <= 16)
        std::memcpy(g_bits, fresh, 64);
}

bool keys_ready()
{
    return g_keys > 0x7FFFFFFFFFFFull;
}

bool key_down(int vk)
{
    if (vk <= 0 || vk >= 256 || !keys_ready())
        return false;
    return (g_bits[key_byte(vk)] & key_mask(vk)) != 0;
}

} // namespace mem
