#pragma once

namespace settings {

inline constexpr int kNameCap = 64;

struct Data {
    char process[kNameCap];
    char module[kNameCap];
    int menu_key;
    int quit_key;
};

Data& get();
void load();
void save();

}
