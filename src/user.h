#pragma once

struct ImDrawList;

namespace user {

struct View {
    bool attached = false;
    unsigned pid = 0;
    unsigned long long module_base = 0;
};

void frame(ImDrawList* draw, const View& view);

}
