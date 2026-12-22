#pragma once
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <random>
#include <stop_token>
#include <thread>
#include <vector>
#include "Buffer.hpp"
#include "SampleVariant.hpp"
#include "SensorKey.hpp"

/**
 * @author fwaan
 * @class FakeDataSource
 * @brief TEMPORARY fake producer that does what the Ingress will do: pushes SampleVariant into the Buffer from its own thread
 *
 * @details every period it pushes a random value for each sensor, a bit outside the limits sometimes,
 * so OK / WARNING / CRITICAL can be seen. When the network part is ready it is replaced by the Ingress in main.cpp
 */
class FakeDataSource {
public:
    struct FakeSensor {
        SensorKey key;
        double min;
        double max;
    };

    FakeDataSource(Buffer<SampleVariant<double>>& destination, std::vector<FakeSensor> sensors,
                   std::chrono::milliseconds period = std::chrono::milliseconds(500));
    ~FakeDataSource();

    FakeDataSource(const FakeDataSource&) = delete;
    FakeDataSource& operator=(const FakeDataSource&) = delete;

    void start();
    void stop();

    /// pushes a DeviceStatus, like a device that connects or disconnects
    void setDeviceOnline(const std::string& deviceId, bool online);

    /// stops (or restarts) the samples of a device without sending the status: its sensors become STALE
    void setDeviceSilent(const std::string& deviceId, bool silent);

private:
    void run(std::stop_token token);

    Buffer<SampleVariant<double>>& destination_;
    std::vector<FakeSensor> sensors_;
    std::chrono::milliseconds period_;
    std::mt19937 rng_{std::random_device{}()};

    std::mutex mux_;
    std::condition_variable_any wake_;
    std::vector<std::string> silent_;   // devices that do not send samples
    std::jthread thread_;
};