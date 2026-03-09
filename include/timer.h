#pragma once

#include <atomic>
#include <chrono>

inline std::chrono::high_resolution_clock::time_point get_current_time_fenced() {
    std::atomic_thread_fence(std::memory_order_seq_cst);
    auto t = std::chrono::high_resolution_clock::now();
    std::atomic_thread_fence(std::memory_order_seq_cst);
    return t;
}

template <class Duration>
inline long long to_ms(const Duration& d) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(d).count();
}
