#include "InMemoryDeviceCatalog.hpp"
#include <algorithm>

void InMemoryDeviceCatalog::loadExampleDevices() {
    addDevice({"DJ-01", "Drone DJ-01", "Civil test drone", "Rev. A", {
                                                                         {"TEMP-M1", "Temperature", "°C", 0.0, 26.0},
                                                                         {"VOLT-B1", "Voltage", "V", 10.0, 12.6},
                                                                         {"ALT-01", "Altitude", "m", 0.0, 200.0},
                                                                         }});
    addDevice({"B2", "Engine bench B2", "Engine test bench", "Rev. C", {
                                                                           {"TEMP-E1", "Temperature", "°C", 20.0, 90.0},
                                                                           {"VIB-01", "Vibration", "mm/s", 0.0, 10.0},
                                                                           }});
    addDevice({"R-7", "Robot R-7", "Industrial robot arm", "Rev. B", {
                                                                         {"CURR-J1", "Current", "A", 0.0, 5.0},
                                                                         }});
    addDevice({"EL-3", "Electronic unit EL-3", "Electronic equipment", "Rev. A", {
                                                                                     {"TEMP-B1", "Temperature", "°C", 0.0, 70.0},
                                                                                     }});
}

std::vector<DeviceInfo> InMemoryDeviceCatalog::devices() const {
    std::lock_guard lock(mux_);
    return devices_;   // a copy: the caller can read it without the mutex
}

std::optional<DeviceInfo> InMemoryDeviceCatalog::findDevice(const std::string& deviceId) const {
    std::lock_guard lock(mux_);
    const auto it = std::ranges::find(devices_, deviceId, &DeviceInfo::device_id);
    if (it == devices_.end())
        return std::nullopt;
    return *it;
}

bool InMemoryDeviceCatalog::addDevice(const DeviceInfo& device) {
    std::lock_guard lock(mux_);
    if (find(device.device_id))
        return false;
    devices_.push_back(device);
    return true;
}

bool InMemoryDeviceCatalog::updateDevice(const DeviceInfo& device) {
    std::lock_guard lock(mux_);
    DeviceInfo* d = find(device.device_id);
    if (!d)
        return false;
    d->name = device.name;
    d->description = device.description;
    d->revision = device.revision;
    return true;
}

bool InMemoryDeviceCatalog::addSensor(const std::string& deviceId, const SensorInfo& sensor) {
    std::lock_guard lock(mux_);
    DeviceInfo* d = find(deviceId);
    if (!d || std::ranges::find(d->sensors, sensor.sensor_id, &SensorInfo::sensor_id) != d->sensors.end())
        return false;
    d->sensors.push_back(sensor);
    return true;
}

bool InMemoryDeviceCatalog::updateSensor(const std::string& deviceId, const SensorInfo& sensor) {
    std::lock_guard lock(mux_);
    DeviceInfo* d = find(deviceId);
    if (!d)
        return false;
    const auto it = std::ranges::find(d->sensors, sensor.sensor_id, &SensorInfo::sensor_id);
    if (it == d->sensors.end())
        return false;
    *it = sensor;
    return true;
}

bool InMemoryDeviceCatalog::removeSensor(const std::string& deviceId, const std::string& sensorId) {
    std::lock_guard lock(mux_);
    DeviceInfo* d = find(deviceId);
    if (!d)
        return false;
    return std::erase_if(d->sensors, [&](const SensorInfo& s) { return s.sensor_id == sensorId; }) > 0;
}

DeviceInfo* InMemoryDeviceCatalog::find(const std::string& deviceId) {
    const auto it = std::ranges::find(devices_, deviceId, &DeviceInfo::device_id);
    return it == devices_.end() ? nullptr : &*it;
}