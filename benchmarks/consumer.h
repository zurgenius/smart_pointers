#pragma once

#include <cstdint>

// The compiler sees an opaque use of the object and a memory barrier, not a CPU fence.
template <class T> inline void keep_value(const T &value) {
#if defined(__GNUC__) || defined(__clang__)
    asm volatile("" : : "g"(&value) : "memory");
#else
#error "These benchmarks require GCC or Clang compiler barriers"
#endif
}

void consume_result(std::uint64_t value);
