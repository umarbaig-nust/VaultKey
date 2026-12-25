#pragma once
#include <atomic>

class BenchmarkCounter {
public:
    void increment() { count_.fetch_add(1, std::memory_order_relaxed); }
    unsigned long value() const { return count_.load(std::memory_order_relaxed); }

private:
    std::atomic<unsigned long> count_{0};
};
