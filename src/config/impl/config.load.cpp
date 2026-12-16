#include "config/config.h"
#include "config/impl/config.state.h"
#include "game/identity.h"

#include <cstdlib>
#include <fstream>
#include <string>

namespace config {

data& get()
{
    return detail::current;
}

void load()
{
    detail::copy_name(detail::current.process, game::process_name);
    detail::copy_name(detail::current.module, game::module_name);
    detail::current.menu_key = game::menu_key;
    detail::current.quit_key = game::quit_key;

    std::ifstream in(detail::file_path());
    if (!in) {
        save();
        return;
    }
    std::string line;
    while (std::getline(in, line)) {
        detail::trim(line);
        if (line.empty() || line[0] == '#')
            continue;
        const auto eq = line.find('=');
        if (eq == std::string::npos)
            continue;
        const std::string key = line.substr(0, eq);
        std::string value = line.substr(eq + 1);
        detail::trim(value);
        if (key == "process")
            detail::copy_name(detail::current.process, value);
        else if (key == "module")
            detail::copy_name(detail::current.module, value);
        else if (key == "menu")
            detail::current.menu_key = std::atoi(value.c_str());
        else if (key == "quit")
            detail::current.quit_key = std::atoi(value.c_str());
    }
}

} // namespace config
