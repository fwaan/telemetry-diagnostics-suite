#pragma once
#include <optional>
#include <string>
#include <vector>
#include "DeviceInfo.hpp"

/**
 * @author fwaan
 * @interface DeviceCatalog
 * @brief the devices and sensors as the GUI sees them
 *
 * @details the GUI depends only on this interface. Now it is implemented by InMemoryDeviceCatalog (fake data),
 * later by an adapter over the device registry of the network part.
 * Implementations must be thread safe.
 */
class DeviceCatalog {
public:
    virtual ~DeviceCatalog() = default;

    virtual std::vector<DeviceInfo> devices() const = 0;
    virtual std::optional<DeviceInfo> findDevice(const std::string& deviceId) const = 0;

    /// @returns false if a device with the same id already exists
    virtual bool addDevice(const DeviceInfo& device) = 0;
    /// updates name, description and revision (not the sensors) @returns false if not found
    virtual bool updateDevice(const DeviceInfo& device) = 0;

    /// @returns false if the device does not exist or the sensor id is already used
    virtual bool addSensor(const std::string& deviceId, const SensorInfo& sensor) = 0;
    /// @returns false if the sensor does not exist
    virtual bool updateSensor(const std::string& deviceId, const SensorInfo& sensor) = 0;
    /// @returns false if the sensor does not exist
    virtual bool removeSensor(const std::string& deviceId, const std::string& sensorId) = 0;
};