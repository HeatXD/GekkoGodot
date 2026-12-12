#include "deterministic_random.h"

static const uint64_t PCG_MULTIPLIER = 6364136223846793005ULL;
static const uint64_t PCG_INCREMENT = 1442695040888963407ULL;

void DeterministicRandom::seed(uint64_t value) {
    state = 0;
    next();
    state += value;
    next();
}

uint64_t DeterministicRandom::get_state() const {
    return state;
}

void DeterministicRandom::set_state(uint64_t value) {
    state = value;
}

uint32_t DeterministicRandom::next() {
    uint64_t previous = state;
    state = previous * PCG_MULTIPLIER + PCG_INCREMENT;

    uint32_t shifted = uint32_t(((previous >> 18u) ^ previous) >> 27u);
    uint32_t rotation = uint32_t(previous >> 59u);
    return (shifted >> rotation) | (shifted << ((-rotation) & 31));
}

int64_t DeterministicRandom::range(int64_t from, int64_t to) {
    if (to < from) {
        return from;
    }

    uint64_t span = uint64_t(to - from) + 1;
    return from + int64_t(next() % span);
}

double DeterministicRandom::unit() {
    return next() / 4294967296.0;
}
