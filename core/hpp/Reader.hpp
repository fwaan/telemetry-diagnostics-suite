#pragma once
#include <chrono>
#include <mutex>
#include <optional>
#include <stop_token>
#include <thread>
#include <vector>
#include "Analysis.hpp"
#include "Buffer.hpp"
#include "SampleVariant.hpp"

namespace analysis {

    /**
     * @class Reader
     * @brief thread that reads from the Buffer and sends every message to Analysis
     *
     * @details the Buffer receives SampleVariant: a Sample (measure) or a DeviceStatus
     * (device online/offline). The Reader understand which is which with std::visit.
     * It also keeps the read samples aside, which the database-saving process retrieves in blocks using takeSamples()
     */
    class Reader {
    public:
        Reader(Buffer<SampleVariant<double>>& buffer, Analysis& analysis);
        ~Reader();

        Reader(const Reader&) = delete;
        Reader& operator=(const Reader&) = delete;

        void start();

        /// closes the buffer and waits for the thread to end
        void stop();

        /// reads a message from the buffer
        std::optional<SampleVariant<double>> read();

        /// returns the accumulated samples and empties the vector
        std::vector<Sample<double>> takeSamples();

    private:
        void run(std::stop_token token);

        Buffer<SampleVariant<double>>& buffer_;
        Analysis& analysis_;
        std::mutex samples_mux_;
        std::vector<Sample<double>> samples_;
        std::jthread thread_;
    };

}