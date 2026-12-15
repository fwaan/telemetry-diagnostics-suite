#include "Reader.hpp"

#include <type_traits>
#include <utility>
#include <variant>

namespace analysis {

    Reader::Reader(Buffer<SampleVariant<double>>& buffer, Analysis& analysis)
        : buffer_(buffer), analysis_(analysis) {}

    Reader::~Reader() {
        stop();
    }

    void Reader::start() {
        if (thread_.joinable())
            return;
        thread_ = std::jthread([this](std::stop_token token) { run(token); });
    }

    void Reader::stop() {
        if (!thread_.joinable())
            return;
        thread_.request_stop();
        buffer_.close();   // unlocks the waiting pop()
        thread_.join();
    }

    std::optional<SampleVariant<double>> Reader::read() {
        return buffer_.pop();
    }

    std::vector<Sample<double>> Reader::takeSamples() {
        std::lock_guard lock(samples_mux_);
        return std::exchange(samples_, {});
    }

    void Reader::run(std::stop_token token) {
        while (!token.stop_requested()) {
            auto message = read();
            if (!message)
                break;   // buffer closed

            std::visit([this](auto&& m) {
                using T = std::decay_t<decltype(m)>;
                if constexpr (std::is_same_v<T, Sample<double>>) {
                    analysis_.process(m);
                    std::lock_guard lock(samples_mux_);
                    samples_.push_back(m);
                } else {
                    analysis_.update(m);   // DeviceStatus
                }
            }, *message);
        }
    }
}