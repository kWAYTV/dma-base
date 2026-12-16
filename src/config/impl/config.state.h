#pragma once

#include "config/config.h"

#include <cstdio>
#include <filesystem>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace config::detail {

inline data current{};

inline std::filesystem::path file_path()
{
    wchar_t buffer[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    return std::filesystem::path(buffer).parent_path() / "base.cfg";
}

inline void trim(std::string& text)
{
    while (!text.empty() && (text.back() == '\r' || text.back() == ' ' || text.back() == '\t'))
        text.pop_back();
    std::size_t start = 0;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t'))
        ++start;
    if (start)
        text.erase(0, start);
}

inline void copy_name(char* dst, const std::string& value)
{
    std::snprintf(dst, k_name_cap, "%s", value.c_str());
}

}
