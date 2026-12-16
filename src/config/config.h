#pragma once

namespace config {

inline constexpr int k_name_cap = 64;

struct data {
    char process[k_name_cap];
    char module[k_name_cap];
    int menu_key;
    int quit_key;
};

data& get();
void load();
void save();

}
