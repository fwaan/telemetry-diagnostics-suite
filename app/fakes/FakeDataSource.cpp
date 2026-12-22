#include "FakeDataSource.hpp"
#include <algorithm>
#include <utility>

FakeDataSource::FakeDataSource(Buffer<SampleVariant<double>>& destination, std::vector<FakeSensor> sensors,
                               std::chrono::milliseconds period)
    : destination_(destination), sensors_(std::move(sensors)), period_(period) {}

FakeDataSource::~FakeDataSource() {
    stop();
}

void FakeDataSource::start() {
    if (thread_.joinable())
        return;
    thread_ = std::jthread([this](std::stop_token token) { run(token); });
}

void FakeDataSource::stop() {
    if (!thread_.joinable())
        return;
    thread_.request_stop();   // also wakes up the wait in run()
    thread_.join();
}

void FakeDataSource::setDeviceOnline(const std::string& deviceId, bool online) {
    DeviceStatus st;
    st.device_id = deviceId;
    st.timestamp = std::chrono::system_clock::now();
    st.s = online ? device_status::ONLINE : device_status::OFFLINE;
    destination_.try_push(std::move(st));
    setDeviceSilent(deviceId, !online);   // an offline device does not send samples
}

void FakeDataSource::setDeviceSilent(const std::string& deviceId, bool silent) {
    std::lock_guard lock(mux_);
    std::erase(silent_, deviceId);
    if (silent)
        silent_.push_back(deviceId);
}

void FakeDataSource::run(std::stop_token token) {
    while (!token.stop_requested()) {
        const auto now = std::chrono::system_clock::now();
        {
            std::unique_lock lock(mux_);
            for (const auto& s : sensors_) {
                if (std::ranges::find(silent_, s.key.device_id) != silent_.end())
                    continue;
                // range a bit wider than the limits: sometimes WARNING or CRITICAL
                const double margin = (s.max - s.min) * 0.15;
                std::uniform_real_distribution<double> value(s.min - margin, s.max + margin);
                destination_.try_push(Sample<double>{s.key, now, now, value(rng_)});
            }
            // waits for the period, but wakes up immediately if stop is requested
            wake_.wait_for(lock, token, period_, [] { return false; });
        }
    }
}