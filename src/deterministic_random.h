#pragma once

#include <cstdint>

class DeterministicRandom {
  public:
    void seed(uint64_t value);

    uint64_t get_state() const;
    void set_state(uint64_t value);

    uint32_t next();
    int64_t range(int64_t from, int64_t to);
    double unit();

  private:
    uint64_t state = 0x853c49e6748fea9bULL;
};
