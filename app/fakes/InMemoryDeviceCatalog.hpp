#pragma once
#include <mutex>
#include "catalog/DeviceCatalog.hpp"

/**
 * @author fwaan
 * @class InMemoryDeviceCatalog
 * @brief TEMPORARY catalog kept in memory, until the device registry of the network part is ready
 * @details loadExampleDevices() adds the same devices that were in MockData.qml
 */
class InMemoryDeviceCatalog final : public DeviceCatalog {
public:
    /// adds the example devices of MockData.qml
    void loadExampleDevices();

    std::vector<DeviceInfo> devices() const override;
    std::optional<DeviceInfo> findDevice(const std::string& deviceId) const override;
    bool addDevice(const DeviceInfo& device) override;
    bool updateDevice(const DeviceInfo& device) override;
    bool addSensor(const std::string& deviceId, const SensorInfo& sensor) override;
    bool updateSensor(const std::string& deviceId, const SensorInfo& sensor) override;
    bool removeSensor(const std::string& deviceId, const std::string& sensorId) override;

private:
    DeviceInfo* find(const std::string& deviceId);   // call with the mutex locked

    mutable std::mutex mux_;
    std::vector<DeviceInfo> devices_;
};