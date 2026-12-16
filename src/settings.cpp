#include "settings.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

std::filesystem::path config_path()
{
    wchar_t buffer[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    return std::filesystem::path(buffer).parent_path() / "base.cfg";
}

void trim(std::string& text)
{
    while (!text.empty() && (text.back() == '\r' || text.back() == ' ' || text.back() == '\t'))
        text.pop_back();
    std::size_t start = 0;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t'))
        ++start;
    if (start)
        text.erase(0, start);
}

void copy_name(char* dst, const std::string& value)
{
    std::snprintf(dst, settings::kNameCap, "%s", value.c_str());
}

settings::Data g_data{"Game.exe", "Game.exe", VK_INSERT, VK_END};

} // namespace

namespace settings {

Data& get()
{
    return g_data;
}

void load()
{
    const auto path = config_path();
    std::ifstream in(path);
    if (!in) {
        save();
        return;
    }
    std::string line;
    while (std::getline(in, line)) {
        trim(line);
        if (line.empty() || line[0] == '#')
            continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        const std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);
        trim(value);
        if (key == "process")
            copy_name(g_data.process, value);
        else if (key == "module")
            copy_name(g_data.module, value);
        else if (key == "menu")
            g_data.menu_key = std::atoi(value.c_str());
        else if (key == "quit")
            g_data.quit_key = std::atoi(value.c_str());
    }
}

void save()
{
    std::ofstream out(config_path(), std::ios::trunc);
    if (!out)
        return;
    out << "process=" << g_data.process << "\n";
    out << "module=" << g_data.module << "\n";
    out << "menu=" << g_data.menu_key << "\n";
    out << "quit=" << g_data.quit_key << "\n";
}

} // namespace settings
