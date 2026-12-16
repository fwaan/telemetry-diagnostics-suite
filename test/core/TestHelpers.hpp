#pragma once
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <optional>
#include <string>
#include "Buffer.hpp"
#include "Sample.hpp"

namespace testutil {

using namespace std::chrono_literals;

inline std::chrono::system_clock::time_point t0() {
    return std::chrono::system_clock::time_point{} + std::chrono::hours(1000);
}

inline Sample<double> sample(const std::string& device, const std::string& sensor, double value,
                             std::chrono::system_clock::time_point at = t0()) {
    Sample<double> s;
    s.key = {device, sensor};
    s.value = value;
    s.timestamp = at;
    s.reception_time = at;
    return s;
}

/// minimum queue for test purposes, instead of the bondedqueue
template <typename T>
class SimpleQueue final : public Buffer<T> {
public:
    bool try_push(T item) override {
        {
            std::lock_guard lock(mux_);
            if (closed_)
                return false;
            items_.push_back(std::move(item));
        }
        cv_.notify_one();
        return true;
    }

    std::optional<T> pop() override {
        std::unique_lock lock(mux_);
        cv_.wait(lock, [this] { return closed_ || !items_.empty(); });
        if (items_.empty())
            return std::nullopt;
        T item = std::move(items_.front());
        items_.pop_front();
        return item;
    }

    void close() override {
        {
            std::lock_guard lock(mux_);
            closed_ = true;
        }
        cv_.notify_all();
    }

private:
    std::mutex mux_;
    std::condition_variable cv_;
    std::deque<T> items_;
    bool closed_ = false;
};

}