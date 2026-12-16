#pragma once

#include <cstdint>

namespace mem {

bool open();
void close();
bool connected();

bool attach(const char* process_name);
unsigned process_id();
unsigned long long module_base(const char* module_name);

bool read(unsigned long long address, void* destination, unsigned size);

template <class T>
bool read_value(unsigned long long address, T& out)
{
    return read(address, &out, static_cast<unsigned>(sizeof(T)));
}

void refresh_keys();
bool keys_ready();
bool key_down(int vk);

// One FPGA round-trip. submit() runs before the batch would cover more than 16 pages.
// A single read larger than that is sent on its own.
class batch {
public:
    batch();
    ~batch();
    batch(const batch&) = delete;
    batch& operator=(const batch&) = delete;

    void add(unsigned long long address, void* destination, unsigned size);
    void submit();

private:
    void* handle_ = nullptr;
    unsigned long long pages_[16]{};
    int count_ = 0;
    bool pending_ = false;
};

}
