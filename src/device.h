#pragma once

#include <cstdint>

namespace device {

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

// One FPGA round-trip. submit() runs automatically before the batch would
// cover more than 16 pages. A single read larger than that is sent alone.
class Batch {
public:
    Batch();
    ~Batch();
    Batch(const Batch&) = delete;
    Batch& operator=(const Batch&) = delete;

    void add(unsigned long long address, void* destination, unsigned size);
    void submit();

private:
    void* handle_ = nullptr;
    unsigned long long pages_[16]{};
    int count_ = 0;
    bool pending_ = false;
};

}
