#include "config/config.h"
#include "config/impl/config.state.h"

#include <fstream>

namespace config {

void save()
{
    std::ofstream out(detail::file_path(), std::ios::trunc);
    if (!out)
        return;
    out << "process=" << detail::current.process << "\n";
    out << "module=" << detail::current.module << "\n";
    out << "menu=" << detail::current.menu_key << "\n";
    out << "quit=" << detail::current.quit_key << "\n";
}

} // namespace config
