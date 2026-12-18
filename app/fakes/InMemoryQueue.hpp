#pragma once
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include "Buffer.hpp"

/**
 * @author fwaan
 * @class InMemoryQueue
 * @brief TEMPORARY fake bounded queue, used by the app until the real Buffer implementation of the network part is merged
 *
 * @details try_push never waits: it returns false if the queue is full or closed.
 * pop waits on the condition variable until an element is available or the queue is closed.
 */
template <typename T>
class InMemoryQueue final : public Buffer<T> {
public:
    explicit InMemoryQueue(std::size_t capacity) : capacity_(capacity) {}

    bool try_push(T item) override {
        {
            std::lock_guard lock(mux_);
            if (closed_ || items_.size() >= capacity_)
                return false;
            items_.push_back(std::move(item));
        }
        not_empty_.notify_one();
        return true;
    }

    std::optional<T> pop() override {
        std::unique_lock lock(mux_);
        not_empty_.wait(lock, [this] { return closed_ || !items_.empty(); });
        if (items_.empty())
            return std::nullopt;   // closed and empty
        T item = std::move(items_.front());
        items_.pop_front();
        return item;
    }

    void close() override {
        {
            std::lock_guard lock(mux_);
            closed_ = true;
        }
        not_empty_.notify_all();
    }

private:
    std::mutex mux_;
    std::condition_variable not_empty_;
    std::deque<T> items_;
    std::size_t capacity_;
    bool closed_ = false;
};